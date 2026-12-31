#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every library of other people's that a Braino build compiles in, once.

The project lists what it ships in three places a reader looks -- README's
dependency table and "Credits and licensing", and NOTICE.md -- and publishes
binaries in three more: the ESP32 release assets, the web installer and the
card images. wasm3 reached every ESP32 product image, every Linux card image
and the Android build, and none of the three places that list what Braino
ships named it, because nothing tied the list to the build. This is that tie:

  - `tools/check_credits.py` fails when a `lib_deps` entry in
    platformio.ini, one of Braino's own Buildroot packages, a CMake
    FetchContent library or a folder of host/third_party/ has no entry here,
    when the pinned version here disagrees with the build's, when README or
    NOTICE.md does not name an entry and its holders, and when an entry's
    licence texts are not in the tree exactly as recorded here.
  - `notices()` writes THIRD-PARTY-LICENSES.txt for the ESP32 images:
    every library they compile in, the platform under them and what that is
    made of, each with its licence texts in full. `tools/pack_release.py`
    puts it beside a release's binaries and the Pages workflow beside the
    installer's.

THE TEXTS ARE KEPT HERE, NOT FETCHED. Each entry names its licence files by
the path its own source tree gives them, and a copy of each, byte for byte,
is in tools/third_party/licences/<name>-<version>/ with its SHA-256 below.
The release file used to point at the Arduino core's and ESP-IDF's licences
by URL, which is a promise that a page will still be there rather than the
text a licence asks to travel with the binary; and the library texts were
read from `.pio/libdeps/`, so the file could be written only after a build
and said whatever that build happened to fetch. A version moved here moves
the folder name with it, so a bump cannot keep last version's text by
accident: check_credits.py fails until the new text is in its folder.
Where a build has fetched a library, `notices()` still compares that copy
with the one kept here and refuses to write if they differ. A project that
states its terms at the top of a source file and nowhere else has that
notice kept, whole, and `texts_from` says which file it is from.

WHAT THE PLATFORM IS MADE OF IS LISTED TOO (`ESP32_PARTS`). arduino-esp32
and ESP-IDF arrive as archives already compiled, and many are neither's own
work: FreeRTOS, lwIP, Mbed TLS, newlib, littlefs. No `lib_deps` line names
one. The release file used to say that their licences were in ESP-IDF's
source, which is the pointer above again, one level down; and littlefs,
which does not come from ESP-IDF, was named nowhere. What an image really
has in it is in the linker's map of it, so that is what is read:
`linked_problems()` fails on an archive that no entry accounts for. Each
board's CI job runs it on the image it built (`check_credits.py --map`), and
`notices()` runs it again before it writes a release's file.

The game maker's Windows installer carries two things of other people's:
the Python it runs on and Inno Setup's uninstaller. They are entries here too
(`installer`), with the libraries python-build-standalone builds that Python
with (`PY_PARTS`), whose licence files its archive does not carry; and
`installer_notices()`, which tools/game_maker/installer/build.py calls,
writes that installer's own THIRD-PARTY-LICENSES.txt from the texts kept
here, the same way.
Its FydeOS installer carries none: it downloads the same Python, which
tools/game_maker/setup.sh pins to the version setup.ps1 does, and that
Python brings its own licence.

The card images need nothing from here: Buildroot's `make legal-info` copies
each package's licence files (`BRAINO_WASM3_LICENSE_FILES` and the rest) into
the source bundle card-image.yml and pi-image.yml publish, and Braino's own
package carries LICENSE and NOTICE.md.

    python tools/third_party.py notices --out FILE [--env ENV ...]
    python tools/third_party.py installer-notices --out FILE
"""

import argparse
import hashlib
import html
import os
import re
import sys
import textwrap
from collections import namedtuple

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LICENCES = os.path.join(ROOT, "tools", "third_party", "licences")

ESP32 = "ESP32 images"
LINUX = "Linux builds"
ANDROID = "Android build"
INSTALLER = "game maker installer"

Library = namedtuple("Library", (
    "name",       # as README and NOTICE.md write it
    "version",    # the version every build pins
    "url",
    "licence",    # as README and NOTICE.md write it
    "holders",    # each as the library's own licence names it
    "reaches",    # which builds compile it in
    "pio",        # its lib_deps line in platformio.ini, or None
    "pio_dir",    # its folder under .pio/libdeps/<env>/, or None
    "buildroot",  # its package under host/buildroot/package/, or None
    "fetch",      # its FetchContent_Declare name in host/, or None
    "vendored",   # its folder under host/third_party/, or None
    "texts",      # ((path in its own tree, SHA-256), ...): its licence files
    "texts_from", # where the copies kept here were taken from
    "installer",  # what the game maker's Windows installer carries (or the FydeOS one fetches) it as, or None
    "drawings",   # its commit's name in tools/gen_sharp_art.py, whose files hold its drawings, or None
), defaults=(None, None))

# What the ESP32 libraries are built on. Not a lib_deps line: PlatformIO
# brings it with the platform, so its pin is the `platform =` line.
Platform = namedtuple("Platform", (
    "name", "version", "url", "licence", "holders",
    "pio_platform",  # every `platform =` line in platformio.ini says this
    "archives",      # what an image links that is its own work
    "texts", "texts_from",
))

# Other people's work that the platform brings into every ESP32 image. Its
# archives may be shared -- TLSF is one file of ESP-IDF's libheap.a -- so an
# archive can be under two entries. A part whose project gives it no version,
# or whose version ESP-IDF does not say, is "as in ESP-IDF 4.4.7".
Esp32Part = namedtuple("Esp32Part", (
    "name", "version", "url", "licence", "holders",
    "pio_platform",  # as in Platform: a platform bump asks for each again
    "archives",      # where an image links it from
    "texts", "texts_from",
))

LIBRARIES = (
    Library(
        name="TFT_eSPI", version="2.5.43",
        url="https://github.com/Bodmer/TFT_eSPI",
        licence="FreeBSD (BSD-2-Clause), with BSD and MIT parts from Adafruit",
        holders=("Bodmer", "Adafruit Industries"),
        reaches=(ESP32, LINUX, ANDROID),
        pio="bodmer/TFT_eSPI@2.5.43", pio_dir="TFT_eSPI",
        buildroot="braino-tft-espi", fetch="tft_espi", vendored=None,
        texts=(("license.txt",
                "f79bffc86315004815e4e7f11a23e757de0f25793022e6020938e2db1a495a9d"),
               ("Fonts/GFXFF/license.txt",
                "88fbd81b248caadf3167ba4b8ed394dcd95bd09e553ecf0d3088c733cb6033de")),
        texts_from="PlatformIO's bodmer/TFT_eSPI@2.5.43"),
    Library(
        name="ArduinoJson", version="7.4.3",
        url="https://github.com/bblanchon/ArduinoJson",
        licence="MIT",
        holders=("Benoit Blanchon",),
        reaches=(ESP32, LINUX, ANDROID),
        pio="bblanchon/ArduinoJson@7.4.3", pio_dir="ArduinoJson",
        buildroot="braino-arduinojson", fetch="arduinojson", vendored=None,
        texts=(("LICENSE.txt",
                "4a7ee9c96b28cbf30c5bf7c2d211a0ef57179f0328e68ad7b7fa7d754b7da1a2"),),
        texts_from="PlatformIO's bblanchon/ArduinoJson@7.4.3"),
    Library(
        name="map-n-flag", version="6f516cbfcb87ccd2cacacae5329ffe185ace00ab",
        url="https://github.com/iamankushpandit/map-n-flag",
        licence="MIT",
        holders=("iamankushpandit",),
        reaches=(ESP32, LINUX, ANDROID),
        pio=("https://github.com/iamankushpandit/map-n-flag.git"
             "#6f516cbfcb87ccd2cacacae5329ffe185ace00ab"),
        pio_dir="map-n-flag",
        buildroot="braino-map-n-flag", fetch="map_n_flag", vendored=None,
        texts=(("LICENSE",
                "f3d81022f262cf20910f402f4d070be2b6416afa0c7e4ea24edcf9974e999b11"),
               ("NOTICE.md",
                "4c02fd4efa21e0be91ecba86d95758789055fa60a76f99b99a0af21f5088b0c3")),
        texts_from="PlatformIO's checkout of the pinned commit"),
    Library(
        name="NimBLE-Arduino", version="1.4.3",
        url="https://github.com/h2zero/NimBLE-Arduino",
        licence="Apache-2.0",
        holders=("h2zero", "the Apache Software Foundation"),
        reaches=(ESP32,),
        pio="h2zero/NimBLE-Arduino@1.4.3", pio_dir="NimBLE-Arduino",
        buildroot=None, fetch=None, vendored=None,
        # The top LICENSE names the bundled NimBLE host and tinycrypt and
        # sends the reader to their files, and Apache-2.0 asks for a NOTICE
        # to travel with the work: all four go.
        texts=(("LICENSE",
                "b0930510b13ccffb6f19c0e22aa2321c2df2c461279d9c7493f5dcafa5c6f76a"),
               ("src/nimble/LICENSE",
                "1c5a59ff4e7eb0cb000f43ca173c36b2cd2643bed66b3e2ebdee0c7dbe87a6fa"),
               ("src/nimble/NOTICE",
                "99f8311c2ed9af65a5939eea186e7a270ba99aa821f777b00bd6354ac46bf462"),
               ("src/nimble/ext/tinycrypt/LICENSE",
                "b2d451fcba3577b118741d733d37ebd15bdd0b6b381e554a7345bdbfa3743108")),
        texts_from="PlatformIO's h2zero/NimBLE-Arduino@1.4.3"),
    Library(
        name="wasm3", version="0.5.0",
        url="https://github.com/wasm3/wasm3",
        licence="MIT",
        holders=("Steven Massey", "Volodymyr Shymanskyy"),
        reaches=(ESP32, LINUX, ANDROID),
        pio="wasm3/Wasm3@0.5.0", pio_dir="Wasm3",
        buildroot="braino-wasm3", fetch="wasm3", vendored=None,
        texts=(("LICENSE",
                "c67aa5c0d77ea831c9a9a025fcbdb69d8241da5d7c673243ae34b1a660afcda2"),),
        texts_from="PlatformIO's wasm3/Wasm3@0.5.0"),
    Library(
        name="stb_truetype", version="1.26",
        url="https://github.com/nothings/stb",
        licence="public domain or MIT",
        holders=("Sean Barrett",),
        reaches=(LINUX, ANDROID),
        pio=None, pio_dir=None,
        buildroot=None, fetch=None, vendored="stb",
        # stb carries its licence at the end of the header itself; the copy
        # kept here is that comment's body, and check_credits.py holds it to
        # the vendored header.
        texts=(("LICENSE",
                "9407f57d550d1d36974de15c7aad3dbf21e59c4b3312fc762157f05fdea6ff41"),),
        texts_from="the end of host/third_party/stb/stb_truetype.h"),
    Library(
        # Drawings, not code: host/art/flags.bin, by tools/gen_sharp_art.py.
        name="flag-icons", version="293bf30c",
        url="https://github.com/lipis/flag-icons",
        licence="MIT",
        holders=("Panayiotis Lipiridis",),
        reaches=(LINUX, ANDROID),
        pio=None, pio_dir=None,
        buildroot=None, fetch=None, vendored=None, drawings="FLAG_ICONS",
        texts=(("LICENSE",
                "fc0231ccb89981e55d600f3015d8ae43adea79b2cf636da976b643d476b10336"),),
        texts_from="the checkout tools/gen_sharp_art.py read the flags from"),
    Library(
        name="curl", version="8.11.1",
        url="https://curl.se",
        licence="curl (an MIT-style licence)",
        holders=("Daniel Stenberg",),
        reaches=(ANDROID,),
        pio=None, pio_dir=None,
        buildroot=None, fetch="curl", vendored=None,
        texts=(("COPYING",
                "adb1fc06547fd136244179809f7b7c2d2ae6c4534f160aa513af9b6a12866a32"),),
        texts_from="the Android build's FetchContent checkout of curl-8_11_1"),
    Library(
        name="CPython", version="3.12.16",
        url="https://github.com/astral-sh/python-build-standalone",
        licence="PSF License Version 2, with its parts' own licences",
        holders=("the Python Software Foundation",),
        reaches=(INSTALLER,),
        pio=None, pio_dir=None,
        buildroot=None, fetch=None, vendored=None, installer="cpython",
        texts=(("LICENSE.txt",
                "886a0ead2d89030ee62dbff52b04e47ab91998341295bb9c56fb952b4e081c7a"),),
        texts_from="python/LICENSE.txt in python-build-standalone 20261215's "
                   "install-only archive for Windows x64, the one setup.ps1 "
                   "pins: CPython's licence, with bzip2's, Tcl/Tk's and the "
                   "Microsoft runtime's terms for that build"),
    Library(
        name="Inno Setup", version="6",
        url="https://jrsoftware.org/isinfo.php",
        licence="the Inno Setup licence, a permissive one",
        holders=("Jordan Russell", "Martijn Laan"),
        reaches=(INSTALLER,),
        pio=None, pio_dir=None,
        buildroot=None, fetch=None, vendored=None, installer="inno-setup",
        texts=(("license.txt",
                "2e5346868c2a18434489824e11d65c3031620f792fefc415d05f19cd441abf5c"),),
        texts_from="license.txt beside ISCC.exe in Inno Setup 6.7.4; "
                   "installer/build.py refuses an Inno Setup whose own "
                   "license.txt is not this one"),
    Library(
        # Its own libraries are linked into braino-web.wasm, the console the
        # game maker's page plays a game in (host/web/, installer/made.py).
        name="Emscripten", version="7.0.5",
        url="https://github.com/emscripten-core/emscripten",
        licence="MIT or NCSA, with musl (MIT) and LLVM's libraries (Apache-2.0 with LLVM Exceptions)",
        holders=("the Emscripten authors", "Rich Felker", "the LLVM Project contributors"),
        reaches=(INSTALLER,),
        pio=None, pio_dir=None,
        buildroot=None, fetch=None, vendored=None, installer="emscripten",
        texts=(("LICENSE",
                "620a78084fc7ca97c0b5dea9abf891f3ffcadfdbf305276f099c9c4e12fc1d86"),
               ("system/lib/libc/musl/COPYRIGHT",
                "b870108ec5e7790e9f9919064f1b9421d62d5f9b0e6c230c6adf7ea2da62e97b"),
               ("system/lib/libcxx/LICENSE.TXT",
                "539dd7aed86e8a4f12cbdd0e6c50c189c7d74847e4fecc64ce2c6ee3a01da38b"),
               ("system/lib/libcxxabi/LICENSE.TXT",
                "e2b35be49f7284a45b7baca8fc7b3ab7440e7902392b2528a457816b5bb2a15c"),
               ("system/lib/compiler-rt/LICENSE.TXT",
                "1a8f1058753f1ba890de984e48f0242a3a5c29a6a8f2ed9fd813f36985387e8d"),
               ("system/lib/llvm-libc/LICENSE.TXT",
                "ebcd9bbf783a73d05c53ba4d586b8d5813dcdf3bbec50265860ccc885e606f47")),
        texts_from="upstream/emscripten/ in the Emscripten 7.0.5 that "
                   "tools/game_maker/setup.py pins"),
)

PLATFORMS = (
    Platform(
        name="arduino-esp32", version="2.0.17",
        url="https://github.com/espressif/arduino-esp32",
        licence="LGPL-2.1-or-later, with Apache-2.0 and MIT parts",
        holders=("Espressif Systems",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=tuple("""
            libFrameworkArduino.a libFS.a libHTTPClient.a libLittleFS.a
            libPreferences.a libSD.a libSPI.a libWiFi.a libWiFiClientSecure.a
            libWire.a""".split()),
        texts=(("LICENSE.md",
                "994ce1902a23c74519b5d118c6bbb657edabce91dd6b7cc825d86bb8f5c9780f"),
               ("cores/esp32/libb64/LICENSE",
                "834b7afa1b3c40289a3be775d3625016be1c0d7ea7a4a26c1eb207f53dc961d8"),
               ("libraries/WiFi/src/WiFiUdp.h",
                "401dc6e8eb2945a5d903e489179f0182d549715b868f68f06f8c5b060eb70aec")),
        texts_from="LICENSE.md from arduino-esp32's tag 2.0.17 on GitHub; "
                   "libb64's from PlatformIO's package "
                   "framework-arduinoespressif32 3.20017.241212, which "
                   "carries no LICENSE.md; WiFiUdp.h's is the notice at the "
                   "top of that file in the same package, the one MIT part "
                   "of the core that an image links"),
    Platform(
        name="ESP-IDF", version="4.4.7",
        url="https://github.com/espressif/esp-idf",
        licence="Apache-2.0",
        holders=("Espressif Systems",),
        pio_platform="platformio/espressif32@7.0.1",
        # Espressif's closed Wi-Fi, Bluetooth and radio libraries are among
        # these: their own README puts them under ESP-IDF's licence.
        archives=tuple("""
            libapp_update.a libbootloader_support.a libbt.a libbtbb.a
            libbtdm_app.a libcoexist.a libcore.a libcxx.a libdriver.a
            libefuse.a libesp_adc_cal.a libesp_common.a libesp_eth.a
            libesp_event.a libesp_hw_support.a libesp_ipc.a libesp_netif.a
            libesp_phy.a libesp_pm.a libesp_ringbuf.a libesp_rom.a
            libesp_system.a libesp_timer.a libesp_wifi.a libespcoredump.a
            libhal.a libheap.a liblog.a libnet80211.a libnewlib.a
            libnvs_flash.a libphy.a libpp.a libprotocomm.a libpthread.a
            librtc.a libsmartconfig.a libsoc.a libspi_flash.a
            libtcpip_adapter.a libvfs.a libwifi_provisioning.a""".split()),
        texts=(("LICENSE",
                "cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30"),),
        texts_from="ESP-IDF's tag v4.4.7 on GitHub, the version arduino-esp32 2.0.17 "
                   "is built from (its tools/sdk/versions.txt)"),
)

ESP32_PARTS = (
    Esp32Part(
        name="FreeRTOS", version="10.4.3",
        url="https://www.freertos.org",
        licence="MIT",
        holders=("Amazon.com, Inc. or its affiliates",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libfreertos.a",),
        texts=(("LICENSE.md",
                "508a77d2e7b51d98adeed32648ad124b7b30241a8e70b2e72c99f92d8e5874d1"),),
        texts_from="components/freertos/LICENSE.md at ESP-IDF's tag v4.4.7"),
    Esp32Part(
        name="Xtensa HAL", version="12.0.9",
        url="https://github.com/espressif/esp-idf/tree/v4.4.7/components/xtensa",
        licence="MIT",
        holders=("Cadence Design Systems, Inc.",),
        pio_platform="platformio/espressif32@7.0.1",
        # The processor's own layer, and FreeRTOS's port to it.
        archives=("libxt_hal.a", "libxtensa.a", "libfreertos.a"),
        texts=(("hal.h",
                "082caa3b03b0563e4e419897fa5f9edb0994b0004b209c6e3f88473569fe5e65"),
               ("xtensa_rtos.h",
                "e5823eb8e73d183700c2ba7c8cdd1e82bd069712cdcb951fb468f2a3617cd97e")),
        texts_from="the notices at the top of xtensa/hal.h and of "
                   "freertos/xtensa_rtos.h, as arduino-esp32 2.0.17 ships "
                   "ESP-IDF's headers (tools/sdk/esp32/include/)"),
    Esp32Part(
        name="lwIP", version="2.1.2",
        url="https://savannah.nongnu.org/projects/lwip/",
        licence="BSD-3-Clause",
        holders=("the Swedish Institute of Computer Science",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("liblwip.a",),
        texts=(("COPYING",
                "8fb15ebdb19eb669e1d37fcd8e57a44c477fcc0e93a9ab0d181760965f94d5ed"),),
        texts_from="COPYING in the lwIP that ESP-IDF v4.4.7 pins"),
    Esp32Part(
        name="Mbed TLS", version="2.28.7",
        url="https://www.trustedfirmware.org/projects/mbed-tls/",
        licence="Apache-2.0 or GPL-2.0-or-later",
        holders=("the Mbed TLS Contributors",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libmbedcrypto.a", "libmbedtls_2.a", "libmbedx509.a"),
        texts=(("LICENSE",
                "9b405ef4c89342f5eae1dd828882f931747f71001cfba7d114801039b52ad09b"),),
        texts_from="LICENSE in the Mbed TLS that ESP-IDF v4.4.7 pins"),
    Esp32Part(
        name="wpa_supplicant", version="as in ESP-IDF 4.4.7",
        url="https://w1.fi/wpa_supplicant/",
        licence="BSD-3-Clause",
        holders=("Jouni Malinen and contributors",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libwpa_supplicant.a",),
        texts=(("COPYING",
                "e9f84e02bb9ba965464e21604014f13d0f3c9299a1b5f7882574a9b4a261abe7"),
               ("README",
                "17ccbcf4b17a910795292fb4a95f4742d2ecda37d06fcf20d60ffbd70cfbc609")),
        texts_from="COPYING and README in components/wpa_supplicant/ at "
                   "ESP-IDF's tag v4.4.7"),
    Esp32Part(
        name="fastpbkdf2", version="as in ESP-IDF 4.4.7",
        url="https://github.com/ctz/fastpbkdf2",
        licence="CC0-1.0",
        holders=("Joseph Birr-Pixton",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libwpa_supplicant.a",),
        texts=(("LICENSE",
                "7c7296f71ee0bfd706f943f7332dbbdead579516e30a716ed569f9ea1c3507fc"),),
        texts_from="the notice at the top of components/wpa_supplicant/src/"
                   "crypto/fastpbkdf2.h at ESP-IDF's tag v4.4.7"),
    Esp32Part(
        name="FatFs", version="R0.13c",
        url="http://elm-chan.org/fsw/ff/",
        licence="its own, a BSD-style licence of one condition",
        holders=("ChaN",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libfatfs.a",),
        texts=(("LICENSE",
                "81560b2499d6bd3dccb5412b2a146256f1bae0f1f711bf7188f38a5ae4beac27"),),
        texts_from="the notice at the top of fatfs/src/ff.h, as "
                   "arduino-esp32 2.0.17 ships ESP-IDF's headers"),
    Esp32Part(
        name="littlefs", version="2.9.0",
        url="https://github.com/littlefs-project/littlefs",
        licence="BSD-3-Clause",
        holders=("the littlefs authors", "Arm Limited"),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libesp_littlefs.a",),
        texts=(("LICENSE.md",
                "0cb4ff1daf5fdc1359c6a6ee3116092f08fc100c9d58b1b77ab17bfd801f856d"),),
        texts_from="LICENSE.md in the littlefs that esp_littlefs 1.14.1 pins"),
    Esp32Part(
        name="esp_littlefs", version="1.14.1",
        url="https://github.com/joltwallet/esp_littlefs",
        licence="MIT",
        holders=("Brian Pugh",),
        pio_platform="platformio/espressif32@7.0.1",
        # What joins littlefs to ESP-IDF, in the same archive.
        archives=("libesp_littlefs.a",),
        texts=(("LICENSE",
                "b6bbf3bd17c2b5532bc25a7acf1760faac0b995d6e0ad8bec29435166727d4c5"),),
        texts_from="LICENSE at esp_littlefs's tag v1.14.1 on GitHub"),
    Esp32Part(
        name="cJSON", version="1.7.17",
        url="https://github.com/DaveGamble/cJSON",
        licence="MIT",
        holders=("Dave Gamble and cJSON contributors",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libjson.a",),
        texts=(("LICENSE",
                "3384d75264549cd04a5c00538a15871785f3f6ba60a779781df747d591655892"),),
        texts_from="the notice at the top of json/cJSON/cJSON.h, as "
                   "arduino-esp32 2.0.17 ships ESP-IDF's headers"),
    Esp32Part(
        name="TLSF", version="3.1",
        url="https://github.com/mattconte/tlsf",
        licence="BSD-3-Clause",
        holders=("Matthew Conte",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libheap.a",),
        texts=(("LICENSE",
                "ed6fb03d1f60749069487729e2570f47042b1ec235375e0382f1a97757dc57f1"),),
        texts_from="the notice at the top of components/heap/heap_tlsf.h at "
                   "ESP-IDF's tag v4.4.7"),
    Esp32Part(
        name="net80211", version="as in ESP-IDF 4.4.7",
        url="https://www.freebsd.org",
        licence="BSD-2-Clause",
        holders=("Sam Leffler, Errno Consulting",),
        pio_platform="platformio/espressif32@7.0.1",
        # FreeBSD's, inside Espressif's closed Wi-Fi library: ESP-IDF's own
        # list of what it carries (docs/en/COPYRIGHT.rst) names it and gives
        # its copyright line, 2004-2008, but no version. FreeBSD 8.0.0 has
        # that line.
        archives=("libnet80211.a",),
        texts=(("LICENSE",
                "c3a2a5f0a6872ed6c090f6fa35c88ec92fb4db98336c4aad2a4c7ea1e13d385b"),),
        texts_from="the notice at the top of sys/net80211/ieee80211_acl.c at "
                   "FreeBSD's tag release/8.0.0, which has the copyright "
                   "line ESP-IDF gives for it"),
    Esp32Part(
        name="UBSAN runtime", version="as in ESP-IDF 4.4.7",
        url="https://github.com/espressif/esp-idf/blob/v4.4.7/components/esp_system/ubsan.c",
        licence="BSD-2-Clause",
        holders=("Linaro Limited", "Jiří Zárevúcky"),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libesp_system.a",),
        texts=(("LICENSE",
                "2129f5aa2184656f084fbe304baca72ed43dc93bd213a70c6edb570bef683e45"),),
        texts_from="the notice at the top of components/esp_system/ubsan.c, "
                   "from ESP-IDF 6.1"),
    Esp32Part(
        name="ESP Insights", version="203a87f6",
        url="https://github.com/espressif/esp-insights",
        licence="Apache-2.0",
        holders=("Espressif Systems",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libesp_diagnostics.a",),
        texts=(("LICENSE",
                "c71d239df91726fc519c6eb72d318ec65820627232b2f796219e87dcf35d0ab4"),),
        texts_from="LICENSE at the commit the esp-rainmaker arduino-esp32 "
                   "2.0.17 is built with pins"),
    Esp32Part(
        name="newlib", version="3.3.0",
        url="https://sourceware.org/newlib/",
        licence="BSD and other permissive licences, file by file",
        holders=("Red Hat, Inc.", "the University of California, Berkeley",
                 "the others its licence file names"),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libc.a", "libm.a"),
        texts=(("COPYING.NEWLIB",
                "dec5d419a7a4b27c064c8367a21e5d7b58aefc162719dc169bc4f82a88994859"),),
        texts_from="share/licenses/newlib/ in PlatformIO's compiler for the "
                   "ESP32, toolchain-xtensa-esp32 8.4.0+2021r2-patch5"),
    Esp32Part(
        name="GCC runtime", version="8.4.0",
        url="https://gcc.gnu.org",
        licence="GPL-3.0-or-later with the GCC Runtime Library Exception",
        holders=("the Free Software Foundation, Inc.",),
        pio_platform="platformio/espressif32@7.0.1",
        archives=("libgcc.a", "libstdc++.a"),
        texts=(("COPYING.RUNTIME",
                "9d6b43ce4d8de0c878bf16b54d8e7a10d9bd42b75178153e3af6a815bdc90f74"),
               ("COPYING3",
                "8ceb4b9ee5adedde47b31e975c1d90c73ad27b6b165a1dcd80c7c545eb65b903")),
        texts_from="share/licenses/gcc/ in PlatformIO's compiler for the "
                   "ESP32, toolchain-xtensa-esp32 8.4.0+2021r2-patch5"),
)

# What the bundled Python carries besides CPython. python-build-standalone
# builds its Windows Python with these, linked into its DLLs, and its
# install-only archive keeps none of their licence files -- only CPython's
# LICENSE.txt, above. They are the installer's, not a build's, so they are
# not entries of LIBRARIES; installer_notices() prints them. `reports` is
# how the bundled Python says its version, which installer/build.py checks
# against the version here before it writes anything; None where Python
# has no way to say it.
Part = namedtuple("Part", (
    "name", "version", "url", "licence", "holders", "reports",
    "texts", "texts_from",
))

PY_PARTS = (
    Part(
        name="OpenSSL", version="3.5.10",
        url="https://www.openssl.org",
        licence="Apache-2.0",
        holders=("the OpenSSL Project Authors",),
        reports="ssl.OPENSSL_VERSION.split()[1]",
        texts=(("LICENSE.txt",
                "7d5450cb2d142651b8afa315b5f238efc805dad827d91ba367d8516bc9d49e7a"),),
        texts_from="OpenSSL's tag openssl-3.5.10 on GitHub"),
    Part(
        name="libffi", version="3.8.3",
        url="https://github.com/libffi/libffi",
        licence="MIT",
        holders=("Anthony Green", "Red Hat, Inc and others"),
        reports=None,
        texts=(("LICENSE",
                "17b64dc60f3b6897a60f971e288b973f655c2edcdf08b25f3c3dd5549857881c"),),
        texts_from="libffi's tag v3.8.3 on GitHub; the version is the one "
                   "DLLs/libffi-8.dll names"),
    Part(
        name="SQLite", version="3.55.0",
        url="https://www.sqlite.org",
        licence="public domain",
        holders=("the SQLite authors",),
        reports="sqlite3.sqlite_version",
        texts=(("copyright.html",
                "44ca9f793055c8e32fc65f65a4f5bcf813a33f5bdaaa084067dd617a4ed3cc70"),),
        texts_from="https://www.sqlite.org/copyright.html as served on "
                   "2026-12-22 (last updated 2026-01-12): SQLite ships no "
                   "licence file, and this page is where it states its terms"),
    Part(
        name="zlib", version="1.4",
        url="https://zlib.net",
        licence="zlib",
        holders=("Jean-loup Gailly", "Mark Adler"),
        reports="zlib.ZLIB_RUNTIME_VERSION",
        texts=(("LICENSE",
                "e32ff4e00d9d94930537635291da39e7e612703334bf6fde8c7f1686fe8a45a2"),),
        texts_from="zlib's tag v1.4 on GitHub"),
    Part(
        name="xz", version="5.8.5",
        url="https://tukaani.org/xz/",
        licence="0BSD (liblzma)",
        holders=("the XZ Utils authors and contributors",),
        reports=None,
        texts=(("COPYING",
                "616a3ad264ce29b8f1cb97e53037b139d406899ca8d1f799651e17bfa09830b8"),
               ("COPYING.0BSD",
                "0b01625d853911cd0e2e088dcfb743261034a091bb379246cb25a14cc4c74bf1")),
        texts_from="xz's tag v5.8.5 on GitHub. Python cannot say liblzma's "
                   "version; 5.8.5 is the one python-build-standalone "
                   "20261215's pythonbuild/downloads.json pins, which is "
                   "also where the OpenSSL, libffi, SQLite and zlib versions "
                   "the bundled Python reports come from"),
    Part(
        name="mpdecimal", version="2.5.1",
        url="https://www.bytereef.org/mpdecimal/",
        licence="BSD-2-Clause",
        holders=("Stefan Krah",),
        reports="_decimal.__libmpdec_version__",
        texts=(("libmpdec.rst",
                "e59cc21ee1f03744ecd930d930886aa36a0d51f6a3735d297416fb99cf6af16a"),),
        texts_from="the libmpdec section of Doc/license.rst at CPython's tag "
                   "v3.12.16 on GitHub (its lines 978-1008, kept verbatim): "
                   "on Windows CPython builds its own copy of libmpdec, 2.5.1, "
                   "not the 4.0.0 python-build-standalone's downloads.json "
                   "pins for other systems, and mpdecimal's own site states "
                   "the licence by name only"),
    Part(
        name="Expat", version="2.9.0",
        url="https://libexpat.github.io",
        licence="MIT",
        holders=("Thai Open Source Software Center Ltd", "Clark Cooper",
                 "Expat maintainers"),
        reports="pyexpat.EXPAT_VERSION.split('_')[1]",
        texts=(("COPYING",
                "31b15de82aa19a845156169a17a5488bf597e561b2c318d159ed583139b25e87"),),
        texts_from="expat/COPYING at libexpat's tag R_2_9_0 on GitHub. "
                   "2.9.0 is what the bundled Python reports: on Windows "
                   "CPython builds the Expat in its own source tree, not the "
                   "2.11.0 python-build-standalone's downloads.json pins for "
                   "other systems"),
)



def die(message):
    sys.stderr.write("third_party.py: %s\n" % message)
    sys.exit(1)


def text_dir(entry):
    """Where an entry's licence texts are kept: <name>-<version>, and for a
    part that is "as in ESP-IDF 4.4.7", <name>-ESP-IDF-4.4.7."""
    version = entry.version.replace("as in ", "").replace(" ", "-")
    return os.path.join(LICENCES, "%s-%s" % (entry.name, version))


def read_text(path):
    """A kept text as the release file prints it: line endings made LF."""
    with open(path, "rb") as handle:
        return handle.read().decode("utf-8", "replace").replace(
            "\r\n", "\n").rstrip("\n")


def sha256(path):
    with open(path, "rb") as handle:
        return hashlib.sha256(handle.read()).hexdigest()


def text_problems(entries=None):
    """Every way the kept texts fall short of what the entries say: a text
    missing, empty or not the bytes recorded, a file in a folder that no
    entry names, and a folder no entry owns."""
    whole = entries is None
    entries = (LIBRARIES + PLATFORMS + ESP32_PARTS + PY_PARTS if whole
               else entries)
    problems = []
    owned = set()
    for entry in entries:
        folder = text_dir(entry)
        owned.add(os.path.basename(folder))
        rel_folder = os.path.relpath(folder, ROOT).replace(os.sep, "/")
        if not entry.texts:
            problems.append("%s %s names no licence text" % (entry.name,
                                                           entry.version))
        named = set()
        for path, digest in entry.texts:
            named.add(path)
            full = os.path.join(folder, *path.split("/"))
            if not os.path.isfile(full):
                problems.append("%s %s has no licence text at %s/%s"
                                % (entry.name, entry.version, rel_folder, path))
            elif os.path.getsize(full) == 0:
                problems.append("%s/%s is empty" % (rel_folder, path))
            elif digest is None:
                problems.append("%s/%s has no SHA-256 in tools/third_party.py "
                                "-- record %s" % (rel_folder, path,
                                                  sha256(full)))
            elif sha256(full) != digest:
                problems.append("%s/%s is not the text recorded in "
                                "tools/third_party.py (SHA-256 %s, recorded %s)"
                                % (rel_folder, path, sha256(full), digest))
        if os.path.isdir(folder):
            for base, _, files in os.walk(folder):
                for name in files:
                    rel = os.path.relpath(os.path.join(base, name),
                                          folder).replace(os.sep, "/")
                    if rel not in named:
                        problems.append("%s/%s is kept but %s %s does not "
                                        "name it" % (rel_folder, rel,
                                                     entry.name, entry.version))
    if whole:
        if os.path.isdir(LICENCES):
            for name in sorted(os.listdir(LICENCES)):
                if name not in owned:
                    problems.append("tools/third_party/licences/%s belongs to "
                                    "no entry in tools/third_party.py" % name)
    return problems


# The top-level files of a fetched library that carry its terms.
LICENCE_FILE = re.compile(r"^(licen[cs]e|copying|notice)([._-].*)?$", re.I)


def by_pio_dir(name):
    for library in LIBRARIES:
        if library.pio_dir == name:
            return library
    return None


def check_fetched(envs, libdeps=None):
    """Where the environments have been built, what they fetched agrees
    with this list: no library this list does not name, and each licence
    file PlatformIO fetched is the text kept here. An environment not built
    here is skipped -- the texts kept in the tree are what is published."""
    libdeps = libdeps or os.path.join(ROOT, ".pio", "libdeps")
    for env in envs:
        folder = os.path.join(libdeps, env)
        if not os.path.isdir(folder):
            continue
        for name in sorted(os.listdir(folder)):
            path = os.path.join(folder, name)
            if not os.path.isdir(path):
                continue
            library = by_pio_dir(name)
            if library is None:
                die("[env:%s] compiled in %s, which tools/third_party.py does "
                    "not list -- add it there, and to README and NOTICE.md"
                    % (env, name))
            for rel, _ in library.texts:
                fetched = os.path.join(path, *rel.split("/"))
                kept = os.path.join(text_dir(library), *rel.split("/"))
                if (os.path.isfile(fetched) and os.path.isfile(kept)
                        and read_text(fetched) != read_text(kept)):
                    die("%s's %s as [env:%s] fetched it differs from "
                        "tools/third_party/licences/ -- copy the fetched one "
                        "in and record its SHA-256" % (library.name, rel, env))


def esp32_entries():
    return [lib for lib in LIBRARIES if ESP32 in lib.reaches]


# A line of the linker's map that puts something in the image: an address, a
# size, and the file it came from. A long section name has a line to itself
# and these three are on the next.
MAP_LINE = re.compile(r"\s0x0*([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$")
MAP_MEMBER = re.compile(r"([^/\\]+\.a)\([^)]+\)$")
# A library PlatformIO links as loose objects, with no archive between, is
# known by its folder: .pio/build/<env>/lib<hash>/<library>/....c.o
MAP_OBJECT = re.compile(r"[/\\]lib[0-9a-f]{3}[/\\]([^/\\]+)[/\\].*\.o$")
# Where the ESP32 and the ESP32-S3 have their flash and memory. A map lists
# the debug sections as well, from address 0 up; those are in no image.
CHIP_MEMORY = range(0x3C000000, 0x61000000)


def linked_archives(lines):
    """What a linker's map says the image was made from: every archive, and
    every library linked as loose objects, with at least a byte in it."""
    found = set()
    mapped = False
    for line in lines:
        if not mapped:
            mapped = line.startswith("Linker script and memory map")
            continue
        match = MAP_LINE.search(line.rstrip())
        if (not match or int(match.group(1), 16) not in CHIP_MEMORY
                or int(match.group(2), 16) == 0):
            continue
        source = (MAP_MEMBER.search(match.group(3))
                  or MAP_OBJECT.search(match.group(3)))
        if source:
            found.add(source.group(1))
    return found


def accounted_for():
    """Every archive and library folder an ESP32 image may be made from."""
    known = set()
    for entry in PLATFORMS + ESP32_PARTS:
        known.update(entry.archives)
    for library in esp32_entries():
        known.update((library.pio_dir, "lib%s.a" % library.pio_dir))
    return known


def linked_problems(envs, build=None):
    """(images read, problems): what is in the images built here that no
    entry accounts for. An environment not built here is passed over; one
    built with no map beside it is a problem, because nothing can say what
    is in it."""
    build = build or os.path.join(ROOT, ".pio", "build")
    known = accounted_for()
    images, problems = 0, []
    for env in envs:
        if not os.path.isfile(os.path.join(build, env, "firmware.elf")):
            continue
        images += 1
        path = os.path.join(build, env, "firmware.map")
        if not os.path.isfile(path):
            problems.append("[env:%s] is built and has no firmware.map, so "
                            "nothing says what is in its image" % env)
            continue
        with open(path, encoding="utf-8", errors="replace") as handle:
            linked = linked_archives(handle)
        if not linked:
            problems.append("no archive could be read from [env:%s]'s "
                            "firmware.map" % env)
        for name in sorted(linked - known):
            problems.append("[env:%s]'s image has %s in it, which "
                            "tools/third_party.py does not account for -- "
                            "find out whose it is, and add it to the entry "
                            "it belongs to or give it one, with its licence "
                            "text" % (env, name))
    return images, problems


def notices(version, envs=(), libdeps=None, build=None):
    """THIRD-PARTY-LICENSES.txt for the ESP32 images."""
    libraries = sorted(esp32_entries(), key=lambda lib: lib.name.lower())
    parts = sorted(ESP32_PARTS, key=lambda part: part.name.lower())
    entries = list(PLATFORMS) + parts + libraries
    problems = text_problems(entries) + linked_problems(envs, build)[1]
    if problems:
        die("; ".join(problems))
    check_fetched(envs, libdeps)
    rule = "=" * 72
    lines = [
        "Braino! %s: other people's software in the ESP32 images" % version,
        "",
        "Braino! is free software under GPL-3.0-or-later, copyright",
        "iamankushpandit; its source is https://github.com/iamankushpandit/Gume.",
        "The images also contain the software below, each under its own",
        "licence. Each licence text follows in full, exactly as the project",
        "ships it, at the version these images were built from unless the list",
        "says otherwise. A project that states its terms only at the top of a",
        "source file has that notice.",
    ]
    for heading, listed in (("Built on:", PLATFORMS),
                            ("Which bring with them:", parts),
                            ("Libraries:", libraries)):
        lines += ["", heading]
        for entry in listed:
            lines.append("  %s %s -- %s" % (entry.name, entry.version,
                                            entry.licence))
            lines.append("    copyright %s; %s" % (", ".join(entry.holders),
                                                  entry.url))
            if listed is parts:
                lines += textwrap.wrap("text from " + entry.texts_from, 72,
                                       initial_indent="    ",
                                       subsequent_indent="    ",
                                       break_on_hyphens=False)
    lines.append("")
    for entry in entries:
        for rel, _ in entry.texts:
            text = read_text(os.path.join(text_dir(entry), *rel.split("/")))
            lines += [rule, "%s %s: %s" % (entry.name, entry.version, rel),
                      rule, "", text, ""]
    return "\n".join(lines)


def printable(rel, text):
    """A kept text as the release file prints it. A licence kept as a web
    page -- SQLite's, which ships no licence file -- is printed as the words
    of its first section, from its first <h2> to the next: the statement
    of its terms, without the page around it."""
    if not rel.endswith(".html"):
        return text
    parts = re.split(r"(?i)<h2[^>]*>", text)
    if len(parts) < 2:
        die("%s has no <h2> to print the terms from" % rel)
    body = "<h2>" + parts[1]
    body = re.sub(r'(?is)<div class="rightsidebar.*?</div>', "", body)
    body = re.sub(r"(?i)</?(p|h2|div|li|ul|ol|br)\b[^>]*>", "\n\n", body)
    body = html.unescape(re.sub(r"<[^>]+>", "", body))
    paragraphs = [" ".join(p.split()) for p in re.split(r"\n\s*\n", body)]
    return "\n\n".join(textwrap.fill(p, 72) for p in paragraphs if p)


def installer_entries():
    """CPython, what its Windows build carries, and Inno Setup."""
    cpython = [lib for lib in LIBRARIES if lib.installer == "cpython"]
    inno = [lib for lib in LIBRARIES if lib.installer == "inno-setup"]
    return cpython + list(PY_PARTS) + inno


def python_release():
    """python-build-standalone's release, as tools/game_maker/setup.ps1
    pins it: the one place it is stated."""
    with open(os.path.join(ROOT, "tools", "game_maker", "setup.ps1"),
              encoding="utf-8") as handle:
        match = re.search(r'^\$Release = "(\d+)"', handle.read(), re.M)
    if not match:
        die("no $Release in tools/game_maker/setup.ps1")
    return match.group(1)


def installer_notices():
    """THIRD-PARTY-LICENSES.txt for the game maker's Windows installer:
    what it carries that is not Braino's, each licence text in full."""
    entries = installer_entries()
    problems = text_problems(entries)
    if problems:
        die("; ".join(problems))
    cpython, inno = entries[0], entries[-1]
    rule = "=" * 72
    lines = [
        "Braino! game maker for Windows: other people's software in this installer",
        "",
        "The game maker is part of Braino!, free software under GPL-3.0-or-later,",
        "copyright iamankushpandit; its source is https://github.com/iamankushpandit/Gume",
        "and every file of it here carries its own notice. The installer also",
        "carries the software below, each under its own licence. Each licence",
        "text follows in full, as the project ships it -- SQLite, which ships",
        "none, by the words of its copyright page.",
        "",
        "  CPython %s, the Python the game maker runs on, as built by"
        % cpython.version,
        "    python-build-standalone (release %s)," % python_release(),
        "    https://github.com/astral-sh/python-build-standalone. CPython is under",
        "    the PSF License Version 2, copyright the Python Software Foundation.",
        "    Its LICENSE.txt, which follows and is also at",
        "    .game-maker\\runtime\\python\\LICENSE.txt, carries the terms of the",
        "    bzip2, Tcl/Tk and Microsoft runtime parts of this build as well.",
        "  pip, with the libraries it carries, each licence file as pip ships it,",
        "    in .game-maker\\runtime\\python\\Lib\\site-packages\\pip-*.dist-info\\licenses.",
        "    pip is under the MIT licence, copyright the pip developers.",
        "  Inno Setup %s, which made this installer and its uninstaller,"
        % inno.version,
        "    copyright %s, %s." % (" and ".join(inno.holders), inno.url),
        "",
        "The bundled Python's own files also contain:",
        "",
    ]
    for part in PY_PARTS:
        lines.append("  %s %s -- %s; copyright %s; %s"
                     % (part.name, part.version, part.licence,
                        ", ".join(part.holders), part.url))
    lines.append("")
    for entry in entries:
        for rel, _ in entry.texts:
            text = read_text(os.path.join(text_dir(entry), *rel.split("/")))
            lines += [rule, "%s %s: %s" % (entry.name, entry.version, rel),
                      rule, "", printable(rel, text), ""]
    return "\n".join(lines)


def console_entries():
    """What is compiled into the console for a browser: every library of the
    Linux builds, and Emscripten's own."""
    return [lib for lib in LIBRARIES if LINUX in lib.reaches or lib.installer == "emscripten"]


def console_notices():
    """THIRD-PARTY-LICENSES.txt beside braino-web.wasm in the game maker's
    installers, each licence text in full."""
    entries = console_entries()
    problems = text_problems(entries)
    if problems:
        die("; ".join(problems))
    rule = "=" * 72
    lines = ["Braino! for a browser, in the game maker: other people's software in it", "",
             "Braino! is free software under GPL-3.0-or-later, copyright iamankushpandit;",
             "its source is https://github.com/iamankushpandit/Gume. braino-web.wasm and",
             "braino-web.js also contain:", ""]
    lines += ["  %s %s -- %s; copyright %s; %s" % (e.name, e.version, e.licence, ", ".join(e.holders), e.url)
              for e in entries] + [""]
    for entry in entries:
        for rel, _ in entry.texts:
            lines += [rule, "%s %s: %s" % (entry.name, entry.version, rel), rule, "",
                      read_text(os.path.join(text_dir(entry), *rel.split("/"))), ""]
    return "\n".join(lines)


def maker_fetches():
    """(name, version, licence, by) of what the game maker fetches from its
    publishers at its first start. It is in no build and no installer, so no
    texts are kept for it: each comes with its own. The list is the lock file
    the fetching reads, so there is no second one to forget;
    tools/game_maker/test_parts.py holds NOTICE.md to it."""
    import json
    with open(os.path.join(ROOT, "tools", "game_maker", "versions.lock.json"),
              encoding="utf-8") as handle:
        return [(p["name"], p["version"], p["licence"], p["by"])
                for p in json.load(handle)["parts"]]


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import envs as env_kinds  # noqa: E402

    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    write = sub.add_parser("notices", help="write THIRD-PARTY-LICENSES.txt")
    write.add_argument("--out", required=True)
    write.add_argument("--env", action="append",
                       help="an environment whose fetched libraries to "
                            "compare (default: every product one)")
    write.add_argument("--version", help="default: BRAINO_VERSION")
    maker = sub.add_parser("installer-notices",
                           help="write the game maker installer's "
                                "THIRD-PARTY-LICENSES.txt")
    maker.add_argument("--out", required=True)
    args = parser.parse_args()

    if args.command == "installer-notices":
        text = installer_notices()
        with open(args.out, "w", encoding="utf-8", newline="\r\n") as handle:
            handle.write(text + "\n")
        print("Wrote %s (%d bytes)" % (args.out, os.path.getsize(args.out)))
        return

    version = args.version
    if not version:
        with open(os.path.join(ROOT, "include", "AppVersion.h"),
                  encoding="utf-8") as handle:
            match = re.search(r'#define\s+BRAINO_VERSION\s+"([^"]+)"',
                              handle.read())
        if not match:
            die("no BRAINO_VERSION in include/AppVersion.h")
        version = match.group(1)
    envs = args.env or env_kinds.of_kind(env_kinds.PRODUCT)
    text = notices(version, envs)
    with open(args.out, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text + "\n")
    print("Wrote %s (%d bytes)" % (args.out, len(text.encode("utf-8")) + 1))


if __name__ == "__main__":
    main()
