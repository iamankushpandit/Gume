# Privacy, page 3 of 5

[&larr; Back](06-02-where-the-wi-fi-password-is-kept.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-04-the-ble-beacon.md)

<!-- page -->

### Android (the Galaxy Tab A and the Meta Portal+)

On Android, Braino is the device's home screen and makes the same requests a
board makes, from the same code. Its Bluetooth beacon is a board's opt-in
beacon, built by the same code, off until it is switched on in Settings, and
carrying the same bytes. Android lays the advertisement out itself, so two
things differ: it advertises from a private address Android makes and rotates,
never the radio's own, and the beacon's `Braino-<id>` name is sent as the
tablet's Bluetooth name, which Braino sets while the beacon is on and puts back
when it stops. Listening for other consoles needs Android's location
permission and the device's location switched on, which Android puts in front
of Bluetooth and Wi-Fi scans. Where one is missing Nearby, Settings and the
first-time setup say so, with a button to Android's question or page. Braino
looks whether location is on and never reads where the device is.

Two settings are the device's own rather than copies of them, and nothing
about either leaves the device: Braino's volume slider sets Android's media
volume (and follows the volume keys), and its brightness slider sets Android's
screen brightness when the install has let it change system settings. A new
install starts both at medium, like any new console. The
Wi-Fi screen reads the network Android is on from the device's own list of
saved networks, so it can name it with location switched off.

On a tablet with a card slot, Braino holds Android's storage permission to
read a card's `apps/` folder. It keeps those games' saves in its own folder on
the same card, and reads nothing else on the card or in the tablet's own
storage. Its log names a card by its place in the list, never by
the path Android mounts it at, which carries the card's serial number. The
Portal+ takes no cards and looks at no storage.

<!-- /page -->

---

[&larr; Back](06-02-where-the-wi-fi-password-is-kept.md) &middot; [Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](06-04-the-ble-beacon.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
