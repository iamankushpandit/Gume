# Braino! Game Maker

Make a small game for the [Braino!](https://github.com/iamankushpandit/Gume)
console by talking about it. An adult runs it; a young player gives the
ideas. Everything runs on your own computer: what is said and what is made
does not leave it.

```
npx braino-game-maker
```

The first start puts the maker in a folder of its own and downloads a Python
for it, checked against its checksum. Then it works without the internet. Its page
offers the adult the programs it hears and speaks with (about 290 MB), and
fetches them only when that button is pressed.

| | |
|---|---|
| `npx braino-game-maker` | install or update it, then open it |
| `npx braino-game-maker --no-start` | install or update it only |
| `npx braino-game-maker where` | print the folder it is in |
| `npx braino-game-maker uninstall` | remove it; the games you made stay |
| `npx braino-game-maker uninstall --everything` | remove those too |

It needs Node.js 18 or newer, on Windows (x64) or on Linux with glibc (x64 or
ARM64). It is installed in `%LOCALAPPDATA%\braino-game-maker-npm` or
`~/.local/share/braino-game-maker-npm`; `BRAINO_GAME_MAKER_HOME` names another.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
