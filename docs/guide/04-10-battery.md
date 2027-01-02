# The screens, page 10 of 10

[&larr; Back](04-09-scores.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](05-educators.md)

<!-- page -->

### Battery

The gauge reads GPIO34 through the board's divider, converted with the ESP32's
own eFuse ADC calibration rather than a nominal 3.3V reference — at 11dB
attenuation the converter is only linear to about 2.45V and its reference varies
part to part, so the naive `raw / 4095 × 3.3` is wrong twice over.

Percentage comes off a piecewise LiPo discharge curve, not a straight line: a
cell sits near 3.7V for most of its life, so a linear map reads about 20 points
high through the middle.

**There is no charging indicator on this board, because it has no
charge-status line** (a handheld or a tablet whose system reports its charger
shows a bolt beside the number). The charger's CHRG pin never reaches a GPIO, so the only thing the
firmware can see is the cell voltage on GPIO34. It used to infer "charging"
from how that voltage moved; that was a guess shown as a fact, so since 5.10.0
the icon shows the percentage and nothing else.

The **battery icon shows the percentage as a number**, inside the shell, the
way an iPhone or an Android status bar does it — because eleven pixels of fill
is not a figure anyone can read, and "how long have I got?" is a number
question. Underneath the digits a two-pixel gauge still runs along the inside
of the shell, so the analogue cue is there too. It is in the same ink as
every other sign in the header until the battery is at **15%** or below, when
shell and digits go red: it is the only colour up there, which is what makes
*charge me* visible across a room.

**The header's signs are one family**, as in a phone's status bar: the same
height, the same line and the theme's own ink, on every console. Each says its
state by its shape. Wi-Fi lights an arc for each step of signal, the clock has
a tick once it is set and an exclamation mark until then, the card is full or
an empty outline, and whatever is off has one slash through it.

**This board cannot tell whether a battery is fitted, and the gauge does not
claim to.** The charger holds its BAT output at float voltage whether or not a
cell is attached, so running on USB with no pack reads *between* the two
states a real pack produces — measured here as 4.159 V with no pack, against
4.066 V on a pack alone and 4.224 V on a pack plus USB. No threshold can
separate them in either direction. With no pack fitted the gauge therefore
reads **high, close to full**, rather than showing an empty or absent battery.
The digits blank only when the ADC reads outside a plausible range, which means
a sensor fault, not a missing pack.

**The Attaky Core is the exception: its Power module reports the cell over
I²C, not through a divider.** Attaky make three, with three different chips,
and the firmware finds whichever is fitted: on the Standard Cell 1.0 a
MAX17048 fuel gauge, whose own state of charge the badge shows; on the
Standard Cell 1.1 an INA219 and on the 18650 Cell an INA226, which measure
the voltage, so the badge uses the same LiPo curve as every other board. The
thresholds and the steadying are the same either way. Unclip the module
and the gauge stops answering, so the badge disappears and no warning is raised
-- the console does not mistake a missing module for an empty battery.

The icon is **one size at every level**, the width `100` needs, with the
number centred inside it, so it does not shrink as the battery drops from 10%
to 9%. The status rows around it are still laid out from its measured width,
because a board with no battery sense shows no icon at all.

At **15% or less** it turns red, and an exclamation mark stands behind the
number in place of the gauge, unless the console knows it is on the charger
and shows its bolt there. A [notice](04-08-lock-now.md#notices) says so too, on whatever
screen is open: *Battery low - time to charge*, and *Battery empty - plug in
the charger* at 5%. It shows for six seconds and repeats every two minutes, so it
stays a warning rather than becoming furniture. A board cannot tell that it is
charging, so there the notice goes by the percentage alone and stops once the
reading climbs back above 15%. A console that can tell shows none while it is
on the charger.

The divider ratio itself is still an assumption pending a meter on the board.

### Reliability

A background **watchdog** supervises the main loop (`src/hal/Watchdog.cpp`). The
ESP32 hardware task watchdog reboots the device if any frame takes longer than
12 seconds, so a hung game cannot leave a player staring at a frozen screen, and
a low-priority monitor task samples frame times and heap once a second, logging
a stall long before that. After an unclean reset the breadcrumb -- which screen
was up, uptime, heap low-water mark -- survives the reboot and is printed on the
next boot.

<!-- /page -->

---

[&larr; Back](04-09-scores.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](05-educators.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
