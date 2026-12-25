# Galaxy Tab A 8.0 (SM-T350) on postmarketOS -- research

Status: research only, read on 2026-11-23. Nothing here was run against the
tablet. It describes a way to make the SM-T350 (`gt58wifi`, Snapdragon 410 /
APQ8016) run Braino alone, on mainline Linux instead of Android.

**Verdict: feasible, with one blocker that is about safety rather than code:
mainline has no charger driver for this tablet.** The project's wiki says the
battery level can be read and the tablet charges only while switched off.
Everything else Braino needs works on mainline. The Braino side is mostly the
RG40XX V's DRM path, plus touch input and a portrait panel.

A note on names: every `wiki.postmarketos.org` URL below now answers with a
301 redirect to `wiki.nura.eco`. The pages there call the distribution "Nura",
but the package and kernel names are still `postmarketos`. This report keeps
the old URLs, because they are what the project itself redirects from.

## 1. Support status

| Question | Answer | Source |
|---|---|---|
| Device port | `samsung-gt58` (every 8.0-inch Tab A 2015, the Wi-Fi SM-T350 included), **category: archived**. It no longer appears in pmbootstrap and is "likely broken" as its own port | [device page][gt58] |
| How it runs today | As part of the **generic `qcom-msm8916` port** (`device-qcom-msm8916`, kernel `linux-postmarketos-qcom-msm8916`, 6.12.x). Category **testing**, and it lists `samsung-gt58` | [generic port][generic] |
| Kernel | **Mainline.** `msm8916-samsung-gt58.dts` was merged upstream in January 2023 (v6.1 era) | [LKML patch][dts] |
| Architecture | aarch64 kernel and userspace. The stock 32-bit Android userspace does not matter here | [device page][gt58] |
| Wi-Fi-only chip | The SM-T350 is APQ8016, with no modem. Same SoC otherwise | [SoC page][soc] |

Feature table for gt58, from the [device page][gt58]:

| Braino needs | Status | Notes |
|---|---|---|
| Display | Works | 768x1024, portrait panel. Brightness changes can leave artifacts until the display is turned off and on again. Owners report a whistling noise at some brightness levels |
| Touch | Works | **Multi-touch does not work** (the driver misreads the controller's event format). Braino takes one touch point, so this does not matter |
| Wi-Fi | Works | wcn36xx (WCNSS) |
| Bluetooth | Works | WCNSS Bluetooth. LE advertising and scanning are not listed separately and are **unverified** |
| Audio | Works | The page warns the speakers distort at 100%. Braino's 85% volume ceiling helps |
| Battery | **Partial** | `max170xx_battery` reports `capacity` and `current_now`. **"A charger driver is not present yet"**: you charge it by plugging it in while it is off |
| Accelerometer | Works | Not needed: orientation is a setting in Braino |
| Suspend | **Disabled in the kernel** since v6.1 on msm8916, because devices did not wake. Listed as "Partial" on the [SoC page][soc] |
| GPU | Works (freedreno, Adreno 306) | Not needed: the DRM path draws without a GPU |
| USB OTG | Broken | Not needed |

The SoC page also warns about charging in general: charging "may or may not
be dangerous on long-time use", and **"DO NOT LET THE DEVICE CHARGE UNATTENDED"**
([SoC page, Battery][soc]). For a device a young player leaves on a charger
overnight, that rules it out until a charger driver exists and has been
checked, or until the owner accepts charging it only while it is switched off.

## 2. Flashing, and whether any of it is a jailbreak

The path is the documented one for every MSM8916 device ([device page][gt58],
[lk2nd README][lk2nd]):

1. Put the tablet in Samsung's Download (Odin) mode: Volume Down + Home +
   Power, then Volume Up.
2. `heimdall flash --BOOT lk2nd-msm8916.img`. lk2nd is a second-stage
   bootloader that sits in the **boot partition**, where an Android kernel
   would go. The stock bootloader loads it, and it offers ordinary fastboot.
   It does not replace the stock bootloader.
3. Boot into lk2nd's fastboot (Volume Down + Power, without Home), then flash
   the rootfs to `userdata` or put it on an SD card. lk2nd boots from an SD
   card too, so the eMMC's other partitions can be left as they are.

**Is any of it a jailbreak? No.** Heimdall talks to Samsung's own Download
mode, the flashing interface Samsung ships in the bootloader. lk2nd is an open
bootloader written to the boot partition through that interface. No exploit
is used, nothing bypasses a signature check, and no vulnerability is needed.
Samsung's bootloaders from this era accept an unsigned boot image and record
it: the KNOX warranty bit trips permanently, and the tablet shows a warning at
power-on. Under the owner's rule, that is a sanctioned flash path. It is the
same class of step as `fastboot flash` on an unlockable phone.

**One step to check on the tablet first (needs the owner's go-ahead):**
Samsung tablets updated to Android 7 have an **OEM unlocking** switch in
Developer options. Reports on other Samsung models say that with Factory Reset
Protection active and that switch off, Download mode refuses the image with
"Custom binary blocked by FRP lock"
([iFixit](https://www.ifixit.com/Answers/View/533157/FRP+lock+blocks+flashing!),
[Android Central](https://forums.androidcentral.com/threads/how-do-i-unbrick-my-phone-custom-rom-and-recovery-after-turning-off-oem-unlock.800206)).
No source covers the SM-T350 specifically. Turning the switch on is a setting
in Android, not an exploit. Since the tablet was just factory reset, the
switch has to be turned on during setup, before anyone tries heimdall.

**The way back:** flash the stock firmware with heimdall or Odin. Flashing
only the stock `boot.img` puts Android's kernel back over lk2nd. The KNOX bit
stays tripped either way.

## 3. How Braino would run there

Braino would not run as an app on a postmarketOS desktop. It would run like
the RG40XX V image: one program on the panel, no session, no shell on screen.
postmarketOS gives a good place to start (Alpine, OpenRC, pmbootstrap builds
the kernel and image). An alternative is a Buildroot image on the
msm8916-mainline kernel, as `host/rg40xxv/` does for the H700. pmbootstrap is
the quicker way to prove it. Buildroot is the way to a reproducible release
asset with `legal-info`.

**UI: none.** Install the `none` (console) UI, and add an OpenRC service that
starts `braino` as its own user on the DRM device, the way the RG40XX V's
init scripts do. No compositor is needed: `BRAINO_HOST_DRM`
(`host/src/HostDrm.cpp`) draws to the kernel's DRM device directly, and
msm8916 has a mainline display driver (MDSS/DSI). Using cage plus SDL's
Wayland backend would also work, but it adds a compositor that the RG40XX V
proved unnecessary.

What carries over unchanged, and what needs new code:

| Area | Carries over | New code |
|---|---|---|
| Drawing | `BRAINO_HOST_DRM` against the panel's DRM device | **Portrait panel.** The panel is 768x1024 portrait, and the RG40XX V's is landscape. The DRM path has to rotate on scan-out, or report the panel as portrait and let the firmware's own rotation do the work. With a UI scale of 2, `PanelSize` gives 384x512, more than the 320x240 canvas in either orientation |
| Touch | -- | **New.** In DRM mode SDL is started without video (`SDL_INIT_AUDIO \| GAMECONTROLLER \| EVENTS`, `host/src/HostPlatform.cpp:1240`), so no touch or mouse events arrive. The RG40XX V never needed them because it uses a gamepad. Needs a small evdev reader for the touchscreen (`ABS_MT_POSITION_*` / `BTN_TOUCH`) that feeds the same path as a mouse click, mapped through the rotation |
| Keys | -- | Volume Up/Down and Power arrive as evdev keys (`gpio-keys`, and the PMIC's power key). Power maps to Lock, like the Attaky Core's power key. **Home is a capacitive key** on this tablet. If the touch-key driver reports it, it is the BOOT key (Home). Nothing may be reachable only by key, so this is a convenience |
| Battery | `HostBattery` picks the first supply whose `type` is `Battery`. That is `max170xx_battery`, and its `capacity` is used directly | Probably none. With no charger driver there is no `online` supply, so "plugged in" is always false. Since 5.10 Braino shows no charging state, so nothing is lost |
| Sleep | `HostScreenPower` turns the backlight off and `HostDrm::setPower()` turns the output off | `HostSuspend` must say **unsupported** on this kernel (suspend is disabled), so Settings hides Deep sleep. Panel-off idle plus `HostSleep` taking cores and Wi-Fi down is what is left. **Battery life asleep is unmeasured** |
| Wi-Fi | `HostWifiOs` drives wpa_supplicant or NetworkManager. wcn36xx is a normal nl80211 driver | None expected. Pick one manager in the image |
| BLE beacon and Nearby | `HostNimBLE` on a raw HCI socket (`hci0`, `BRAINO_HCI_DEV`) | None expected **if** WCNSS Bluetooth (`btqcomsmd`) accepts the LE advertise and scan commands. **Not verified anywhere: the first thing to test.** BlueZ's daemon may run beside it or not at all |
| Audio | SDL audio over ALSA (msm8916 has mainline sound) | Possibly a UCM profile, or forcing S16_LE (the [SoC page][soc] notes PipeWire problems; ALSA direct avoids PipeWire) |
| Secrets | `HostSecret` derives the key from the processor serial | Check that msm8916 exposes a stable serial (`/proc/cpuinfo` or the SoC ID). If it does not, the build keeps Wi-Fi in memory only, as the rule already says |
| Privacy | The shims only answer. The closed list of four flows holds | The image must add nothing that phones home: no Alpine/pmOS update checker, no NTP daemon beside Braino's own query, no `apk` cron |

## 4. Fit with the project's rules, and the trade-off against the APK

**Appliance-only: fits.** The tablet would run Braino and nothing else, like
the RG40XX V. Nothing needs a jailbreak (see section 2).

Compared with the Android APK as home screen (`host/android/` on its branch):

| | postmarketOS / mainline | Android APK takeover |
|---|---|---|
| Whole device is Braino | Yes, by construction: there is nothing else on it | Only as far as Android allows. Removing system services boot-looped the tablet, which needed a factory reset |
| Code path | The same Linux host build as the RG40XX V, the same DRM backend | A second platform layer to maintain |
| Outbound flows | Exactly what the image contains, and it can be audited like the RG40XX V | Android and Google services keep their own traffic unless removed |
| Charging | **No charger driver: charges only while off, and unattended charging is warned against** | Samsung's validated charger |
| Suspend and standby | Suspend disabled, so standby drain is high | Android's doze |
| Warranty | KNOX bit tripped permanently | Untouched |
| Maintenance | Device port archived. Relies on the generic msm8916 port staying healthy | Android 7.1.1, no updates, but it is stable |
| Reversible | Yes, by reflashing stock firmware | Yes |

## Blocking unknowns

1. **Charging.** No mainline charger driver. Decide whether "charges only
   while switched off" is acceptable for this product, or wait for a driver.
2. **The OEM unlocking switch** on this tablet after the factory reset, and
   whether Download mode accepts lk2nd with it on.
3. **WCNSS Bluetooth and LE**: whether raw-HCI LE advertising and scanning
   work, which Nearby depends on.
4. **Standby drain** with suspend disabled.
5. **A stable processor serial** for `HostSecret`.

## Next concrete step

Do it without the tablet first. In WSL, build an image of the generic
`qcom-msm8916` port with `pmbootstrap init` (UI `none`, SD card install), and
cross-build Braino with `BRAINO_HOST_DRM` on the existing aarch64 toolchain
(`host/cmake/`). Write the touch evdev reader and the portrait scan-out, and
try them on the PC build where possible. Then, **with the owner's go-ahead**:
turn on OEM unlocking, flash lk2nd with heimdall, and boot from an SD card.
Android's partitions stay untouched apart from `boot`. Test BLE advertising
before anything else.

## Sources

- [gt58]: <https://wiki.postmarketos.org/wiki/Samsung_Galaxy_Tab_A_8.0_2015_(samsung-gt58)> (redirects to wiki.nura.eco, page edited 2026-11-18)
- [generic]: <https://wiki.postmarketos.org/wiki/Qualcomm_MSM8916_(qcom-msm8916)> (edited 2026-11-21)
- [soc]: <https://wiki.postmarketos.org/wiki/Qualcomm_Snapdragon_410/412_(MSM8916)>
- [lk2nd]: <https://github.com/msm8916-mainline/lk2nd>
- [dts]: <https://lore.kernel.org/all/20230105123240.1089375-3-nikita@trvn.ru/>
- pmOS package: <https://pkgs.postmarketos.org/package/v25.06/postmarketos/aarch64/device-samsung-gt58>

[gt58]: https://wiki.postmarketos.org/wiki/Samsung_Galaxy_Tab_A_8.0_2015_(samsung-gt58)
[generic]: https://wiki.postmarketos.org/wiki/Qualcomm_MSM8916_(qcom-msm8916)
[soc]: https://wiki.postmarketos.org/wiki/Qualcomm_Snapdragon_410/412_(MSM8916)
[lk2nd]: https://github.com/msm8916-mainline/lk2nd
[dts]: https://lore.kernel.org/all/20230105123240.1089375-3-nikita@trvn.ru/

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
