#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""
Privacy & Data Leak Audit for GUme/Braino!

This script enforces the privacy guarantees stated in CONTRIBUTING.md:
- Only four outbound data flows are allowed (AUTHORIZED_FLOWS below):
  1. NTP time query (pool.ntp.org, then time.google.com, time.cloudflare.com)
  2. Timezone lookup (ip-api.com), at each start-up and Sync until a zone is picked
  3. BLE beacon (opt-in, device ID, game/score, and the turns of games between consoles)
  4. The daily update check (one static file, nothing about the device)

The list is a promise about the whole device, so it is held beyond the
firmware too: under Braino in every whole-device Linux image (no package,
script or overlay file of its own reaches out), for games from a card (no
call a game can make reaches the network), and for the phone page (it
answers phones on a private network and asks nobody for anything).

No unauthorized data transmission is permitted:
- No analytics, telemetry, or crash reporting
- No profile names, player names, or identifying information
- No game progress or individual scores
- No location tracking
- No unauthorized HTTP/UDP/DNS endpoints
- No dependencies that phone home

It also polices the *wording* of the public privacy claim, which is a separate
failure mode and the one that actually shipped. The README and the installer
page both read "The device collects nothing and sends nothing anywhere" while
going on to describe NTP, the ip-api.com time-zone lookup and the BLE beacon a
few lines below, and the About app's credits page said "No data ever leaves the
device" two screens along from a page that shows the beacon broadcasting. A
privacy claim the firmware itself contradicts is worse than no claim, because it
is the one a reader believes -- and it hands a critic the easiest possible way
to discredit a project whose actual privacy posture is strong. The strong claims
stay; only the absolute ones go.
"""

import os
import re
import sys
from pathlib import Path

import doc_pages
import guide

# Define the repository root
REPO_ROOT = Path(__file__).parent.parent

# Allowed network endpoints
ALLOWED_NTP_SERVERS = {
    "pool.ntp.org",
    "time.google.com",
    "time.cloudflare.com",
}

ALLOWED_HTTP_ENDPOINTS = {
    "ip-api.com",  # One-time timezone lookup only
    "iamankushpandit.github.io",  # Update-availability manifest; see below
}

# Patterns that indicate UNAUTHORIZED data transmission
# These are strict patterns to avoid false positives
FORBIDDEN_PATTERNS = [
    # External analytics libraries (actual imports/calls)
    (r"#include.*analytics|#include.*sentry|#include.*mixpanel|#include.*firebase|#include.*datadog", "external analytics library"),
    (r"Sentry\w*\.captureException|Mixpanel\.track|Firebase\.analytics|DatadogRum\.", "external analytics call"),

    # Crash reporting services
    (r"#include.*bugsnag|#include.*rollbar|#include.*sentry", "crash reporting library"),
    (r"reportCrash|sendCrashReport|captureException.*http", "crash report transmission"),

    # Unauthorized HTTP methods (only POST/PUT/PATCH/DELETE for non-time-sync)
    (r"http\.POST\((?!.*time\.google|.*pool\.ntp|.*ip-api\.com)", "unauthorized HTTP POST"),
    (r"http\.PUT\(|http\.PATCH\(|http\.DELETE\(", "unauthorized HTTP method"),
    (r"client\.post\(|client\.put\(|client\.patch\(", "unauthorized HTTP client call"),

    # Explicit unauthorized data transmission
    (r"sendData\(|uploadData\(|transmitData\(|uploadProfile\(|sendProfile\(", "unauthorized data transmission function"),
    (r"profileName.*http|playerName.*http|score.*uploadToServer", "PII transmission over network"),

    # Device fingerprinting for tracking
    (r"deviceFingerprint\(|fingerprint\(|createIdentifier\(", "device fingerprinting"),
    (r"macAddress.*send|serialNumber.*transmit", "device identifier transmission"),

    # Location tracking (not the word 'location', but actual location collection)
    (r"getLocation\(|requestLocation|gpsData\(|GPS\.read|latitude.*send|longitude.*send", "location tracking"),

    # Phoning home for updates
    (r"checkForUpdates\(|phoneHome|callHome\(|checkVersion.*http", "update checking"),

    # Third-party SDK initialization that might send data
    (r"analyticsInit\(|telemetryBegin\(.*http|crashHandlerSetup", "third-party telemetry setup"),
]

# Files that are expected to handle network (whitelist for inspection)
NETWORK_FILES = {
    "src/hal/BoardNetwork.cpp",
    # The update-availability check. A fourth outbound flow, agreed as a
    # deliberate change to what the product promises rather than slipped in as
    # a feature: the device fetches one static file listing every board's
    # current version and compares locally. It sends nothing about itself --
    # no version, no board id, no query string -- which is why the manifest
    # lists all boards instead of being fetched per board. See
    # include/UpdateChannel.h and the assertions in
    # check_update_channel_is_anonymous() below.
    "src/hal/BoardUpdate.cpp",
    "src/hal/BleBeacon.cpp",
    "src/hal/BleBeacon.h",
    "src/hal/BleScanner.cpp",
    "src/hal/BleScanner.h",
    "src/engine/NearbyPlay.h",
    "src/engine/NearbyPlay.cpp",
    "src/games/AboutApp.cpp",
    "src/games/WifiApp.cpp",
}

# Patterns that are ALLOWED in network code with context
ALLOWED_PATTERNS = [
    # NTP/Time sync
    r"pool\.ntp\.org",
    r"time\.google\.com",
    r"time\.cloudflare\.com",
    r"NTP|ntp|SNTP|sntp",
    r"configTzTime|applyTimeConfig|ntpUdpProbe",

    # IP-API timezone lookup (each start-up and Sync until a zone is picked)
    r"ip-api\.com",
    r"detectTimezone",

    # BLE beacon (documented, opt-in)
    r"BleBeacon|BLE|ble|bluetooth|NimBLE",
    r"deviceId|gameIndex|bestScore",
    r"sharesActivity|Nearby",
    r"Advertisement|payload",

    # Wi-Fi credentials (for local connection only)
    r"wifiSsid|wifiPassword|WiFi\.begin",
    r"wifiCreds",

    # Serial logging (local debug only, not transmitted)
    r"Serial\.printf|Serial\.println",
    r"logNetworkActivity",
]


def check_http_endpoints(filepath: Path) -> list:
    """Check for unauthorized HTTP endpoints."""
    issues = []
    with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
        content = f.read()

    # Find all http.begin() calls
    http_begins = re.findall(r'http\.begin\(["\']([^"\']+)["\']\)', content)
    for endpoint in http_begins:
        is_allowed = any(allowed in endpoint for allowed in ALLOWED_HTTP_ENDPOINTS)
        if not is_allowed:
            issues.append(f"Unauthorized HTTP endpoint: {endpoint}")

    return issues


def check_ntp_servers(filepath: Path) -> list:
    """Check that only approved NTP servers are configured."""
    issues = []
    with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
        content = f.read()

    # Find all NTP server configurations
    ntp_servers = re.findall(r'pool\.ntp\.org|time\.google\.com|time\.cloudflare\.com|setNtpServer', content)

    # Check for custom NTP server setups
    custom_ntp = re.findall(r'ntpServer.*=|setNtpServer\(["\']([^"\']+)["\']\)', content)
    for server in custom_ntp:
        if isinstance(server, tuple):
            server = server[0] if server[0] else server[1] if len(server) > 1 else ""
        if server and server not in ALLOWED_NTP_SERVERS and "DEFAULT_NTP_SERVER" not in str(server):
            if not any(allowed in str(server) for allowed in ALLOWED_NTP_SERVERS):
                issues.append(f"Non-approved NTP server reference: {server}")

    return issues


def check_forbidden_patterns(filepath: Path, is_network_file: bool) -> list:
    """Check for forbidden patterns indicating data leaks."""
    issues = []
    try:
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            content = f.read()
            lines = content.split('\n')
    except:
        return issues

    for line_num, line in enumerate(lines, 1):
        # Skip comments and documentation
        stripped = line.strip()
        if stripped.startswith('//') or stripped.startswith('*') or stripped.startswith('/*'):
            continue
        # Skip string literals that mention these words (like in comments)
        if '/*' in line or '*/' in line:
            continue

        for pattern, description in FORBIDDEN_PATTERNS:
            if re.search(pattern, line):
                # Check context: skip if in allowed context
                # If it's a local device telemetry, not transmission
                if "readBatteryTelemetry" in line or "displaySleep" in line or "storageTelemetry" in line:
                    continue
                if "BatteryTelemetry" in line or "DisplaySleepTelemetry" in line or "StorageTelemetry" in line:
                    continue
                # Skip amplitude if it's a physics variable (screen saver)
                if "bobAmplitude" in line or "sinf" in line or "effH" in line:
                    continue
                # Skip if it's just the word "location" in comments about what's NOT transmitted
                if "No name, no profile, no location" in line or "not.*location" in line.lower():
                    continue
                # Skip generic segment/coordinate references in UI code
                if "SEGMENTS" in line or "vpDatum" in line or "Clear" in line:
                    continue
                # Skip Sentry in comments/variable names like "ProfileNvsEntry"
                if "ProfileNvsEntry" in line or "ProfileMove" in line:
                    continue
                # Skip crash reporting mentions in watchdog documentation/comments
                if "/** Label the current screen" in line or "crash report says" in line:
                    continue

                issues.append(f"Line {line_num}: {description} - {line.strip()[:80]}")

    return issues


def check_file(filepath: Path) -> list:
    """Check a single file for privacy violations."""
    issues = []
    rel_path = filepath.relative_to(REPO_ROOT)

    if not filepath.exists():
        return issues

    is_network_file = str(rel_path).replace('\\', '/') in NETWORK_FILES

    # Check for forbidden patterns
    issues.extend([f"{rel_path}: {issue}" for issue in check_forbidden_patterns(filepath, is_network_file)])

    # Check for unauthorized HTTP endpoints
    if filepath.suffix in ['.cpp', '.h']:
        issues.extend([f"{rel_path}: {issue}" for issue in check_http_endpoints(filepath)])

        # Only network files should be making HTTP calls
        with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
            if 'http.begin' in f.read() and not is_network_file:
                issues.append(f"{rel_path}: HTTP call in non-network file (should be in network layer)")

    return issues


# Public-facing documents whose privacy wording is audited below. These are
# what a reader outside the project actually sees: the repository front page,
# the installer landing page, the contributor rules, the security policy and
# the About app on the device itself. public_docs() adds the site's other
# pages, found rather than listed.
PUBLIC_DOCS = (
    "README.md",
    "site/index.template.html",
    "CONTRIBUTING.md",
    "NOTICE.md",
    "SECURITY.md",
    "src/games/AboutApp.cpp",
)

# Absolute claims of network silence. Each is contradicted by the four
# documented outbound flows, so none may appear in a public document.
#
# The patterns are deliberately narrow. "nothing about your device is sent
# anywhere" on the installer page is about the *browser*, not the firmware, and
# is true; "Never sent: names, scores, progress." in About is a scoped claim
# about specific fields and is also true. Neither may be caught here. What is
# banned is the unqualified form: the device sends nothing, no data ever leaves
# it, there is no network traffic.
BANNED_CLAIMS = (
    (r"collects nothing and sends nothing",
     'the absolute "collects nothing and sends nothing" claim'),
    (r"\bsends? nothing anywhere",
     'the absolute "sends nothing anywhere" claim'),
    (r"[Nn]o data (?:ever )?leaves the device",
     'the absolute "no data leaves the device" claim'),
    (r"[Nn]othing (?:ever )?leaves the device",
     'the absolute "nothing leaves the device" claim'),
    (r"[Nn]o network traffic",
     'the absolute "no network traffic" claim'),
)

# Tried on every run: a sentence, and whether it is refused.
_CLAIM_SAMPLES = (
    ("Braino collects nothing and sends nothing.", True),
    ("By design, Braino collects nothing and\n  sends nothing.", True),
    ("No data ever\nleaves the device.", True),
    ("Braino collects nothing about its players.", False),
    ("Nothing about your device is sent\nanywhere.", False),
)

# The replacement claim has to keep its teeth. A document that deleted the false
# sentence and put nothing in its place would pass the rule above while being
# less useful than what it replaced -- so the two headline documents must still
# make the strong (and true) claims, and must still name the flows they except.
_HEADLINE_CLAIMS = (
    (r"[Nn]o accounts", "the no-accounts claim"),
    (r"telemetry", "the no-telemetry claim"),
    (r"analytics", "the no-analytics claim"),
    (r"ip-api\.com", "the ip-api.com time-zone lookup it excepts"),
)

REQUIRED_CLAIMS = {
    "README.md": _HEADLINE_CLAIMS,
    "site/index.template.html": _HEADLINE_CLAIMS,
}


def public_docs() -> tuple:
    """PUBLIC_DOCS and every other page of the site: its templates, and the
    documents tools/doc_pages.py publishes as pages."""
    pages = ["site/" + p.name
             for p in sorted((REPO_ROOT / "site").glob("*.template.html"))]
    pages += [source.replace(os.sep, "/") for _, source, _, _ in doc_pages.PAGES]
    pages += guide.chapters()
    return PUBLIC_DOCS + tuple(p for p in pages if p not in PUBLIC_DOCS)


def _banned_claims(content: str) -> list:
    """(line number, description) of every banned claim, wherever its line
    is wrapped."""
    return sorted((content.count("\n", 0, m.start()) + 1, description)
                  for pattern, description in BANNED_CLAIMS
                  for m in re.finditer(pattern.replace(" ", r"\s+"), content))


def check_public_privacy_claims() -> list:
    """No public document may claim absolute network silence."""
    issues = []

    for sample, refused in _CLAIM_SAMPLES:
        if bool(_banned_claims(sample)) != refused:
            issues.append("tools/check_privacy.py: BANNED_CLAIMS %s %r"
                          % ("lets through" if refused else "refuses", sample))

    for rel in public_docs():
        path = REPO_ROOT / rel
        if not path.exists():
            issues.append("%s: listed in PUBLIC_DOCS but missing" % rel)
            continue
        content = path.read_text(encoding="utf-8", errors="ignore")

        for line_num, description in _banned_claims(content):
            issues.append(
                "%s: Line %d: %s -- the device makes four documented "
                "outbound exchanges (NTP, the ip-api.com time-zone "
                "lookup, the opt-in BLE beacon, the daily update check). "
                "Say what is not collected, and name the exchanges that do "
                "happen." % (rel, line_num, description))

        for pattern, description in REQUIRED_CLAIMS.get(rel, ()):
            if not re.search(pattern, content):
                issues.append("%s: no longer states %s" % (rel, description))

    return issues


def check_update_channel_is_anonymous():
    """The update check must stay a request that says nothing about the device.

    This is the property the whole feature rests on, and it is one careless
    edit away from being lost. Appending the board or the running version to
    the URL would look like an improvement -- it would let the server answer
    more precisely, and save a few hundred bytes -- and it would quietly turn
    an anonymous fetch into a version-and-model census keyed by IP address.
    Prose in a header does not prevent that. This does.

    Also asserted: the address About shows is compiled in and is never read out
    of the response. A manifest that could name the destination could send a
    young player somewhere of an attacker's choosing, which is a different order of
    problem from being wrong about a version number. See
    include/UpdateChannel.h.
    """
    found = []
    header = REPO_ROOT / "include" / "UpdateChannel.h"
    if not header.exists():
        return ["include/UpdateChannel.h is missing: the update endpoint no "
                "longer has a single definition"]

    text = header.read_text(encoding="utf-8", errors="replace")
    match = re.search(r'BRAINO_UPDATE_MANIFEST_URL[^"]*"([^"]+)"', text)
    if not match:
        return ["include/UpdateChannel.h no longer defines "
                "BRAINO_UPDATE_MANIFEST_URL as a string literal"]

    url = match.group(1)
    if "?" in url or "&" in url:
        found.append("the update URL carries a query string (%s): the request "
                     "must say nothing about this device" % url)
    for token in ("BOARD_NAME", "BRAINO_VERSION", "GUME_VERSION_TAG",
                  "FIRMWARE_VERSION", "%s", "%d"):
        if token in url:
            found.append("the update URL is parameterised with '%s': it must "
                         "be one static path, byte-identical from every board"
                         % token)

    source = REPO_ROOT / "src" / "hal" / "BoardUpdate.cpp"
    if source.exists():
        src = source.read_text(encoding="utf-8", errors="replace")
        if "BRAINO_UPDATE_PAGE_URL" in src:
            found.append("BoardUpdate.cpp references BRAINO_UPDATE_PAGE_URL: "
                         "the address shown to the user must come from the "
                         "firmware, never from anything the fetch touched")
    return found


def check_host_network_identity():
    """What a Linux build must not add to the firmware's requests.

    A board's requests leave from an IPv4 address its router chose. A Linux
    kernel left at its defaults adds an IPv6 address built from the radio's
    MAC (EUI-64), and libcurl prefers IPv6 when it has the choice -- so the
    timezone lookup and the update check carried the one identifier the
    project forbids to the servers they reached. Nothing in src/ shows that:
    it is a property of a kernel configuration and of one libcurl option,
    which is why it is asserted here rather than left to a comment.

    The DHCP client is the other place a Linux system volunteers things: a
    client identifier that is the MAC again, a vendor string, a hostname.
    """
    host = REPO_ROOT / "host"
    if not host.exists():
        return []

    found = []

    def text_of(rel):
        path = REPO_ROOT / rel
        if not path.exists():
            found.append("%s is missing" % rel)
            return ""
        return path.read_text(encoding="utf-8", errors="replace")

    net = text_of("host/src/HostNet.cpp")
    if net and "CURL_IPRESOLVE_V4" not in net:
        found.append("host/src/HostNet.cpp: the HTTP client no longer forces "
                     "IPv4 (CURLOPT_IPRESOLVE): over IPv6 a request can carry "
                     "an address built from the radio's MAC")
    if net and "AF_INET6" in net:
        found.append("host/src/HostNet.cpp opens an IPv6 socket: a board's "
                     "requests are IPv4 only, and so are the host's")

    wifi = text_of("host/src/HostWifiOs.cpp")
    for call in re.findall(r'\{\s*"udhcpc"[^}]*\}', wifi):
        if '"-C"' not in call:
            found.append("host/src/HostWifiOs.cpp: udhcpc is started without "
                         "-C, so it sends the radio's MAC as its client "
                         "identifier")
        if not re.search(r'"-V",\s*""', call):
            found.append("host/src/HostWifiOs.cpp: udhcpc is started without "
                         "-V \"\", so it sends a vendor string")
        if '"-F"' in call or '"-x"' in call:
            found.append("host/src/HostWifiOs.cpp: udhcpc is told to send a "
                         "hostname or an extra option; it must send neither")
    if wifi and '"udhcpc"' in wifi and not re.search(r'\{\s*"udhcpc"', wifi):
        found.append("host/src/HostWifiOs.cpp: the udhcpc call has changed "
                     "shape and can no longer be checked")
    # What each whole-device image's kernel and overlay may do is
    # check_linux_images_stay_quiet()'s, for every image under host/.
    return found


# --- The whole-device Linux images ------------------------------------------
#
# A card image is the whole device: a kernel, an init, a dozen packages and an
# overlay of scripts, and Braino on top. The closed list of outbound flows is
# a promise about the device, so it has to hold for everything underneath
# Braino too. Braino keeps the clock itself (NTP is one of the four flows), so
# nothing in an image may run a time client of its own, and nothing else in
# it may reach out at all. Every image under host/ with a Buildroot defconfig
# is held to this, the RG40XX V's and both Raspberry Pi images alike.

# Packages that reach the network on their own, or would answer it from
# outside: a time daemon, something that announces the console, a login, a
# network manager or another DHCP client (each sends a host name and a client
# identifier of its own choosing), a downloader, a server, or an init that
# brings its own time and name resolution.
_IMAGE_PACKAGES_DENIED = (
    (r"BR2_PACKAGE_(?:NTP|NTPSEC|CHRONY|OPENNTPD|HTPDATE|RDATE)\b",
     "a time client of its own: Braino keeps the clock, and NTP is its flow"),
    (r"BR2_PACKAGE_(?:AVAHI|NSS_MDNS|MDNSRESPONDER|LIBMDNS)\b",
     "a service that announces the console on the network"),
    (r"BR2_PACKAGE_(?:DROPBEAR|OPENSSH|TELNET|INETUTILS)\b",
     "a remote login"),
    (r"BR2_PACKAGE_(?:CONNMAN|NETWORK_MANAGER|IWD|NETIFRC|DHCPCD|DHCP)\b",
     "a network manager or DHCP client: Braino's udhcpc call is the one "
     "that is checked to name nobody"),
    (r"BR2_PACKAGE_(?:WGET|LIBCURL_CURL|ARIA2|RSYNC)\b",
     "a downloader on the image"),
    (r"BR2_PACKAGE_(?:LIGHTTPD|NGINX|APACHE|BOA|THTTPD|MONGOOSE|SAMBA4|"
     r"VSFTPD|PROFTPD|MOSQUITTO|NFS_UTILS)\b",
     "a server"),
    (r"BR2_PACKAGE_(?:SYSTEMD|OPKG|SWUPDATE|RAUC|MENDER)\b",
     "an init or updater that reaches out for time, names or updates"),
    (r"BR2_INIT_SYSTEMD\b",
     "systemd as init, which brings its own time and name resolution"),
)

# Commands an overlay script may not run: time clients, downloaders, DHCP
# clients, remote shells, name lookups, and the daemons that would answer
# from outside. The overlay is what runs at boot and around Braino; none of
# these has a job there. Each counts bare or by its path, which is how the
# images' own inittab starts everything, and wherever it stands, because a
# line that writes or pipes a command is as good as one that runs it.
_OVERLAY_COMMANDS_DENIED = re.compile(
    r"(?<![\w.-])(ntpd|ntpdate|sntp|rdate|chronyd|htpdate|wget|curl|nc|netcat|"
    r"telnet|ssh|scp|sftp|rsync|ftpget|ftpput|tftp|nslookup|dig|whois|sendmail|"
    r"udhcpc6?|dhclient|dhcpcd|telnetd|sshd|dropbear|httpd|lighttpd|nginx|ftpd|"
    r"tftpd|inetd|tcpsvd|udpsvd|dnsd|avahi-daemon|mdnsd)(?![\w.-])")

# `host` looks names up, and is an ordinary word too. It counts only bare or
# in a program folder, because "$i"/host*/ is also a pattern over /sys, and
# not where a script prints it: "no USB host" is something to read.
_OVERLAY_HOST = re.compile(
    r"(?<![\w./-])(?:/(?:usr/)?(?:local/)?s?bin/)?(host)(?![\w.*-])")

# `echo` or `printf` with its words, where they end there or go to the
# console or to a file of the kernel's. Words with a command inside them,
# $(...) or `...`, and words piped on or written to any other file are not
# taken for print, because a shell may be what reads them.
_OVERLAY_PRINTED = re.compile(
    r"""(?<![\w.-])(?:echo|printf)(?![\w.-])
        (?: \s | '[^']*' | "(?:[^"`$\\]|\\.|\$(?!\())*"
          | [^\s"'`$\\;&|<>()] | \\. | \$(?!\() )*
        (?= $ | ; | && | \|\| | >&2 | >>?\s*/(?:dev|proc|sys)/ )""", re.X)

# Tried on every run (check_linux_images_stay_quiet()): a line, and the
# command it must be refused for, or None. An address here is a private one.
_OVERLAY_COMMAND_SAMPLES = (
    ("::respawn:/usr/sbin/ntpd -n -p 192.168.0.1", "ntpd"),
    ("/usr/bin/wget 192.168.0.1/x", "wget"),
    ("wget 192.168.0.1/x", "wget"),
    ("/usr/sbin/telnetd -l /bin/sh", "telnetd"),
    ("    httpd -h /tmp &", "httpd"),
    ("/usr/sbin/dropbear -R", "dropbear"),
    ("udhcpc -i wlan0", "udhcpc"),
    ("/usr/bin/host braino", "host"),
    ("host braino", "host"),
    ("::respawn:/usr/bin/braino-run", None),
    ('ls -d "$i"/host*/target*/*/block/*', None),
    ('dnsmasq -C "$RUN/dnsmasq.conf"', None),
    ("echo ssh-less nc.old", None),
    ("echo wget 192.168.0.1/x", "wget"),
    ("echo host names", None),
    ('echo "== USB host"; ls /sys/bus/usb/devices', None),
    ('/bin/echo "braino: $1 is no host" >/dev/console', None),
    ("echo up; host braino", "host"),
    ("echo up || host braino", "host"),
    ('echo "up: $(host braino)"', "host"),
    ("echo up `host braino`", "host"),
    ("echo host braino | sh", "host"),
    ("echo host braino >/tmp/look", "host"),
)

# Anything that would carry a phone's traffic out of the room: forwarding,
# NAT, a route the console adds for others.
_OVERLAY_FORWARDING = re.compile(
    r"ip_forward|\biptables\b|\bip6tables\b|\bnft\b|MASQUERADE"
    r"|\bip\s+route\s+add\b|\broute\s+add\b")

# A name with a public top-level domain. An overlay names no server: the
# firmware's time servers and lookups are the firmware's, chosen in src/.
_OVERLAY_DOMAIN = re.compile(
    r"\b[a-z0-9-]+(?:\.[a-z0-9-]+)*\.(?:com|org|net|io|dev|app|cloud|info|"
    r"co|uk|de|fr|cn|ru|in|us|gov|edu|xyz|me|tv)\b", re.I)

_OVERLAY_URL = re.compile(r"\b(?:https?|wss?|ftp)://([^/\s\"'<>]+)", re.I)


def _private_or_variable(host: str) -> bool:
    """A URL host that is the console itself: a shell variable naming its
    own address, localhost, or a private IPv4 literal."""
    host = host.split(":")[0]
    if re.fullmatch(r"\$\{?\w+\}?", host) or host == "localhost":
        return True
    parts = host.split(".")
    if len(parts) != 4 or not all(p.isdigit() for p in parts):
        return False
    a, b = int(parts[0]), int(parts[1])
    return (a == 10 or a == 127 or (a == 172 and 16 <= b <= 31)
            or (a == 192 and b == 168) or (a == 169 and b == 254))


def _image_externals() -> dict:
    """BR2_EXTERNAL name -> directory, from every external.desc under host/."""
    names = {}
    for desc in sorted((REPO_ROOT / "host").glob("*/external.desc")):
        text = desc.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"^name:\s*(\w+)", text, re.M)
        if m:
            names[m.group(1)] = desc.parent
    return names


def _image_paths(value: str, externals: dict) -> list:
    """The files or folders a defconfig value names, $(BR2_EXTERNAL_X_PATH)
    resolved. A value naming something outside the tree is skipped."""
    out = []
    for item in value.split():
        m = re.match(r"\$\(BR2_EXTERNAL_(\w+)_PATH\)(.*)", item)
        if not m or m.group(1) not in externals:
            continue
        out.append((externals[m.group(1)] / m.group(2).lstrip("/")).resolve())
    return out


def _rel(path: Path) -> str:
    try:
        return str(path.relative_to(REPO_ROOT.resolve())).replace("\\", "/")
    except ValueError:
        return str(path)


def check_linux_images_stay_quiet():
    """Nothing in a whole-device image reaches out on its own.

    For every host/<image>/configs/*_defconfig:

      - no package that reaches the network by itself (_IMAGE_PACKAGES_DENIED),
        no DHCP client started at boot (BR2_SYSTEM_DHCP empty), and the host
        name, where one is set, the same fixed word a board gives its router;
      - the kernel fragment compiles IPv6 out, and the post-build script fails
        a kernel that has it anyway;
      - if dnsmasq is installed, post-build takes its boot script away, so it
        runs only when Braino starts it;
      - every file of every overlay the image uses runs no time client,
        downloader, DHCP client, remote shell or server of its own, bare or
        by its path, names no server by its domain, links to no address but
        the console's own, forwards nothing, and a dnsmasq configuration in
        it answers from the console alone (no-resolv, no upstream server=);
      - the overlay's wpa_supplicant.conf names no network and cannot save one.
    """
    found = []
    for sample, command in _OVERLAY_COMMAND_SAMPLES:
        if _overlay_command(sample) != command:
            found.append("tools/check_privacy.py: _overlay_command() "
                         "reads %r as %s, not %s"
                         % (sample, _overlay_command(sample), command))
    externals = _image_externals()
    read = set()
    defconfigs = sorted((REPO_ROOT / "host").glob("*/configs/*_defconfig"))
    for defconfig in defconfigs:
        rel = _rel(defconfig.resolve())
        text = defconfig.read_text(encoding="utf-8", errors="replace")
        settings = {}
        for line in text.splitlines():
            m = re.match(r"^(BR2_\w+)=(.*)$", line.strip())
            if m:
                settings[m.group(1)] = m.group(2).strip()
        for key, value in settings.items():
            if value == "n":
                continue
            for pattern, why in _IMAGE_PACKAGES_DENIED:
                if re.fullmatch(pattern, key):
                    found.append("%s: %s -- %s" % (rel, key, why))
        if settings.get("BR2_SYSTEM_DHCP", '""') != '""':
            found.append("%s: BR2_SYSTEM_DHCP starts a DHCP client at boot, "
                         "which names the console to the router; Braino asks "
                         "for an address itself, with nothing in it" % rel)
        hostname = settings.get("BR2_TARGET_GENERIC_HOSTNAME")
        if hostname is not None and hostname != '"braino"':
            found.append("%s: BR2_TARGET_GENERIC_HOSTNAME is %s; it must be "
                         "\"braino\", the word every board gives its router"
                         % (rel, hostname))

        fragments = _image_paths(
            settings.get("BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES", "").strip('"'),
            externals)
        if not fragments:
            found.append("%s names no kernel fragment, so nothing compiles "
                         "IPv6 out of its kernel" % rel)
        for fragment in fragments:
            frag = fragment.read_text(encoding="utf-8", errors="replace") \
                if fragment.exists() else ""
            if not re.search(r"^# CONFIG_IPV6 is not set$", frag, re.M):
                found.append("%s no longer compiles IPv6 out of the image's "
                             "kernel: over IPv6 a request can carry an "
                             "address built from the radio's MAC"
                             % _rel(fragment))
            if re.search(r"^CONFIG_IPV6=", frag, re.M):
                found.append("%s switches IPv6 on" % _rel(fragment))

        posts = _image_paths(
            settings.get("BR2_ROOTFS_POST_BUILD_SCRIPT", "").strip('"'), externals)
        post = "".join(p.read_text(encoding="utf-8", errors="replace")
                       for p in posts if p.exists())
        if "CONFIG_IPV6=" not in post:
            found.append("%s: its post-build script no longer fails the build "
                         "when the kernel that was really built has IPv6" % rel)
        if settings.get("BR2_PACKAGE_DNSMASQ") == "y" and "S80dnsmasq" not in post:
            found.append("%s installs dnsmasq and its post-build script no "
                         "longer removes S80dnsmasq: it would run at every "
                         "boot rather than only while Braino starts it" % rel)

        overlays = _image_paths(
            settings.get("BR2_ROOTFS_OVERLAY", "").strip('"'), externals)
        if not overlays:
            found.append("%s names no overlay this check can read" % rel)
        wpa_seen = False
        for overlay in overlays:
            if not overlay.is_dir():
                found.append("%s: overlay %s is missing" % (rel, _rel(overlay)))
                continue
            for path in sorted(p for p in overlay.rglob("*") if p.is_file()):
                if path.name == "wpa_supplicant.conf":
                    wpa_seen = True
                if path in read:
                    continue          # an overlay two images share, once
                read.add(path)
                found.extend(_overlay_file_issues(path))
        if not wpa_seen:
            found.append("%s: no overlay replaces wpa_supplicant.conf, so "
                         "Buildroot's, which joins any open network, ships"
                         % rel)
    if not defconfigs:
        found.append("host/*/configs/ holds no image defconfig to check")
    return found


def _overlay_command(line: str):
    """The denied command this line of an overlay file runs, or None."""
    m = (_OVERLAY_COMMANDS_DENIED.search(line)
         or _OVERLAY_HOST.search(_OVERLAY_PRINTED.sub("", line)))
    return m.group(1) if m else None


def _overlay_file_issues(path: Path) -> list:
    found = []
    rel = _rel(path.resolve())
    try:
        text = path.read_text(encoding="utf-8")
    except (UnicodeDecodeError, OSError):
        return found                      # not text: nothing it can run
    code = [(n, line) for n, line in enumerate(text.splitlines(), 1)
            if line.strip() and not line.lstrip().startswith("#")]
    for n, line in code:
        command = _overlay_command(line)
        if command:
            found.append("%s: Line %d: runs %s -- nothing in an image reaches "
                         "out on its own; Braino's own requests are the "
                         "closed list" % (rel, n, command))
        if _OVERLAY_FORWARDING.search(line):
            found.append("%s: Line %d: forwards or routes traffic for others "
                         "(%s): a phone on the console's network must reach "
                         "the console and nothing past it"
                         % (rel, n, line.strip()[:60]))
        for host in _OVERLAY_URL.findall(line):
            if not _private_or_variable(host):
                found.append("%s: Line %d: links to %s, which is not the "
                             "console itself" % (rel, n, host))
        stripped = _OVERLAY_URL.sub("", line)
        m = _OVERLAY_DOMAIN.search(stripped)
        if m:
            found.append("%s: Line %d: names %s -- an image names no server; "
                         "the firmware's time servers and lookups are chosen "
                         "in src/" % (rel, n, m.group(0)))
    body = "\n".join(line for _, line in code)
    if re.search(r"^\s*(?:dhcp-range|address=/)", body, re.M):
        if not re.search(r"^\s*no-resolv\s*$", body, re.M):
            found.append("%s: a dnsmasq configuration without no-resolv "
                         "would ask the router's DNS for every name a phone "
                         "looks up" % rel)
        if re.search(r"^\s*server=", body, re.M):
            found.append("%s: a dnsmasq configuration names an upstream "
                         "server=, so names a phone looks up leave the room"
                         % rel)
    if path.name == "wpa_supplicant.conf":
        if re.search(r"^\s*network=", body, re.M):
            found.append("%s names a network: the image must know none of "
                         "its own" % rel)
        if re.search(r"^\s*update_config\s*=\s*1", body, re.M):
            found.append("%s lets wpa_supplicant save networks to the card"
                         % rel)
    return found


# --- The console's own network ----------------------------------------------
#
# A console with HDMI makes a Wi-Fi network of its own for phones when it has
# no other (host/src/HotspotPolicy.h). check_linux_images_stay_quiet() holds
# it to forwarding nothing and its DNS to answering for the console alone;
# what is held here is the network's password, which is on the television
# for the room to read and must go nowhere else.

_HOTSPOT_CODE = ("HostHotspot*.cpp", "HostPhones*.cpp", "HostWifiOs*.cpp",
                 "HotspotPolicy.h", "HostSavedWifi.h")


def check_hotspot_keeps_its_password():
    """The console's own network: WPA2, and its password shown, not kept.

    - every image's braino-hotspot is the same file, so what is checked here
      is what every console runs;
    - it makes a WPA2 (CCMP) network only, writes its configuration under
      umask 077, and reads the password from standard input -- never from
      its arguments, which every account on the machine can read;
    - no line of the hotspot's code, the phone page's or the Wi-Fi's prints a
      password, and none of it writes one to the settings (Preferences, NVS).
    """
    found = []
    scripts = sorted(REPO_ROOT.glob("host/*/board/overlay/usr/bin/braino-hotspot"))
    if not (REPO_ROOT / "host").exists():
        return found
    if not scripts:
        return ["host/*/board/overlay/usr/bin/braino-hotspot: no hotspot "
                "script to check"]
    first = scripts[0].read_bytes()
    for path in scripts[1:]:
        if path.read_bytes() != first:
            found.append("%s differs from %s: every image makes its network "
                         "with the same script" % (_rel(path), _rel(scripts[0])))
    for path in scripts:
        rel = _rel(path)
        body = "\n".join(line for _, line in
                         [(n, l) for n, l in enumerate(path.read_text(
                             encoding="utf-8", errors="replace").splitlines(), 1)
                          if l.strip() and not l.lstrip().startswith("#")])
        if not re.search(r"^\s*wpa=2\s*$", body, re.M) or \
                not re.search(r"^\s*rsn_pairwise=CCMP\s*$", body, re.M):
            found.append("%s no longer makes a WPA2 (CCMP) network" % rel)
        if not re.search(r"^\s*umask 077\s*$", body, re.M):
            found.append("%s writes its configuration without umask 077" % rel)
        if not re.search(r"\bread\s+-r\s+PASS\b", body):
            found.append("%s no longer reads the password from standard "
                         "input" % rel)
        if re.search(r"wpa_passphrase=\$\{?[0-9]", body):
            found.append("%s takes the password from its arguments, which "
                         "every account can read" % rel)

    host_src = REPO_ROOT / "host"
    files = sorted({p for pattern in _HOTSPOT_CODE
                    for p in host_src.rglob(pattern) if p.is_file()})
    for path in files:
        rel = _rel(path.resolve())
        lines = _code_lines(path)
        for at, (number, raw) in enumerate(lines):
            # A print's arguments may run onto the next line; its length is
            # not the password, and neither are the words in its format.
            line = raw
            if not raw.rstrip().endswith((";", "{", "}")) and at + 1 < len(lines):
                line += " " + lines[at + 1][1]
            line = re.sub(r"\bpassword\s*\.\s*(?:size|length|empty)\s*\(\s*\)", "", line, flags=re.I)
            line = re.sub(r'"(?:[^"\\]|\\.)*"', '""', line)
            if re.search(r"\b(?:printf|fprintf|puts|Log\.\w+|__android_log_\w+)\b"
                         r".*\b(?:password|PASS)\b", line, re.I):
                found.append("%s: Line %d: prints a password (%s)"
                             % (rel, number, line.strip()[:60]))
            if re.search(r"\b(?:put\w*|nvs_set\w*)\s*\([^)]*\bpassword\b",
                         raw, re.I):
                found.append("%s: Line %d: stores a password in the settings"
                             % (rel, number))
    return found


# --- Games from a card -------------------------------------------------------
#
# A card game is a program somebody else wrote. What it can do is exactly the
# calls the runtime links into it, so that set is the whole of its reach: it
# may draw, read the controls, play sounds, keep files and use the nearby
# service (Bluetooth, as the built-in games do) -- and no call may reach the
# internet. The owner's words: card games get Bluetooth, "but no internet".

# Words that name the network in a call a game could make.
_NETWORK_WORDS = {"http", "https", "url", "net", "network", "internet",
                  "online", "socket", "wifi", "fetch", "dns", "connect",
                  "download", "upload", "web", "ip", "tcp", "udp", "request",
                  "post", "server", "host", "ntp", "email", "mail"}

# Headers and calls that reach the network. None belongs in the card-game
# runtime: its one radio is the nearby service, reached through NearbyPlay.
_WASM_NETWORK_CODE = re.compile(
    r"#\s*include\s*[<\"][^>\"]*(?:WiFi|HTTPClient|esp_http|esp_wifi|lwip|"
    r"sys/socket|netinet|arpa/|netdb|curl|HostNet|HostWifi|BoardNetwork|"
    r"BoardUpdate)"
    r"|\bWiFi\.|\bHTTPClient\b|\bcurl_\w+|\bHostNet::|\bHostWifiOs::"
    r"|(?<![\w.:>])(?:::)?(?:socket|connect|getaddrinfo|gethostbyname)\s*\(")

# wasm3's own libraries of imports. Linked, a game could reach WASI's
# filesystem and clock or the C library's; Braino links only "braino".
_WASM_FOREIGN_LINKS = re.compile(
    r"\bm3_Link(?:WASI|LibC|SpecTest|Tracer|Emscripten\w*|GasMeter)\b")


def _wasm_import_order() -> list:
    header = REPO_ROOT / "wasm" / "braino.h"
    if not header.exists():
        return []
    text = header.read_text(encoding="utf-8", errors="replace")
    return re.findall(r'^\s*BRAINO_IMPORT\("(\w+)"\)', text, re.M)


def _wasm_linked_names() -> dict:
    """name -> file, for every row of every `const Link X[] = {...};` table."""
    linked = {}
    for path in sorted((REPO_ROOT / "src" / "wasm").glob("*.cpp")):
        text = path.read_text(encoding="utf-8", errors="replace")
        for table in re.finditer(r"const\s+Link\s+\w+\s*\[\]\s*=\s*\{(.*?)\};",
                                 text, re.S):
            for name in re.findall(r'\{\s*"(\w+)"\s*,', table.group(1)):
                linked[name] = _rel(path.resolve())
    return linked


def check_card_games_reach_no_network():
    """A game from a card has no call that reaches the internet.

    - every call the runtime links into a game is declared in wasm/braino.h,
      and every call braino.h declares is one the runtime links, so the
      header a game maker reads is the whole of a game's reach, and in the
      same order, because a call is made by its number;
    - no call's name speaks of the network (_NETWORK_WORDS);
    - every call is linked from those tables, by one module, "braino": no
      name is linked on its own beside them, where the two rules above would
      not see it, and none of wasm3's own import libraries is (WASI, libc);
    - no file of the card-game runtime, on a board or on Linux, includes a
      network header or makes a network call.
    """
    found = []
    order = _wasm_import_order()
    imports = set(order)
    linked = _wasm_linked_names()
    if not imports:
        return ["wasm/braino.h declares no BRAINO_IMPORT: the calls a card "
                "game can make have no description to check"]
    if not linked:
        return ["src/wasm/ has no `const Link ...[] = {...}` table: the calls "
                "linked into a card game can no longer be checked"]
    for name in sorted(set(linked) - imports):
        found.append("%s links \"%s\" into every card game, and wasm/braino.h "
                     "does not declare it: a game's reach must be the header"
                     % (linked[name], name))
    for name in sorted(imports - set(linked)):
        found.append("wasm/braino.h declares \"%s\", which the runtime does "
                     "not link" % name)
    if imports == set(linked) and order != list(linked):
        found.append("src/wasm/CardCalls.cpp has the calls in another order than "
                     "wasm/braino.h: a call's number is its place in both, and "
                     "a game on a card calls by number")
    for name in sorted(imports | set(linked)):
        words = set(name.lower().split("_"))
        if words & _NETWORK_WORDS:
            found.append("a card game can call \"%s\": no call a card game "
                         "makes may reach the network" % name)

    sources = sorted((REPO_ROOT / "src" / "wasm").glob("*.[ch]*"))
    sources += sorted((REPO_ROOT / "host" / "src").glob("HostWasm*.cpp"))
    sources += [REPO_ROOT / "src" / "engine" / "AppRuntimeWasm.cpp"]
    for path in sources:
        if not path.exists():
            continue
        rel = _rel(path.resolve())
        for number, line in _code_lines(path):
            if _WASM_NETWORK_CODE.search(line):
                found.append("%s: Line %d: the card-game runtime reaches for "
                             "the network (%s)" % (rel, number, line.strip()[:60]))
            if _WASM_FOREIGN_LINKS.search(line):
                found.append("%s: Line %d: links one of wasm3's own import "
                             "libraries into a card game" % (rel, number))
        for number, what in _wasm_link_issues(_code_lines(path)):
            found.append("%s: Line %d: %s" % (rel, number, what))
    for lines, refused in _WASM_LINK_SAMPLES:
        if bool(_wasm_link_issues(list(enumerate(lines, 1)))) != refused:
            found.append("tools/check_privacy.py: _wasm_link_issues() %s %r"
                         % ("no longer refuses" if refused else "refuses",
                            " ".join(lines)))
    return found


# Tried on every run: a call that links, as it may be written, and whether
# it is refused.
_WASM_LINK_SAMPLES = (
    (['m3_LinkRawFunctionEx(run.mod, "braino", l.name, l.sig, &guarded,',
      "                     fn);"], False),
    (['m3_LinkRawFunction(mod, "braino", "http_get", "i(*)", &get);'], True),
    (['m3_LinkRawFunction(mod, "braino",', '    "http_get", "i(*)", &get);'], True),
    (['m3_LinkRawFunction(mod, "env", l.name, l.sig, &get);'], True),
    (["m3_LinkRawFunction(mod, where, l.name, l.sig, &get);"], True),
)


def _wasm_link_issues(lines: list) -> list:
    """(line number, what is wrong) for each call that links a function into
    a card game: its module must be the literal "braino" and its name must
    come from a Link table, never be typed at the call."""
    issues = []
    code = "\n".join(line for _, line in lines)
    for m in re.finditer(r"\bm3_LinkRawFunction\w*\s*\(\s*[^,]+,\s*([^,]+?)\s*,"
                         r"\s*([^,]+?)\s*,", code):
        number = lines[code.count("\n", 0, m.start())][0]
        module, name = m.groups()
        if module != '"braino"':
            issues.append((number, "links module %s; a card game is given "
                                   "\"braino\" alone" % module))
        if '"' in name:
            issues.append((number, "links %s at the call; a card game's calls "
                                   "are the rows of the Link tables, which "
                                   "are held to wasm/braino.h" % name))
    return issues


# What the calls linked into a card game may touch of the console. A call can
# reach a player's name, a setting or the Wi-Fi details only through what its
# file includes, so that is held to a list, and through the one door to the
# console itself, CardDoor.cpp, where what is asked is held to one: a call added to a game that needs more is a decision to be made
# here, with README and PRIVACY.md open. The nearby calls carry numbers and
# consoles' tags; NearbySeat also has the administrator's label for a console
# in it, which is why its two name fields are refused by name.
_CARD_CALL_FILES = {
    "CardCalls.cpp": {"string.h", "wasm/CardCalls.h"},
    "WasmPlay.cpp": {
        "Arduino.h", "stdio.h", "string.h", "hal/Sound.h",
        "wasm/CardCalls.h", "wasm/CardDoor.h", "wasm/CardFiles.h", "wasm/CardGame.h", "wasm/CardSaves.h", "wasm/WasmFiles.h", "wasm/WasmRun.h", "wasm/WasmStack.h",
        "../../wasm/braino.h"},
    "WasmDraw.cpp": {
        "Arduino.h", "string.h", "ui/Lang.h", "ui/Renderer.h", "ui/Ui.h", "vm/Picture.h", "vm/Shapes.h",
        "wasm/CardCalls.h", "wasm/NoPicture.h", "wasm/WasmClip.h", "wasm/WasmRun.h"},
}
_CARD_HOST_CALLS = {
    "playSound", "pulseRgb",
    "nearbySeatCount", "nearbySeatAt", "nearbyInvite", "nearbyInviteForUs",
    "nearbyTakeJoin", "nearbyPublish", "nearbyEnd", "nearbyStop",
    "nearbyStopLater", "nearbyTurnFrom", "nearbyPeerSilentMs",
    "nearbyPeerAwayMs", "nearbySelfId", "nearbyFreshSession"}
_CARD_DOOR_INCLUDES = {
    "wasm/CardDoor.h", "string.h", "engine/Game.h", "engine/PeerNames.h",
    "hal/Board.h", "hal/Sound.h"}


def _card_door_reaches(code: str) -> list:
    """What CardDoor.cpp asks the console for that is not on the list: of
    the game surface _CARD_HOST_CALLS alone, and of the board the name the
    administrator gave a console, to be drawn. Where `AppContext* console_`
    is said to exist is no use of it."""
    asked = [m.group(1) or "itself" for m in re.finditer(
        r"\bconsole_\s*->\s*(\w+)|(?<!\bAppContext)\*\s*console_\b", code)
        if m.group(1) not in _CARD_HOST_CALLS]
    asked += [m.group(1) for m in re.finditer(r"\bboard\s*\(\s*\)\s*(?:\.\s*(\w+))?", code)
              if m.group(1) != "peerName"]
    return asked


_CARD_OUT_OF_REACH = re.compile(
    # `name` of anything at all, whatever the seat is called, but for the mark
    # a game gives its own picture (run.mark).
    r"(?:\.|->)\s*name\b|\bpartnerName\b|"
    r"\breinterpret_cast\s*<\s*[^*<>]*>|"
    r"\b(?:Board|BOARD|Preferences|nvs_\w+|WiFi|SSID|ESP|getenv|fopen|opendir|SD|LittleFS|"
    r"u?intptr_t|DataFiles|loadBlob|saveBlob|loadConsoleBlob|profileName|activeProfile)\b")


# What h_file_read() asks before a data file is read: a number that is one of
# the files the game's own game.wasm names, each checked as it opened.
_CARD_FILE_CHECKED = "if (file < 1 || file > run.files ||"


def check_card_games_read_nothing_of_the_console() -> list:
    """A card game cannot read a player's name, a setting, the Wi-Fi details
    or another game's files.

    README and the site promise it. A game reaches the console through the
    calls linked into it and nothing else, so it is a property of the files
    those calls are in: every link table is in one of _CARD_CALL_FILES; each
    includes only what is listed there; what CardDoor.cpp asks the console
    for is on a list too (_card_door_reaches()); and a file is only ever one of this game's own
    saves, `appName` being the folder the runtime opened and p.file a name
    CardGame::saveName() made -- or one of the data files it was packed with,
    known by a number no higher than the count checked as the game opened.
    Nor does a call turn a place in the console's memory into a number.
    """
    found = []
    folder = REPO_ROOT / "src" / "wasm"
    for path in sorted(folder.glob("*.cpp")):
        text = "\n".join(line for _, line in _code_only(path))
        listed = _CARD_CALL_FILES.get(path.name)
        if listed is None:
            # `guarded` is what WasmApp.cpp puts round every one of them.
            if re.search(r"\bm3ApiRawFunction\s*\(\s*(?!guarded\b)|\bCARD_CALL\s*\(|\bconst\s+Link\s+\w+\s*\[\]", text):
                found.append("%s has calls for card games and is not in _CARD_CALL_FILES: "
                             "what they may reach has not been decided" % _rel(path))
            continue
        for name in re.findall(r'#\s*include\s*[<"]([^">]+)[">]', text):
            if name not in listed:
                found.append("%s includes %s: a card game's calls could reach what it "
                             "declares" % (_rel(path), name))
        for number, line in _code_only(path):
            code = _STRING_LITERAL.sub('""', line)
            if not line.lstrip().startswith("#"):
                m = _CARD_OUT_OF_REACH.search(code)
                if m:
                    found.append("%s:%d: a card game's call reaches %s"
                                 % (_rel(path), number, m.group(0)))
            for call in re.finditer(r"\bWasmFiles\s*::\s*(\w+)\s*(\([^;]*)?", code):
                if (call.group(1) == "dataRead" and _CARD_FILE_CHECKED in text and
                        re.match(r"\(\s*appName\s*,\s*static_cast<uint8_t>\(p\.a\)\s*,", call.group(2) or "")):
                    continue
                if (call.group(1) not in ("saveRead", "saveWrite") or
                        not re.match(r"\(\s*appName\s*,\s*p\.file\s*,", call.group(2) or "")):
                    found.append("%s:%d: a card game's call opens something other than its own "
                                 "saves (%s)" % (_rel(path), number, line.strip()[:60]))
            for use in re.finditer(r"\bp\s*\.\s*file\b", code):
                around = code[max(0, use.start() - 40):use.end()]
                if not re.search(r"(?:saveRead|saveWrite)\(\s*appName\s*,\s*p\.file$|"
                                 r"CardGame::saveName\(\s*p\.file$|sizeof\(\s*p\.file$", around):
                    found.append("%s:%d: a card game's file name is made somewhere other than "
                                 "CardGame::saveName()" % (_rel(path), number))
    door = folder / "CardDoor.cpp"
    if door.exists():
        code = "\n".join(line for _, line in _code_only(door))
        for name in re.findall(r'#\s*include\s*[<"]([^">]+)[">]', code):
            if name not in _CARD_DOOR_INCLUDES:
                found.append("%s includes %s" % (_rel(door), name))
        for asked in _card_door_reaches(code):
            found.append("%s: a card game's call asks the console for %s" % (_rel(door), asked))
    for sample, refused in (("console_->playSound(cue);", False), ("console_->getScore(0);", True),
                            ("host(*console_);", True), ("AppContext* console_ = nullptr;", False),
                            ("h.board().peerName(id)", False),
                            ("h.board().profileName(0)", True)):
        if bool(_card_door_reaches(sample)) != refused:
            found.append("tools/check_privacy.py: _card_door_reaches() is wrong about %s" % sample)
    for name in list(_CARD_CALL_FILES) + ["CardDoor.cpp"]:
        if not (folder / name).exists():
            found.append("src/wasm/%s is missing: the calls a card game can make can no "
                         "longer be checked" % name)
    return found


# --- The phone page ----------------------------------------------------------
#
# Group games and the phone remote serve a page to phones in the room. It is
# not an outbound flow because the console only answers: it binds IPv4,
# answers a phone on a private network alone, and asks nobody for anything.

# Every file of the phone page, the group games and the hotspot.
_PHONE_FILES = ("HostPhone*.cpp", "HostPhone*.h", "HostPhones*.cpp",
                "HostPhones*.h", "HostParty*.cpp", "HostParty*.h",
                "Party*.cpp", "Party*.h", "Phone*.h",
                "HostHotspot.cpp", "HostHotspot.h", "HostQr*.cpp", "HostQr*.h",
                "HostStage*.cpp", "HostStage*.h")

# What would make the page ask rather than answer.
_PHONE_OUTBOUND = re.compile(
    r"(?<![\w.:>])(?:::)?(?:connect|sendto|getaddrinfo|gethostbyname|res_query)\s*\("
    r"|\bcurl_\w+|\bHTTPClient\b|\bHostNet::|#\s*include\s*[<\"][^>\"]*"
    r"(?:curl|HostNet|netdb)")


# An address that is not the console's own. The page's one absolute address is
# its socket's, on location.host; and an address with no scheme is still an
# address, since a browser reads "//elsewhere/x" as http://elsewhere/x.
_PAGE_SCHEMELESS = re.compile(r"(?:[\"'`=]|\burl\()\s*//[\w\[]", re.I)


def _page_line_names_elsewhere(line: str) -> bool:
    for m in re.finditer(r"\b(?:https?|wss?)://", line, re.I):
        if not re.match(r"\"\s*\+\s*location\.host", line[m.end():m.end() + 24]):
            return True
    return bool(_PAGE_SCHEMELESS.search(line))


# Tried on every run: a line of the page, and whether it is refused.
_PAGE_SAMPLES = (
    ('ws=new WebSocket("ws://"+location.host+"/ws");', False),
    ('<img src="/braino.png">', False),
    ("a.href='http://elsewhere/'", True),
    ('img.src="//elsewhere/x?"+name', True),
    ("<img src=//elsewhere/x.png>", True),
    ("el.setAttribute('href', '//elsewhere/x.css')", True),
    ("background:url(//elsewhere/x.png)", True),
)


def _page_script_lines(path: Path) -> list:
    """The page itself, which is a C++ string: every line, comments too,
    because what a browser runs is inside the literal."""
    return list(enumerate(path.read_text(encoding="utf-8",
                                         errors="replace").splitlines(), 1))


def check_phone_page_answers_the_room():
    """The phone page answers phones in the room and asks nobody anything.

    - HostPhoneServer opens IPv4 only, and accepts a connection only from a
      peer inRoom() says is on a private network, link-local or this machine,
      with inRoom() covering exactly those ranges;
    - no file of the page, the group games or the hotspot opens an outbound
      connection, resolves a name or calls the HTTP client;
    - the page a phone loads fetches nothing from anywhere but the console:
      no absolute address, with a scheme or without one, no fetch() or
      beacon, its socket on location.host.
    """
    found = []
    for sample, refused in _PAGE_SAMPLES:
        if _page_line_names_elsewhere(sample) != refused:
            found.append("tools/check_privacy.py: _page_line_names_elsewhere() "
                         "%s %r" % ("no longer refuses" if refused
                                    else "refuses", sample))
    host_src = REPO_ROOT / "host" / "src"
    if not host_src.exists():
        return found
    server = host_src / "HostPhoneServer.cpp"
    header = host_src / "HostPhoneServer.h"
    if not server.exists() or not header.exists():
        return ["host/src/HostPhoneServer.{h,cpp} is missing: the phone "
                "page's server can no longer be checked"]

    code = "\n".join(line for _, line in _code_lines(server))
    if re.search(r"\bAF_INET6\b", code):
        found.append("host/src/HostPhoneServer.cpp opens an IPv6 socket: the "
                     "page is IPv4, as every request of the console's is")
    if not re.search(r"::socket\(\s*AF_INET\b", code):
        found.append("host/src/HostPhoneServer.cpp no longer opens its socket "
                     "as AF_INET, so where it listens cannot be checked")
    accepts = re.findall(r"accept4?\s*\(([^;]*)\)\s*;", code)
    if not accepts:
        found.append("host/src/HostPhoneServer.cpp: no accept() to check")
    for args in accepts:
        if re.search(r",\s*nullptr\s*,\s*nullptr", args):
            found.append("host/src/HostPhoneServer.cpp accepts a connection "
                         "without reading who made it, so it answers anyone "
                         "who can reach it, not the room")
    if not re.search(r"!\s*inRoom\s*\(\s*ntohl\s*\(\s*\w+\.sin_addr\.s_addr", code):
        found.append("host/src/HostPhoneServer.cpp no longer closes a "
                     "connection from outside the room (inRoom())")

    head = header.read_text(encoding="utf-8", errors="replace")
    room = re.search(r"constexpr\s+bool\s+inRoom\s*\([^)]*\)\s*\{(.*?)\}", head, re.S)
    if not room:
        found.append("host/src/HostPhoneServer.h no longer defines inRoom()")
    else:
        # The ranges are the whole definition of "the room". Exactly these.
        want = {">>24)==10u", ">>20)==0xAC1u", ">>16)==0xC0A8u",
                ">>16)==0xA9FEu", ">>24)==127u"}
        have = {re.sub(r"\s+", "", h) for h in
                re.findall(r">>\s*\d+\)\s*==\s*\w+", room.group(1))}
        if have != want or "||" not in room.group(1) or "&&" in room.group(1):
            found.append("host/src/HostPhoneServer.h: inRoom() no longer "
                         "answers exactly 10/8, 172.16/12, 192.168/16, "
                         "169.254/16 and 127/8")

    files = sorted({p for pattern in _PHONE_FILES for p in host_src.glob(pattern)})
    if not files:
        found.append("host/src/ has none of the phone page's files to check")
    for path in files:
        rel = _rel(path.resolve())
        if path.name == "HostPhonePage.h":
            continue                     # the page is a script; below
        for number, line in _code_lines(path):
            if _PHONE_OUTBOUND.search(line):
                found.append("%s: Line %d: the phone page asks rather than "
                             "answers (%s)" % (rel, number, line.strip()[:60]))

    page = host_src / "HostPhonePage.h"
    if not page.exists():
        found.append("host/src/HostPhonePage.h is missing")
        return found
    for number, line in _page_script_lines(page):
        if "SPDX" in line or "Part of Braino! --" in line:
            continue
        if _page_line_names_elsewhere(line):
            found.append("host/src/HostPhonePage.h: Line %d: the page names "
                         "an address that is not the console's (%s)"
                         % (number, line.strip()[:60]))
        if re.search(r"\bfetch\s*\(|XMLHttpRequest|sendBeacon|EventSource"
                     r"|\bimport\s*\(|<script[^>]*\bsrc=|<link[^>]*\bhref="
                     r"|@import", line):
            found.append("host/src/HostPhonePage.h: Line %d: the page loads "
                         "or sends something by itself (%s)"
                         % (number, line.strip()[:60]))
    return found


# The standalone bench probes: each is built alone by its own diagnostic
# environment, has no Board to call, and none of them joins a network -- they
# scan, and a scan sends no DHCP request, so no name is given to any router.
# The WiFi.begin() rule below still covers them, so a probe that learns to
# join fails this check until the question has been answered for it.
_PROBE_SOURCES = {
    "src/audiodiag.cpp",
    "src/battery_diag.cpp",
    "src/diag4.cpp",
    "src/s3_diag.cpp",
    "src/wifi_diag.cpp",
}

# Every way this core has of giving an interface a name.
_HOSTNAME_SETTERS = re.compile(
    r"\bsetHostname\s*\(|\.hostname\s*\(|esp_netif_set_hostname\s*\("
    r"|tcpip_adapter_set_hostname\s*\(")

# How many lines of code may sit between naming the station and starting it.
_HOSTNAME_LOOKBACK = 6


def _code_lines(path: Path) -> list:
    """(line number, text) for every line that is code rather than comment."""
    out = []
    in_block = False
    text = path.read_text(encoding="utf-8", errors="replace")
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if in_block:
            if "*/" in stripped:
                in_block = False
            continue
        if stripped.startswith("/*"):
            if "*/" not in stripped:
                in_block = True
            continue
        if not stripped or stripped.startswith("//") or stripped.startswith("*"):
            continue
        out.append((number, line.split("//")[0]))
    return out


def check_station_hostname_is_fixed():
    """The name given to the router must be one fixed word, never the MAC.

    Left alone, the Arduino core names the station "esp32-" plus the low three
    bytes of the Wi-Fi MAC and lwIP sends that to the router as DHCP option
    12. Nothing in the firmware asked for it, which is how it went unnoticed:
    the leak was an absence, a call that was never made, and no pattern over
    the source finds a line that is not there. So this asserts the call.

    Three properties, each one edit away from being lost:

      - the name is a string literal -- not formatted, and so not formatted
        from a MAC, a device id or a profile name;
      - nothing else in src/ names an interface, so there is no second
        setter for a later change to make clever;
      - the station is named at boot, and again immediately before every
        call that can start it. The core applies the name on the transition
        into station mode and at no other time, so a start with no name in
        force is the MAC form going back on the air.
    """
    found = []

    header = REPO_ROOT / "src" / "hal" / "Board.h"
    text = header.read_text(encoding="utf-8", errors="replace") if header.exists() else ""
    match = re.search(r'\bWIFI_HOSTNAME\b[^=;]*=\s*([^;]+);', text)
    if not match:
        return ["src/hal/Board.h no longer defines Board::WIFI_HOSTNAME: the "
                "name given to the router has no single definition"]
    literal = re.fullmatch(r'"([^"]*)"', match.group(1).strip())
    if not literal:
        return ["Board::WIFI_HOSTNAME is not a plain string literal (%s): the "
                "name given to the router must be the same fixed word from "
                "every console" % match.group(1).strip()]
    name = literal.group(1)
    if not re.fullmatch(r"[a-z][a-z0-9-]{0,30}", name):
        found.append("Board::WIFI_HOSTNAME is '%s': it must be one lowercase "
                     "word a router will accept as a host name" % name)
    if "%" in name or re.search(r"[0-9a-f]{6}", name):
        found.append("Board::WIFI_HOSTNAME is '%s': it looks formatted, or "
                     "carries hex that could be part of a MAC" % name)

    setters = 0
    for path in sorted((REPO_ROOT / "src").rglob("*")):
        if path.suffix not in (".cpp", ".h"):
            continue
        rel = str(path.relative_to(REPO_ROOT)).replace("\\", "/")
        lines = _code_lines(path)

        for number, line in lines:
            if not _HOSTNAME_SETTERS.search(line):
                continue
            if (rel == "src/hal/BoardNetwork.cpp"
                    and re.search(r"WiFi\.setHostname\(\s*WIFI_HOSTNAME\s*\)", line)):
                setters += 1
                continue
            found.append("%s: Line %d: names a network interface itself (%s) "
                         "-- the only setter is Board::applyWifiHostname(), "
                         "and it takes Board::WIFI_HOSTNAME"
                         % (rel, number, line.strip()[:60]))

        for index, (number, line) in enumerate(lines):
            starts = "WiFi.begin(" in line
            if rel not in _PROBE_SOURCES and "WiFi.mode(WIFI_STA" in line:
                starts = True
            if not starts:
                continue
            before = lines[max(0, index - _HOSTNAME_LOOKBACK):index]
            if not any("applyWifiHostname()" in prior for _, prior in before):
                found.append("%s: Line %d: starts the Wi-Fi station without "
                             "calling applyWifiHostname() just before it -- "
                             "the core would name it from the MAC"
                             % (rel, number))

    if setters != 1:
        found.append("src/hal/BoardNetwork.cpp: expected exactly one "
                     "WiFi.setHostname(WIFI_HOSTNAME), found %d" % setters)

    boot = REPO_ROOT / "src" / "hal" / "Board.cpp"
    if boot.exists() and not any(
            "applyWifiHostname()" in line for _, line in _code_lines(boot)):
        found.append("src/hal/Board.cpp: Board::begin() no longer names the "
                     "station before any radio code runs")
    return found


# The closed list itself. Every rulebook that counts it has to agree with
# this, and adding a fifth entry here is the maintainer's decision, recorded
# in an issue first -- see "No data collection" in CLAUDE.md.
AUTHORIZED_FLOWS = (
    "NTP time synchronization",
    "One-time timezone lookup (ip-api.com)",
    "BLE beacon (opt-in: device ID, game, score, and the turns\n"
    "             of games between consoles -- no names, no profiles)",
    "Update-availability manifest (anonymous GET, no device data)",
)

# Where the list is counted in prose. AGENTS.md went on saying three for
# releases after CLAUDE.md said four, and the pull-request template asked
# every contributor to tick a box against three.
RULEBOOKS = ("CLAUDE.md", "AGENTS.md", "CONTRIBUTING.md",
             ".github/pull_request_template.md", "README.md",
             "host/CLAUDE.md", "src/hal/CLAUDE.md", "src/engine/CLAUDE.md",
             "src/games/CLAUDE.md", "src/ui/CLAUDE.md", "docs/PORTING.md")
_CARDINALS = ("zero", "one", "two", "three", "four", "five", "six", "seven",
              "eight", "nine", "ten")
_ORDINALS = ("zeroth", "first", "second", "third", "fourth", "fifth", "sixth",
             "seventh", "eighth", "ninth", "tenth")


def check_stated_flow_count() -> list:
    """Every rulebook that counts the outbound flows counts them right.

    Two phrasings carry the number: "N things leave the device" and "a
    <next> outbound flow needs the maintainer's agreement". Either one
    disagreeing with AUTHORIZED_FLOWS is a rulebook telling its reader the
    product promises something it does not.
    """
    issues = []
    count = len(AUTHORIZED_FLOWS)
    leave = re.compile(r"\b(\w+)\s+things\s+leave\s+the\s+device", re.I)
    nth = re.compile(r"\b[Aa]\s+(\w+)\s+outbound\s+flow\s+needs", re.I)
    for rel in RULEBOOKS + tuple(guide.chapters()):
        path = REPO_ROOT / rel
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in leave.finditer(text):
            word = m.group(1).lower()
            if word in _CARDINALS and _CARDINALS.index(word) != count:
                line = text.count("\n", 0, m.start()) + 1
                issues.append("%s:%d says %s things leave the device; the "
                              "closed list has %s" % (rel, line, word,
                                                      _CARDINALS[count]))
        for m in nth.finditer(text):
            word = m.group(1).lower()
            if word in _ORDINALS and _ORDINALS.index(word) != count + 1:
                line = text.count("\n", 0, m.start()) + 1
                issues.append("%s:%d calls the next outbound flow the %s; with "
                              "%d on the list it is the %s" %
                              (rel, line, word, count, _ORDINALS[count + 1]))
    return issues


# --------------------------------------------------------------------------
# Four promises in PRIVACY.md, SECURITY.md and README.md that no rule above
# held (docs/TESTS.md lists every promise and what proves it). Each is about
# what a line of code may hand to the air, a log or the disk, so each is a
# rule over the source rather than a test of a running console.

# The standalone bench probes: each is its own image, never the product's,
# and wifi_diag.cpp prints the network it was told to join on purpose.
_BENCH_PROBES = {"wifi_diag.cpp", "s3_diag.cpp", "diag4.cpp", "battery_diag.cpp"}

# Serial and the serial console's reply stream (`Print& out`), which goes to
# the same cable; not the panel's print(), which is the screen.
_PRINT_CALL = re.compile(
    r"\b(?:(?:Serial\d?|out)\s*(?:\.|->)\s*(?:printf|println|print|write)|std::printf|std::fprintf|"
    r"(?<![\w:.])printf|(?<![\w:.])fprintf|std::puts|(?<![\w:.])puts|syslog|"
    r"__android_log_print|__android_log_write|log_[ewidv])\s*\(")
_STRING_LITERAL = re.compile(r'"(?:[^"\\]|\\.)*"')


def _code_only(path: Path) -> list:
    """(line number, text) for every line with its comments blanked out and
    its string literals kept whole -- unlike _code_lines(), which cuts a
    line at the // of "http://"."""
    text = path.read_text(encoding="utf-8", errors="replace")
    out, i, n, state = [], 0, len(text), None
    while i < n:
        c = text[i]
        two = text[i:i + 2]
        if state is None:
            if two == "//":
                state = "line"
                i += 2
                continue
            if two == "/*":
                state = "block"
                i += 2
                continue
            if c in "\"'":
                state = c
            out.append(c)
        elif state == "line":
            if c == "\n":
                state = None
                out.append(c)
        elif state == "block":
            if two == "*/":
                state = None
                i += 2
                continue
            if c == "\n":
                out.append(c)
        else:   # inside a string or a character literal
            out.append(c)
            if c == "\\" and i + 1 < n:
                out.append(text[i + 1])
                i += 2
                continue
            if c == state or c == "\n":
                state = None
        i += 1
    return [(number, line) for number, line in enumerate("".join(out).splitlines(), 1)
            if line.strip()]


def _print_statements(path: Path) -> list:
    """(line, arguments with their string literals taken out) for every call
    that prints, however many lines it spans."""
    lines = _code_only(path)
    text = "\n".join(t for _, t in lines)
    starts, pos = [], 0
    for number, t in lines:
        starts.append((pos, number))
        pos += len(t) + 1
    found = []
    for m in _PRINT_CALL.finditer(text):
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        args = _STRING_LITERAL.sub('""', text[m.end():i - 1])
        number = next(n for p, n in reversed(starts) if p <= m.start())
        found.append((number, args))
    return found


def _source_files(*roots) -> list:
    out = []
    for root in roots:
        base = REPO_ROOT / root
        if base.exists():
            out += [p for p in base.rglob("*") if p.suffix in (".cpp", ".h", ".c", ".java", ".kt")
                    and p.name not in _BENCH_PROBES and "third_party" not in p.parts]
    return sorted(out)


def check_beacon_reads_no_name() -> list:
    """The beacon's bytes are built from the console's id and numbers alone.

    PRIVACY.md and the site: no player name is ever in the broadcast, and the
    names the administrator gives other consoles are never sent -- the
    advertisement is identical byte for byte whether every peer is named or
    none is. That holds because nothing the advertisement is built in can
    reach a name, so it is held as exactly that: the beacon's own files name
    no accessor that returns a player's, a profile's, a peer's or a
    network's name.
    """
    issues = []
    forbidden = re.compile(
        r"\b(?:peerName|setPeerName|profileName|copyProfileName|profileShownName|"
        r"activeProfile|adminProfileIndex|wifiSsid|wifiPassword|hasWifiCredentials|"
        r"PROFILE_NAME_MAX|loadBlob|getString)\b")
    for path in sorted((REPO_ROOT / "src" / "hal").glob("BleBeacon*")):
        for number, line in _code_only(path):
            m = forbidden.search(line)
            if m:
                issues.append("%s:%d: the beacon reaches %s -- what it broadcasts "
                              "must be built from the console's id and numbers only"
                              % (_rel(path), number, m.group(0)))
    return issues


# Who may name the record of how a player gets on (engine/PlayRecord.h): what
# keeps it, the rules over it, the calls between, and the one screen.
PLAY_RECORD_READERS = {
    "src/engine/PlayRecord.h", "src/engine/PlayRecord.cpp",
    "src/engine/PlayInsight.h", "src/engine/PlayInsight.cpp",
    "src/engine/AppRuntimeProgress.cpp", "src/engine/AppRuntime.h", "src/engine/Game.h",
    "src/games/ProgressApp.h", "src/games/ProgressApp.cpp",
}


def check_play_record_stays_put() -> list:
    """How a player gets on is read by Progress, for the administrator, and
    goes nowhere else.

    PRIVACY.md, README and the screen itself say so. Held as four facts: no
    file but the ones above names the record or the rules over it, so the
    console, the phones' page, the beacon and a card game cannot reach it;
    those files print no value, send nothing and open no connection; the app
    is the administrator's; and the runtime gives the record to an
    administrator only.
    """
    issues = []
    names = re.compile(r"\b(?:PlayRecord|PlayInsight|playRecordOf|playFile_)\b|-prog%")
    for path in _source_files("src", "include", "host/src", "host/shim", "host/android"):
        rel = _rel(path).replace("\\", "/")
        if rel in PLAY_RECORD_READERS:
            continue
        for number, line in _code_only(path):
            if names.search(line):
                issues.append("%s:%d: reaches the record of how a player gets on -- only "
                              "Progress may (PLAY_RECORD_READERS)" % (rel, number))
    outward = re.compile(r"\b(?:WiFi\w*|HTTPClient|HttpClient|BleBeacon|BleScan|PhoneLink|NearbyPlay|"
                         r"curl_\w+|socket|sendto|nearby[A-Z]\w*)\b")
    for rel in sorted(PLAY_RECORD_READERS - {"src/engine/AppRuntime.h", "src/engine/Game.h"}):
        path = REPO_ROOT / rel
        if not path.exists():
            issues.append("%s: not there, though PLAY_RECORD_READERS names it" % rel)
            continue
        for number, line in _code_only(path):
            m = outward.search(line)
            if m:
                issues.append("%s:%d: reaches %s -- the record of how a player gets on "
                              "never leaves the console" % (rel, number, m.group(0)))
        for number, args in _print_statements(path):
            if args.replace('""', "").strip():
                issues.append("%s:%d: prints a value -- nothing about how a player gets on "
                              "goes into a log" % (rel, number))
    registry = "\n".join(t for _, t in _code_only(REPO_ROOT / "src/engine/AppRegistry.cpp"))
    entry = re.search(r'systemApp\(\s*"progress"[^;]*?\),\n', registry)
    if not entry or "APP_CAP_ADMIN_ONLY" not in entry.group(0):
        issues.append("src/engine/AppRegistry.cpp: Progress is not APP_CAP_ADMIN_ONLY -- it is "
                      "the administrator's alone")
    # A phone is told nothing the screen says: what is sent to one is written in
    # these files, and none of them may ask what is drawn or which app is up.
    # HostPhonesType.cpp does, to tell a keyboard from a pad, and sends one of
    # four words. phone_guard_test.py (progress) reads every message.
    for path in sorted((REPO_ROOT / "host/src").glob("Host*.cpp")):
        if not path.name.startswith(("HostPhone", "HostParty")) or path.name == "HostPhonesType.cpp":
            continue
        for number, line in _code_only(path):
            if re.search(r"(?:\.|->)label\b|\bWatchdog::context\b", line):
                issues.append("%s:%d: reads what is on the screen where phones are sent messages -- "
                              "Progress promises that it never leaves the console" % (_rel(path), number))
    keeper = "\n".join(t for _, t in _code_only(REPO_ROOT / "src/engine/AppRuntimeProgress.cpp"))
    given = keeper.split("::playRecordOf(", 1)[-1].split("\n}", 1)[0]
    if "isAdminProfile(board_.activeProfile())" not in given:
        issues.append("src/engine/AppRuntimeProgress.cpp: playRecordOf() does not ask whether the "
                      "administrator is the player using the console")
    return issues


def check_logs_name_no_network() -> list:
    """No line the product prints carries the Wi-Fi network's name or password.

    SECURITY.md: the saved SSID is absent from every serial write; README:
    the password is never sent over the radio, the cable or the screen. A
    print may say how long either is -- that is what catches a failed NVS
    write -- and nothing more, or whether two copies agree. The bench probes
    are their own images and are left out; wifi_diag.cpp exists to print
    what it joins.
    """
    issues = []
    secret = re.compile(r"\b\w*(?:ssid|password|passwd|pass_|wifipass)\w*\b", re.I)
    # A length, an emptiness test, or one side of a comparison: each prints
    # a number or a verdict, never the words.
    harmless = re.compile(r"\s*(?:\.\s*(?:length|size|isEmpty|empty)\s*\(\s*\)|\[\s*0\s*\]|[=!]=)")
    for path in _source_files("src", "host/src", "host/android"):
        for number, args in _print_statements(path):
            for m in secret.finditer(args):
                before = args[:m.start()].rstrip()
                if harmless.match(args[m.end():]) or re.search(r"(?:\b(?:strlen|sizeof)\s*\(|[=!]=)$", before):
                    continue
                if re.fullmatch(r"\w*(?:Len|Length|Bytes|Count)", m.group(0)):
                    continue
                issues.append("%s:%d: prints %s -- a log may give the network's "
                              "name and password only as lengths" % (_rel(path), number, m.group(0)))
    return issues


def check_pairing_code_kept_in_memory() -> list:
    """The code a phone types is shown on the television and nowhere else.

    PRIVACY.md and SECURITY.md: the pairing code is made at start, held in
    memory, never stored and never written to a log. Every place that reads
    it reads it into a buffer of its own (PhoneLink::pairingCode(),
    PhonePairing::codeText()); none of those buffers may reach a print, a
    stored setting or a file.
    """
    issues = []
    reader = re.compile(r"\b(?:pairingCode|codeText)\s*\(\s*(\w+)")
    keeps = re.compile(r"\b(?:put\w*|saveBlob|saveConsoleBlob|DataFiles::write|fwrite|fputs|write)\s*\(([^;]*)")
    for path in _source_files("src", "host/src"):
        code = _code_only(path)
        buffers = {m.group(1) for _, line in code for m in reader.finditer(line)}
        buffers -= {"char", "const", "unsigned"}
        if not buffers:
            continue
        word = re.compile(r"\b(?:%s)\b" % "|".join(sorted(buffers)))
        for number, args in _print_statements(path):
            if word.search(args):
                issues.append("%s:%d: prints the pairing code" % (_rel(path), number))
        for number, line in code:
            m = keeps.search(line)
            if m and word.search(_STRING_LITERAL.sub('""', m.group(1))):
                issues.append("%s:%d: stores the pairing code" % (_rel(path), number))
    return issues


# Variables a test reads to know or choose what the console would otherwise
# draw at random or keep to itself: the phones' pairing code, the seed of
# esp_random(), which the device id's random bits come from, and the program
# that is run as root and handed the hotspot's password. Read anywhere but a
# test build, one word in an environment -- a start script, or the kernel
# command line on a card's FAT boot partition, which init hands on -- gives
# every console the same code (issue 57).
#
# The rest drive the program or make it say what it shows: three log the words on
# the screen, players' names among them (issue 69).
_TEST_ONLY_VARIABLES = ("BRAINO_PHONE_CODE", "BRAINO_SEED", "BRAINO_HOTSPOT_SCRIPT",
                        "BRAINO_ANSWER_AS",
                        "BRAINO_SLOW_FRAME_MS", "BRAINO_HOST_COMMANDS", "BRAINO_WALK_LOG",
                        "BRAINO_FIT_LOG", "BRAINO_SHOTS", "BRAINO_TAPS", "BRAINO_PHONES",
                        "BRAINO_BLE_LOOPBACK", "BRAINO_FAKE_SUSPEND",
                        "BRAINO_WORDS_LOG", "BRAINO_SLOW_CARD_MS", "BRAINO_HEAR")
# What a product build may read: which device it is on and how an image has set
# it up, and measurements that log numbers alone. A variable in neither list
# fails, so a new test switch cannot reach a console by being forgotten here.
_PRODUCT_VARIABLES = ("BRAINO_APPS", "BRAINO_BOOT_SPLASH", "BRAINO_CONSOLE_DIR",
                      "BRAINO_CONSOLE_PROFILE", "BRAINO_DATA_DIR", "BRAINO_DISPLAY",
                      "BRAINO_DT_COMPATIBLE", "BRAINO_FOCUS_LOG", "BRAINO_FULLSCREEN",
                      "BRAINO_HCI_DEV", "BRAINO_LAUNCHER_TEXT", "BRAINO_LED_RAINBOW",
                      "BRAINO_LED_TTY", "BRAINO_PANEL", "BRAINO_PHONES_PORT", "BRAINO_POSE",
                      "BRAINO_PRESENT_LOG", "BRAINO_SLEEP_CORES", "BRAINO_SLEEP_INPUT",
                      "BRAINO_SLEEP_LCD", "BRAINO_SLEEP_WIFI", "BRAINO_STDIN", "BRAINO_SUSPEND",
                      "BRAINO_TEXT", "BRAINO_TYPE_ZOOM", "BRAINO_UI_SCALE", "BRAINO_WIFI_IFACE")
# However it is written: whole, as "BRAINO_X=" against environ, or as the first
# of two pieces -- pieces on one line are joined first, and one cut short by the
# end of a line is a name in neither list.
_VARIABLE_LITERAL = re.compile(r'"(BRAINO_[A-Z0-9_]*)')
_TWO_PIECES = re.compile(r'(?<!\\)"\s*"(?=[A-Z0-9_])')
# The one reader of them outside a guard; its own getenv() is inside one.
_TEST_READER = re.compile(r'\bHostTestEnv::get\(\s*"(BRAINO_[A-Z0-9_]+)"\s*\)')
_TEST_READER_FILE = "host/src/HostTestEnv.h"
# The whole condition: with an || in it, or a ! or a comparison, the branch is
# not a test build's alone. A further && only narrows it.
_TEST_GUARD = re.compile(r"#\s*(?:ifdef\s+GUME_HOST_TEST_HOOKS|if\s+(?:GUME_HOST_TEST_HOOKS|"
                         r"defined\s*\(\s*GUME_HOST_TEST_HOOKS\s*\)|defined\s+GUME_HOST_TEST_HOOKS)"
                         r"(?:\s*&&[^|]*)?)\s*$")
# Where an image anybody is given is built from: none may turn the hooks on.
_IMAGE_TREES = ("host/buildroot", "host/rg40xxv", "host/rpizero2w", "host/rpizerow",
                "host/android", "host/muos", "host/cmake")
_IMAGE_WORKFLOWS = ("release.yml", "pi-image.yml", "card-image.yml", "android.yml", "pages.yml")


def _guarded_code(path: Path):
    """(line, text, inside the true branch of a GUME_HOST_TEST_HOOKS #if) for
    every line of code that is not itself a preprocessor conditional."""
    stack = []
    for number, line in _code_only(path):
        s = line.strip()
        if re.match(r"#\s*if", s):
            stack.append(bool(_TEST_GUARD.match(s)))
        elif re.match(r"#\s*(?:elif|else)\b", s):
            if stack:
                stack[-1] = False
        elif re.match(r"#\s*endif\b", s):
            if stack:
                stack.pop()
        else:
            yield number, line, any(stack)


def check_test_variables_need_a_test_build() -> list:
    """The variables a test sets (_TEST_ONLY_VARIABLES) are read only in a test build.

    - every mention of one in code under src/, include/ or host/ (comments
      aside) sits inside `#if GUME_HOST_TEST_HOOKS`, which only
      -DBRAINO_TEST_HOOKS=ON defines, or is HostTestEnv::get()'s argument,
      whose own getenv() does;
    - every other BRAINO_ variable the code names is in _PRODUCT_VARIABLES;
    - no source file defines GUME_HOST_TEST_HOOKS itself;
    - host/CMakeLists.txt keeps that option off by default and refuses it in
      a cross-compiled build, which every card image is; the web build, a
      bench published nowhere, keeps it off by default;
    - nothing an image or a publishing workflow is built from turns it on;
    - every image's braino-run drops the BRAINO_ variables it was handed
      before it sets its own, because the kernel passes unknown words of its
      command line to init as variables; and so does every start script of a
      program in the image that takes a BRAINO_ variable, or that takes one
      itself.
    """
    issues = []
    for root in ("src", "include", "host"):
        base = REPO_ROOT / root
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in (".cpp", ".h", ".c", ".cc") or "third_party" in path.parts:
                continue
            for number, line, guarded in _guarded_code(path):
                if re.match(r"\s*#\s*define\s+GUME_HOST_TEST_HOOKS\b", line):
                    issues.append("%s:%d: turns the test hooks on; only -DBRAINO_TEST_HOOKS=ON may"
                                  % (_rel(path), number))
                if guarded:
                    continue
                line = _TWO_PIECES.sub("", line)
                if _rel(path) == _TEST_READER_FILE and re.search(r"getenv|environ\b", line):
                    issues.append("%s:%d: reads the environment outside #if GUME_HOST_TEST_HOOKS"
                                  % (_rel(path), number))
                read_by_reader = set(_TEST_READER.findall(line))
                line = _TEST_READER.sub("", line)
                for name in sorted(read_by_reader - set(_TEST_ONLY_VARIABLES)):
                    issues.append("%s:%d: %s is read as a test's variable and is not in "
                                  "_TEST_ONLY_VARIABLES (tools/check_privacy.py)" % (_rel(path), number, name))
                for name in _VARIABLE_LITERAL.findall(line):
                    if name in _TEST_ONLY_VARIABLES:
                        issues.append("%s:%d: reads %s outside #if GUME_HOST_TEST_HOOKS: a "
                                      "product build must never take it from its environment "
                                      "(HostTestEnv::get())" % (_rel(path), number, name))
                    elif name not in _PRODUCT_VARIABLES:
                        issues.append("%s:%d: %s is in neither list: a test's variable is read with "
                                      "HostTestEnv::get(), and one a console may take is named in "
                                      "_PRODUCT_VARIABLES (tools/check_privacy.py)"
                                      % (_rel(path), number, name))

    cmake = REPO_ROOT / "host" / "CMakeLists.txt"
    if cmake.exists():
        text = cmake.read_text(encoding="utf-8", errors="replace")
        if not re.search(r'option\(BRAINO_TEST_HOOKS\s+"[^"]*"\s+OFF\)', text):
            issues.append("host/CMakeLists.txt: BRAINO_TEST_HOOKS is no longer an option that is off by default")
        block = re.search(r"if\(BRAINO_TEST_HOOKS\)(.*?)\nendif\(\)", text, re.S)
        if not block or not re.search(r"if\(CMAKE_CROSSCOMPILING\)\s*\n\s*message\(FATAL_ERROR", block.group(1)):
            issues.append("host/CMakeLists.txt: a cross-compiled build no longer refuses "
                          "BRAINO_TEST_HOOKS -- every card image is cross-compiled")

    web = REPO_ROOT / "host" / "web" / "CMakeLists.txt"
    if web.exists():
        text = web.read_text(encoding="utf-8", errors="replace")
        block = re.search(r"\nif\(BRAINO_TEST_HOOKS\)\n(.*?)\nendif\(\)", text, re.S)
        if (not re.search(r'option\(BRAINO_TEST_HOOKS\s+"[^"]*"\s+OFF\)', text) or not block
                or "GUME_HOST_TEST_HOOKS" in text.replace(block.group(0), "")):
            issues.append("host/web/CMakeLists.txt: the test hooks are no longer an option that is off by default")

    # Android's build has one for the emulator (tools/driver_android.py): off
    # by default, and refused for every processor but the emulator's, which no
    # device Braino is put on has. The block that does it is the one place in
    # an image's tree that may name the hooks.
    android, emulator_only = REPO_ROOT / "host" / "android" / "CMakeLists.txt", ""
    if android.exists():
        text = android.read_text(encoding="utf-8", errors="replace")
        block = re.search(r"\nif\(BRAINO_TEST_HOOKS\)\n(.*?)\nendif\(\)", text, re.S)
        if block:
            emulator_only = block.group(0)
            if (not re.search(r'option\(BRAINO_TEST_HOOKS\s+"[^"]*"\s+OFF\)', text)
                    or not re.match(r'\s*if\(NOT ANDROID_ABI STREQUAL "x86_64"\)\s*\n\s*message\(FATAL_ERROR',
                                    block.group(1))):
                issues.append("host/android/CMakeLists.txt: the test hooks are no longer off by default and "
                              "refused for every processor but the emulator's x86_64")

    turns_on = re.compile(r"BRAINO_TEST_HOOKS\s*[=:]|GUME_HOST_TEST_HOOKS")
    # A source file that asks whether they are on does not turn them on.
    asks = re.compile(r"\s*#\s*(?:if|ifdef)\s+GUME_HOST_TEST_HOOKS\s*$")
    image_files = [p for tree in _IMAGE_TREES for p in (REPO_ROOT / tree).rglob("*")
                   if p.is_file() and p.suffix != ".md"]
    image_files += [REPO_ROOT / ".github" / "workflows" / w for w in _IMAGE_WORKFLOWS]
    for path in image_files:
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if path == android and emulator_only:
            text = text.replace(emulator_only, "\n" * emulator_only.count("\n"), 1)
        for number, line in enumerate(text.splitlines(), 1):
            if turns_on.search(line) and not (path.suffix in (".cpp", ".h") and asks.match(line)):
                issues.append("%s:%d: an image's build turns the test hooks on" % (_rel(path), number))

    runs = sorted(REPO_ROOT.glob("host/*/board/overlay/usr/bin/braino-run"))
    if not runs:
        issues.append("host/*/board/overlay/usr/bin/braino-run: no image's start script to check")
    drop = re.compile(r"case\s+\$\{?name\}?\s+in\s+BRAINO_\*\)\s*unset\b")
    for path in runs:
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        first_export = next((i for i, l in enumerate(lines) if re.match(r"\s*export\s+BRAINO_", l)), len(lines))
        if not any(drop.search(l) for l in lines[:first_export]):
            issues.append("%s: does not drop the BRAINO_ variables it was handed before setting its "
                          "own (the kernel command line reaches init's environment)" % _rel(path))

    # Any other program in an image that takes a BRAINO_ variable is started
    # by an init script, which must have dropped what it was handed by then --
    # and before it reads one itself.
    for script in sorted(REPO_ROOT.glob("host/*/board/overlay/etc/init.d/*")):
        for number, line in enumerate(script.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            if drop.search(line):
                break
            if re.search(r"\$\{?BRAINO_", line) and not line.lstrip().startswith("#"):
                issues.append("%s:%d: takes a BRAINO_ variable from the start-up line without dropping "
                              "the ones it was handed" % (_rel(script), number))
    for program in sorted(REPO_ROOT.glob("host/*/board/overlay/usr/bin/*")):
        if program.name == "braino-run" or not re.search(
                r"\$\{?BRAINO_", program.read_text(encoding="utf-8", errors="replace")):
            continue
        overlay = program.parents[2]
        for script in sorted(overlay.glob("etc/init.d/*")):
            lines = script.read_text(encoding="utf-8", errors="replace").splitlines()
            started = next((i for i, l in enumerate(lines)
                            if "/" + program.name in l and not l.lstrip().startswith("#")), None)
            if started is not None and not any(drop.search(l) for l in lines[:started]):
                issues.append("%s: starts %s, which takes BRAINO_ variables, without dropping the ones it "
                              "was handed" % (_rel(script), program.name))
    return issues


_LOCATION_SWITCH_FILE = "host/android/java/io/github/iamankushpandit/braino/BrainoHear.java"
_LOCATION_SWITCH = ("isLocationEnabled", "getAllProviders", "isProviderEnabled")


def _beyond_the_switch(line: str) -> list:
    """What a line of BrainoHear.java does with location beyond asking
    whether it is on."""
    wrong = ["imports %s; only android.location.LocationManager may be" % name
             for name in re.findall(r"\bandroid\.location\.([\w.*]+)", line) if name != "LocationManager"]
    wrong += ["asks the LocationManager for %s(), not whether location is on" % call
              for call in re.findall(r"\bmanager\s*\.\s*(\w+)", line) if call not in _LOCATION_SWITCH]
    # Under any other name, or handed on, its calls could not be read here.
    if "LocationManager" in line and not re.search(
            r"^\s*import android\.location\.LocationManager;|"
            r"^\s*LocationManager manager = \(LocationManager\) a\.getSystemService\(Context\.LOCATION_SERVICE\);",
            line):
        wrong.append("holds the LocationManager under another name than `manager`")
    if re.search(r"\bmanager\b(?!\s*(?:\.|==|= \(LocationManager\)))", line):
        wrong.append("hands the LocationManager on")
    if "LOCATION_SERVICE" in line and "LocationManager manager =" not in line:
        wrong.append("asks for the location service again")
    return wrong


def check_no_location_is_read() -> list:
    """Braino reads no location on any device.

    PRIVACY.md and DATA-FLOWS.md: Android makes Braino hold a location
    permission to list Wi-Fi networks, and Braino never uses it to read
    where it is. Nothing under src/ or host/ may call a location service.

    One file may hold Android's LocationManager, because Android hears no
    Bluetooth while location is off and Braino has to say so (issue 437), and
    there it may be asked only whether location is on: the calls in
    _LOCATION_SWITCH, none of which has a place in its answer.
    """
    issues = []
    reads = re.compile(r"\b(?:LocationManager|getLastKnownLocation|requestLocationUpdates|"
                       r"requestSingleUpdate|FusedLocationProvider\w*|getCurrentLocation|"
                       r"LocationServices|getLatitude|getLongitude|CLLocationManager|geoclue)\b")
    for path in _source_files("src", "host/src", "host/android"):
        for number, line in _code_only(path):
            if _rel(path) == _LOCATION_SWITCH_FILE:
                issues.extend("%s:%d: %s" % (_rel(path), number, wrong) for wrong in _beyond_the_switch(line))
                line = re.sub(r"\bLocationManager\b", "", line)
            m = reads.search(line)
            if m:
                issues.append("%s:%d: reads a location (%s)" % (_rel(path), number, m.group(0)))
    return issues


def _body(text: str, head: str) -> str:
    """The braces after `head`, or "" when it is not there."""
    at = text.find(head)
    if at < 0:
        return ""
    start = i = text.find("{", at)
    depth = 0
    while 0 <= i < len(text):
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        if depth == 0:
            return text[start:i + 1]
        i += 1
    return ""


def check_every_image_asks_for_updates() -> list:
    """Every image makes the daily update check, one with card games included.

    README and About promise it, and every image with games from a card once
    did without: tickUpdateCheck() returned at an #if. So the check is built
    the same everywhere -- no preprocessor conditional inside it or the
    request it makes -- it reaches the request, and the main loop calls it in
    both kinds of image: with nothing in its way where there are no card
    games, and otherwise told whether one is open and whether the card is
    being looked at, which only put it off (hal/UpdateGate.h).
    """
    found = []

    def code(rel):
        path = REPO_ROOT / rel
        return "\n".join(l for _, l in _code_only(path)) if path.exists() else ""

    update = code("src/hal/BoardUpdate.cpp")
    tick = _body(update, "bool Board::tickUpdateCheck(")
    if "fetchUpdateManifest(" not in tick:
        found.append("src/hal/BoardUpdate.cpp: tickUpdateCheck() never reaches "
                     "fetchUpdateManifest(), so no image looks for an update")
    for head in ("bool Board::tickUpdateCheck(", "::fetchUpdateManifest("):
        body = _body(update, head)
        if not body:
            found.append("src/hal/BoardUpdate.cpp: %s...) is gone: the update check can no "
                         "longer be checked" % head)
        # GUME_EXPERIMENTAL picks which line of the answer is read, after it.
        elif re.search(r"^\s*#\s*(?:if(?!\s+GUME_EXPERIMENTAL\s*$)|elif)", body, re.M):
            found.append("src/hal/BoardUpdate.cpp: %s...) has a preprocessor conditional: the "
                         "update check is the same in every image" % head)
    # When it may run is decided in this header, and by what it is told.
    gate = code("src/hal/UpdateGate.h")
    if "due(" not in gate:
        found.append("src/hal/UpdateGate.h no longer holds due(): when the update check runs "
                     "can no longer be checked")
    if re.search(r"^\s*#\s*(?:if|elif)", gate, re.M) or "GUME_CARD_GAMES" in gate:
        found.append("src/hal/UpdateGate.h has a preprocessor conditional: when the update check "
                     "runs is the same in every image")
    if "GUME_CARD_GAMES" in update:
        found.append("src/hal/BoardUpdate.cpp reads GUME_CARD_GAMES: an image with card games "
                     "looks for updates as any other does")
    squash = lambda s: re.sub(r"\s+", "", s)
    loop = squash(_body(code("src/engine/AppRuntime.cpp"), "void BrainoApp::loop("))
    if ("#ifGUME_CARD_GAMEStickCardsUpdateCheck();#elseboard_.tickUpdateCheck(false,false);#endif"
            not in loop):
        found.append("src/engine/AppRuntime.cpp: the main loop no longer calls "
                     "tickCardsUpdateCheck() with card games and "
                     "board_.tickUpdateCheck(false, false) without")
    cards = squash(_body(code("src/engine/AppRuntimeWasm.cpp"), "void BrainoApp::tickCardsUpdateCheck("))
    if cards != ("{updateWantsCardsQuiet_=board_.tickUpdateCheck(activeGame_==&wasmApp(),"
                 "WasmFiles::looking());}"):
        found.append("src/engine/AppRuntimeWasm.cpp: tickCardsUpdateCheck() no longer makes the "
                     "update check every turn, told only whether a card game is open and whether "
                     "the card is being looked at")
    return found


def check_ble_screen_shows_what_is_sent() -> list:
    """System Info shows the beacon's bytes from the one description that is sent.

    test/host/beacon_payload_test.cpp proves that BleBeacon::broadcasting() is
    what the radio was handed. This is the other half: the radio is handed the
    payload buffer and nothing beside it, and the screen draws from
    broadcasting() or configured() and never types the bytes out itself.
    """
    found = []
    beacon = "\n".join(l for _, l in _code_only(REPO_ROOT / "src/hal/BleBeacon.cpp"))
    given = re.findall(r"\.\s*(addData|setName|setManufacturerData|setFlags|setServiceData|"
                       r"setCompleteServices\w*|setAppearance|addServiceUUID|setScanResponse\w*)\s*\(([^;]*);",
                       beacon)
    if not given:
        found.append("src/hal/BleBeacon.cpp hands the radio no payload this check can see")
    for call, args in given:
        if call != "addData" or not re.fullmatch(
                r"std::string\(reinterpret_cast<const char\*>\(adv_\.payload\), adv_\.payloadLen\)\)", args):
            found.append("src/hal/BleBeacon.cpp: %s(%s: the radio is handed something other than "
                         "the payload System Info shows" % (call, args.strip()[:50]))
    screen = "\n".join(l for _, l in _code_only(REPO_ROOT / "src/games/SystemInfoApp.cpp"))
    want = ("const BleBeacon::Advertisement& src = onAir ? *live : cfg;",
            "BleBeacon::toHex(src.payload + off, n)",
            "BleBeacon::toHex(src.manufacturerData, src.manufacturerLen)")
    for line in want:
        if re.sub(r"\s+", "", line) not in re.sub(r"\s+", "", screen):
            found.append("src/games/SystemInfoApp.cpp no longer draws the beacon from the bytes "
                         "that are sent (%s)" % line)
    return found


def check_absent_services() -> list:
    """What DATA-FLOWS.md says is in no image, held to the source.

    No over-the-air update and no Bluetooth connection (GATT) service on any
    platform, and on the ESP32 boards (src/ and include/) no web server, no
    ESP-NOW, no mDNS and no Wi-Fi access point either. A console that cannot
    be connected to and cannot fetch code is a promise about what is absent,
    which a list of allowed endpoints never sees: none of these needs a
    server name to exist.
    """
    issues = []
    everywhere = re.compile(
        r"\b(?:ArduinoOTA|esp_ota_\w+|esp_https_ota\w*|HTTPUpdate|httpUpdate|Update\s*\.\s*begin|"
        r"NimBLEServer|BLEServer|createServer|ble_gatts_\w+|esp_ble_gatts_\w+)\b")
    board_only = re.compile(
        r"\b(?:WebServer|AsyncWebServer|ESP8266WebServer|httpd_start|esp_now_\w+|ESPmDNS|"
        r"MDNS\s*\.\s*begin|mdns_init|softAP\w*|WIFI_AP_STA|WIFI_MODE_AP|WIFI_MODE_APSTA|WIFI_AP)\b")
    for path in _source_files("src", "include", "host/src", "host/android"):
        on_board = _rel(path).startswith(("src/", "include/"))
        for number, line in _code_only(path):
            for rule in (everywhere, board_only) if on_board else (everywhere,):
                m = rule.search(line)
                if m:
                    issues.append("%s:%d: %s -- DATA-FLOWS.md says no image has this"
                                  % (_rel(path), number, m.group(0)))
    return issues


def check_timezone_lookup_asks_the_offset_only() -> list:
    """PRIVACY.md and README: the time-zone lookup asks for the offset in
    seconds and nothing else, so no address or place comes back. Every URL
    to the service, on every platform, is that one."""
    issues, seen = [], 0
    for path in _source_files("src", "host/src", "host/android"):
        for number, line in _code_only(path):
            for literal in _STRING_LITERAL.findall(line):
                if "ip-api.com/" in literal:
                    seen += 1
                    if literal != '"http://ip-api.com/line/?fields=offset"':
                        issues.append("%s:%d: the time-zone lookup asks %s; it may ask "
                                      "for the offset only" % (_rel(path), number, literal))
    if not seen:
        issues.append("no time-zone lookup URL found under src/ -- if it moved, "
                      "check_timezone_lookup_asks_the_offset_only must follow it")
    return issues


def main():
    """Run the privacy audit on all source files."""
    print("=" * 70)
    print("GUme/Braino! Privacy & Data Leak Audit")
    print("=" * 70)

    all_issues = []
    src_dir = REPO_ROOT / "src"

    if not src_dir.exists():
        print("ERROR: src/ directory not found")
        return 1

    # Check all source files
    source_files = list(src_dir.rglob('*.cpp')) + list(src_dir.rglob('*.h'))
    for filepath in source_files:
        issues = check_file(filepath)
        all_issues.extend(issues)

    # Check platformio.ini for suspicious dependencies
    pio_file = REPO_ROOT / "platformio.ini"
    if pio_file.exists():
        with open(pio_file, 'r') as f:
            pio_content = f.read()

        # Check for phoning-home libraries
        suspicious_libs = [
            'firebase', 'sentry', 'mixpanel', 'amplitude', 'segment',
            'google-analytics', 'bugsnag', 'rollbar', 'datadog'
        ]
        for lib in suspicious_libs:
            if lib.lower() in pio_content.lower():
                all_issues.append(f"platformio.ini: Suspicious dependency: {lib}")

    # The wording of the public claim, which is a different failure from a
    # rogue endpoint and is not visible anywhere in src/.
    all_issues.extend(check_public_privacy_claims())

    # The update check's anonymity, which is a property of a URL rather than
    # of any line of code, and so is invisible to every check above.
    all_issues.extend(check_update_channel_is_anonymous())

    # What a Linux build could add underneath the firmware's own requests:
    # an address made from the MAC, and a DHCP client that introduces itself.
    all_issues.extend(check_host_network_identity())
    # Everything underneath Braino in a whole-device image: no package,
    # script or overlay file of its own reaches out.
    all_issues.extend(check_linux_images_stay_quiet())
    # A game from a card: no call it can make reaches the network.
    all_issues.extend(check_card_games_reach_no_network())
    all_issues.extend(check_card_games_read_nothing_of_the_console())
    # The phone page: answers the room, asks nobody.
    all_issues.extend(check_phone_page_answers_the_room())
    # The console's own network: WPA2, its password shown and never kept.
    all_issues.extend(check_hotspot_keeps_its_password())
    # The name the router is given. The leak this guards against was a call
    # that was never made, which no pattern over the source can find.
    all_issues.extend(check_station_hostname_is_fixed())
    # The rulebooks' count of the closed list.
    all_issues.extend(check_stated_flow_count())
    # What the beacon, the logs and the disk may be handed (docs/TESTS.md).
    all_issues.extend(check_beacon_reads_no_name())
    all_issues.extend(check_ble_screen_shows_what_is_sent())
    all_issues.extend(check_every_image_asks_for_updates())
    all_issues.extend(check_logs_name_no_network())
    all_issues.extend(check_play_record_stays_put())
    all_issues.extend(check_pairing_code_kept_in_memory())
    all_issues.extend(check_test_variables_need_a_test_build())
    all_issues.extend(check_no_location_is_read())
    all_issues.extend(check_absent_services())
    all_issues.extend(check_timezone_lookup_asks_the_offset_only())

    # Print results
    if all_issues:
        print("\n[FAILED] PRIVACY AUDIT FAILED\n")
        print("Found potential data transmission violations:\n")
        for issue in all_issues:
            print(f"  - {issue}")
        print(f"\nTotal issues: {len(all_issues)}")
        print("\n" + "=" * 70)
        return 1
    else:
        print("\n[PASSED] PRIVACY AUDIT PASSED\n")
        print("No unauthorized data transmission patterns detected.")
        print("Authorized flows verified:")
        for n, flow in enumerate(AUTHORIZED_FLOWS, 1):
            print("  %d. %s" % (n, flow))
        if (REPO_ROOT / "host").exists():
            print("Linux builds: requests are IPv4 only, DHCP sends no client")
            print("  identifier, vendor string or hostname, and the card image's")
            print("  kernel has no IPv6.")
            print("Card images: no package, script or overlay file of their")
            print("  own reaches out, and a hotspot forwards nothing.")
            print("The console's own network: WPA2, the same script in every")
            print("  image, its password read from standard input and never")
            print("  printed or stored.")
            print("Phone page: answers phones on a private network only, and")
            print("  asks nobody for anything.")
        print("Card games: every call a game can make is in wasm/braino.h,")
        print("  and none of them reaches the network, a player's name, a setting,")
        print("  the Wi-Fi details or another game's files.")
        print("Update check: made by every image, card games or not.")
        print("Public privacy wording: no absolute network-silence claims.")
        print("Beacon: built from the console's id and numbers; it reaches no name.")
        print("How players get on: read by Progress alone, for the administrator.")
        print("Logs: the Wi-Fi network's name and password only as lengths;")
        print("  the phones' pairing code never printed or stored.")
        print("Test variables: %d, the pairing code's and the random seed's among" % len(_TEST_ONLY_VARIABLES))
        print("  them, are read only in a test build, and no image builds one or")
        print("  passes them on.")
        print("Location: nothing asks where the device is; one file asks whether it is on.")
        print("Absent: no OTA and no GATT service anywhere; on the boards no web")
        print("  server, ESP-NOW, mDNS or access point. Time zone: the offset only.")
        print("Router host name: one fixed word, set before every station start.")
        print("\n" + "=" * 70)
        return 0


if __name__ == "__main__":
    sys.exit(main())
