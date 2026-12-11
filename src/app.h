/* Application: boot sequence and the 4.5 ms control pass.  Hardware-facing glue between the pure modules. */
#ifndef APP_H
#define APP_H
#include "compat.h"

/* the screens: 0 = main, then the modes drawn over the main screen.  1..6 are reserved and unused, so the screen number the
   telemetry reports (USB.md, page 1 byte 12) does not shift */
#define SCR_CAL    11     /* on-device calibration (calmenu.h) */
#define SCR_BUDGIE 12     /* the budgie easter egg (ui.c) */
#define SCR_PORTS  13     /* the port settings (portset.h) */
#define SCR_DEV    14     /* developer mode (dev.h) */
#define SCR_MENU   15     /* the menu (menu.h) */

void app_boot(void);      /* blocking: splash, input check; the rail self-test runs on the first start; returns with the main screen drawn */
void app_pass(void);      /* one control pass; blocks until PASS_TICKS have elapsed since the previous one */

#endif
