/**
 * @file inkplate10.h
 * @brief Driver for Inkplate 10 board.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/boards/Inkplate10.h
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

#ifndef INKPLATE10_H
#define INKPLATE10_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_rom_sys.h"
#include "soc/gpio_reg.h"
#include "soc/gpio_struct.h"

#include "board-common.h"
#include "graphics-defs.h"
#include "pcal.h"
#include "pins.h"
#include "tps.h"
#include "waveforms.h"

#define E_INK_WIDTH 1200
#define E_INK_HEIGHT 825

/**
 * @brief C translation of the Inkplate10 class.
 *
 * Inkplate10 inherits from BoardCommon in C++, so the C struct embeds
 * board_common_t as its first member ("base").
 */
typedef struct inkplate10 {
  board_common_t base;
  /* RTC rtc; not translated in this port */
  uint32_t *m_glut;
  uint32_t *m_glut2;
  uint32_t *m_pinLUT;
} inkplate10_t;

/* Inkplate10::Inkplate10() */
void inkplate10_init(inkplate10_t *self);

/* Inkplate10::partialUpdate() */
uint32_t inkplate10_partial_update(inkplate10_t *self, bool forced,
                                   bool leaveOn);

/* Inkplate10::einkOn() */
esp_err_t inkplate10_eink_on(inkplate10_t *self);

/* Inkplate10::einkOff() */
esp_err_t inkplate10_eink_off(inkplate10_t *self);

/* Inkplate10::setWaveform() */
esp_err_t inkplate10_set_waveform(inkplate10_t *self, uint8_t waveformNumber,
                                  bool burnToEEPROM);

/* Inkplate10::getWaveformFromEEPROM() */
esp_err_t inkplate10_get_waveform_from_eeprom(
    inkplate10_t *self, struct waveformData *waveformData);

/* Inkplate10::changeWaveform() */
esp_err_t inkplate10_change_waveform(inkplate10_t *self, uint8_t *waveform);

/* private in C++ */
/* Inkplate10::initBuffers() */
esp_err_t inkplate10_init_buffers(inkplate10_t *self);

/* Inkplate10::calculateLUTs() */
void inkplate10_calculate_luts(inkplate10_t *self);

/* Inkplate10::display3b() */
esp_err_t inkplate10_display3b(inkplate10_t *self, bool leaveOn);

/* Inkplate10::display1b() */
esp_err_t inkplate10_display1b(inkplate10_t *self, bool leaveOn);

/* Inkplate10::hscanStart() */
void inkplate10_hscan_start(inkplate10_t *self, uint32_t data);

/* Inkplate10::gpioInit() */
void inkplate10_gpio_init(inkplate10_t *self);

/* Inkplate10::clean() */
void inkplate10_clean(inkplate10_t *self, uint8_t c, uint8_t rep);

/* Inkplate10::pinsAsOutputs() */
void inkplate10_pins_as_outputs(inkplate10_t *self);

/* Inkplate10::pinsZstate() */
void inkplate10_pins_zstate(inkplate10_t *self);

/* Inkplate10::calculateChecksum() */
uint8_t inkplate10_calculate_checksum(struct waveformData waveformData);

/* Inkplate10::burnWaveformToEEPROM() */
esp_err_t inkplate10_burn_waveform_to_eeprom(struct waveformData waveformData);

#endif /* INKPLATE10_H */
