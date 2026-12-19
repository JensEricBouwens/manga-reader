/**
 * @file tps.h
 * @brief Driver for TPS65186.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/features/TPS.h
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

#ifndef TPS_H
#define TPS_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#include "i2c.h"
#include "pcal.h"

#define TPS_I2C_ADDR 0x48

#define TPS_PWR_GOOD 0b11111010
#define TPS_PWRUP_SEQ 0b11100100
#define TPS_PWRDN_SEQ 0b00011011

// IO expander pin wired to TPS65186 INT output
#define TPS_INT_PIN IO_NUM_A6

/**
 * @brief C translation of the TPS class.
 */
typedef struct tps {
  i2c_master_dev_handle_t m_handle;
} tps_t;

/* TPS::TPS() */
void tps_init(tps_t *self, i2c_t *i2c);

/* TPS::initSequences() */
esp_err_t tps_init_sequences(tps_t *self);

/* TPS::enableRails() */
esp_err_t tps_enable_rails(tps_t *self);

/* TPS::disableRails() */
esp_err_t tps_disable_rails(tps_t *self);

/* TPS::setPowerUpSequence() */
esp_err_t tps_set_power_up_sequence(tps_t *self, uint8_t seq);

/* TPS::setPowerDownSequence() */
esp_err_t tps_set_power_down_sequence(tps_t *self, uint8_t seq);

/* TPS::readPowerGood() */
uint8_t tps_read_power_good(tps_t *self);

/* TPS::waitPowerGood() */
bool tps_wait_power_good(tps_t *self, bool target);

/* TPS::writeVCOM() */
esp_err_t tps_write_vcom(tps_t *self, double vcom, pcal_t *expander);

/* TPS::readVCOM() */
double tps_read_vcom(tps_t *self);

/* TPS::readTemperature() */
int8_t tps_read_temperature(tps_t *self);

#endif /* TPS_H */
