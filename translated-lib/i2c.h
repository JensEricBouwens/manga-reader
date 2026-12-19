/**
 * @file i2c.h
 * @brief Helper for I2C communication.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/features/I2C.h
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

#ifndef I2C_H
#define I2C_H

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_err.h"

#ifndef CONFIG_INKPLATE_BOARD_INKPLATE13
#define I2C_SDA GPIO_NUM_21
#define I2C_SCL GPIO_NUM_22
#else
#define I2C_SDA GPIO_NUM_8
#define I2C_SCL GPIO_NUM_9
#endif

/**
 * @brief C translation of the I2C class.
 */
typedef struct i2c {
  i2c_master_bus_handle_t m_busHandle;
} i2c_t;

/* I2C::I2C() */
void i2c_init(i2c_t *self);

/* I2C::addDevice() */
esp_err_t i2c_add_device(i2c_t *self, uint8_t addr,
                         i2c_master_dev_handle_t *handle);

/* I2C::getBusHandle() */
i2c_master_bus_handle_t i2c_get_bus_handle(i2c_t *self);

#endif /* I2C_H */
