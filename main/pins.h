/**
 * @file pins.h
 * @brief C port of the Inkplate 10 pin map (from the ESP-IDF component's
 *        BoardCommon.h / Inkplate10.h).
 *
 * Lint-only helper. Nothing here is final — the SET/CLEAR macros call thin C
 * shims that you still have to implement against your own PCAL6416A port.
 *
 * Upstream: SolderedElectronics/Inkplate-ESP-IDF-component, GPL-3.0
 */

#ifndef INKPLATE10_PINS_H
#define INKPLATE10_PINS_H

#include <stdbool.h>
#include <stdint.h>

#include "soc/gpio_struct.h"

/* ------------------------------------------------------------------------- */
/* PCAL6416A expander pin numbers: port A = 0..7, port B = 8..15             */
/* ------------------------------------------------------------------------- */

enum {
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
};

enum { IO_MODE_INPUT = 0, IO_MODE_OUTPUT };

enum { IO_PORT_0 = 0, IO_PORT_1 };

/* ------------------------------------------------------------------------- */
/* Expander shims — these are the C equivalents of expander1.setLevel(...)    */
/* etc. Implement them in your PCAL port; they exist so the macros below can  */
/* be written in plain C.                                                     */
/* ------------------------------------------------------------------------- */

void pcal1_set_level(uint8_t pin, uint8_t level);
void pcal1_set_direction(uint8_t pin, uint8_t mode);
void pcal2_set_port(uint8_t port, uint8_t value);
void pcal2_set_port_direction(uint8_t port, uint8_t value);

/* ------------------------------------------------------------------------- */
/* Expander1 control lines (active high, port A/B of the internal expander)   */
/* ------------------------------------------------------------------------- */

/* enables the GPIO0/CL level shifter */
#define GPIO0_ENABLE IO_NUM_B0

#define WAKEUP IO_NUM_A3
#define WAKEUP_SET pcal1_set_level(WAKEUP, 1)
#define WAKEUP_CLEAR pcal1_set_level(WAKEUP, 0)

#define PWRUP IO_NUM_A4
#define PWRUP_SET pcal1_set_level(PWRUP, 1)
#define PWRUP_CLEAR pcal1_set_level(PWRUP, 0)

#define VCOM IO_NUM_A5
#define VCOM_SET pcal1_set_level(VCOM, 1)
#define VCOM_CLEAR pcal1_set_level(VCOM, 0)

#define OE IO_NUM_A0
#define OE_SET pcal1_set_level(OE, 1)
#define OE_CLEAR pcal1_set_level(OE, 0)

#define GMOD IO_NUM_A1
#define GMOD_SET pcal1_set_level(GMOD, 1)
#define GMOD_CLEAR pcal1_set_level(GMOD, 0)

#define SPV IO_NUM_A2
#define SPV_SET pcal1_set_level(SPV, 1)
#define SPV_CLEAR pcal1_set_level(SPV, 0)

/* MOSFET that switches the SD card power */
#define SD_PMOS_PIN IO_NUM_B2

/* ------------------------------------------------------------------------- */
/* ESP32 GPIO bit masks (GPIO 0..31 in out_w1ts/out_w1tc, 32/33 in out1_*)    */
/* ------------------------------------------------------------------------- */

#define CL 0x01 /* GPIO0  */
#define LE 0x04 /* GPIO2  */
#define CKV 0x01 /* GPIO32 */
#define SPH 0x02 /* GPIO33 */

#define CL_SET                                                                 \
  do {                                                                         \
    GPIO.out_w1ts = CL;                                                        \
  } while (0)
#define CL_CLEAR                                                               \
  do {                                                                         \
    GPIO.out_w1tc = CL;                                                        \
  } while (0)

#define LE_SET                                                                 \
  do {                                                                         \
    GPIO.out_w1ts = LE;                                                        \
  } while (0)
#define LE_CLEAR                                                               \
  do {                                                                         \
    GPIO.out_w1tc = LE;                                                        \
  } while (0)

#define CKV_SET                                                                \
  do {                                                                         \
    GPIO.out1_w1ts.val = CKV;                                                  \
  } while (0)
#define CKV_CLEAR                                                              \
  do {                                                                         \
    GPIO.out1_w1tc.val = CKV;                                                  \
  } while (0)

#define SPH_SET                                                                \
  do {                                                                         \
    GPIO.out1_w1ts.val = SPH;                                                  \
  } while (0)
#define SPH_CLEAR                                                              \
  do {                                                                         \
    GPIO.out1_w1tc.val = SPH;                                                  \
  } while (0)

/* 8-bit parallel data bus: GPIO4, 5, 18, 19, 23, 25, 26, 27 */
#define DATA 0x0E8C0030

#endif /* INKPLATE10_PINS_H */
