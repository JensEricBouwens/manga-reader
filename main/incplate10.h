/**
 * @file incplate10.h
 * @brief Lint-only header for the hand port of the Inkplate 10 driver.
 *
 * This is NOT part of the repo. It exists so clangd / gcc -fsyntax-only can
 * resolve every identifier incplate10.c uses, and so declaration/definition
 * mismatches show up as errors.
 *
 * It declares driver state as file-scope globals, because that is what
 * incplate10.c currently does. Once the panel refreshes, thread a real
 * struct through instead (see NOTES.md).
 *
 * Upstream reference: SolderedElectronics/Inkplate-ESP-IDF-component, GPL-3.0
 */

#ifndef INKPLATE10_H
#define INKPLATE10_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "soc/gpio_struct.h"

#include "pins.h"
#include "waveforms.h"

#ifndef TAG
#define TAG "inkplate10"
#endif

/* ------------------------------------------------------------------------- */
/* Panel geometry                                                            */
/* ------------------------------------------------------------------------- */

#define E_INK_WIDTH 1200
#define E_INK_HEIGHT 825

/* 1200 * 825 / 8 = 123750 bytes, one bit per pixel */
#define FRAMEBUFFER_SIZE (E_INK_WIDTH * E_INK_HEIGHT / 8)

/* ------------------------------------------------------------------------- */
/* Driver state                                                              */
/* ------------------------------------------------------------------------- */

extern uint8_t *m_framebuffer;     /* what is currently on the glass */
extern uint8_t *m_new_framebuffer; /* what you just drew */
extern uint32_t m_pinLUT[256];     /* nibble -> GPIO bitmask */
extern bool m_blockPartial;
extern bool m_panelState;

/* ------------------------------------------------------------------------- */
/* TPS65186 PMIC shims (C equivalents of tps.enableRails() etc.)             */
/* ------------------------------------------------------------------------- */

#define TPS_PWRUP_SEQ 0b11100100

void tps_enable_rails(void);
void tps_set_power_up_sequence(uint8_t seq);
void tps_set_power_down_sequence(uint8_t seq);
bool tps_wait_power_good(bool enable);

/* ------------------------------------------------------------------------- */
/* Panel power / scan primitives                                             */
/* ------------------------------------------------------------------------- */

bool getPanelState(void);
void setPanelState(bool state);

esp_err_t einkOn(void);
esp_err_t einkOff(void);

void vscanStart(void);
void vscanEnd(void);
void hscanStart(uint32_t data);

/* ------------------------------------------------------------------------- */
/* Functions being ported                                                    */
/* ------------------------------------------------------------------------- */

struct Inkplate10; /* empty in the current port; drop the param when you can */

esp_err_t display1b(struct Inkplate10 *self, bool leaveOn);
void clean(uint8_t c, uint8_t rep);
void gpioInit(void);
void pinsAsOutputs(void);
void pinsZstate(void);

#endif /* INKPLATE10_H */
