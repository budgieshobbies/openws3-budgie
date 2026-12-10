/*
 * Runtime calibration: a gain and offset per ADC scale, applied to the counts before cal.h turns them into units.
 *
 * This is the board-to-board trim: the nominal scales in cal.h stay the reference, while a two-point measurement with a DMM moves each
 * channel onto its own line.  The correction is a Q12 gain (4096 = 1.0) and a signed offset, both clamped to a small range so a bad
 * calibration cannot hide an over-voltage, over-current or weak input from the safety code.
 *
 * Pure functions, no hardware.  cfg_pure.c validates and stores calib_t; adc.c applies it in adc_now()/adc_get().
 */
#ifndef CALIB_H
#define CALIB_H
#include "compat.h"

#define CAL_N           14       /* 6 port voltages, rail, input, 6 port currents */
#define CAL_GAIN_ONE    4096     /* Q12: 1.000 */
#define CAL_GAIN_MIN    2048     /* 0.500 */
#define CAL_GAIN_MAX    8192     /* 2.000 */
#define CAL_OFF_BIAS    128      /* stored offset = signed offset + this */
#define CAL_OFF_MAX     120      /* signed offset range: -120 .. +120 counts */
#define CAL_OFF_MIN     8        /* stored range: 8 .. 248; 0 / 0xFF = an erased page */
#define CAL_OFF_MAX_ST  248

#define CAL_EFF_DEFAULT 90       /* assumed converter efficiency, percent */
#define CAL_EFF_MIN     50
#define CAL_EFF_MAX     100

enum {
    CAL_V1 = 0, CAL_V2, CAL_V3, CAL_V4, CAL_V5, CAL_V6,
    CAL_RAIL, CAL_VIN,
    CAL_I1, CAL_I2, CAL_I3, CAL_I4, CAL_I5, CAL_I6
};

typedef struct {
    uint16_t gain[CAL_N];        /* Q12 */
    uint8_t  off[CAL_N];         /* signed offset + CAL_OFF_BIAS */
} calib_t;

void    calib_default(calib_t *c) REENT;                 /* identity: gain 1.0, offset 0 */
uint8_t calib_validate(calib_t *c) REENT;                /* 1 = something was out of range and repaired */
int8_t  calib_slot(uint8_t ch);                          /* ADC channel -> CAL_* index, -1 = no trim */
uint8_t calib_ch(uint8_t scale);                         /* CAL_* index -> ADC channel, 0xFF = bad index */
uint16_t calib_apply(const calib_t *c, uint8_t ch, uint16_t raw);   /* corrected counts, clamped to 0..4095 */
uint8_t calib_is_current(uint8_t scale);
int32_t calib_value_to_raw(uint8_t scale, uint16_t value);          /* mV / mA -> nominal raw counts */
uint8_t calib_fit_measured(calib_t *c, uint8_t scale, uint16_t raw1, uint16_t raw2, uint16_t m1, uint16_t m2) REENT;
uint8_t calib_fit_offset(calib_t *c, uint8_t scale, uint16_t raw, uint16_t measured) REENT;
const char *calib_name(uint8_t scale);

#endif
