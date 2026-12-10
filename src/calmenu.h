#ifndef CALMENU_H
#define CALMENU_H
#include "compat.h"
#include "calib.h"
#include "rowbuf.h"

#define CALMENU_ROWS 10
#define CALMENU_RESET CAL_N
#define CALMENU_COUNT (CAL_N + 1)

enum { CALMODE_ADV = 0, CALMODE_PORT, CALMODE_INPUT, CALMODE_RESET };
enum { CAL_OUT_OFF = 0, CAL_OUT_380, CAL_OUT_420 };

void        calmenu_open(uint8_t run) REENT;
void        calmenu_open_mode(uint8_t mode, uint8_t run) REENT;
void        calmenu_context(uint8_t run) REENT;
void        calmenu_live(uint16_t raw, uint16_t value) REENT;
void        calmenu_out_ready(uint8_t ready) REENT;
void        calmenu_out_fault(void) REENT;
uint8_t     calmenu_scale(void) REENT;
uint8_t     calmenu_mode(void) REENT;
uint8_t     calmenu_port(void) REENT;
uint8_t     calmenu_output(void) REENT;
uint8_t     calmenu_event(uint8_t ev) REENT;
const char *calmenu_text(uint8_t row) REENT;

#endif
