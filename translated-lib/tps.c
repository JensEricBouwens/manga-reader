/**
 * @file tps.c
 * @brief Driver for TPS65186.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   src/features/TPS.cpp
 *   https://github.com/SolderedElectronics/Inkplate-ESP-IDF-component
 *
 * DISCLAIMER: This is a machine-assisted C++ -> C translation, not a
 * hand-reviewed rewrite. Numbers, macros and register values are copied
 * verbatim from the C++ source.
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

#include <stdlib.h>

#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "tps.h"

static const char *TAG = "TPS";

/* private methods of the C++ class, forward declared here */
static esp_err_t tps_write_reg(tps_t *self, uint8_t reg, uint8_t val);
static uint8_t tps_read_reg(tps_t *self, uint8_t reg);

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */

/* TPS::TPS() */
void tps_init(tps_t *self, i2c_t *i2c) {
  ESP_ERROR_CHECK(i2c_add_device(i2c, TPS_I2C_ADDR, &self->m_handle));
}

/* TPS::initSequences() */
esp_err_t tps_init_sequences(tps_t *self) {
  uint8_t buf[5] = {0x09, 0b00011011, 0b00000000, 0b00011011, 0b00000000};
  return i2c_master_transmit(self->m_handle, buf, sizeof(buf), -1);
}

/* TPS::enableRails() */
esp_err_t tps_enable_rails(tps_t *self) {
  return tps_write_reg(self, 0x01, 0b00100000);
}

/* TPS::disableRails() */
esp_err_t tps_disable_rails(tps_t *self) {
  return tps_write_reg(self, 0x01, 0b00000000);
}

/* TPS::setPowerUpSequence() */
esp_err_t tps_set_power_up_sequence(tps_t *self, uint8_t seq) {
  return tps_write_reg(self, 0x09, seq);
}

/* TPS::setPowerDownSequence() */
esp_err_t tps_set_power_down_sequence(tps_t *self, uint8_t seq) {
  return tps_write_reg(self, 0x0B, seq);
}

/* TPS::readPowerGood() */
uint8_t tps_read_power_good(tps_t *self) { return tps_read_reg(self, 0x0F); }

/* TPS::waitPowerGood() */
bool tps_wait_power_good(tps_t *self, bool target) {
  int64_t timer = esp_timer_get_time();
  do {
    esp_rom_delay_us(1000);
  } while ((tps_read_power_good(self) == TPS_PWR_GOOD) != target &&
           (esp_timer_get_time() - timer) < 250000LL);

  return (esp_timer_get_time() - timer) < 250000LL;
}

/* TPS::writeVCOM() */
esp_err_t tps_write_vcom(tps_t *self, double vcom, pcal_t *expander) {
  if (vcom < -5.0 || vcom > 0.0)
    return ESP_ERR_INVALID_ARG;

  // Configure INT pin as input with pull-up
  pcal_set_direction(expander, TPS_INT_PIN, IO_MODE_INPUT, true);
  pcal_set_pull_mode(expander, TPS_INT_PIN, IO_PULLUP, true);

  // Convert to 9-bit raw value (abs * 100, e.g. -1.23V → 123)
  int raw = abs((int)(vcom * 100.0)) & 0x1FF;
  uint8_t vcomL = (uint8_t)(raw & 0xFF);
  uint8_t vcomMSB = (uint8_t)((raw >> 8) & 0x01);

  // Write low 8 bits to REG_VCOM1 (0x03)
  tps_write_reg(self, 0x03, vcomL);

  // Read REG_VCOM2 (0x04), preserve reserved bits, set MSB, clear program bit
  uint8_t r4 = tps_read_reg(self, 0x04);
  r4 &= ~((1 << 0) | (1 << 6));
  r4 |= vcomMSB;
  tps_write_reg(self, 0x04, r4);
  esp_rom_delay_us(1000);

  // Strobe EEPROM program bit (bit 6)
  tps_write_reg(self, 0x04, r4 | (1 << 6));

  // Wait for INT to go low (programming done), 1 s timeout
  int64_t deadline = esp_timer_get_time() + 1000000LL;
  while (pcal_get_level(expander, TPS_INT_PIN, true) &&
         esp_timer_get_time() < deadline)
    esp_rom_delay_us(1000);

  // Clear interrupt by reading INT1 register (0x07)
  (void)tps_read_reg(self, 0x07);

  // Readback verification
  uint8_t rdL = tps_read_reg(self, 0x03);
  uint8_t rdH = tps_read_reg(self, 0x04) & 0x01;
  int check = ((int)rdH << 8) | rdL;

  ESP_LOGI(TAG, "VCOM program: raw=%d readback=%d %s", raw, check,
           (check == raw) ? "OK" : "FAIL");

  return (check == raw) ? ESP_OK : ESP_FAIL;
}

/* TPS::readVCOM() */
double tps_read_vcom(tps_t *self) {
  uint8_t vcomL = tps_read_reg(self, 0x03);
  uint8_t vcomH = tps_read_reg(self, 0x04) & 0x01;
  int raw = ((int)vcomH << 8) | vcomL;
  return -(raw / 100.0);
}

/* TPS::readTemperature() */
int8_t tps_read_temperature(tps_t *self) {
  tps_write_reg(self, 0x0D, 0x80);
  vTaskDelay(pdMS_TO_TICKS(50));
  uint8_t raw = tps_read_reg(self, 0x00);
  return (int8_t)raw;
}

/* -------------------------------------------------------------------------- */
/*                              Private functions                             */
/* -------------------------------------------------------------------------- */

/* TPS::writeReg() */
static esp_err_t tps_write_reg(tps_t *self, uint8_t reg, uint8_t val) {
  uint8_t buf[2] = {reg, val};
  return i2c_master_transmit(self->m_handle, buf, sizeof(buf), -1);
}

/* TPS::readReg() */
static uint8_t tps_read_reg(tps_t *self, uint8_t reg) {
  uint8_t val = 0;
  i2c_master_transmit_receive(self->m_handle, &reg, 1, &val, 1, -1);
  return val;
}
