# OpenWS3 Budgie Edition user guide

How to use a WhoopStor V3 charger running OpenWS3 Budgie Edition: reading the screen, starting a charge, and what every setting does.
All pictures are what the unit's 160 x 80 screen shows; they are drawn by the firmware's own screen code (`make screens`).

> **This firmware is early.** You are charging lithium cells with software that is still being tested. Stay with the
> charger and use it at your own risk. See `README.md` for the status and for how to install it.

## Contents

1. [The two buttons](#the-two-buttons)
2. [Start up](#start-up)
3. [The main screen](#the-main-screen)
4. [Charging](#charging)
5. [Per-port settings](#per-port-settings)
6. [The menu](#the-menu)
7. [Running from a weak supply: the limits](#running-from-a-weak-supply-the-limits)
8. [USB data with XT60 power](#usb-data-with-xt60-power)
9. [Calibration](#calibration-bench)
10. [Themes](#themes)
11. [Sounds](#sounds)
12. [Default settings](#default-settings)
13. [When something is wrong](#when-something-is-wrong)

## The two buttons

There are two buttons under the screen: **left (B1)** and **right (B2)**. Everything is done with four gestures:

| Gesture | Name in this guide | Where |
|---|---|---|
| tap one button | **B1** / **B2** | everywhere |
| hold one button | **hold B1** / **hold B2** | on the main screen |
| tap both together | **OK** | everywhere |
| hold both together for 0.8 s (a beep) | **BACK** | menus and port settings |

In the menus a held single button repeats, faster the longer you hold it, so long value lists scroll quickly.
To press both buttons together, press them within about 0.2 s of each other and release.

## Start up

The unit shows the budgie splash for 2.5 s and beeps twice, then the main screen. It needs an input of about 4.6 V or more: below that it shows
`INPUT LOW` and waits until a supply is connected.

| Budgie splash | No input |
|---|---|
| <img src="docs/screens/splash.png" width="320"> | <img src="docs/screens/input_low.png" width="320"> |

`PREFERENCES` > `BUDGIE BIRD` brings the budgie back; any button returns to the menu.

<img src="docs/screens/budgie.png" width="320">

Photo: BudgieFPV.

## The main screen

<img src="docs/screens/main_idle.png" width="480">

**Top row, three boxes**

| Box | Shows |
|---|---|
| left | the charge current each port gets (`0.3A`). A `*` after it means some port has its own current or is switched off |
| middle | the input voltage (`5.00V`). When the unit stops on its own, the reason replaces it, see [When something is wrong](#when-something-is-wrong) |
| right | the target voltage the cells are charged to (`4.20V`) |

The boxes turn red while charging.

**The six cells** are the six ports, numbered by the coloured tab. Each shows the port's voltage and, below it, what it is doing.
An empty port reads `0.00V`. A cell reading below 1.00 V is treated as not there: a deeply discharged cell is not charged.

The line under the voltage and the small square in the corner give the port state:

| Line | Square (CLASSIC names; shades vary by theme) | Meaning |
|---|---|---|
| `>0.3A` | none | idle: the current this port will charge at when you start |
| `OFF` (dim) | none | idle, and this port is set to sit the run out |
| `TEST` | yellow | a cell was found; the charger is checking it before charging |
| `0.60A` | red | charging, at the measured current |
| `LIMIT` | red | charging is wanted but an [input limit](#running-from-a-weak-supply-the-limits) holds this port until there is room |
| `REST` | orange | output off for a moment; the cell voltage is read to decide what to do next |
| `WAIT` | light green | this port is to be charged, but another cell is far above the target (a full cell on a storage setting) and would hold the supply voltage up; it is discharged first, then this one is tested and charged |
| `DONE` | white; the whole cell is tinted green | the cell is at the target voltage; the port keeps watching it |
| `BLEED` | blue | the cell is above the target, so the port discharges it down to the target |
| `ERR` | magenta, blinking | over-voltage or over-current on that port; it stays off until you remove the cell or stop the run |

While charging, a port shows its measured current and the current it is aiming for (`>0.6A`) in turn, one second each, and the charge so far (`+35 MAH`) when there is some.
Tap **B2** to hold one of these on all ports: the measured current (`0.60A`), the target (`>0.6A`), the charge (`+35 MAH`), and around again. After 15 s without a tap, or when the run stops, the ports go back to showing all in turn.

<img src="docs/screens/main_charging.png" width="480">

**The charge count.** A port that has taken or given at least 1 mAh since the run started (or since its cell was put in) adds the net
charge to the line, as a third item while charging or a second one in the other states (`DONE`, `REST`, ...), one second like the others, in small letters for the unit: `+35MAH` went into the cell, `-12MAH` came out of
it (it was discharged). The sign is always there. The count stops at 999 mAh either way. It stays on a `DONE` port, alternating with
`DONE`, until the cell is removed. A discharge is estimated from the cell voltage, not measured. The web tool and `fwmon` show the same count.

<img src="docs/screens/main_counts.png" width="480">

A port held by a limit shows `LIMIT`, and a port set to `OFF` shows `OFF`; the `*` marks that some ports differ from the rest:

<img src="docs/screens/main_limit.png" width="480">

## Charging

**Set the current and the voltage** before you start (both are locked while charging):

| Action | Effect |
|---|---|
| **B1** tap | charge current +0.1 A: 0.3 A, 0.4 A ... 1.3 A, then back to 0.3 A |
| **B2** tap | target voltage: 4.20 V, 4.35 V, 3.80 V storage, 3.85 V storage, then back to 4.20 V |

The choice is saved a few seconds after your last tap.

| Target | Use |
|---|---|
| 4.20 V | a normal full charge |
| 4.35 V | a full charge for high-voltage (HV) cells only. Never use it on a cell that is not rated for 4.35 V |
| 3.80 V storage, 3.85 V storage | storage charge: the same as a full charge, but to a lower voltage, for cells you will not use for a while |

A cell that is **above** the target is discharged down to it (`BLEED`), whichever target you chose.
Check the target before you insert a cell that you want to keep full.

**Start and stop:** hold **B1** (about 0.35 s). The first start after power-up runs the rail self-test first, which takes about a second;
each port with a cell then begins charging, ramping its current up gently. Hold **B1** again to stop once charging has started; a USB `stop`
also cancels a pending first-start test. A cell inserted after the start is picked up too. A run does not end by itself: when every port says `DONE` the ports stay on guard and top a
cell up if it sags, so stop the run when you are done.

The charger beeps twice when a port is done. It stops on its own if the input drops too low or something is wrong with the
supply (see [When something is wrong](#when-something-is-wrong)).

## Per-port settings

Every port can charge at its own current, or be left out of the run. **Hold B2** on the main screen. The top row says `PORTS`, and
port 1 gets a frame.

| | Selecting a port | Editing a value |
|---|---|---|
| **B1** / **B2** | previous / next port | value down / up (hold to repeat) |
| **OK** | edit this port | confirm |
| **BACK** | done, saves | cancel, the old value comes back |
| 10 s without a key | done, saves | cancel, done |

The value steps through `OFF`, `AUTO`, and 0.3 A to 1.3 A. `AUTO` means the current from the top-left box. The small word under the value
says which kind it is (`AUTO`, `SET` or `OFF`).

| Selecting (port 2 has its own current, port 5 is off) | Editing port 2 (the frame blinks) | While charging |
|---|---|---|
| <img src="docs/screens/ports_select.png" width="300"> | <img src="docs/screens/ports_edit.png" width="300"> | <img src="docs/screens/ports_locked.png" width="300"> |

While charging you can look at the values but not change them (`LOCKED`).

## The menu

**Tap both buttons (OK)** on the main screen to open the menu. It works while charging too, but the voltage and the current are then locked.

<img src="docs/screens/menu_categories.png" width="480">

There are five categories. The top row shows where you are, the key hint, and the position (`1/5`). The bottom row always shows what
the two buttons do right now.

| In | B1 | B2 | OK | BACK |
|---|---|---|---|---|
| category list | up | down | open the category | close the menu and save |
| a category | up | down | edit the item | back to the categories |
| editing an item | value down | value up | keep the value | cancel, the old value comes back |

Lists wrap around. A new value works at once; everything is saved when you close the menu, and only what changed is written.

While you edit, the item is marked orange and the bottom row changes to `< -`, `BOTH OK`, `+ >`:

<img src="docs/screens/menu_edit.png" width="480">

### Settings

| Category | Item | What it does |
|---|---|---|
| **CHARGING** | VOLTAGE | the target voltage, as the right button does on the main screen |
| | CURRENT | the charge current, 0.3 to 1.3 A in 0.1 A steps |
| **LIMITS** | MAX IN AMPS | a ceiling on the current taken from the input: `OFF`, or 0.5 to 3.0 A in 0.1 A steps, then 0.5 A steps up to 10 A |
| | MIN IN VOLTS | a floor for the input voltage: `OFF`, or 4.80 to 5.00 V in 0.05 V steps, up to 6.0 V in 0.1 V steps, then 0.5 V steps up to 25 V |
| | BELOW MIN | what happens when the input falls below that floor: `LIMIT` or `STOP RUN` |
| | REGULATION | which ports get the available current first: `EQUAL`, `CH1 FIRST` or `HIGH V FIRST` |
| **PREFERENCES** | SOUND | beeps `ON` or `OFF` |
| | THEME | the colours: `BUDGIE`, `CLASSIC`, `CALM`, `AMBER`, `HIGH CONTRAST` |
| | DISABLE USB POWER | `NO` or `YES`. With `YES` the USB-C input is never switched on: use it when the charger is powered from the XT60 and the USB-C is only a data link to a computer (monitor, web page, flashing). A computer then neither powers the unit nor gets power from it. While it is on, the input voltage in the header is green and reads `USB OFF` for a second every four seconds, so you can see at a glance that the USB-C is isolated. With `NO`, a measured external input of 6 V or more still keeps the bypass off automatically; a low-voltage USB input may switch it on when the board straps it so. On USB alone with `YES` the unit shows `INPUT LOW` with `USB POWER OFF, USE XT60` and waits for the XT60; the menu still opens, so the setting can be switched back. Not while charging; takes effect at once, switching back to `NO` waits for the next start |
| | BUDGIE BIRD | shows the budgie screen; any button returns to the menu |
| **CALIBRATION** | PORT VOLTAGE | guided two-point trim for all six port-voltage readings at 3.80 V and 4.20 V; leave the ports empty and charging stopped |
| | INPUT VOLTAGE | quick one-point trim for the input-voltage reading; keeps the gain and adjusts only the offset |
| | ADVANCED | the full two-point editor for any scale, and the rail target between its two points |
| | RESET ALL | restores every calibration trim and the efficiency estimate to nominal |

| CHARGING | LIMITS | PREFERENCES |
|---|---|---|
| <img src="docs/screens/menu_charging.png" width="300"> | <img src="docs/screens/menu_limits.png" width="300"> | <img src="docs/screens/menu_preferences.png" width="300"> |

| CALIBRATION |
|---|
| <img src="docs/screens/menu_calibration.png" width="300"> |

While a run is going, **OK** on VOLTAGE or CURRENT does nothing and the bottom row says why:

<img src="docs/screens/menu_locked.png" width="480">

### Diagnostics

The technical readings are on the website rather than on the charger: open `build/openws3.html`, press **Connect** and open
**Diagnostics**. It shows the six pages the menu used to open: power, port voltages, port currents, status, raw ADC values and the limits.
You do not need them for normal use. The limits page is the one worth knowing: it shows the estimated input current, the power budget and
which ports are held (`H`) or waiting (`W`).

Raw port counts and the thermistor are only available in developer mode, which the charger refuses while it is charging.

## Running from a weak supply: the limits

A PC USB port, a small power bank or a battery pack cannot supply as much as a wall adapter. The charger cannot know what its source can
deliver, so you tell it. Both limits work on one **power budget**, the most the ports may draw together; the smaller of the two rules.

* **MAX IN AMPS** caps the current taken from the input. The charger estimates it from what the ports draw. Use the rating of your supply:
  for example 0.5 A for a USB 2.0 port.
* **MIN IN VOLTS** protects a source that sags under load. The default is 4.90 V, just above the point where the charger refuses to run
  (about 4.6 V). With **BELOW MIN** on `LIMIT` the charger lowers the charge current while the input is below the floor and lets it recover once
  the input is back, so a weak source steadies itself instead of collapsing. With `STOP RUN` the charger stops the run after one second below
  the floor and shows `V LIMIT` in the input box.

  <img src="docs/screens/main_stopped.png" width="320">

* **REGULATION** decides who gets the current when the budget is short:

| REGULATION | Who gets the current first |
|---|---|
| `EQUAL` | the port with the lowest current, so the currents even out |
| `CH1 FIRST` | port 1, then port 2 and so on. The highest port number is reduced first, down to nothing (`LIMIT`) |
| `HIGH V FIRST` | the cell with the highest voltage, so the nearly full cells finish first |

A port held back by a limit shows `LIMIT` and starts again as soon as there is room. Ports only grow into the budget, never past it, so a newly
inserted cell cannot draw more before the others have given way.

### Example: charging from a laptop USB port

A laptop port gives a few watts and its voltage sags as you load it. The charger throttles itself to keep the input above the floor you
set in MIN IN VOLTS, so that setting is how you tune it to the source. A lower floor lets the source sag further before the
charger backs off, so more current flows. Set it too low and the source runs out of what it can give and browns out: the port resets,
or the laptop switches it off.

1. Leave MIN IN VOLTS at its default of **4.90 V** and BELOW MIN on `LIMIT`. This works with most ports.
2. Put one or two cells in, then **hold B1** to start. Watch the middle box on the main screen: it shows the input voltage under load.
   Ports that cannot get room show `LIMIT`, and the currents of the others drop. That is the limiter keeping the input at the floor, not a fault.
3. If the source copes and charging is slower than you need, lower the floor one step, to **4.85 V**. The charger then lets the input sag a bit
   more before it throttles, so the ports draw more.
4. If the port drops out, or the laptop disconnects it, the floor is too low for that source. Raise it a step (4.90 V, then 4.95 V, 5.00 V) and try again.
5. A weak or long-cable source needs a higher floor than a strong one, so the right value can change with the laptop, the port and the cable.
   You can change MIN IN VOLTS while charging, so you can adjust it during a run.

Changes of 0.05 V matter here, so move one step at a time. Below 4.80 V the menu does not go, and under about 4.6 V the charger refuses to run at all.
MAX IN AMPS is a second way to cap the draw, if you know what your port is rated for. The Diagnostics panel in the web tool shows the estimated
input current and the budget the charger is working to.

**From a LiPo pack:** the charger does not detect the pack or its cell count. Set MIN IN VOLTS to the pack's cut-off voltage (about 3.3 V per
cell: 6.6 V for 2S, 13.2 V for 4S, 19.8 V for 6S) and BELOW MIN to `STOP RUN`, so charging stops before the pack is over-discharged.
The unit itself stays on and draws a little current: unplug it from the pack when you are done.

## USB data with XT60 power

The USB-C input has a switch that, once the USB supply has been negotiated, bypasses a diode in the input path. That switch conducts both
ways: with it on, the voltage on the XT60 reaches the USB-C connector. The firmware now forces that switch off automatically whenever the
measured input is 6 V or more, so an XT60 or bench supply cannot feed back into the USB-C connector. The **DISABLE USB POWER** setting still
keeps the switch off in every case; use it when the external supply may be below 6 V.

To use the monitor, the web page or flashing while the charger runs from the XT60:

1. Open the menu and set **DISABLE USB POWER** to `YES` (not while charging).
2. Check the input voltage in the header: it is **green**, and reads `USB OFF` for a second every four seconds. This is the sign that the
   switch is off and cannot be turned on, so it is safe to connect the computer.
3. Connect the USB-C cable. The computer neither powers the unit nor gets power from it; only data passes.

With the setting on, the switch stays off after every start and cannot be turned on from the menu, the PC link or the web page. Powered from
USB alone the unit shows the amber `INPUT LOW` screen with `USB POWER OFF, USE XT60` and waits for the XT60; the menu still opens to
switch the setting back. Set it back to `NO` to charge from a USB-C supply again.

## Calibration (bench)

The voltage and current readings leave the factory with nominal scales. The `CALIBRATION` category has a guided port-voltage trim, a quick
input-voltage trim, the full advanced two-point editor, and `RESET ALL`. The web tool's Advanced calibration panel and
`python3 tools/fwmon.py cal SCALE` (`v1`..`v6`, `rail`, `vin`, `i1`..`i6`) use the same stored gain and offset.

**Port voltage.** `CALIBRATION` > `PORT VOLTAGE` walks through all six ports at 3.80 V and 4.20 V. Stop charging and leave the ports empty.
The unit refuses to start on a port that already reads a cell, and it then drives that port itself at 0.3 A, so fit nothing while it runs.
Connect the DMM to the port being calibrated.

| No cell on the port | Output on, waiting for 3.80 V |
|---|---|
| <img src="docs/screens/cal_port_ready.png" width="300"> | <img src="docs/screens/cal_port_active.png" width="300"> |

| Enter the DMM reading | Saved, next port |
|---|---|
| <img src="docs/screens/cal_port_point1.png" width="300"> | <img src="docs/screens/cal_port_saved.png" width="300"> |

1. Press both buttons to start the first port. The unit switches only that port on, through a 0.3 A current limit, and waits for its reading
   to settle at 3.80 V. The status row shows `WAIT FOR OUTPUT` until it is ready.
2. Enter the DMM reading with `B1`/`B2` and both buttons, as below. The port output goes off while you enter the number.
3. The unit then drives the same port to 4.20 V for the second point. Enter that DMM reading; the final both-button press fits and saves the
   gain and offset for that port, and the screen shows `SAVED PORT n`.
4. Press both buttons again for the next port, or `BACK` to leave. If a port cannot reach its target, or the output times out or is aborted,
   the screen says so and turns it off.

**Input voltage.** `CALIBRATION` > `INPUT VOLTAGE` is a one-point trim: apply a steady input, capture it, and enter the DMM reading. It keeps
the existing gain and adjusts only the offset, so use it to correct a small constant error near the voltage you care about. Stop charging
first. Use `ADVANCED` > `VIN` if you need a full two-point fit.

**Entering a number.** The editor opens on the most significant digit; `B1`/`B2` change that digit and both buttons move to the next digit.
On the last digit both buttons store the reading. `BACK` steps left and cancels the edit; `BACK` from the first digit abandons that point.
A raw reading of 0 or 4095, or a value outside the scale's range, is refused with a message.

**Advanced.** `CALIBRATION` > `ADVANCED` is the full editor. `B1`/`B2` choose the scale; the last entry is `RESET ALL`.

| Select the scale | Enter the first reading |
|---|---|
| <img src="docs/screens/cal_select.png" width="300"> | <img src="docs/screens/cal_point1.png" width="300"> |

| Second point ready | Saved |
|---|---|
| <img src="docs/screens/cal_point2.png" width="300"> | <img src="docs/screens/cal_saved.png" width="300"> |

Apply a steady voltage or current, capture point 1, enter the DMM reading, then repeat at a second well-separated point. Point 2 fits and
saves the gain and offset. For `RAIL V` between the two points, `B1`/`B2` also choose the target voltage while charging is stopped.
Current points may be captured while a cell charges; use a steady source for voltage points. `RESET ALL` needs charging stopped and restores
every scale and the efficiency estimate to nominal after a second both-button confirmation.

**Web tool.** In `Advanced`, the `Calibration` card selects the same scale, shows the live reading and the raw count, and sends each DMM
reading with its point. Point 2 fits immediately; `Reset all` asks for confirmation and is disabled while charging.

The fit is clamped to a safe range, so a typo cannot hide an over-voltage or over-current from the protections. The assumed converter
efficiency (90 % default) is stored separately in `settings.cal_eff`.

## Themes

The theme changes colours only, never behaviour, and applies at once. In every theme the same colours mean the same kind of thing
(red/orange for charging and warnings, green for good, blue for bleed). A full cell is tinted in every theme, so it shows from
across the room (green; in `AMBER` a brighter amber).

| BUDGIE (default) | CLASSIC |
|---|---|
| <img src="docs/screens/main_budgie.png" width="360"> | <img src="docs/screens/main_classic.png" width="360"> |
| **CALM** | **AMBER** |
| <img src="docs/screens/main_calm.png" width="360"> | <img src="docs/screens/main_amber.png" width="360"> |
| **HIGH CONTRAST** | |
| <img src="docs/screens/main_contrast.png" width="360"> | |

`BUDGIE` is the default wild-type dark budgie look: forest-green background, lime voltages, sky-blue input and sunflower warnings.
`CLASSIC` is the original look, `CALM` colours only what carries meaning, `AMBER` is one hue on black with red for trouble, and
`HIGH CONTRAST` uses pure colours.

## Sounds

| Sound | When |
|---|---|
| two short bursts | the unit has started |
| one short beep | a button press was accepted |
| two beeps | a port is done |
| two long beeps | an error: a port fault, a stop by MIN IN VOLTS, or a locked item that you tried to change |
| a repeating triple beep | the output rail is out of regulation (`RAIL!`): charging has stopped |

PREFERENCES, SOUND `OFF` mutes all of them.

## Default settings

A unit with nothing saved starts with these values:

| Setting | Default |
|---|---|
| VOLTAGE | 4.20 V |
| CURRENT | 0.3 A |
| MAX IN AMPS | OFF |
| MIN IN VOLTS | 4.90 V |
| BELOW MIN | LIMIT |
| REGULATION | CH1 FIRST |
| SOUND | ON |
| THEME | BUDGIE |
| DISABLE USB POWER | NO |
| every port | AUTO |

## When something is wrong

**A full-screen message replaces the main screen.** An **amber** title means the unit is waiting: nothing is charged, and the message goes away
by itself when the condition clears (both buttons still open the menu, for example to change DISABLE USB POWER). A **red** title means a
fault: everything stays off until the power is cycled (the USB link keeps working, so the unit can still be read and flashed).

| You see | Meaning | What to do |
|---|---|---|
| amber `INPUT LOW` | the input is below about 4.6 V, at start or during a run (a run is stopped). With DISABLE USB POWER on the second line says `USB POWER OFF, USE XT60` | connect or strengthen the supply, or use a lower current |
| amber `VCC LOW` | the unit's own supply voltage is 4.4 V or less | try another supply or cable |
| amber `RAIL OUT OF RANGE`, with repeating beeps | the output rail is out of regulation for a while | check the supply; a run resumes by itself |
| red `VCC HIGH` | the unit's own supply is over 5.0 V | power off, use a supply of at most the rated voltage |
| red `RAIL OVERVOLTAGE` | the output rail was beyond what can be measured | power off; see `HARDWARE.md` if it repeats |
| red `NO RAIL` | the rail has not come up although the input is fine | power off, check the unit; see `HARDWARE.md` |
| red `RAIL TEST FAIL` | the rail could not be regulated to the test levels (the two voltages shown are what it reached at the 3.80 V and 4.35 V levels) | power off and try again; see `HARDWARE.md` if it repeats |
| `V LIMIT` in the input box | the input fell below MIN IN VOLTS with BELOW MIN on `STOP RUN` | as above, or set BELOW MIN to `LIMIT` |
| a port shows `ERR` | over-voltage or over-current on that port | remove the cell, check it, or stop the run |
| a port stays at `0.00V` | no cell, or a cell below 1.00 V, which is not charged | check the contacts and the cell |
| a port shows `LIMIT` | an input limit holds it | wait for room, or raise MAX IN AMPS, or use a stronger supply |
| a port shows `BLEED` | the cell is above the target voltage and is being discharged | wait, or choose a higher target |
| menu item says `LOCKED WHILE CHARGING` | voltage and current cannot change during a run | stop the run first |

For monitoring from a computer, the web tool and flashing, see `README.md` and `USB.md`.
