/**
 * @file wifi.h
 * @brief Helper for network communication.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   include/features/WiFi.h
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

#ifndef WIFI_H
#define WIFI_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * @brief C translation of the WiFi class.
 *
 * The C++ class has a single static member m_connected; in C it is a
 * file-scope static in wifi.c, so it is not part of this struct.
 */
typedef struct wifi {
  bool m_timeSet;
  const char *m_certificate;
} wifi_t;

/* WiFi::WiFi() */
void wifi_init(wifi_t *self);

/* WiFi::begin() */
esp_err_t wifi_begin(wifi_t *self);

/* WiFi::waitForConnect() */
bool wifi_wait_for_connect(wifi_t *self, uint32_t timeout_ms);

/* WiFi::downloadFile() */
uint8_t *wifi_download_file(wifi_t *self, const char *url, int32_t *len);

/* WiFi::downloadFileHTTPS() */
uint8_t *wifi_download_file_https(wifi_t *self, const char *url, int32_t *len);

/* WiFi::setCurrentTime() */
void wifi_set_current_time(wifi_t *self);

/* WiFi::setCertificate() */
void wifi_set_certificate(wifi_t *self, const char *cert);

/* WiFi::isConnected() */
bool wifi_is_connected(wifi_t *self);

/* WiFi::isTimeSet() */
bool wifi_is_time_set(wifi_t *self);

#endif /* WIFI_H */
