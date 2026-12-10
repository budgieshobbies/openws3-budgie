/* Host tests for the on-device calibration editor.  make test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calmenu.h"
#include "cfg.h"
#include "cal.h"
#include "board.h"
#include "input.h"
#include "menu.h"

#include "check.h"

static void fresh(uint8_t run)
{
    settings.volt = 0;
    calib_default(&settings.cal);
    settings.cal_eff = CAL_EFF_DEFAULT;
    calmenu_open(run);
}

static void down(int n) { while (n--) calmenu_event(EV_B2); }
static void up(int n) { while (n--) calmenu_event(EV_B1); }
static void ok(void) { calmenu_event(EV_OK); }
static int has(const char *row, const char *s) { return strstr(row, s) != 0; }

static void check_rows(void)
{
    int k;
    for (k = 0; k < CALMENU_ROWS; k++) {
        const char *t = calmenu_text((uint8_t)k);
        int n = 0, bad = 0;
        while (t[n]) { if (t[n] < 32 || t[n] > 126) bad = 1; n++; }
        CHECK(n == ROW_COLS && !bad);
    }
}

static void t_select(void)
{
    fresh(0);
    CHECK(calmenu_scale() == 0);
    CHECK(has(calmenu_text(0), "PORT V1") && has(calmenu_text(0), "1/15"));
    down(1); CHECK(calmenu_scale() == CAL_V2);
    up(2); CHECK(calmenu_scale() == CALMENU_RESET);
    down(1); CHECK(calmenu_scale() == 0);
    check_rows();
}

static void t_voltage_fit(void)
{
    uint16_t r1 = (uint16_t)calib_value_to_raw(CAL_V1, 1200);
    uint16_t r2 = (uint16_t)calib_value_to_raw(CAL_V1, 2200);
    fresh(0);
    calmenu_live(r1, (uint16_t)cal_port_mv(r1));
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    ok(); ok(); ok(); ok();
    CHECK(has(calmenu_text(0), "CAL PORT V1"));
    CHECK(has(calmenu_text(2), "P1"));
    calmenu_live(r2, (uint16_t)cal_port_mv(r2));
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    ok(); ok(); ok();
    CHECK(calmenu_event(EV_OK) == MA_APPLY);
    CHECK(has(calmenu_text(2), "SAVED"));
    CHECK(settings.cal.gain[CAL_V1] != CAL_GAIN_ONE || settings.cal.off[CAL_V1] != CAL_OFF_BIAS);
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(calmenu_event(EV_BACK) == MA_EXIT);
}

static void t_rail_target(void)
{
    fresh(0);
    down(CAL_RAIL);
    calmenu_live(2600, (uint16_t)cal_port_mv(2600));
    ok();
    ok(); ok(); ok(); ok();
    CHECK(has(calmenu_text(3), "TARGET 4.20V"));
    CHECK(calmenu_event(EV_B2) == MA_CHANGED && settings.volt == 1);
    CHECK(calmenu_event(EV_B1) == MA_CHANGED && settings.volt == 0);
    CHECK(calmenu_event(EV_BACK) == MA_CHANGED);
    CHECK(calmenu_event(EV_BACK) == MA_EXIT);
}

static void t_range(void)
{
    int i;
    fresh(0);
    calmenu_live(2000, (uint16_t)cal_port_mv(2000));
    ok();
    for (i = 0; i < 10 && !has(calmenu_text(2), "[9]"); i++) calmenu_event(EV_B2);
    CHECK(has(calmenu_text(2), "[9]"));
    ok(); ok(); ok();
    CHECK(calmenu_event(EV_OK) == MA_ERROR);
    CHECK(has(calmenu_text(4), "OUT OF RANGE"));
}

static void t_input(void)
{
    uint16_t r = (uint16_t)calib_value_to_raw(CAL_VIN, 12000);
    fresh(0);
    calmenu_open_mode(CALMODE_INPUT, 0);
    CHECK(calmenu_mode() == CALMODE_INPUT && calmenu_scale() == CAL_VIN);
    CHECK(calmenu_port() == 0 && calmenu_output() == CAL_OUT_OFF);
    CHECK(has(calmenu_text(0), "CAL INPUT V QUICK"));
    CHECK(has(calmenu_text(1), "NOW"));
    check_rows();
    calmenu_live(r, cal_vin_mv(r));
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(has(calmenu_text(2), "["));
    ok(); ok(); ok();
    CHECK(calmenu_event(EV_OK) == MA_APPLY);
    CHECK(has(calmenu_text(2), "SAVED"));
    CHECK(abs((int)cal_vin_mv(calib_apply(&settings.cal, ADC_VIN, r)) - 12000) <= 5);
    CHECK(calmenu_event(EV_OK) == MA_EXIT);
    check_rows();

    fresh(1);
    calmenu_open_mode(CALMODE_INPUT, 1);
    calmenu_live(r, cal_vin_mv(r));
    CHECK(calmenu_event(EV_OK) == MA_LOCKED);
    CHECK(has(calmenu_text(4), "STOP CHARGING"));
}

static void t_port(void)
{
    uint16_t r1 = (uint16_t)calib_value_to_raw(CAL_V1, 3800);
    uint16_t r2 = (uint16_t)calib_value_to_raw(CAL_V1, 4200);
    fresh(0);
    calmenu_open_mode(CALMODE_PORT, 0);
    CHECK(calmenu_mode() == CALMODE_PORT && calmenu_scale() == CAL_V1);
    CHECK(calmenu_port() == 0 && calmenu_output() == CAL_OUT_OFF);
    CHECK(has(calmenu_text(0), "CAL PORT 1/6"));
    CHECK(has(calmenu_text(2), "NO CELL ON PORT 1"));
    check_rows();
    calmenu_live(r1, (uint16_t)cal_port_mv(r1));
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(calmenu_output() == CAL_OUT_380);
    CHECK(calmenu_event(EV_OK) == MA_ERROR);
    CHECK(has(calmenu_text(4), "WAIT FOR OUTPUT"));
    calmenu_out_ready(1);
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(calmenu_output() == CAL_OUT_OFF);
    CHECK(has(calmenu_text(2), "["));
    ok(); ok(); ok(); ok();
    CHECK(calmenu_output() == CAL_OUT_420);
    CHECK(has(calmenu_text(2), "SET 4.20V"));
    calmenu_out_ready(1);
    calmenu_live(r2, (uint16_t)cal_port_mv(r2));
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(calmenu_output() == CAL_OUT_OFF);
    ok(); ok(); ok();
    CHECK(calmenu_event(EV_OK) == MA_APPLY);
    CHECK(calmenu_output() == CAL_OUT_OFF && calmenu_port() == 0);
    CHECK(has(calmenu_text(2), "SAVED PORT 1"));
    check_rows();
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(calmenu_port() == 1 && calmenu_scale() == CAL_V2);
    CHECK(has(calmenu_text(2), "NO CELL ON PORT 2"));

    fresh(0);
    calmenu_open_mode(CALMODE_PORT, 0);
    calmenu_event(EV_OK);
    calmenu_out_fault();
    CHECK(calmenu_output() == CAL_OUT_OFF);
    CHECK(has(calmenu_text(4), "OUTPUT ABORTED"));
    CHECK(has(calmenu_text(2), "NO CELL ON PORT 1"));
}

static void t_reset(void)
{
    fresh(0);
    down(CALMENU_RESET);
    CHECK(has(calmenu_text(0), "RESET ALL"));
    CHECK(calmenu_event(EV_OK) == MA_CHANGED);
    CHECK(calmenu_event(EV_OK) == MA_APPLY);
    CHECK(has(calmenu_text(4), "RESET DONE"));

    fresh(1);
    down(CALMENU_RESET);
    CHECK(calmenu_event(EV_OK) == MA_LOCKED);
    CHECK(has(calmenu_text(4), "STOP CHARGING"));
}

int main(void)
{
    t_select(); t_voltage_fit(); t_rail_target(); t_range(); t_input(); t_port(); t_reset();
    return check_report("calmenu");
}
