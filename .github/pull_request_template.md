# What changed

<!-- One or two sentences. What does the device do now that it did not before? -->

# Why

<!-- The problem, not the patch. If it fixes an issue, link it. -->

# How it was tested

<!--
CI proves the firmware links and fits in flash. It cannot prove a screen draws,
a touch target is reachable or a battery reading is sane, so say which of these
you did. "Built only" is an honest and acceptable answer for a PR targeting
`dev` — firmware that has only been built, never run, is exactly what `dev` is
for. It is not acceptable for `main`.
-->

- [ ] `pio run` succeeds
- [ ] Every `python tools/check_*.py` is clean, and `python tools/run_host_tests.py` if `src/` changed
- [ ] Used on the device it changes: an ESP32 board, the Attaky Cyber Deck Plus, the Anbernic RG40XX V, a Raspberry Pi on a television or an Android tablet
- [ ] Both orientations checked (system/UI screens only — they must read `tft.width()`/`height()`, never `SCREEN_WIDTH`/`SCREEN_HEIGHT`)

**Size figures** (from your own `pio run`, if the firmware changed):

```
RAM:   x.x% (used ..... bytes from 327680 bytes)
Flash: xx.x% (used ....... bytes from 3670016 bytes)
```

# Docs in the same commit

<!--
Not a follow-up. A README claiming the wrong game count or a stale flash figure
is a defect belonging to whoever last changed the thing it describes. Tick what
applied; delete what did not.
-->

- [ ] `README.md` — feature set, game count, size figures, version
- [ ] `CHANGELOG.md`
- [ ] `CLAUDE.md` / `AGENTS.md` / the relevant directory `CLAUDE.md`
- [ ] The **About** app — and it *derives* the fact rather than restating it
- [ ] `python tools/gen_screens.py` re-run, and I looked at the PNGs
- [ ] New stills added to `PLAYABLE_STILLS`/`SYSTEM_SHOWCASE` and `SCREEN_CAPTIONS` in `tools/gen_site.py`
- [ ] Nothing here changed any of the above

# The two rules that outrank everything

- [ ] **This adds no new outbound flow.** Exactly four things leave the
      device — an NTP query, one `ip-api.com` timezone lookup, the opt-in
      BLE beacon and the daily update-availability check. If this PR changes that, stop and open an issue first: it is
      a change to what the product promises, not a feature to be reviewed on
      merit. If it changes what is transmitted or stored, the About radio page,
      the README privacy section and the installer page are part of *this*
      commit.
- [ ] **The commit author is the accountable person.** No `Co-Authored-By:`
      naming a model and no "Generated with…" footers, in commits or in this
      description -- a trailer is a claim of authorship and copyright that a
      tool cannot hold. Using AI tools is fine and is disclosed in NOTICE.md;
      mention it in the commit body in plain words if it is worth saying.

# Contribution terms

- [ ] I accept the [contribution terms](https://github.com/iamankushpandit/Gume/blob/dev/NOTICE.md#contribution-terms).

<!--
Targeting: open against `dev` unless you are a maintainer cutting a release.
Please leave "Allow edits by maintainers" ticked so a check can be fixed for you.
-->

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
