/**
 * @file i2c.c
 * @brief Helper for I2C communication.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   src/features/I2C.cpp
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

#include "esp_log.h"

#include "i2c.h"

static const char *TAG = "I2C";

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */

/* I2C::I2C() */
void i2c_init(i2c_t *self) {
  i2c_master_bus_config_t bus_config = {0};
  bus_config.i2c_port = I2C_NUM_0;
  bus_config.sda_io_num = I2C_SDA;
  bus_config.scl_io_num = I2C_SCL;
  bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
  bus_config.glitch_ignore_cnt = 7;
  bus_config.flags.enable_internal_pullup = true;

  ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &self->m_busHandle));
  ESP_LOGI(TAG, "I2C bus initialized");
}

/* I2C::addDevice() */
esp_err_t i2c_add_device(i2c_t *self, uint8_t addr,
                         i2c_master_dev_handle_t *handle) {
  i2c_device_config_t dev_config = {0};
  dev_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
  dev_config.device_address = addr;
  dev_config.scl_speed_hz = 100000;

  return i2c_master_bus_add_device(self->m_busHandle, &dev_config, handle);
}

/* I2C::getBusHandle() */
i2c_master_bus_handle_t i2c_get_bus_handle(i2c_t *self) {
  return self->m_busHandle;
}
