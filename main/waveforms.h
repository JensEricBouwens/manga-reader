/**
 * @file waveforms.h
 * @brief Lookup tables + waveform data for the Inkplate 10.
 *
 * C port of the ESP-IDF component's GraphicsDefs.h and Inkplate10.h.
 * Lint-only helper.
 *
 * Upstream: SolderedElectronics/Inkplate-ESP-IDF-component, GPL-3.0
 */

#ifndef INKPLATE10_WAVEFORMS_H
#define INKPLATE10_WAVEFORMS_H

#include <stdint.h>

/* 4-bit nibble -> 4 pixels of the parallel bus */
static const uint8_t LUTB[16] = {0xFF, 0xFD, 0xF7, 0xF5, 0xDF, 0xDD,
                                 0xD7, 0xD5, 0x7F, 0x7D, 0x77, 0x75,
                                 0x5F, 0x5D, 0x57, 0x55};

static const uint8_t LUTW[16] = {0xFF, 0xFE, 0xFB, 0xFA, 0xEF, 0xEE,
                                 0xEB, 0xEA, 0xBF, 0xBE, 0xBB, 0xBA,
                                 0xAF, 0xAE, 0xAB, 0xAA};

static const uint8_t LUT2[16] = {0xAA, 0xA9, 0xA6, 0xA5, 0x9A, 0x99,
                                 0x96, 0x95, 0x6A, 0x69, 0x66, 0x65,
                                 0x5A, 0x59, 0x56, 0x55};

static const uint8_t pixelMaskLUT[8] = {0x1,  0x2,  0x4,  0x8,
                                        0x10, 0x20, 0x40, 0x80};
static const uint8_t pixelMaskGLUT[2] = {0xF, 0xF0};

/* grayscale (3-bit) waveform used by calculateLUTs() / display3b() */
static const uint8_t waveform3Bit[8][9] = {
    {0, 0, 0, 0, 0, 0, 0, 1, 0}, {0, 0, 0, 2, 2, 2, 1, 1, 0},
    {0, 0, 2, 1, 1, 2, 2, 1, 0}, {0, 1, 2, 2, 1, 2, 2, 1, 0},
    {0, 0, 2, 1, 2, 2, 2, 1, 0}, {0, 2, 2, 2, 2, 2, 2, 1, 0},
    {0, 0, 0, 0, 0, 2, 1, 2, 0}, {0, 0, 0, 2, 2, 2, 2, 2, 0}};

#endif /* INKPLATE10_WAVEFORMS_H */
