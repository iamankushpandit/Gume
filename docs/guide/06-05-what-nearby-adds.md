# Privacy, page 5 of 5

[&larr; Back](06-04-the-ble-beacon.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](07-build.md)

<!-- page -->

### What Nearby adds, and only while it is on

[Nearby](04-05-nearby.md#nearby) is a second opt-in on top of the beacon. While it is on, two
more fields join the manufacturer data:

| Field | Contents |
|---|---|
| Open game | An index into the playable-game list — `12` is Maze |
| Best score | This device's best score for that game |

While it is off, those fields are **absent from the payload** rather than
present and zeroed: the manufacturer block is five bytes shorter and the flag
bit is clear. "Not transmitted" has to be structural to be worth claiming.

A **poke** adds one more thing, and only for the few seconds it is on air: the
device id being poked, plus a counter that lets the target tell a repeat from a
new poke. A **find** is that same poke with one spare flag bit set, so it adds
nothing further at all -- what differs is entirely what the *receiving* console
does about it. That id is not new information on the radio — it is the same id that
device is already broadcasting as its own name. Because the payload is already
full, the poke *replaces* the best-score bytes while it is live rather than
being added to them.

Neither field says who is playing. There is no name, no profile, and no way to
get from a score back to a player — the exchange is a leaderboard with nobody's
name on it. Listening is passive, so a console that is only watching transmits
nothing extra.

*System Info -> BLE* reports **Open game** and **Best score** as `Broadcast` or
`Not Broadcast` read from the same structure the controller was handed, so that
row cannot disagree with the radio — including the moment a poke has displaced
the score, where it reports the truth rather than the setting.

### You can check all of this on the device

<p align="center">
  <img src="../../docs/screens/systeminfo-ble.png" width="420" alt="System Info: what BLE is broadcasting">
</p>

*System Info -> BLE* shows whether advertising is currently active, the actual
name being advertised, every decoded field of the manufacturer data, the privacy
list above, and -- under *Show advanced* -- the interval, TX power, advertising
type, controller address and a **hex dump of the bytes actually on air** (27 of
the 31 legal bytes with Nearby off, all 31 with it on, 30 while a poke is being
transmitted).

Turn the beacon off and the same screen says *Broadcasting: Nothing*, relabelling
the identity block as configuration so nothing reads as being transmitted when it
is not.

None of that is UI copy describing the payload from memory. There is one
authoritative structure -- `BleBeacon::Advertisement` -- which is compiled into a
raw byte buffer, handed to the controller verbatim, and read back by the screen.
The display and the radio cannot drift apart. The contract is written down in
[`docs/BLE_BEACON_SPEC.md`](../../docs/BLE_BEACON_SPEC.md).

The governing principle: **if the device transmits something wirelessly, the
owner should be able to see what it is transmitting, from the device itself.**

<!-- /page -->

---

[&larr; Back](06-04-the-ble-beacon.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](07-build.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
