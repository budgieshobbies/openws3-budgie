#include "calmenu.h"
#include "menu.h"
#include "input.h"
#include "cfg.h"
#include "sup.h"
#include "board.h"

enum { PH_SELECT, PH_WAIT1, PH_EDIT1, PH_WAIT2, PH_EDIT2, PH_DONE, PH_RESET };
enum { MSG_NONE, MSG_RAW, MSG_RANGE, MSG_FAIL, MSG_RESET, MSG_STOP, MSG_WAIT, MSG_FAULT };

static uint8_t XD mode, sel, phase, pos, run, digit[4], msg, port, out, ready;
static uint16_t XD p1raw, p1val, p2raw, now_raw, now_val;
static char XD rowtxt[ROW_COLS + 1];

static uint8_t unit_step(uint8_t s) REENT { return s == CAL_VIN ? 10 : 1; }
static uint16_t max_value(uint8_t s) REENT { return s == CAL_VIN ? 26850 : calib_is_current(s) ? 2000 : 4499; }
static uint16_t max_digits(uint8_t s) REENT { return (uint16_t)(max_value(s) / unit_step(s)); }
static char unit_char(uint8_t s) REENT { return calib_is_current(s) ? 'A' : 'V'; }

static uint16_t edit_value(void) REENT
{
    return (uint16_t)((digit[0] * 1000u + digit[1] * 100u + digit[2] * 10u + digit[3]) * unit_step(sel));
}

static uint8_t value_ok(uint16_t v) REENT
{
    int32_t r;
    if (!v || v > max_value(sel)) return 0;
    r = calib_value_to_raw(sel, v);
    return r >= 0 && r <= 4095;
}

static void load_digits(void) REENT
{
    uint16_t v = (uint16_t)((now_val + unit_step(sel) / 2u) / unit_step(sel));
    if (v > max_digits(sel)) v = max_digits(sel);
    digit[0] = (uint8_t)(v / 1000u);
    digit[1] = (uint8_t)((v / 100u) % 10u);
    digit[2] = (uint8_t)((v / 10u) % 10u);
    digit[3] = (uint8_t)(v % 10u);
    pos = 0;
}

static void put_value(uint16_t v) REENT { rb_v3(v); rb_ch(unit_char(sel)); }

static void put_edit(void) REENT
{
    uint8_t i, dec = sel == CAL_VIN ? 1 : 0;
    for (i = 0; i < 4; i++) {
        if (i == dec + 1) rb_ch('.');
        if (i == pos) rb_ch('[');
        rb_ch((char)('0' + digit[i]));
        if (i == pos) rb_ch(']');
    }
    rb_ch(unit_char(sel));
}

static const char *msg_text(uint8_t m) REENT
{
    switch (m) {
    case MSG_RAW:   return "RAW INVALID";
    case MSG_RANGE: return "VALUE OUT OF RANGE";
    case MSG_FAIL:  return "NO FIT - CHECK POINTS";
    case MSG_RESET: return "RESET DONE";
    case MSG_STOP:  return "STOP CHARGING FIRST";
    case MSG_WAIT:  return "WAIT FOR OUTPUT";
    case MSG_FAULT: return "OUTPUT ABORTED";
    default:        return "";
    }
}

void calmenu_open_mode(uint8_t m, uint8_t r) REENT
{
    mode = m; run = r;
    sel = phase = msg = pos = port = out = ready = 0;
    p1raw = p1val = p2raw = now_raw = now_val = 0;
    digit[0] = digit[1] = digit[2] = digit[3] = 0;
    if (mode == CALMODE_PORT) { sel = CAL_V1; phase = PH_WAIT1; }
    else if (mode == CALMODE_INPUT) { sel = CAL_VIN; phase = PH_WAIT1; }
    else if (mode == CALMODE_RESET) { sel = CALMENU_RESET; phase = PH_RESET; }
    else phase = PH_SELECT;
}

void calmenu_open(uint8_t r) REENT { calmenu_open_mode(CALMODE_ADV, r); }
void calmenu_context(uint8_t r) REENT { run = r; }
void calmenu_live(uint16_t raw, uint16_t value) REENT { now_raw = raw; now_val = value; }
void calmenu_out_ready(uint8_t r) REENT { ready = r; if (r && msg == MSG_WAIT) msg = MSG_NONE; }
void calmenu_out_fault(void) REENT
{
    out = CAL_OUT_OFF; ready = 0;
    if (mode == CALMODE_PORT) { phase = PH_WAIT1; p1raw = p1val = p2raw = 0; }
    msg = MSG_FAULT;
}
uint8_t calmenu_scale(void) REENT { return sel; }
uint8_t calmenu_mode(void) REENT { return mode; }
uint8_t calmenu_port(void) REENT { return port; }
uint8_t calmenu_output(void) REENT { return out; }

static uint8_t capture(uint8_t point) REENT
{
    if (!now_raw || now_raw >= 4095) { msg = MSG_RAW; return MA_ERROR; }
    if (point == 1) { p1raw = now_raw; phase = PH_EDIT1; }
    else { p2raw = now_raw; phase = PH_EDIT2; }
    msg = MSG_NONE;
    load_digits();
    return MA_CHANGED;
}

static uint8_t confirm_edit(void) REENT
{
    uint16_t v = edit_value();
    if (!value_ok(v)) { msg = MSG_RANGE; return MA_ERROR; }
    if (phase == PH_EDIT1) {
        if (mode == CALMODE_INPUT) {
            if (!calib_fit_offset(&settings.cal, CAL_VIN, p1raw, v)) { msg = MSG_FAIL; return MA_ERROR; }
            phase = PH_DONE;
            msg = MSG_NONE;
            return MA_APPLY;
        }
        p1val = v;
        if (mode == CALMODE_PORT) { out = CAL_OUT_420; ready = 0; }
        phase = PH_WAIT2;
        msg = MSG_NONE;
        return MA_CHANGED;
    }
    if (!calib_fit_measured(&settings.cal, sel, p1raw, p2raw, p1val, v)) {
        if (mode == CALMODE_PORT) { out = CAL_OUT_420; ready = 0; phase = PH_WAIT2; }
        msg = MSG_FAIL;
        return MA_ERROR;
    }
    out = CAL_OUT_OFF; ready = 0;
    phase = PH_DONE;
    msg = MSG_NONE;
    return MA_APPLY;
}

uint8_t calmenu_event(uint8_t ev) REENT
{
    uint8_t prev = ev == EV_B1 || ev == EV_B1_REP, next = ev == EV_B2 || ev == EV_B2_REP;
    if (phase == PH_EDIT1 || phase == PH_EDIT2) {
        if (prev || next) {
            if (next) digit[pos] = (uint8_t)((digit[pos] + 1u) % 10u);
            else digit[pos] = digit[pos] ? (uint8_t)(digit[pos] - 1u) : 9u;
            return MA_CHANGED;
        }
        if (ev == EV_OK) { if (pos < 3) { pos++; return MA_CHANGED; } return confirm_edit(); }
        if (ev == EV_BACK) {
            if (pos) { pos--; return MA_CHANGED; }
            if (phase == PH_EDIT2) { if (mode == CALMODE_PORT) { out = CAL_OUT_OFF; p1raw = p1val = 0; phase = PH_WAIT1; } else phase = PH_WAIT2; }
            else if (mode == CALMODE_ADV) phase = PH_SELECT;
            else if (mode == CALMODE_PORT) { out = CAL_OUT_OFF; p1raw = 0; phase = PH_WAIT1; }
            else phase = PH_WAIT1;
            msg = MSG_NONE;
            return MA_CHANGED;
        }
        return MA_NONE;
    }

    switch (phase) {
    case PH_SELECT:
        if (ev == EV_B1) { sel = sel ? (uint8_t)(sel - 1) : (uint8_t)(CALMENU_COUNT - 1); msg = MSG_NONE; return MA_CHANGED; }
        if (ev == EV_B2) { sel = sel < CALMENU_COUNT - 1 ? (uint8_t)(sel + 1) : 0; msg = MSG_NONE; return MA_CHANGED; }
        if (ev == EV_BACK) return MA_EXIT;
        if (ev == EV_OK) {
            if (sel == CALMENU_RESET) {
                if (run) { msg = MSG_STOP; return MA_LOCKED; }
                phase = PH_RESET; msg = MSG_NONE;
                return MA_CHANGED;
            }
            return capture(1);
        }
        return MA_NONE;
    case PH_WAIT1:
        if (mode == CALMODE_PORT) {
            if (ev == EV_BACK) {
                if (out) { out = CAL_OUT_OFF; ready = 0; msg = MSG_NONE; return MA_CHANGED; }
                return MA_EXIT;
            }
            if (out) {
                if (ev == EV_OK) {
                    if (run) { msg = MSG_STOP; return MA_LOCKED; }
                    if (!ready) { msg = MSG_WAIT; return MA_ERROR; }
                    out = CAL_OUT_OFF; ready = 0;
                    return capture(1);
                }
                return MA_NONE;
            }
            if (ev == EV_OK) {
                if (run) { msg = MSG_STOP; return MA_LOCKED; }
                out = CAL_OUT_380; ready = 0; msg = MSG_NONE;
                return MA_CHANGED;
            }
            return MA_NONE;
        }
        if (ev == EV_OK) {
            if (mode == CALMODE_INPUT && run) { msg = MSG_STOP; return MA_LOCKED; }
            return capture(1);
        }
        if (ev == EV_BACK) return mode == CALMODE_ADV ? (phase = PH_SELECT, MA_CHANGED) : MA_EXIT;
        return MA_NONE;
    case PH_WAIT2:
        if (ev == EV_BACK) {
            if (mode == CALMODE_PORT) { out = CAL_OUT_OFF; ready = 0; p1raw = p1val = 0; phase = PH_WAIT1; }
            else phase = PH_SELECT;
            msg = MSG_NONE;
            return MA_CHANGED;
        }
        if (ev == EV_OK) {
            if (mode == CALMODE_PORT) {
                if (run) { msg = MSG_STOP; return MA_LOCKED; }
                if (!ready) { msg = MSG_WAIT; return MA_ERROR; }
                out = CAL_OUT_OFF; ready = 0;
            }
            return capture(2);
        }
        if (sel == CAL_RAIL && mode == CALMODE_ADV && !run) {
            if (ev == EV_B1) { settings.volt = settings.volt ? (uint8_t)(settings.volt - 1) : (uint8_t)(NVOLTS - 1); return MA_CHANGED; }
            if (ev == EV_B2) { settings.volt = (uint8_t)((settings.volt + 1) % NVOLTS); return MA_CHANGED; }
        }
        return MA_NONE;
    case PH_DONE:
        if (mode == CALMODE_PORT) {
            if (ev == EV_BACK) return MA_EXIT;
            if (ev == EV_OK) {
                if (port + 1u < NPORTS) {
                    port++;
                    sel = (uint8_t)(CAL_V1 + port);
                    p1raw = p1val = p2raw = 0;
                    phase = PH_WAIT1;
                    msg = MSG_NONE;
                    return MA_CHANGED;
                }
                return MA_EXIT;
            }
            return MA_NONE;
        }
        if (mode == CALMODE_INPUT) return (ev == EV_OK || ev == EV_BACK) ? MA_EXIT : MA_NONE;
        if (ev == EV_BACK) return MA_EXIT;
        if (ev == EV_OK) { phase = PH_SELECT; msg = MSG_NONE; return MA_CHANGED; }
        return MA_NONE;
    case PH_RESET:
        if (ev == EV_BACK) { phase = PH_SELECT; msg = MSG_NONE; return MA_CHANGED; }
        if (ev == EV_OK) {
            if (run) { phase = PH_SELECT; msg = MSG_STOP; return MA_LOCKED; }
            calib_default(&settings.cal);
            settings.cal_eff = CAL_EFF_DEFAULT;
            phase = PH_DONE;
            msg = MSG_RESET;
            return MA_APPLY;
        }
        return MA_NONE;
    }
    return MA_NONE;
}

const char *calmenu_text(uint8_t row) REENT
{
    rb_begin(rowtxt);
    if (row == 0) {
        if (mode == CALMODE_PORT) { rb_str("CAL PORT "); rb_num((uint32_t)port + 1, 0); rb_ch('/'); rb_num(NPORTS, 0); }
        else if (mode == CALMODE_INPUT) rb_str("CAL INPUT V QUICK");
        else if (mode == CALMODE_RESET || (phase == PH_SELECT && sel == CALMENU_RESET)) rb_str("CAL RESET ALL");
        else { rb_str("CAL "); rb_str(calib_name(sel)); }
        if (mode == CALMODE_ADV) {
            rb_pad(18); rb_num((uint32_t)sel + 1, 0); rb_ch('/'); rb_num(CALMENU_COUNT, 0);
        }
    } else if (row == 1) {
        if (mode == CALMODE_RESET) rb_str("RESET ALL CAL?");
        else if (mode == CALMODE_PORT && (phase == PH_EDIT1 || phase == PH_EDIT2)) {
            rb_str("CAPTURED RAW "); rb_num(phase == PH_EDIT1 ? p1raw : p2raw, 4);
        } else {
            rb_str("NOW "); put_value(now_val); rb_str(" RAW "); rb_num(now_raw, 4);
        }
    } else if (row == 2) {
        if (mode == CALMODE_RESET) rb_str("EFFICIENCY -> 90%");
        else if (phase == PH_EDIT1 || phase == PH_EDIT2) { rb_str("SET "); put_edit(); }
        else if (phase == PH_DONE) {
            rb_str("SAVED");
            if (mode == CALMODE_PORT) { rb_str(" PORT "); rb_num((uint32_t)port + 1, 0); }
        } else if (mode == CALMODE_PORT && phase == PH_WAIT1) {
            if (out) rb_str("SET 3.80V");
            else { rb_str("NO CELL ON PORT "); rb_num((uint32_t)port + 1, 0); }
        } else if (mode == CALMODE_PORT && phase == PH_WAIT2) rb_str("SET 4.20V");
        else if (mode == CALMODE_INPUT && phase == PH_WAIT1) rb_str("MEASURE INPUT");
        else if (phase == PH_WAIT2) { rb_str("P1 "); put_value(p1val); }
        else rb_str("P1 -");
    } else if (row == 3) {
        if ((mode == CALMODE_PORT || mode == CALMODE_ADV) && (phase == PH_WAIT2 || phase == PH_EDIT2 || phase == PH_DONE)) { rb_str("P1 "); put_value(p1val); }
        if (phase == PH_WAIT2 && mode == CALMODE_ADV && sel == CAL_RAIL) { rb_str("  TARGET "); rb_str(sup_volt_name(settings.volt)); }
    } else if (row == 4) {
        rb_str(msg_text(msg));
    } else if (row == MENU_ROWS - 1) {
        if (mode == CALMODE_INPUT) {
            if (phase == PH_EDIT1) rb_str("B1/B2 DIGIT  BOTH:SAVE");
            else if (phase == PH_WAIT1) rb_str("BOTH:CAPTURE  HOLD:BACK");
            else rb_str("BOTH:BACK");
        } else if (mode == CALMODE_PORT) {
            if (phase == PH_EDIT1 || phase == PH_EDIT2) { rb_str("B1/B2 DIGIT  BOTH:"); rb_str(pos < 3 ? "NEXT" : "SAVE"); }
            else if (phase == PH_WAIT1) rb_str(out ? "BOTH:CAPTURE  HOLD:BACK" : "BOTH:START  HOLD:BACK");
            else if (phase == PH_WAIT2) rb_str("BOTH:CAPTURE  HOLD:BACK");
            else if (phase == PH_DONE) rb_str(port + 1u < NPORTS ? "BOTH:NEXT PORT  HOLD" : "BOTH:DONE  HOLD:BACK");
            else rb_str("HOLD:BACK");
        } else if (phase == PH_EDIT1 || phase == PH_EDIT2) {
            rb_str("B1/B2 DIGIT  BOTH:"); rb_str(pos < 3 ? "NEXT" : "SAVE");
        } else if (phase == PH_WAIT2) {
            if (sel == CAL_RAIL && !run) rb_str("B1/B2 TARGET BOTH:POINT2");
            else rb_str("BOTH:POINT2  HOLD:BACK");
        } else if (phase == PH_DONE) {
            rb_str("BOTH:NEXT  HOLD:BACK");
        } else if (phase == PH_RESET || sel == CALMENU_RESET) {
            rb_str("BOTH:RESET  HOLD:BACK");
        } else {
            rb_str("B1/B2 SCALE  BOTH:POINT1");
        }
    }
    return rb_end();
}
