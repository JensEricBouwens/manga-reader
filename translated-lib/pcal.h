/**
 * @file pcal.h
 * @brief Driver for PCAL6416A IO expander.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/features/PCAL.h
 *   https://github.com/SolderedElectronics/Inkplate-ESP-IDF-component
 *
 * DISCLAIMER: This is a machine-assisted C++ -> C translation, not a
 * hand-reviewed rewrite. Numbers, macros and register values are copied
 * verbatim from the C++ source. C has no default arguments, so the C++
 * defaults (bypass = false) are explicit parameters here.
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

#ifndef PCAL_H
#define PCAL_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "i2c.h"

// PCAL6416A registers
#define PCAL6416A_INPORT0 0x00
#define PCAL6416A_INPORT1 0x01
#define PCAL6416A_OUTPORT0 0x02
#define PCAL6416A_OUTPORT1 0x03
#define PCAL6416A_POLINVPORT0 0x04
#define PCAL6416A_POLINVPORT1 0x05
#define PCAL6416A_CFGPORT0 0x06
#define PCAL6416A_CFGPORT1 0x07
#define PCAL6416A_OUTDRVST_REG00 0x40
#define PCAL6416A_OUTDRVST_REG01 0x41
#define PCAL6416A_OUTDRVST_REG10 0x42
#define PCAL6416A_OUTDRVST_REG11 0x43
#define PCAL6416A_INLAT_REG0 0x44
#define PCAL6416A_INLAT_REG1 0x45
#define PCAL6416A_PUPDEN_REG0 0x46
#define PCAL6416A_PUPDEN_REG1 0x47
#define PCAL6416A_PUPDSEL_REG0 0x48
#define PCAL6416A_PUPDSEL_REG1 0x49
#define PCAL6416A_INTMSK_REG0 0x4A
#define PCAL6416A_INTMSK_REG1 0x4B
#define PCAL6416A_INTSTAT_REG0 0x4C
#define PCAL6416A_INTSTAT_REG1 0x4D
#define PCAL6416A_OUTPORT_CONF 0x4F

typedef enum {
  IO_NUM_A0 = 0,
  IO_NUM_A1,
  IO_NUM_A2,
  IO_NUM_A3,
  IO_NUM_A4,
  IO_NUM_A5,
  IO_NUM_A6,
  IO_NUM_A7,
  IO_NUM_B0,
  IO_NUM_B1,
  IO_NUM_B2,
  IO_NUM_B3,
  IO_NUM_B4,
  IO_NUM_B5,
  IO_NUM_B6,
  IO_NUM_B7
} IOPin_t;

typedef enum {
  IO_MODE_INPUT = 0,
  IO_MODE_OUTPUT,
} IOMode_t;

typedef enum {
  IO_PULLUP = 0,
  IO_PULLDOWN,
} IOPullMode_t;

typedef enum {
  IO_PORT_0 = 0,
  IO_PORT_1,
} IOPort_t;

typedef enum {
  IO_PUSH_PULL = 0,
  IO_OPEN_DRAIN,
} IOOutputMode_t;

typedef enum {
  IO_DRIVE_25 = 0,
  IO_DRIVE_50,
  IO_DRIVE_75,
  IO_DRIVE_100,
} IODriveStrength_t;

/**
 * @brief C translation of the PCAL class.
 */
typedef struct pcal {
  uint16_t m_blockedPins;
  i2c_master_dev_handle_t m_devHandle;
} pcal_t;

/* PCAL::PCAL() */
void pcal_init(pcal_t *self, uint8_t addr, i2c_t *i2c);

/* PCAL::setLevel() */
esp_err_t pcal_set_level(pcal_t *self, IOPin_t pin, uint8_t level, bool bypass);

/* PCAL::getLevel() */
int pcal_get_level(pcal_t *self, IOPin_t pin, bool bypass);

/* PCAL::setPort() */
esp_err_t pcal_set_port(pcal_t *self, IOPort_t port, uint8_t value);

/* PCAL::getPort() */
int pcal_get_port(pcal_t *self, IOPort_t port);

/* PCAL::setPortDirection() */
esp_err_t pcal_set_port_direction(pcal_t *self, IOPort_t port, uint8_t mask);

/* PCAL::setDirection() */
esp_err_t pcal_set_direction(pcal_t *self, IOPin_t pin, IOMode_t mode,
                             bool bypass);

/* PCAL::setPullMode() */
esp_err_t pcal_set_pull_mode(pcal_t *self, IOPin_t pin,
                             IOPullMode_t pullMode, bool bypass);

/* PCAL::setPolarityInversion() */
esp_err_t pcal_set_polarity_inversion(pcal_t *self, IOPin_t pin, bool invert,
                                      bool bypass);

/* PCAL::setInputLatch() */
esp_err_t pcal_set_input_latch(pcal_t *self, IOPin_t pin, bool latch,
                               bool bypass);

/* PCAL::setOutputMode() */
esp_err_t pcal_set_output_mode(pcal_t *self, IOPort_t port,
                               IOOutputMode_t mode);

/* PCAL::setDriveStrength() */
esp_err_t pcal_set_drive_strength(pcal_t *self, IOPin_t pin,
                                  IODriveStrength_t strength, bool bypass);

/* PCAL::interruptEnable() */
esp_err_t pcal_interrupt_enable(pcal_t *self, IOPin_t pin, bool bypass);

/* PCAL::interruptDisable() */
esp_err_t pcal_interrupt_disable(pcal_t *self, IOPin_t pin, bool bypass);

/* PCAL::getInterrupt() */
bool pcal_get_interrupt(pcal_t *self, IOPin_t pin);

/* PCAL::blockPin() */
esp_err_t pcal_block_pin(pcal_t *self, IOPin_t pin);

/* PCAL::unblockPin() */
esp_err_t pcal_unblock_pin(pcal_t *self, IOPin_t pin);

#endif /* PCAL_H */
