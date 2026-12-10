/* Host tests for the runtime gain/offset calibration.  make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calib.h"
#include "cal.h"
#include "board.h"

#include "check.h"

static void t_default(void)
{
    calib_t c;
    uint8_t k;
    calib_default(&c);
    for (k = 0; k < CAL_N; k++) {
        CHECK(c.gain[k] == CAL_GAIN_ONE && c.off[k] == CAL_OFF_BIAS);
    }
    CHECK(calib_apply(&c, ADC_VIN, 1234) == 1234);
    CHECK(calib_apply(&c, 12, 345) == 345);
    CHECK(calib_apply(&c, ADC_BANDGAP, 1071) == 1071);     /* no trim on the reference channel */
}

static void t_validate(void)
{
    calib_t c;
    calib_default(&c);
    c.gain[0] = 0; c.off[0] = 0;
    c.gain[1] = CAL_GAIN_MAX + 1; c.off[1] = CAL_OFF_MAX_ST + 1;
    CHECK(calib_validate(&c) == 1);
    CHECK(c.gain[0] == CAL_GAIN_ONE && c.off[0] == CAL_OFF_BIAS);
    CHECK(c.gain[1] == CAL_GAIN_ONE && c.off[1] == CAL_OFF_BIAS);
    CHECK(calib_validate(&c) == 0);
}

static void t_map(void)
{
    uint8_t k;
    for (k = 0; k < 6; k++) CHECK(calib_slot((uint8_t)(1 + k)) == CAL_V1 + k && calib_ch(CAL_V1 + k) == 1 + k);
    CHECK(calib_slot(ADC_RAIL) == CAL_RAIL && calib_ch(CAL_RAIL) == ADC_RAIL);
    CHECK(calib_slot(ADC_VIN) == CAL_VIN && calib_ch(CAL_VIN) == ADC_VIN);
    CHECK(calib_slot(12) == CAL_I1 && calib_slot(14) == CAL_I2 && calib_slot(13) == CAL_I3);
    CHECK(calib_slot(9) == CAL_I4 && calib_slot(10) == CAL_I5 && calib_slot(11) == CAL_I6);
    CHECK(calib_ch(CAL_I1) == 12 && calib_ch(CAL_I6) == 11);
    CHECK(calib_slot(0) == -1 && calib_slot(ADC_BANDGAP) == -1 && calib_ch(CAL_N) == 0xFF);
    CHECK(!calib_is_current(CAL_V1) && !calib_is_current(CAL_RAIL) && calib_is_current(CAL_I1) && calib_is_current(CAL_I6));
}

static void t_apply(void)
{
    calib_t c;
    calib_default(&c);
    c.gain[CAL_V1] = CAL_GAIN_ONE / 2;                 /* 0.5: 2000 -> 1000 */
    CHECK(calib_apply(&c, 1, 2000) == 1000);
    c.gain[CAL_V1] = CAL_GAIN_ONE;
    c.off[CAL_V1] = CAL_OFF_BIAS + 10;
    CHECK(calib_apply(&c, 1, 2000) == 2010);
    c.off[CAL_V1] = CAL_OFF_BIAS - 10;
    CHECK(calib_apply(&c, 1, 5) == 0);                  /* clamped */
    CHECK(calib_apply(&c, 1, 4095) == 4085);
}

static void t_fit_voltage(void)
{
    calib_t c;
    uint16_t r1 = (uint16_t)calib_value_to_raw(CAL_V1, 1100);
    uint16_t r2 = (uint16_t)calib_value_to_raw(CAL_V1, 2200);
    calib_default(&c);
    CHECK(calib_fit_measured(&c, CAL_V1, r1, r2, 1100, 2200));
    CHECK(abs((int)cal_port_mv(calib_apply(&c, 1, r1)) - 1100) <= 2);
    CHECK(abs((int)cal_port_mv(calib_apply(&c, 1, r2)) - 2200) <= 2);
    CHECK(c.gain[CAL_V1] >= CAL_GAIN_MIN && c.gain[CAL_V1] <= CAL_GAIN_MAX);
    CHECK(!calib_fit_measured(&c, CAL_V1, r1, r1 + 2, 1100, 2200));     /* too little raw movement */
    CHECK(!calib_fit_measured(&c, CAL_V1, r1, r2, 0, 0));               /* no measured movement */
}

static void t_fit_current(void)
{
    calib_t c;
    uint16_t r1 = (uint16_t)calib_value_to_raw(CAL_I1, 700);
    uint16_t r2 = (uint16_t)calib_value_to_raw(CAL_I1, 1400);
    calib_default(&c);
    CHECK(calib_fit_measured(&c, CAL_I1, r1, r2, 700, 1400));
    CHECK(abs((int)cal_port_ma(calib_apply(&c, 12, r1)) - 700) <= 8);
    CHECK(abs((int)cal_port_ma(calib_apply(&c, 12, r2)) - 1400) <= 8);
}

static void t_fit_vin(void)
{
    calib_t c;
    uint16_t r1 = (uint16_t)calib_value_to_raw(CAL_VIN, 12000);
    uint16_t r2 = (uint16_t)calib_value_to_raw(CAL_VIN, 20000);
    calib_default(&c);
    CHECK(calib_fit_measured(&c, CAL_VIN, r1, r2, 12000, 20000));
    CHECK(abs((int)cal_vin_mv(calib_apply(&c, ADC_VIN, r1)) - 12000) <= 5);
    CHECK(abs((int)cal_vin_mv(calib_apply(&c, ADC_VIN, r2)) - 20000) <= 5);
}

static void t_fit_offset(void)
{
    calib_t c;
    uint16_t r = (uint16_t)calib_value_to_raw(CAL_VIN, 12000);
    calib_default(&c);
    CHECK(calib_fit_offset(&c, CAL_VIN, r, 12300));
    CHECK(c.gain[CAL_VIN] == CAL_GAIN_ONE);
    CHECK(abs((int)cal_vin_mv(calib_apply(&c, ADC_VIN, r)) - 12300) <= 5);
    CHECK(!calib_fit_offset(&c, CAL_VIN, 0, 12000));                    /* no raw reading */
    CHECK(!calib_fit_offset(&c, CAL_VIN, r, 0));                        /* no DMM reading */
    CHECK(!calib_fit_offset(&c, CAL_N, r, 12000));                      /* not a scale */
    CHECK(!calib_fit_offset(&c, CAL_V1, (uint16_t)calib_value_to_raw(CAL_V1, 3800), 12300));   /* would need too much offset */
}

int main(void)
{
    t_default();
    t_validate();
    t_map();
    t_apply();
    t_fit_voltage();
    t_fit_current();
    t_fit_vin();
    t_fit_offset();
    return check_report("calib");
}
