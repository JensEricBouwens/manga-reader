#include "board-common.h"
#include "inkplate10.h"
#include <esp_err.h>
#include <esp_log.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TAG "MAIN"

#define DISP_W E_INK_WIDTH  /* 1200 */
#define DISP_H E_INK_HEIGHT /* 825  */
#define IMAGE_BYTES (DISP_W * DISP_H / 2)
#define IMAGE_PATH "/sdcard/pannle.bin"

inkplate10_t display;

void app_main(void) {
  board_common_init_peripherals();
  inkplate10_init(&display);

  board_common_set_display_mode(&display.base, GRAYSCALE);
  board_common_clear_display(&display.base);

  esp_err_t err = board_common_sd_card_init(&display.base);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "SD card mount failed: %s", esp_err_to_name(err));
    ESP_LOGE(TAG, "Insert a FAT32-formatted SD card containing %s", IMAGE_PATH);
    return;
  }

  FILE *fp = fopen(IMAGE_PATH, "rb");
  if (!fp) {
    ESP_LOGE(TAG, "Cannot open %s", IMAGE_PATH);
    board_common_sd_card_sleep(&display.base);
    return;
  }

  size_t got = fread(display.base.m_framebufferColor, 1, IMAGE_BYTES, fp);
  fclose(fp);
  board_common_sd_card_sleep(&display.base);

  if (got != IMAGE_BYTES) {
    ESP_LOGE(TAG, "%s: expected %u bytes, got %u", IMAGE_PATH,
             (unsigned)IMAGE_BYTES, (unsigned)got);
    return;
  }

  ESP_LOGI(TAG, "Loaded %s (%u bytes)", IMAGE_PATH, (unsigned)got);
  board_common_display(&display.base, false);
}
