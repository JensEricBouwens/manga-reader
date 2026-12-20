#include "board-common.h"
#include "inkplate10.h"
#include "testpannle.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define DISP_W E_INK_WIDTH  /* 1200 */
#define DISP_H E_INK_HEIGHT /* 825  */

_Static_assert(sizeof(testpannle_bits) == DISP_W * DISP_H / 2,
               "testpannle.h must be 3-bit grayscale nibble-packed");

inkplate10_t display;

void app_main(void) {
  board_common_init_peripherals();
  inkplate10_init(&display);

  board_common_set_display_mode(&display.base, GRAYSCALE);
  board_common_clear_display(&display.base);

  memcpy(display.base.m_framebufferColor, testpannle_bits,
         sizeof(testpannle_bits));

  board_common_display(&display.base, false);
}
