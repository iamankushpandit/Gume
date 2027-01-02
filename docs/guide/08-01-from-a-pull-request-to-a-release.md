# Checks and releases, page 1 of 3

[&larr; Back](08-releases.md) &middot; [Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](08-02-what-runs-on-every-pull-request.md)

<!-- page -->

## How a change is checked and a release is made

Everything runs in GitHub Actions, on a clean runner, from the commit itself.
Nothing is built on a maintainer's machine and uploaded.

The whole way, from a pull request to a release:

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 14, "rankSpacing": 20, "padding": 9, "wrappingWidth": 260, "subGraphTitleMargin": {"top": 0, "bottom": 6}}}}%%
flowchart TB
  accTitle: How a change is checked and a release is made
  accDescr: From a pull request into dev, through its checks, to main, and from a version tag to what is published. The text below the chart says the same in words.

  pr(["A pull request into <b>dev</b>"])
  first["First: the repository's<br/>rules, and which jobs<br/>the change needs"]
  subgraph together["Then, at the same time"]
    direction TB
    boards["Boards built, each<br/>started in an<br/>emulator, and every<br/>screen opened there"]
    pc["PC program: every<br/>screen opened,<br/>without and with<br/>card games"]
    host["Every host test"]
    android["Android compiled"]
    games["Card games built"]
    update["Raspberry Pi update<br/>tried on made-up<br/>cards"]
    pi["Raspberry Pi images<br/>built, and started<br/>in an emulator"]
    rg["RG40XX V image<br/>built, not started"]
    boards ~~~ host ~~~ games ~~~ pi
    pc ~~~ android ~~~ update ~~~ rg
  end
  verify["<b>verify</b>: did it all pass?<br/>The dashed boxes run on<br/>their own, for a change<br/>to the platform, and it<br/>does not wait for them"]
  dev(["<b>dev</b>: checked again,<br/>with every board"])
  hand["By hand, on real devices:<br/>touch, sound, radios,<br/>the RG40XX V's start"]
  prmain(["A pull request into <b>main</b>:<br/>the same checks"])
  main(["<b>main</b>: the website is<br/>built from it alone"])
  tag(["A version tag"])
  again["All of it again from the<br/>tag, dashed boxes too"]
  publish["Everything passed:<br/>one job publishes"]
  images["1. the card images"]
  release["2. the release, with<br/>every board's firmware"]
  site["3. the website"]
  pr --> first --> together --> verify --> dev --> hand --> prmain --> main
  main --> tag --> again --> publish --> images --> release --> site

  classDef branch fill:#0969da,stroke:#0969da,color:#ffffff
  classDef gate fill:#1a7f37,stroke:#1a7f37,color:#ffffff
  classDef person fill:#9a6700,stroke:#9a6700,color:#ffffff
  classDef dashed stroke-dasharray:6 4,stroke-width:2px
  classDef frame fill:none,stroke:#848d97
  class pr,dev,prmain,main,tag branch
  class verify,publish gate
  class hand person
  class pi,rg dashed
  class together frame
```

GitHub keeps the toolchains, the compiled objects and the RG40XX V's finished
operating system between runs, so a run need not start from nothing. A pull
request that changes only documents builds no board.

**On every pull request**

- **The repository's own rules.** Every `tools/check_*.py` runs, found by
  name, so a new rule is enforced from the commit that adds it: the docs
  against the firmware (version, game count, build figures, screenshots, the
  site), every file's licence notice, the closed list of what leaves the
  device, no hardware address or public IP anywhere in the tree, theme
  contrast, translations, the frame and memory rules, the game catalogue.
- **The repository's About box against `.github/about.json`.** The file is
  changed in a pull request and the live box by the maintainer when the
  change is released, so on a pull request, a push to `dev` or a manual run
  a difference is a notice carrying the `gh repo edit` command that fixes
  it. On a push to `main` or a `v*` tag it fails.
- **Every board the change reaches**, each in its own job in parallel, named
  after the board. Which environments exist is read from `platformio.ini` by
  `tools/envs.py`; no workflow keeps a list. A change to a tool or a workflow
  that one of the checks below runs starts that check as well, so none is
  skipped over a change to itself (`tools/check_ci_inputs.py`).

<!-- /page -->

---

[&larr; Back](08-releases.md) &middot; [Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](08-02-what-runs-on-every-pull-request.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
