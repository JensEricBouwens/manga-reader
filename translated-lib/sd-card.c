/**
 * @file sd-card.c
 * @brief Helper for SD card communication.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   src/features/SDCard.cpp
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

#include <stdio.h>

#include "driver/gpio.h"
#include "driver/sdspi_host.h"
#include "esp_rom_sys.h"
#include "esp_vfs_fat.h"

#include "sd-card.h"

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */

/* SDCard::SDCard() */
void sd_card_init(sd_card_t *self, pcal_t *expander, IOPin_t pin) {
  self->m_expander = expander;
  self->m_card = NULL;
  self->m_pin = pin;
}

/* SDCard::sdCardInit() */
esp_err_t sd_card_mount(sd_card_t *self) {
  pcal_set_direction(self->m_expander, self->m_pin, IO_MODE_OUTPUT, true);
  pcal_set_level(self->m_expander, self->m_pin, 0, true);
  esp_rom_delay_us(50000);

  spi_bus_config_t busCfg = {0};
  busCfg.mosi_io_num = SD_MOSI;
  busCfg.miso_io_num = SD_MISO;
  busCfg.sclk_io_num = SD_SCK;
  busCfg.quadwp_io_num = -1;
  busCfg.quadhd_io_num = -1;
  busCfg.max_transfer_sz = 4096;
  esp_err_t ret = spi_bus_initialize(SPI2_HOST, &busCfg, SDSPI_DEFAULT_DMA);
  if (ret != ESP_OK)
    return ret;

  sdmmc_host_t host = SDSPI_HOST_DEFAULT();
  host.slot = SPI2_HOST;

  sdspi_device_config_t slotCfg = SDSPI_DEVICE_CONFIG_DEFAULT();
  slotCfg.gpio_cs = SD_CS;
  slotCfg.host_id = SPI2_HOST;

  esp_vfs_fat_sdmmc_mount_config_t mountCfg = {0};
  mountCfg.format_if_mount_failed = false;
  mountCfg.max_files = 5;
  mountCfg.allocation_unit_size = 16 * 1024;

  ret = esp_vfs_fat_sdspi_mount(SD_MOUNT_POINT, &host, &slotCfg, &mountCfg,
                                &self->m_card);
  if (ret != ESP_OK)
    return ret;

  sdmmc_card_print_info(stdout, self->m_card);
  return ret;
}

/* SDCard::sdCardSleep() */
esp_err_t sd_card_sleep(sd_card_t *self) {
  esp_err_t ret = ESP_OK;
  if (self->m_card) {
    ret = esp_vfs_fat_sdcard_unmount(SD_MOUNT_POINT, self->m_card);
    self->m_card = NULL;
  }
  spi_bus_free(SPI2_HOST);

  gpio_set_direction(SD_MISO, GPIO_MODE_INPUT);
  gpio_set_direction(SD_MOSI, GPIO_MODE_INPUT);
  gpio_set_direction(SD_SCK, GPIO_MODE_INPUT);
  gpio_set_direction(SD_CS, GPIO_MODE_INPUT);
  pcal_set_direction(self->m_expander, self->m_pin, IO_MODE_INPUT, true);

  return ret;
}

/* SDCard::getMountPoint() */
const char *sd_card_get_mount_point(sd_card_t *self) {
  (void)self;
  return SD_MOUNT_POINT;
}
