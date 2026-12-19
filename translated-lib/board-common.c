/**
 * @file board-common.c
 * @brief Shared functions for inkplates.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   src/boards/BoardCommon.cpp
 *   https://github.com/SolderedElectronics/Inkplate-ESP-IDF-component
 *
 * DISCLAIMER: This is a machine-assisted C++ -> C translation, not a
 * hand-reviewed rewrite. Numbers, macros and register values are copied
 * verbatim from the C++ source. C has no default arguments, so the C++
 * defaults are explicit parameters here.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "string.h"

#include "board-common.h"
#include "graphics-defs.h"
#include "i2c.h"
#include "inkplate10.h"
#include "pcal.h"
#include "sd-card.h"
#include "tps.h"

#define NVS_NAMESPACE "inkplate"
#define NVS_VCOM_KEY "vcom"

static const char *TAG = "INKPLATE";

#define _swap_int16_t(a, b)                                                    \
  {                                                                            \
    int16_t t = (a);                                                           \
    (a) = (b);                                                                 \
    (b) = t;                                                                   \
  }

/* BoardBase::getRotation(): default implementation in BoardBase.h. */
static uint8_t get_rotation(void) { return 0; }

/* -------------------------------------------------------------------------- */
/*                         Global peripheral instances                        */
/*           shared by all board implementations (except Inkplate2)           */
/* -------------------------------------------------------------------------- */

/* In C++ these are global objects whose constructors run before app_main();
 * in C they are zero-initialised and set up by
 * board_common_init_peripherals(), called in the same order as the C++
 * constructors: I2C i2c; PCAL expander1(IO_INT_ADDR, i2c); PCAL
 * expander2(IO_EXT_ADDR, i2c); TPS tps(i2c);
 * SDCard sdCard(expander1, SD_PMOS_PIN); */
i2c_t i2c;
pcal_t expander1;
pcal_t expander2;
tps_t tps;
sd_card_t sd_card;

void board_common_init_peripherals(void) {
  i2c_init(&i2c);
  pcal_init(&expander1, IO_INT_ADDR, &i2c);
  pcal_init(&expander2, IO_EXT_ADDR, &i2c);
  tps_init(&tps, &i2c);
  sd_card_init(&sd_card, &expander1, SD_PMOS_PIN);
}

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */

/* BoardCommon::BoardCommon() */
void board_common_init(board_common_t *self, uint16_t einkWidth,
                       uint16_t einkHeight, uint8_t cleanCycles1,
                       uint8_t cleanCycles0) {
  self->m_einkWidth = einkWidth;
  self->m_einkHeight = einkHeight;
  self->m_cleanCycles1 = cleanCycles1;
  self->m_cleanCycles0 = cleanCycles0;

  /* default member initializers from BoardCommon.h */
  self->m_displayMode = GRAYSCALE;
  self->m_framebufferColor = NULL;
  self->m_framebuffer = NULL;
  self->m_newFramebuffer = NULL;
  self->m_waveformBuffer = NULL;
  self->m_partialUpdateLimiter = 10;
  self->m_partialUpdateCounter = 0;
  self->m_blockPartial = true;
  self->m_panelState = false;
}

/* BoardCommon::setDisplayMode() */
void board_common_set_display_mode(board_common_t *self, displayMode_t mode) {
  const char *name;
  if (mode == BLACK_AND_WHITE)
    name = "Black and white";
  else if (mode == GRAYSCALE)
    name = "Grayscale";
  else
    name = "Wrong display mode selected, defaulting to grayscale.";

  ESP_LOGI(TAG, "Selected display mode: %s", name);
  self->m_displayMode = mode;
}

/* BoardCommon::getDisplayMode() */
displayMode_t board_common_get_display_mode(board_common_t *self) {
  return self->m_displayMode;
}

/* BoardCommon::clearDisplay() */
void board_common_clear_display(board_common_t *self) {
  if (self->m_displayMode == BLACK_AND_WHITE)
    memset(self->m_newFramebuffer, 0x00,
           self->m_einkWidth * self->m_einkHeight / 8);
  else if (self->m_displayMode == GRAYSCALE)
    memset(self->m_framebufferColor, 0xFF,
           self->m_einkWidth * self->m_einkHeight / 2);

  ESP_LOGI(TAG, "Display cleared.");
}

/* BoardCommon::fillDisplay() */
void board_common_fill_display(board_common_t *self) {
  if (self->m_displayMode == BLACK_AND_WHITE)
    memset(self->m_newFramebuffer, 0xFF,
           self->m_einkWidth * self->m_einkHeight / 8);
  else if (self->m_displayMode == GRAYSCALE)
    memset(self->m_framebufferColor, 0x00,
           self->m_einkWidth * self->m_einkHeight / 2);

  ESP_LOGI(TAG, "Display filled.");
}

/* BoardCommon::writePixelInternal() */
void board_common_write_pixel_internal(board_common_t *self, int16_t x,
                                       int16_t y, uint16_t color) {
  int16_t x0 = x, y0 = y;

  uint8_t r = get_rotation();
  int16_t logW = (r == 1 || r == 3) ? self->m_einkHeight : self->m_einkWidth;
  int16_t logH = (r == 1 || r == 3) ? self->m_einkWidth : self->m_einkHeight;
  if (x0 < 0 || y0 < 0 || x0 >= logW || y0 >= logH)
    return;

  switch (r) {
  case 1:
    _swap_int16_t(x0, y0);
    x0 = self->m_einkWidth - x0 - 1;
    break;
  case 2:
    x0 = self->m_einkWidth - x0 - 1;
    y0 = self->m_einkHeight - y0 - 1;
    break;
  case 3:
    _swap_int16_t(x0, y0);
    y0 = self->m_einkHeight - y0 - 1;
    break;
  default:
    break;
  }

  if (self->m_displayMode == BLACK_AND_WHITE) {
    int x1 = x0 >> 3;
    int x_sub = x0 & 7;
    uint8_t temp =
        *(self->m_newFramebuffer + (self->m_einkWidth / 8) * y0 + x1);
    *(self->m_newFramebuffer + (self->m_einkWidth / 8) * y0 + x1) =
        (~pixelMaskLUT[x_sub] & temp) | (color ? pixelMaskLUT[x_sub] : 0);
  } else if (self->m_displayMode == GRAYSCALE) {
    color &= 7;
    int x1 = x0 >> 1;
    int x_sub = x0 & 1;
    uint8_t temp =
        *(self->m_framebufferColor + (E_INK_WIDTH / 2) * y0 + x1);
    *(self->m_framebufferColor + (E_INK_WIDTH / 2) * y0 + x1) =
        (pixelMaskGLUT[x_sub] & temp) | (x_sub ? color : color << 4);
  }
}

/* BoardCommon::display() */
esp_err_t board_common_display(board_common_t *self, bool leaveOn) {
  esp_err_t ret = ESP_OK;
  if (self->m_displayMode == BLACK_AND_WHITE)
    ret = inkplate10_display1b((inkplate10_t *)self, leaveOn);
  else if (self->m_displayMode == GRAYSCALE)
    ret = inkplate10_display3b((inkplate10_t *)self, leaveOn);

  ESP_LOGI(TAG, "Content displayed.");
  return ret;
}

/* BoardCommon::blockGpioPins() */
void board_common_block_gpio_pins(board_common_t *self) {
  (void)self;
  pcal_block_pin(&expander1, WAKEUP);
  pcal_block_pin(&expander1, PWRUP);
  pcal_block_pin(&expander1, VCOM);
  pcal_block_pin(&expander1, OE);
  pcal_block_pin(&expander1, GMOD);
  pcal_block_pin(&expander1, SPV);
}

/* BoardCommon::setFullUpdateThreshold() */
void board_common_set_full_update_threshold(board_common_t *self,
                                            uint16_t numberOfPartialUpdates) {
  self->m_partialUpdateLimiter = numberOfPartialUpdates;

  if (numberOfPartialUpdates != 0)
    self->m_blockPartial = true;
}

/* BoardCommon::cleanBurnIn() */
void board_common_clean_burn_in(board_common_t *self, uint8_t clearCycles,
                                uint16_t cyclesDelay) {
  inkplate10_eink_on((inkplate10_t *)self);

  while (clearCycles) {
    inkplate10_clean((inkplate10_t *)self, 1, self->m_cleanCycles1);
    inkplate10_clean((inkplate10_t *)self, 2, 1);
    inkplate10_clean((inkplate10_t *)self, 0, self->m_cleanCycles0);
    inkplate10_clean((inkplate10_t *)self, 2, 1);
    inkplate10_clean((inkplate10_t *)self, 1, self->m_cleanCycles1);
    inkplate10_clean((inkplate10_t *)self, 2, 1);
    inkplate10_clean((inkplate10_t *)self, 0, self->m_cleanCycles0);
    inkplate10_clean((inkplate10_t *)self, 2, 1);

    vTaskDelay(pdMS_TO_TICKS(cyclesDelay));
    clearCycles--;
  }
}

/* BoardCommon::readBattery() */
double board_common_read_battery(board_common_t *self) {
  (void)self;
  pcal_set_level(&expander1, IO_NUM_B1, 1, true);
  esp_rom_delay_us(5000);

  adc_oneshot_unit_handle_t adcHandle;
  adc_oneshot_unit_init_cfg_t initCfg = {0};
  initCfg.unit_id = ADC_UNIT_1;
  adc_oneshot_new_unit(&initCfg, &adcHandle);

  adc_oneshot_chan_cfg_t chanCfg = {0};
  chanCfg.atten = ADC_ATTEN_DB_12;
  chanCfg.bitwidth = ADC_BITWIDTH_12;
  adc_oneshot_config_channel(adcHandle, ADC_CHANNEL_7, &chanCfg);

  adc_cali_handle_t caliHandle = NULL;
  adc_cali_line_fitting_config_t caliCfg = {0};
  caliCfg.unit_id = ADC_UNIT_1;
  caliCfg.atten = ADC_ATTEN_DB_12;
  caliCfg.bitwidth = ADC_BITWIDTH_12;
  bool calibrated =
      (adc_cali_create_scheme_line_fitting(&caliCfg, &caliHandle) == ESP_OK);

  int raw = 0, mv = 0;
  adc_oneshot_read(adcHandle, ADC_CHANNEL_7, &raw);
  if (calibrated) {
    adc_cali_raw_to_voltage(caliHandle, raw, &mv);
    adc_cali_delete_scheme_line_fitting(caliHandle);
  }
  adc_oneshot_del_unit(adcHandle);

  pcal_set_level(&expander1, IO_NUM_B1, 0, true);

  return ((double)mv * 2.0 / 1000.0);
}

/* BoardCommon::setVCOM() */
esp_err_t board_common_set_vcom(board_common_t *self, double vcom) {
  if (vcom < -5.0 || vcom > 0.0)
    return ESP_ERR_INVALID_ARG;

  esp_err_t ret = inkplate10_eink_on((inkplate10_t *)self);
  if (ret != ESP_OK)
    return ret;

  ret = tps_write_vcom(&tps, vcom, &expander1);
  inkplate10_eink_off((inkplate10_t *)self);

  if (ret != ESP_OK)
    return ret;

  nvs_handle_t nvs;
  if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs) == ESP_OK) {
    int32_t stored = (int32_t)(vcom * 100.0);
    nvs_set_i32(nvs, NVS_VCOM_KEY, stored);
    nvs_commit(nvs);
    nvs_close(nvs);
  }

  return ESP_OK;
}

/* BoardCommon::getVCOM() */
double board_common_get_vcom(board_common_t *self) {
  (void)self;
  nvs_handle_t nvs;
  if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs) != ESP_OK)
    return 0.0;

  int32_t stored = 0;
  esp_err_t ret = nvs_get_i32(nvs, NVS_VCOM_KEY, &stored);
  nvs_close(nvs);

  if (ret != ESP_OK)
    return 0.0;

  return stored / 100.0;
}

/* BoardCommon::getStoredVCOM() */
double board_common_get_stored_vcom(board_common_t *self) {
  if (inkplate10_eink_on((inkplate10_t *)self) != ESP_OK)
    return 0.0;

  double vcom = tps_read_vcom(&tps);
  inkplate10_eink_off((inkplate10_t *)self);
  return vcom;
}

/* BoardCommon::readTemperature() */
int8_t board_common_read_temperature(board_common_t *self) {
  if (inkplate10_eink_on((inkplate10_t *)self) != ESP_OK)
    return 0;

  int8_t temp = tps_read_temperature(&tps);
  inkplate10_eink_off((inkplate10_t *)self);
  ESP_LOGI(TAG, "Temperature: %d", temp);
  return temp;
}

/* BoardCommon::sdCardInit() */
esp_err_t board_common_sd_card_init(board_common_t *self) {
  (void)self;
  return sd_card_mount(&sd_card);
}

/* BoardCommon::sdCardSleep() */
esp_err_t board_common_sd_card_sleep(board_common_t *self) {
  (void)self;
  return sd_card_sleep(&sd_card);
}

/* BoardCommon::getMountPoint() */
const char *board_common_get_mount_point(board_common_t *self) {
  (void)self;
  return sd_card_get_mount_point(&sd_card);
}

/* -------------------------------------------------------------------------- */
/*                             Protected functions                            */
/* -------------------------------------------------------------------------- */

/* BoardCommon::vscanStart() */
void board_common_vscan_start(board_common_t *self) {
  (void)self;
  CKV_SET;
  esp_rom_delay_us(7);
  SPV_CLEAR;
  esp_rom_delay_us(10);
  CKV_CLEAR;
  esp_rom_delay_us(0);
  CKV_SET;
  esp_rom_delay_us(8);
  SPV_SET;
  esp_rom_delay_us(10);
  CKV_CLEAR;
  esp_rom_delay_us(0);
  CKV_SET;
  esp_rom_delay_us(18);
  CKV_CLEAR;
  esp_rom_delay_us(0);
  CKV_SET;
  esp_rom_delay_us(18);
  CKV_CLEAR;
  esp_rom_delay_us(0);
  CKV_SET;
}

/* BoardCommon::vscanEnd() */
void board_common_vscan_end(board_common_t *self) {
  (void)self;
  CKV_CLEAR;
  LE_SET;
  LE_CLEAR;
  esp_rom_delay_us(0);
}

/* BoardCommon::setPanelState() */
void board_common_set_panel_state(board_common_t *self, bool state) {
  self->m_panelState = state;
}

/* BoardCommon::getPanelState() */
bool board_common_get_panel_state(board_common_t *self) {
  return self->m_panelState;
}

/* BoardCommon::pmicBegin() */
esp_err_t board_common_pmic_begin(board_common_t *self) {
  (void)self;
  WAKEUP_SET;
  esp_rom_delay_us(1000);
  esp_err_t ret = tps_init_sequences(&tps);
  esp_rom_delay_us(1000);
  WAKEUP_CLEAR;
  return ret;
}
