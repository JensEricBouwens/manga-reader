/**
 * @file inkplate10.c
 * @brief Driver for Inkplate 10 board.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   src/boards/Inkplate10.cpp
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
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "string.h"

#include "board-common.h"
#include "inkplate10.h"
#include "pins.h"

/* Peripherals defined in board-common.c */
extern pcal_t expander2;
extern tps_t tps;
extern i2c_t i2c;

static const char *TAG = "INKPLATE10";

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */

/* Inkplate10::Inkplate10() */
void inkplate10_init(inkplate10_t *self) {
  board_common_init(&self->base, E_INK_WIDTH, E_INK_HEIGHT, 12, 9);

  /* default member initializers from Inkplate10.h */
  self->m_glut = NULL;
  self->m_glut2 = NULL;
  self->m_pinLUT = NULL;

  ESP_ERROR_CHECK(inkplate10_init_buffers(self));
  inkplate10_calculate_luts(self);
  inkplate10_gpio_init(self);
  board_common_block_gpio_pins(&self->base);
  ESP_ERROR_CHECK(board_common_pmic_begin(&self->base));
  /* rtc.begin(i2c.getBusHandle()); - RTC is not translated in this port */

  ESP_LOGI(TAG, "Initialization finished!");
}

/* Inkplate10::partialUpdate() */
uint32_t inkplate10_partial_update(inkplate10_t *self, bool forced,
                                   bool leaveOn) {
  if (self->base.m_displayMode == GRAYSCALE) {
    ESP_LOGI(TAG, "Selected display mode does not support partial updating.");
    return 0;
  }

  if (self->base.m_blockPartial && !forced) {
    inkplate10_display1b(self, leaveOn);
    return 0;
  }

  if (self->base.m_partialUpdateCounter >=
          self->base.m_partialUpdateLimiter &&
      self->base.m_partialUpdateLimiter != 0) {
    ESP_LOGI(TAG, "Partial update limit reached, forcing full update.");
    inkplate10_display1b(self, leaveOn);
    self->base.m_partialUpdateCounter = 0;
    return 0;
  }

  uint32_t position =
      (self->base.m_einkWidth * self->base.m_einkHeight / 8) - 1;
  uint32_t n = (self->base.m_einkWidth * self->base.m_einkHeight / 4) - 1;
  uint8_t diffWhite, diffBlack;
  uint8_t data = 0;
  uint32_t send;
  uint32_t changeCount = 0;

  for (int i = 0; i < self->base.m_einkHeight; i++) {
    for (int j = 0; j < self->base.m_einkWidth / 8; j++) {
      diffWhite = *(self->base.m_framebuffer + position) &
                  ~*(self->base.m_newFramebuffer + position);
      diffBlack = ~*(self->base.m_framebuffer + position) &
                  *(self->base.m_newFramebuffer + position);
      if (diffWhite) {
        for (int bv = 1; bv < 256; bv <<= 1)
          if (diffWhite & bv)
            changeCount++;
      }
      position--;
      *(self->base.m_waveformBuffer + n) =
          LUTW[diffWhite >> 4] & LUTB[diffBlack >> 4];
      n--;
      *(self->base.m_waveformBuffer + n) =
          LUTW[diffWhite & 0x0F] & LUTB[diffBlack & 0x0F];
      n--;
    }
  }

  if (inkplate10_eink_on(self) != ESP_OK)
    return 0;

  for (int k = 0; k < 5; k++) {
    board_common_vscan_start(&self->base);
    n = (self->base.m_einkWidth * self->base.m_einkHeight / 4) - 1;

    for (int i = 0; i < self->base.m_einkHeight; i++) {
      data = *(self->base.m_waveformBuffer + n);
      send = self->m_pinLUT[data];
      inkplate10_hscan_start(self, send);
      n--;

      for (int j = 0; j < (self->base.m_einkWidth / 4) - 1; j++) {
        data = *(self->base.m_waveformBuffer + n);
        send = self->m_pinLUT[data];
        GPIO.out_w1ts = send | CL;
        GPIO.out_w1tc = DATA | CL;
        n--;
      }
      GPIO.out_w1ts = send | CL;
      GPIO.out_w1tc = DATA | CL;
      board_common_vscan_end(&self->base);
    }
    esp_rom_delay_us(230);
  }

  inkplate10_clean(self, 2, 2);
  inkplate10_clean(self, 3, 1);
  board_common_vscan_start(&self->base);

  if (inkplate10_eink_on(self) != ESP_OK)
    inkplate10_eink_off(self);

  memcpy(self->base.m_framebuffer, self->base.m_newFramebuffer,
         self->base.m_einkWidth * self->base.m_einkHeight / 8);

  if (self->base.m_partialUpdateLimiter != 0)
    self->base.m_partialUpdateCounter++;

  return changeCount;
}

/* Inkplate10::einkOn() */
esp_err_t inkplate10_eink_on(inkplate10_t *self) {
  if (board_common_get_panel_state(&self->base))
    return ESP_OK;

  WAKEUP_SET;
  esp_rom_delay_us(5000);

  tps_enable_rails(&tps);
  tps_set_power_up_sequence(&tps, TPS_PWRUP_SEQ);
  tps_set_power_down_sequence(&tps, TPS_PWRDN_SEQ);

  inkplate10_pins_as_outputs(self);
  LE_CLEAR;
  CL_CLEAR;

  SPH_SET;
  GMOD_SET;
  SPV_SET;
  CKV_CLEAR;
  OE_CLEAR;
  PWRUP_SET;
  board_common_set_panel_state(&self->base, true);

  if (!tps_wait_power_good(&tps, true)) {
    inkplate10_eink_off(self);
    return ESP_ERR_TIMEOUT;
  }

  ESP_LOGI(TAG, "Eink turned on.");

  VCOM_SET;
  OE_SET;
  return ESP_OK;
}

/* Inkplate10::einkOff() */
esp_err_t inkplate10_eink_off(inkplate10_t *self) {
  if (!board_common_get_panel_state(&self->base))
    return ESP_OK;

  VCOM_CLEAR;
  OE_CLEAR;
  GMOD_CLEAR;
  GPIO.out &= ~(DATA | LE | CL);

  CKV_CLEAR;
  SPH_CLEAR;
  SPV_CLEAR;
  PWRUP_CLEAR;

  tps_wait_power_good(&tps, false);

  WAKEUP_CLEAR;
  esp_err_t ret = tps_disable_rails(&tps);

  inkplate10_pins_zstate(self);
  board_common_set_panel_state(&self->base, false);

  ESP_LOGI(TAG, "Eink turned off.");
  return ret;
}

/* Inkplate10::setWaveform() */
esp_err_t inkplate10_set_waveform(inkplate10_t *self, uint8_t waveformNumber,
                                  bool burnToEEPROM) {
  if (waveformNumber < 1 || waveformNumber > 5)
    return ESP_ERR_INVALID_ARG;

  uint8_t index = waveformNumber - 1;
  esp_err_t ret =
      inkplate10_change_waveform(self, (uint8_t *)waveformList[index]);
  if (ret != ESP_OK)
    return ret;

  if (!burnToEEPROM)
    return ESP_OK;

  struct waveformData waveformEEPROM;
  waveformEEPROM.waveformId = INKPLATE10_WAVEFORM1 + index;
  memcpy(&waveformEEPROM.waveform, waveformList[index],
         sizeof(waveformEEPROM.waveform));
  waveformEEPROM.checksum = inkplate10_calculate_checksum(waveformEEPROM);

  return inkplate10_burn_waveform_to_eeprom(waveformEEPROM);
}

/* Inkplate10::getWaveformFromEEPROM() */
esp_err_t inkplate10_get_waveform_from_eeprom(
    inkplate10_t *self, struct waveformData *waveformData) {
  (void)self;
  nvs_handle_t handle;
  esp_err_t ret;

  ret = nvs_open("inkplate", NVS_READONLY, &handle);
  if (ret != ESP_OK)
    return ret;

  size_t size = sizeof(struct waveformData);
  ret = nvs_get_blob(handle, "waveform", waveformData, &size);
  nvs_close(handle);
  if (ret != ESP_OK)
    return ret;

  return (inkplate10_calculate_checksum(*waveformData) ==
          waveformData->checksum)
             ? ESP_OK
             : ESP_ERR_INVALID_CRC;
}

/* Inkplate10::changeWaveform() */
esp_err_t inkplate10_change_waveform(inkplate10_t *self, uint8_t *waveform) {
  if (!waveform)
    return ESP_ERR_INVALID_ARG;
  memcpy(waveform3Bit, waveform, sizeof(waveform3Bit));
  inkplate10_calculate_luts(self);
  return ESP_OK;
}

/* -------------------------------------------------------------------------- */
/*                              Private functions                             */
/* -------------------------------------------------------------------------- */

/* Inkplate10::initBuffers() */
esp_err_t inkplate10_init_buffers(inkplate10_t *self) {
  self->base.m_framebufferColor = (uint8_t *)heap_caps_malloc(
      E_INK_WIDTH * E_INK_HEIGHT / 2, MALLOC_CAP_SPIRAM);
  if (!self->base.m_framebufferColor)
    return ESP_ERR_NO_MEM;
  memset(self->base.m_framebufferColor, 0xFF, E_INK_WIDTH * E_INK_HEIGHT / 2);

  self->base.m_framebuffer = (uint8_t *)heap_caps_malloc(
      E_INK_WIDTH * E_INK_HEIGHT / 8, MALLOC_CAP_SPIRAM);
  if (!self->base.m_framebuffer)
    return ESP_ERR_NO_MEM;
  memset(self->base.m_framebuffer, 0x00, E_INK_WIDTH * E_INK_HEIGHT / 8);

  self->base.m_newFramebuffer = (uint8_t *)heap_caps_malloc(
      E_INK_WIDTH * E_INK_HEIGHT / 8, MALLOC_CAP_SPIRAM);
  if (!self->base.m_newFramebuffer)
    return ESP_ERR_NO_MEM;
  memset(self->base.m_newFramebuffer, 0x00, E_INK_WIDTH * E_INK_HEIGHT / 8);

  self->base.m_waveformBuffer = (uint8_t *)heap_caps_malloc(
      E_INK_WIDTH * E_INK_HEIGHT / 4, MALLOC_CAP_SPIRAM);
  if (!self->base.m_waveformBuffer)
    return ESP_ERR_NO_MEM;
  memset(self->base.m_waveformBuffer, 0x00, E_INK_WIDTH * E_INK_HEIGHT / 4);

  self->m_glut = (uint32_t *)heap_caps_malloc(
      9 * 256 * sizeof(uint32_t), MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  if (!self->m_glut)
    return ESP_ERR_NO_MEM;

  self->m_glut2 = (uint32_t *)heap_caps_malloc(
      9 * 256 * sizeof(uint32_t), MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  if (!self->m_glut2)
    return ESP_ERR_NO_MEM;

  self->m_pinLUT = (uint32_t *)heap_caps_malloc(
      256 * sizeof(uint32_t), MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  if (!self->m_pinLUT)
    return ESP_ERR_NO_MEM;

  return ESP_OK;
}

/* Inkplate10::calculateLUTs() */
void inkplate10_calculate_luts(inkplate10_t *self) {
  for (int j = 0; j < 9; ++j)
    for (int i = 0; i < 256; ++i) {
      uint8_t z =
          (waveform3Bit[i & 0x07][j] << 2) | (waveform3Bit[(i >> 4) & 0x07][j]);
      self->m_glut[j * 256 + i] =
          ((z & 0B00000011) << 4) | (((z & 0B00001100) >> 2) << 18) |
          (((z & 0B00010000) >> 4) << 23) | (((z & 0B11100000) >> 5) << 25);
      z = ((waveform3Bit[i & 0x07][j] << 2) |
           (waveform3Bit[(i >> 4) & 0x07][j]))
          << 4;
      self->m_glut2[j * 256 + i] =
          ((z & 0B00000011) << 4) | (((z & 0B00001100) >> 2) << 18) |
          (((z & 0B00010000) >> 4) << 23) | (((z & 0B11100000) >> 5) << 25);
    }
}

/* Inkplate10::display3b() */
esp_err_t inkplate10_display3b(inkplate10_t *self, bool leaveOn) {
  esp_err_t ret = inkplate10_eink_on(self);
  if (ret != ESP_OK) {
    ESP_LOGI(TAG, "Display is not on!");
    return ret;
  }

  inkplate10_clean(self, 1, 1);
  inkplate10_clean(self, 0, 10);
  inkplate10_clean(self, 2, 1);
  inkplate10_clean(self, 1, 10);
  inkplate10_clean(self, 2, 1);
  inkplate10_clean(self, 0, 10);
  inkplate10_clean(self, 2, 1);
  inkplate10_clean(self, 1, 10);

  for (int k = 0; k < 9; k++) {
    uint8_t *dp =
        self->base.m_framebufferColor + E_INK_WIDTH * E_INK_HEIGHT / 2;
    board_common_vscan_start(&self->base);

    for (int i = 0; i < E_INK_HEIGHT; i++) {
      uint32_t t = self->m_glut2[k * 256 + (*(--dp))];
      t |= self->m_glut[k * 256 + (*(--dp))];
      inkplate10_hscan_start(self, t);
      t = self->m_glut2[k * 256 + (*(--dp))];
      t |= self->m_glut[k * 256 + (*(--dp))];
      GPIO.out_w1ts = t | CL;
      GPIO.out_w1tc = DATA | CL;

      for (int j = 0; j < ((E_INK_WIDTH / 8) - 1); j++) {
        t = self->m_glut2[k * 256 + (*(--dp))];
        t |= self->m_glut[k * 256 + (*(--dp))];
        GPIO.out_w1ts = t | CL;
        GPIO.out_w1tc = DATA | CL;
        t = self->m_glut2[k * 256 + (*(--dp))];
        t |= self->m_glut[k * 256 + (*(--dp))];
        GPIO.out_w1ts = t | CL;
        GPIO.out_w1tc = DATA | CL;
      }

      GPIO.out_w1ts = CL;
      GPIO.out_w1tc = DATA | CL;
      board_common_vscan_end(&self->base);
    }
    esp_rom_delay_us(230);
  }

  inkplate10_clean(self, 3, 1);
  board_common_vscan_start(&self->base);

  if (!leaveOn)
    inkplate10_eink_off(self);

  return ESP_OK;
}

/* Inkplate10::display1b() */
esp_err_t inkplate10_display1b(inkplate10_t *self, bool leaveOn) {
  esp_err_t ret = inkplate10_eink_on(self);
  if (ret != ESP_OK) {
    ESP_LOGI(TAG, "Display is not on!");
    return ret;
  }

  inkplate10_clean(self, 0, 1);
  inkplate10_clean(self, 1, 18);
  inkplate10_clean(self, 2, 1);
  inkplate10_clean(self, 0, 18);
  inkplate10_clean(self, 2, 1);
  inkplate10_clean(self, 1, 18);
  inkplate10_clean(self, 2, 1);
  inkplate10_clean(self, 0, 18);
  inkplate10_clean(self, 2, 1);

  memcpy(self->base.m_framebuffer, self->base.m_newFramebuffer,
         E_INK_WIDTH * E_INK_HEIGHT / 8);

  for (int k = 0; k < 5; k++) {
    uint32_t pos = (E_INK_HEIGHT * E_INK_WIDTH / 8) - 1;
    board_common_vscan_start(&self->base);

    for (int i = 0; i < E_INK_HEIGHT; i++) {
      uint8_t dram = *(self->base.m_framebuffer + pos);
      uint8_t data = LUTB[(dram >> 4) & 0x0F];
      inkplate10_hscan_start(self, self->m_pinLUT[data]);
      data = LUTB[dram & 0x0F];
      GPIO.out_w1ts = self->m_pinLUT[data] | CL;
      GPIO.out_w1tc = DATA | CL;
      pos--;

      for (int j = 0; j < ((E_INK_WIDTH / 8) - 1); j++) {
        dram = *(self->base.m_framebuffer + pos);
        data = LUTB[(dram >> 4) & 0x0F];
        GPIO.out_w1ts = self->m_pinLUT[data] | CL;
        GPIO.out_w1tc = DATA | CL;
        data = LUTB[dram & 0x0F];
        GPIO.out_w1ts = self->m_pinLUT[data] | CL;
        GPIO.out_w1tc = DATA | CL;
        pos--;
      }
      GPIO.out_w1ts = CL;
      GPIO.out_w1tc = DATA | CL;
      board_common_vscan_end(&self->base);
    }
    esp_rom_delay_us(230);
  }

  inkplate10_clean(self, 2, 2);
  inkplate10_clean(self, 3, 1);
  board_common_vscan_start(&self->base);

  if (!leaveOn)
    inkplate10_eink_off(self);

  self->base.m_blockPartial = false;
  return ESP_OK;
}

/* Inkplate10::hscanStart() */
void inkplate10_hscan_start(inkplate10_t *self, uint32_t data) {
  (void)self;
  SPH_CLEAR;
  GPIO.out_w1ts = data | CL;
  GPIO.out_w1tc = DATA | CL;
  SPH_SET;
  CKV_SET;
}

/* Inkplate10::gpioInit() */
void inkplate10_gpio_init(inkplate10_t *self) {
  pcal_set_level(&expander1, IO_NUM_B1, 0, true);

  pcal_set_direction(&expander1, VCOM, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, PWRUP, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, WAKEUP, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, GPIO0_ENABLE, IO_MODE_OUTPUT, true);
  pcal_set_level(&expander1, GPIO0_ENABLE, 1, true);

  pcal_set_direction(&expander1, IO_NUM_B6, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, IO_NUM_B7, IO_MODE_OUTPUT, true);
  pcal_set_level(&expander1, IO_NUM_B6, 0, true);
  pcal_set_level(&expander1, IO_NUM_B7, 0, true);

  gpio_set_direction(GPIO_NUM_12, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_13, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_14, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_15, GPIO_MODE_INPUT);

  pcal_set_direction(&expander1, SD_PMOS_PIN, IO_MODE_INPUT, true);

  gpio_set_direction(GPIO_NUM_0, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_32, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_33, GPIO_MODE_OUTPUT);
  pcal_set_direction(&expander1, OE, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, GMOD, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, SPV, IO_MODE_OUTPUT, true);

  gpio_set_direction(GPIO_NUM_4, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_5, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_18, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_19, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_23, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_26, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_27, GPIO_MODE_OUTPUT);

  pcal_set_direction(&expander1, IO_NUM_B2, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, IO_NUM_B3, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, IO_NUM_B4, IO_MODE_OUTPUT, true);
  pcal_set_level(&expander1, IO_NUM_B2, 0, true);
  pcal_set_level(&expander1, IO_NUM_B3, 0, true);
  pcal_set_level(&expander1, IO_NUM_B4, 0, true);

  pcal_set_direction(&expander1, IO_NUM_B1, IO_MODE_OUTPUT, true);
  pcal_set_level(&expander1, IO_NUM_B1, 0, true);

  for (uint32_t i = 0; i < 256; ++i)
    self->m_pinLUT[i] = ((i & 0x03) << 4) | (((i & 0x0C) >> 2) << 18) |
                        (((i & 0x10) >> 4) << 23) | (((i & 0xE0) >> 5) << 25);

  pcal_set_port(&expander2, IO_PORT_0, 0x00);
  pcal_set_port(&expander2, IO_PORT_1, 0x00);
  pcal_set_port_direction(&expander2, IO_PORT_0, 0x00);
  pcal_set_port_direction(&expander2, IO_PORT_1, 0x00);
}

/* Inkplate10::clean() */
void inkplate10_clean(inkplate10_t *self, uint8_t c, uint8_t rep) {
  inkplate10_eink_on(self);
  uint8_t data = 0;
  if (c == 0)
    data = 0B10101010;
  else if (c == 1)
    data = 0B01010101;
  else if (c == 2)
    data = 0B00000000;
  else if (c == 3)
    data = 0B11111111;

  uint32_t send = self->m_pinLUT[data];
  for (int k = 0; k < rep; ++k) {
    board_common_vscan_start(&self->base);
    for (int i = 0; i < E_INK_HEIGHT; ++i) {
      inkplate10_hscan_start(self, send);
      GPIO.out_w1ts = send | CL;
      GPIO.out_w1tc = CL;
      for (int j = 0; j < ((E_INK_WIDTH / 8) - 1); ++j) {
        GPIO.out_w1ts = CL;
        GPIO.out_w1tc = CL;
        GPIO.out_w1ts = CL;
        GPIO.out_w1tc = CL;
      }
      GPIO.out_w1ts = CL;
      GPIO.out_w1tc = CL;
      board_common_vscan_end(&self->base);
    }
    esp_rom_delay_us(230);
  }
}

/* Inkplate10::pinsAsOutputs() */
void inkplate10_pins_as_outputs(inkplate10_t *self) {
  (void)self;
  gpio_set_direction(GPIO_NUM_0, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_32, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_33, GPIO_MODE_OUTPUT);

  pcal_set_direction(&expander1, OE, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, GMOD, IO_MODE_OUTPUT, true);
  pcal_set_direction(&expander1, SPV, IO_MODE_OUTPUT, true);

  gpio_set_direction(GPIO_NUM_4, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_5, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_18, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_19, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_23, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_26, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_27, GPIO_MODE_OUTPUT);
}

/* Inkplate10::pinsZstate() */
void inkplate10_pins_zstate(inkplate10_t *self) {
  (void)self;
  gpio_set_direction(GPIO_NUM_2, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_32, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_33, GPIO_MODE_INPUT);

  pcal_set_direction(&expander1, OE, IO_MODE_INPUT, true);
  pcal_set_direction(&expander1, GMOD, IO_MODE_INPUT, true);
  pcal_set_direction(&expander1, SPV, IO_MODE_INPUT, true);

  gpio_set_direction(GPIO_NUM_0, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_4, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_5, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_18, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_19, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_23, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_25, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_26, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_27, GPIO_MODE_INPUT);
}

/* Inkplate10::calculateChecksum() */
uint8_t inkplate10_calculate_checksum(struct waveformData waveformData) {
  uint8_t *d = (uint8_t *)&waveformData;
  uint16_t sum = 0;
  int n = sizeof(struct waveformData) - 1;
  for (int i = 0; i < n; i++)
    sum += d[i];
  return sum % 256;
}

/* Inkplate10::burnWaveformToEEPROM() */
esp_err_t inkplate10_burn_waveform_to_eeprom(
    struct waveformData waveformData) {
  nvs_handle_t handle;
  esp_err_t ret;

  ret = nvs_open("inkplate", NVS_READWRITE, &handle);
  if (ret != ESP_OK)
    return ret;

  ret = nvs_set_blob(handle, "waveform", &waveformData,
                     sizeof(struct waveformData));
  if (ret == ESP_OK)
    ret = nvs_commit(handle);

  nvs_close(handle);
  return ret;
}
