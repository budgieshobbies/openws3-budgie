#include "calib.h"
#include "board.h"

static int32_t iabs32(int32_t v) { return v < 0 ? -v : v; }

void calib_default(calib_t *c) REENT
{
    uint8_t k;
    for (k = 0; k < CAL_N; k++) { c->gain[k] = CAL_GAIN_ONE; c->off[k] = CAL_OFF_BIAS; }
}

uint8_t calib_validate(calib_t *c) REENT
{
    uint8_t k, fixed = 0;
    for (k = 0; k < CAL_N; k++) {
        if (c->gain[k] < CAL_GAIN_MIN || c->gain[k] > CAL_GAIN_MAX) { c->gain[k] = CAL_GAIN_ONE; fixed = 1; }
        if (c->off[k] < CAL_OFF_MIN || c->off[k] > CAL_OFF_MAX_ST) { c->off[k] = CAL_OFF_BIAS; fixed = 1; }
    }
    return fixed;
}

int8_t calib_slot(uint8_t ch)
{
    if (ch >= 1 && ch <= 6) return (int8_t)(CAL_V1 + ch - 1);
    if (ch == ADC_RAIL) return CAL_RAIL;
    if (ch == ADC_VIN) return CAL_VIN;
    switch (ch) {
    case 12: return CAL_I1;
    case 14: return CAL_I2;
    case 13: return CAL_I3;
    case 9:  return CAL_I4;
    case 10: return CAL_I5;
    case 11: return CAL_I6;
    }
    return -1;
}

uint8_t calib_ch(uint8_t scale)
{
    static const CODE uint8_t ICH[6] = { 12, 14, 13, 9, 10, 11 };
    if (scale < CAL_V1 + 6) return (uint8_t)(scale - CAL_V1 + 1);
    if (scale == CAL_RAIL) return ADC_RAIL;
    if (scale == CAL_VIN) return ADC_VIN;
    if (scale < CAL_I1 + 6) return ICH[scale - CAL_I1];
    return 0xFF;
}

uint16_t calib_apply(const calib_t *c, uint8_t ch, uint16_t raw)
{
    int8_t s = calib_slot(ch);
    int32_t v;
    uint16_t g;
    int16_t o;
    if (s < 0) return raw;
    g = c->gain[s];
    if (g < CAL_GAIN_MIN || g > CAL_GAIN_MAX) g = CAL_GAIN_ONE;
    o = (int16_t)c->off[s] - CAL_OFF_BIAS;
    if (c->off[s] < CAL_OFF_MIN || c->off[s] > CAL_OFF_MAX_ST) o = 0;
    v = (((int32_t)raw * g + 2048) >> 12) + o;
    if (v < 0) v = 0;
    if (v > 4095) v = 4095;
    return (uint16_t)v;
}

uint8_t calib_is_current(uint8_t scale)
{
    return scale >= CAL_I1 && scale < CAL_I1 + 6;
}

int32_t calib_value_to_raw(uint8_t scale, uint16_t value)
{
    if (scale >= CAL_N) return -1;
    if (calib_is_current(scale)) return (int32_t)(((uint32_t)value * 273u + 2000u) / 4000u);
    if (scale == CAL_VIN) {
        uint32_t r;
        if (!value) return 0;
        r = ((uint32_t)value * 61u + 200u) / 400u;
        return r ? (int32_t)(r - 1u) : 0;
    }
    return (int32_t)(((uint32_t)value * 4096u + 2250u) / 4500u);
}

/* Fit raw = a * measured + b from two points; the result is stored as gain a (Q12) and offset b.  Both points must move enough and the
 * result must stay inside the trim range: a typo on the host cannot turn a 4.20 V cell into a 3.80 V reading. */
static int32_t XD f_r1, f_r2, f_v1, f_v2, f_dr, f_dv, f_gain, f_off;

uint8_t calib_fit_measured(calib_t *c, uint8_t scale, uint16_t raw1, uint16_t raw2, uint16_t m1, uint16_t m2) REENT
{
    int32_t t;
    if (scale >= CAL_N) return 0;
    f_r1 = raw1; f_r2 = raw2; f_v1 = calib_value_to_raw(scale, m1); f_v2 = calib_value_to_raw(scale, m2);
    if (f_v1 < 0 || f_v2 < 0 || f_v1 > 4095 || f_v2 > 4095) return 0;
    if (iabs32(f_v2 - f_v1) < 8) return 0;
    f_dr = f_r2 - f_r1; f_dv = f_v2 - f_v1;
    if (f_dr < 0) { t = f_r1; f_r1 = f_r2; f_r2 = t; t = f_v1; f_v1 = f_v2; f_v2 = t; f_dr = -f_dr; f_dv = -f_dv; }
    if (f_dr < 8) return 0;
    f_gain = (f_dv * CAL_GAIN_ONE + f_dr / 2) / f_dr;
    if (f_gain < CAL_GAIN_MIN || f_gain > CAL_GAIN_MAX) return 0;
    f_off = f_v1 - ((f_r1 * f_gain + 2048) >> 12);
    if (f_off < -CAL_OFF_MAX || f_off > CAL_OFF_MAX) return 0;
    c->gain[scale] = (uint16_t)f_gain;
    c->off[scale] = (uint8_t)(f_off + CAL_OFF_BIAS);
    return 1;
}

/* One-point trim: keep the gain and move the offset so the current raw reading matches the DMM at this load.  A single point cannot
 * separate gain from offset, so this is deliberately a trim at the measured voltage/current; the two-point fit remains the full job. */
uint8_t calib_fit_offset(calib_t *c, uint8_t scale, uint16_t raw, uint16_t measured) REENT
{
    int32_t v, g, o;
    uint16_t gg;
    if (scale >= CAL_N || !raw || raw >= 4095 || !measured) return 0;
    v = calib_value_to_raw(scale, measured);
    if (v < 0 || v > 4095) return 0;
    gg = c->gain[scale];
    if (gg < CAL_GAIN_MIN || gg > CAL_GAIN_MAX) gg = CAL_GAIN_ONE;
    g = gg;
    o = v - ((raw * g + 2048) >> 12);
    if (o < -CAL_OFF_MAX || o > CAL_OFF_MAX) return 0;
    c->off[scale] = (uint8_t)(o + CAL_OFF_BIAS);
    return 1;
}

const char *calib_name(uint8_t scale)
{
    static const CODE char *const NAME[CAL_N] = {
        "PORT V1", "PORT V2", "PORT V3", "PORT V4", "PORT V5", "PORT V6",
        "RAIL V", "INPUT V", "PORT I1", "PORT I2", "PORT I3", "PORT I4", "PORT I5", "PORT I6"
    };
    return scale < CAL_N ? NAME[scale] : "?";
}
