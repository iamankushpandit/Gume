# Certification readiness: a checklist for the maintainer

This is a working checklist, not an application. Nothing here has been
submitted, and Braino holds none of these certifications. It records, for
each program, what the program asks for, what the repository now covers, and
what only the maintainer can do.

Every requirement below was read on the program's own pages on **3 December
2026**. Programs change their rules; re-read each page before applying.

**The applicant should be the project, not a person.** Apply as the
`iamankushpandit/Gume` GitHub project (or an organisation set up to hold it),
with a project email address rather than a personal one. Digital Promise in
particular ties its badge to the submitting email and says it cannot be
transferred, so it should be an address the project keeps.

## What this branch adds

| Document | What it is for |
|---|---|
| [docs/DATA-FLOWS.md](DATA-FLOWS.md) | The audit: every flow of data off the device, with file and line evidence |
| [PRIVACY.md](../PRIVACY.md) | The written privacy policy, built only from that audit; published on the site as `privacy.html` |
| [docs/RESEARCH.md](RESEARCH.md) | The public research basis for the learning engine, with verified citations; published on the site as `learning.html` |
| [docs/STANDARDS-ALIGNMENT.md](STANDARDS-ALIGNMENT.md) | Self-assessed, intended alignment of each game to Common Core, NGSS and C3, and of the platform to the ISTE Standards for Students |

## Digital Promise: Research-Based Design (ESSA Tier 4)

**Read:** the program's application page,
<https://productcertifications.microcredentials.digitalpromise.org/explore/research-based-design-essa-tier-4-product-certific>,
and <https://digitalpromise.org/product-certifications/>. Several other
Digital Promise pages returned "not found", including the FAQ.

**What it asks for** (the assessed part of the application):

- A **logic model** giving the rationale for the product's intended impact:
  problem statement, inputs, activities, outputs, short- and long-term
  outcomes, citing at least five well-designed empirical studies.
- An **annotated bibliography** of at least five citations supporting five
  distinct design decisions, on their Research and Design Template. **At least
  one citation must be from the last five years.**
- At least one **qualitative study** of learners' or educators' experiences
  with the product.
- A **public research basis**: a URL anyone can reach without a login, with at
  least five research citations.
- A **signed FERPA letter** on Digital Promise's template.
- Fee shown on the page: **$650**. Results within four weeks. The
  certification lasts two years.
- Whether hardware, offline or open-source products are eligible is not
  stated on the current pages.

**Covered by this branch:**

- [x] Public research basis: `learning.html` on the site, from
  [docs/RESEARCH.md](RESEARCH.md), with far more than five verified citations
  and no login.
- [x] Most of the material for a logic model and an annotated bibliography:
  eight design features, each with what Braino does, the code, and the
  research.
- [x] The privacy facts a FERPA letter rests on: [PRIVACY.md](../PRIVACY.md)
  and [docs/DATA-FLOWS.md](DATA-FLOWS.md).

**Still missing (only the maintainer can do these):**

- [ ] **A citation from the last five years.** The newest verified citation
  in RESEARCH.md is from 2020. `TODO(verify): find and verify a relevant
  study published 2021 or later` (for example a recent meta-analysis on
  retrieval practice or adaptive learning).
- [ ] **A qualitative study.** None exists. The smallest real one is a few
  educators or administrators using Braino with players for some weeks and
  being interviewed, written up honestly. See "Limitations" in RESEARCH.md.
- [ ] **The logic model** itself, on their template. RESEARCH.md has the
  pieces; it is not in their format.
- [ ] **The FERPA letter**, on their template, signed. The template was not
  opened for this checklist, so its wording is unknown here. It must be
  signed by the maintainer, and its statements should match PRIVACY.md.
- [ ] The fee, and a stable project email for the badge.

## ISTE Seal (ISTE+ASCD)

**Read:** <https://iste-ascd.org/iste-seal>, the 2026 FAQ
(<https://cms-live-media.iste.org/iste-seal/reports/ISTE_SEAL_FAQ_2026.pdf>),
the October 2026 framework
(<https://cms-live-media.iste.org/iste-seal/ISTE_Seal_Framework_2026_Oct26_vf.pdf>),
the application portal's FAQ
(<https://istesealofalignment.secure-platform.com/site/page/faq>), and the
ISTE Standards for Students (<https://iste.org/standards/iste-standards-for-students>).

**What it asks for:**

- Evidence for every required indicator in the product's category, plus
  chosen optional ones, given as a link to a slide deck: usually one indicator
  per slide with a screenshot, text or short video.
- Five dimensions: user interface and experience, learning design, digital
  pedagogy, accessibility and relevance, assessment and data.
- Evidence of alignment with the ISTE Standards.
- Fees stated in the 2026 FAQ: **$5,000** for the review, then **$1,500 a
  year** for the licence. Review takes about four to six weeks, by outside
  experts. One free resubmission within six months.
- Eligibility: "solutions at a mature stage of product development". The
  portal describes a product as one that can be purchased; whether a free,
  open-source product qualifies is not stated.

**Covered by this branch:**

- [x] A public statement of how player data is stored and used (framework
  indicator 1.10.a): [PRIVACY.md](../PRIVACY.md).
- [x] Interface free of advertising (indicator 1.3): stated and true; see
  RESEARCH.md section 7.
- [x] Learning design evidence: outcomes and alignment, recall and
  reinforcement, instructional customisation (RESEARCH.md, STANDARDS-ALIGNMENT.md).
- [x] A mapping to the ISTE Standards for Students
  ([STANDARDS-ALIGNMENT.md](STANDARDS-ALIGNMENT.md#the-platform-and-the-iste-standards-for-students)).

**Still missing, or likely to fail:**

- [ ] **Indicators that assume an online, account-based product** will not
  apply or will not be met: login and single sign-on (1.2), a teacher's
  student view (1.6), interoperability (1.9), teacher dashboards and class
  data. Braino has no accounts and no class roster by design. Ask ISTE, before
  paying, whether a product with no accounts can be reviewed fairly.
- [ ] The slide deck of evidence, one indicator per slide.
- [ ] Eligibility of a free, open-source hardware product (ask first).
- [ ] The fee.

## Common Sense Privacy Program

**Read:** <https://privacy.commonsense.org/>,
<https://privacy.commonsense.org/resource/privacy-ratings>,
<https://privacy.commonsense.org/resource/evaluation-framework>,
<https://privacy.commonsense.org/resource/privacy-seal> (in part),
<https://commonsenseprivacy.net/privacy-seal-program> and
<https://www.commonsenseprivacy.net/assessment>.

**What it asks for:**

- Common Sense evaluates a product's **privacy policy and terms of use**. A
  product with no privacy policy is rated **Fail**.
- Ratings: **Pass** (meets their minimum: no selling data, no third-party
  marketing, no targeted ads, no third-party tracking, no cross-app tracking,
  no commercial profiling), **Warning**, **Fail**, and the **Privacy Seal**
  for products that pass a longer rubric and agree to ongoing monitoring.
- The home page offers a free privacy policy evaluation. Who may request one,
  what to submit and how long it takes are not stated. No Seal fee is stated.
- The program says it evaluates apps, services and internet-connected
  devices. A device that is offline unless configured is not mentioned.

**Covered by this branch:**

- [x] A clear written privacy policy: [PRIVACY.md](../PRIVACY.md), also at
  `privacy.html` on the site. It states each of the six Pass practices
  explicitly.

**Still missing:**

- [ ] **Terms of use.** Braino has a licence (GPL-3.0-or-later) and no terms
  of use. Decide whether the licence and NOTICE.md are enough, or write a
  short terms page.
- [ ] Requesting the evaluation (the maintainer's decision).

## Hands-on access for reviewers

Every program above reviews a product someone can use. A reviewer does not
need to buy or flash a board.

### On a computer (Linux, or Windows with WSL)

The same firmware builds as a desktop program. It is a test bench rather than
a published product, but every game and screen in it is the same code as on
a board.

```bash
sudo apt install build-essential cmake pkg-config libsdl2-dev libcurl4-openssl-dev
cmake -S host -B build/host -DCMAKE_BUILD_TYPE=Release
cmake --build build/host -j
./build/host/braino
```

Reviewer notes:

- The mouse is a finger. Arrow keys move a selector; Enter presses; Escape
  goes Home.
- The first start asks how the console is to be set up. **Skip setup**, then
  **Skip**, goes straight to the player picker.
- It then starts on the player picker. Choose Guest to try games without saving
  anything, or add a player to see levels kept between visits.
- The administrator's PIN is `0000` unless one was chosen in the setup. It opens Settings and each
  player's game list (Profiles, then Edit, then Games).
- Settings and scores are kept in `~/.local/share/braino`. Delete that folder
  to start again.
- It goes online only if the computer is online and Wi-Fi is set up in
  Braino; see [PRIVACY.md](../PRIVACY.md).

Full details: [README: The Linux build](../README.md#the-linux-build-the-rg40xx-v-and-a-test-bench)
and [host/CLAUDE.md](../host/CLAUDE.md).

### On an Android tablet

An Android build exists for devices from Android 7.0, but it is
**experimental and not published**: there is no APK to download. The
maintainer builds one ([host/android/CLAUDE.md](../host/android/CLAUDE.md))
and can send it to a reviewer.

Reviewer notes:

- Install it with `adb install braino.apk`, or by opening the file on the
  tablet with installs from unknown sources allowed.
- Installing does **not** take over the tablet. Braino runs as an ordinary
  app. Making it the home screen is a separate, deliberate step that a
  reviewer should skip.
- Uninstalling the app removes Braino and everything it stored.
- `TODO(verify)`: confirm the steps above on a current build before sending
  one to a reviewer; the Android build changes faster than this page.

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
