/**
 * @file board-common.h
 * @brief Shared functions for inkplates.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/boards/BoardBase.h    (displayMode_t, getRotation)
 *   include/boards/BoardCommon.h  (class BoardCommon)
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

#ifndef BOARD_COMMON_H
#define BOARD_COMMON_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_rom_sys.h"

#include "i2c.h"
#include "pcal.h"
#include "pins.h"
#include "sd-card.h"
#include "tps.h"

/* from BoardBase.h */
typedef enum {
  BLACK_AND_WHITE = 0,
  GRAYSCALE,
} displayMode_t;

/**
 * @brief C translation of the BoardCommon class.
 *
 * Inkplate10 embeds this struct as its first member ("base"); the board
 * methods cast between board_common_t * and inkplate10_t * like C++ does
 * with a base-class pointer.
 */
typedef struct board_common {
  uint16_t m_einkWidth;
  uint16_t m_einkHeight;
  uint8_t m_cleanCycles1;
  uint8_t m_cleanCycles0;
  displayMode_t m_displayMode;
  uint8_t *m_framebufferColor;
  uint8_t *m_framebuffer;
  uint8_t *m_newFramebuffer;
  uint8_t *m_waveformBuffer;
  uint16_t m_partialUpdateLimiter;
  uint16_t m_partialUpdateCounter;
  bool m_blockPartial;
  bool m_panelState;
} board_common_t;

/*
 * Global peripheral instances (defined in board-common.c).
 * In the C++ library these are global objects whose constructors run before
 * main(); in C they are zero-initialised and set up by
 * board_common_init_peripherals().
 */
extern i2c_t i2c;
extern pcal_t expander1;
extern pcal_t expander2;
extern tps_t tps;
extern sd_card_t sd_card;

/* sets up i2c, expander1, expander2, tps and sd_card (C++ global constructors) */
void board_common_init_peripherals(void);

/* BoardCommon::BoardCommon() */
void board_common_init(board_common_t *self, uint16_t einkWidth,
                       uint16_t einkHeight, uint8_t cleanCycles1,
                       uint8_t cleanCycles0);

/* BoardCommon::setDisplayMode() */
void board_common_set_display_mode(board_common_t *self, displayMode_t mode);

/* BoardCommon::getDisplayMode() */
displayMode_t board_common_get_display_mode(board_common_t *self);

/* BoardCommon::clearDisplay() */
void board_common_clear_display(board_common_t *self);

/* BoardCommon::fillDisplay() */
void board_common_fill_display(board_common_t *self);

/* BoardCommon::writePixelInternal() */
void board_common_write_pixel_internal(board_common_t *self, int16_t x,
                                       int16_t y, uint16_t color);

/* BoardCommon::display() */
esp_err_t board_common_display(board_common_t *self, bool leaveOn);

/* BoardCommon::blockGpioPins() */
void board_common_block_gpio_pins(board_common_t *self);

/* BoardCommon::setFullUpdateThreshold() */
void board_common_set_full_update_threshold(board_common_t *self,
                                            uint16_t numberOfPartialUpdates);

/* BoardCommon::cleanBurnIn() */
void board_common_clean_burn_in(board_common_t *self, uint8_t clearCycles,
                                uint16_t cyclesDelay);

/* BoardCommon::readBattery() */
double board_common_read_battery(board_common_t *self);

/* BoardCommon::setVCOM() */
esp_err_t board_common_set_vcom(board_common_t *self, double vcom);

/* BoardCommon::getVCOM() */
double board_common_get_vcom(board_common_t *self);

/* BoardCommon::getStoredVCOM() */
double board_common_get_stored_vcom(board_common_t *self);

/* BoardCommon::readTemperature() */
int8_t board_common_read_temperature(board_common_t *self);

/* BoardCommon::sdCardInit() */
esp_err_t board_common_sd_card_init(board_common_t *self);

/* BoardCommon::sdCardSleep() */
esp_err_t board_common_sd_card_sleep(board_common_t *self);

/* BoardCommon::getMountPoint() */
const char *board_common_get_mount_point(board_common_t *self);

/* BoardCommon::vscanStart() */
void board_common_vscan_start(board_common_t *self);

/* BoardCommon::vscanEnd() */
void board_common_vscan_end(board_common_t *self);

/* BoardCommon::setPanelState() */
void board_common_set_panel_state(board_common_t *self, bool state);

/* BoardCommon::getPanelState() */
bool board_common_get_panel_state(board_common_t *self);

/* BoardCommon::pmicBegin() */
esp_err_t board_common_pmic_begin(board_common_t *self);

#endif /* BOARD_COMMON_H */
