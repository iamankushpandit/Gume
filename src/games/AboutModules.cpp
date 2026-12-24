// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AboutApp.h"

/* About's modules page: which of the clip-on modules this console has on, and
 * what each one gives it. Read from the module table at render time -- the
 * same rule as the game list and the radio page, because the owner who
 * unclipped the keyboard yesterday is exactly who a typed-in list would lie
 * to. Present and absent alike, so the page also says what could be added.
 *
 * Each module is a block of the page's flow (AboutPages.h), so a table longer
 * than the panel holds, or a language whose lines stand taller, goes on to a
 * second screen of the page rather than past its foot.
 *
 * Built only where GUME_HAS_ATTAKY_MODULES is set; elsewhere the page does not
 * exist (MODULE_PAGES is 0). */

#if GUME_HAS_ATTAKY_MODULES
#include "hal/modules/Modules.h"
#include "ui/Lang.h"

using Lang::tr;

void AboutApp::renderModules(Flow& f) {
    f.heading(tr("Modules"));
    f.para(tr("What is clipped on, checked at start-up."), Ui::muted(), 10, Ui::Type::Caption);
    for (uint8_t i = 0; i < Modules::count(); ++i) {
        char state[64];
        Modules::describe(i, state, sizeof(state));
        char line[96];
        snprintf(line, sizeof(line), "%s: %s", tr(Modules::driver(i).name), state);
        f.para(line, Modules::present(i) ? Ui::text() : Ui::muted(), i == 0 ? 12 : 6, Ui::Type::Caption);
    }
}

#endif  /* GUME_HAS_ATTAKY_MODULES */
