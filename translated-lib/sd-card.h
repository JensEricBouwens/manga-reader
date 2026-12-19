/**
 * @file sd-card.h
 * @brief Helper for SD card communication.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/features/SDCard.h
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

#ifndef SD_CARD_H
#define SD_CARD_H

#include "esp_err.h"
#include "sdmmc_cmd.h"

#include "pcal.h"

// SPI pin numbers (GPIO)
#if defined(CONFIG_INKPLATE_BOARD_INKPLATE13)
#define SD_MISO GPIO_NUM_13
#define SD_MOSI GPIO_NUM_11
#define SD_SCK GPIO_NUM_12
#define SD_CS GPIO_NUM_10
#else
#define SD_MISO GPIO_NUM_12
#define SD_MOSI GPIO_NUM_13
#define SD_SCK GPIO_NUM_14
#define SD_CS GPIO_NUM_15
#endif

#define SD_MOUNT_POINT "/sdcard"

/**
 * @brief C translation of the SDCard class.
 */
typedef struct sd_card {
  /* PCAL &m_expander in C++ is a reference: a pointer in C. */
  pcal_t *m_expander;
  sdmmc_card_t *m_card;
  IOPin_t m_pin;
} sd_card_t;

/* SDCard::SDCard() */
void sd_card_init(sd_card_t *self, pcal_t *expander, IOPin_t pin);

/* SDCard::sdCardInit() */
esp_err_t sd_card_mount(sd_card_t *self);

/* SDCard::sdCardSleep() */
esp_err_t sd_card_sleep(sd_card_t *self);

/* SDCard::getMountPoint() */
const char *sd_card_get_mount_point(sd_card_t *self);

#endif /* SD_CARD_H */
