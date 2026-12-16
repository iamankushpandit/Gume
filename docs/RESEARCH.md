# Learning design: the research behind Braino

Braino is an open-source handheld learning console. Every quiz-style game
runs on one shared learning engine, so this page describes that engine
rather than each game: what it does, where in the code it does it, and the
published research that its design draws on.

Read this as a **rationale**, not as evidence that Braino works. Braino is
*designed using* research on how people learn and is *intended to support*
the outcomes that research describes. Nobody has yet measured whether
playing Braino improves learning. That gap is set out in
[Limitations and open questions](#limitations-and-open-questions) at the end,
with an invitation to close it.

Every citation below was checked on 3 December 2026 against the publisher's
record for its DOI. Where a claim could not be checked, it says
`TODO(verify)` instead of guessing.

## The engine in one paragraph

A game with levels is a **course** ([src/engine/Course.h](../src/engine/Course.h)).
Each player has their own level in each course, kept on the device between
visits. Within a level, a **deck** deals every question once, in a new order
each time round, and brings a missed question back a few questions later
until it is answered right. A right answer nudges the player up a **ladder**,
a wrong one pulls them down twice as far, and a run of either moves the level
one step. Every answer gets an immediate sound and colour; a step up is
announced, and a step down happens quietly. Some games also keep a mastery
score for each individual item and draw weak items more often
([src/engine/Progress.h](../src/engine/Progress.h)). Which games each player
sees is chosen by the administrator. Everything runs offline, with no ads and
no accounts.

## 1. Spaced repetition, weighted by mastery

**What Braino does.**

- `Course::QuestionDeck` deals every item of a level once before any
  repeats, starting a new pass in a new order, and holds back the last eighth
  of each pass so the end cannot be counted down to
  ([src/engine/Course.h](../src/engine/Course.h), the `QuestionDeck` class).
- An item answered wrong is put back and comes round again after three
  others (`RETRY_AFTER`), and keeps coming back until it is answered right
  (`QuestionDeck::missed()`). Games call it before the ladder moves, for
  example [src/games/FlagGame.cpp](../src/games/FlagGame.cpp) and
  [src/games/SpanishGame.cpp](../src/games/SpanishGame.cpp).
- Where a level has too many questions to number (Math's larger sums),
  `RecentQuestions` draws at random and refuses any of the last ten
  ([src/engine/RecentQuestions.h](../src/engine/RecentQuestions.h)).
- `Progress` keeps a mastery score for each item, from -6 to +6. A right
  answer adds one and a miss takes two. Items are drawn with a weight of 8
  for one missed heavily, 3 for one never seen and 1 for one well known, so
  known items still come back, just rarely
  ([src/engine/Progress.h](../src/engine/Progress.h),
  [src/engine/Progress.cpp](../src/engine/Progress.cpp), `Progress::weight()`).
  Sign ABC uses it to steer its review questions
  ([src/games/SignGame.cpp](../src/games/SignGame.cpp)).

**The research it draws on.** Spreading practice out over time, rather than
massing it together, improves how much is remembered later. A meta-analysis of
hundreds of experiments found spaced study beat massed study, and that the
best gap grows with how long the material has to be remembered (Cepeda et al.,
2006). A large follow-up study measured that relationship directly over
delays of up to a year (Cepeda et al., 2008). A broad review of study
techniques for learners rates distributed practice among the most useful
(Dunlosky et al., 2013; `TODO(verify): the review's "high utility" rating
for distributed practice and practice testing was not read on the page,
only the abstract`).

**Honest limits.** Braino spaces items *within* a session by the order it
deals them, and the deck starts afresh at each visit; only the level and,
in Sign ABC, each item's mastery score are kept between visits. It does not
schedule reviews by calendar days, as dedicated spaced-repetition systems
do. The spacing research is about gaps measured in days to months, so it
supports the direction of this design more than its exact numbers.

## 2. Retrieval practice

**What Braino does.** Almost every game asks a question and waits for an
answer rather than showing the answer to be read: tap the country for this
flag, the product for 7 x 8, the hand for this letter. The answer is
recalled or recognised, then checked. Some games also run it both ways
round (the Spanish word for the English, and the reverse;
[src/games/SpanishCourse.h](../src/games/SpanishCourse.h)), and Pencil Math
asks for every digit of a written method rather than only the final answer
([src/games/PencilMathCourse.h](../src/games/PencilMathCourse.h)).

**The research it draws on.** Taking a test on material improves later
retention more than studying it again, even when restudying feels more
effective at the time (Roediger & Karpicke, 2006). Meta-analyses confirm a
reliable benefit of practice testing over restudy (Rowland, 2014; Adesope,
Trevisan & Sundararajan, 2017), and Rowland found recall tests gave larger
benefits than recognition tests.

**Honest limits.** Most Braino questions are multiple choice, which is
recognition rather than free recall, and Rowland's meta-analysis found
recognition gives the smaller benefit. Pencil Math, the tracing games and
Circuits ask players to *produce* an answer; the quiz games mostly do not.

## 3. Adaptive difficulty

**What Braino does.** `Course::Ladder` keeps each player's level in each
game. A right answer moves a meter up by one, a wrong answer down by two; at
+6 the player moves up a level and at -6 down one
([src/engine/Course.h](../src/engine/Course.h), `Ladder::answer()`). The
arithmetic means a player answering about two in three correctly stays where
they are, and only the first try at a question counts. The level is stored
per player and read when the game starts
([src/engine/AppRuntimeKeep.cpp](../src/engine/AppRuntimeKeep.cpp),
`courseLevel()` and `setCourseLevel()`). The wrong options in each level are
the mistakes players at that level really make, such as forgetting to carry
([src/games/MathCourse.h](../src/games/MathCourse.h)).

**The research it draws on.** Programmes that require mastery of one unit
before moving to the next had positive effects on exam performance in a
meta-analysis of over a hundred evaluations, with larger effects for weaker
students (Kulik, Kulik & Bangert-Drowns, 1990). Tutoring systems that adapt
at each step have been found nearly as effective as human tutors (VanLehn,
2011). A theoretical analysis of learning algorithms found learning is
fastest when the error rate is about 15% (Wilson et al., 2019); that result
is from models, not from people, and is cited here only as a reason to keep
practice hard enough to make some errors. Conditions that slow apparent
progress but improve long-term learning are called "desirable difficulties"
(Bjork & Bjork, 2020; `TODO(verify): the paper's content was not read,
only its record`).

**Honest limits.** Braino's ladder holds players at roughly two right in
three, which is harder than the 85% figure. Its thresholds were chosen by
design and by watching players, not tuned against data.

## 4. Immediate, low-stakes feedback

**What Braino does.** Every answer gets a sound and a light at once: a
correct cue or a wrong cue through one shared vocabulary of sounds
([src/hal/Sound.h](../src/hal/Sound.h)), and a step up plays a level-up
flourish with the new level's name ([src/games/MathGame.cpp](../src/games/MathGame.cpp)).
Several games explain the answer, right or wrong: Space adds one sentence
saying why, Spanish shows the pair and a line of grammar, Roman takes the
numeral apart, and Circuits says what a circuit that does not work is doing
wrong. A step *down* is never announced: the questions just get easier.
Nothing is lost by a wrong answer beyond the ladder's meter.

**The research it draws on.** Feedback is among the strongest influences on
achievement, but whether it helps depends on what it says and how it is
given (Hattie & Timperley, 2007). A later meta-analysis of 435 studies found
a medium average effect that was larger when feedback carried more
information (Wisniewski, Zierer & Hattie, 2020). A review of formative
feedback recommends that it be non-evaluative, supportive, timely and
specific (Shute, 2008). In a classroom survey, most students said regular
low-stakes retrieval practice made them less nervous about tests (Agarwal et
al., 2014); that is self-report, not a measured change.

**Honest limits.** Most games say only right or wrong. The explanations
exist in some games, not all.

## 5. Administrator curation of which games each player sees

**What Braino does.** The administrator, behind a PIN, chooses which games
appear on each player's home screen. The choice is kept per player and keyed
by the game's id ([src/hal/GameVisibility.h](../src/hal/GameVisibility.h),
`Board::setGameVisibleFor()` in [src/hal/Board.h](../src/hal/Board.h)), and
only the administrator may change it
([src/games/ProfileApp.cpp](../src/games/ProfileApp.cpp)).

**The research it draws on.** For novices, guided instruction is more
effective than leaving learners to find their own way (Kirschner, Sweller &
Clark, 2006; Mayer, 2004). Too much irrelevant material competes with what is
being learned: adding interesting but irrelevant details reduced learning in
a meta-analysis of the "seductive details" effect (Rey, 2012).

**Honest limits.** That research is about how a lesson is taught, not about
choosing which games are on a menu. It supports the general idea that an
educator narrowing what a learner faces can help; it does not test this
feature.

## 6. Player profiles and separate progress

**What Braino does.** Each player has a profile. Scores, levels, item
mastery, practice history and the game list are all stored per profile, so
one player's answers never move another's level
([src/hal/Board.h](../src/hal/Board.h), profile-scoped storage;
[src/engine/PracticeLog.h](../src/engine/PracticeLog.h)). A Guest profile
stores nothing.

**The research it draws on.** Individualising practice to each learner's
estimated knowledge is the basis of knowledge tracing in intelligent tutors
(Corbett & Anderson, 1994; `TODO(verify): summary of the paper's method
from its title and general knowledge, abstract not read`). One-to-one
tutoring has long been held up as the benchmark that group instruction
falls short of (Bloom, 1984), though later work found its advantage smaller
than Bloom's figure (VanLehn, 2011).

**Honest limits.** Braino's model of a player is coarse: one level per game,
and in a few games one score per item. It is not a probabilistic model of
each skill.

## 7. Offline, ad-free and distraction-free

**What Braino does.** The device has no web browser, no app store, no
advertising, no in-game purchases, no accounts and no notifications from
outside. It works with no network at all. A single game fills the screen; the
only interruptions are the device's own notices, such as a low battery
([PRIVACY.md](../PRIVACY.md), [docs/DATA-FLOWS.md](DATA-FLOWS.md)).

**The research it draws on.** A review of the learning science behind apps
argues that an app is educational when it gets learners active, engaged
rather than distracted, making meaning, and interacting socially, in pursuit
of a learning goal (Hirsh-Pasek et al., 2015). Irrelevant material competes
with learning (Rey, 2012).

**Honest limits.** This research does not show that a device with no
distractions produces more learning than one with some. It argues against
including them.

## 8. Play across devices

**What Braino does.** Two to four consoles in the same room can play one game
together over Bluetooth: Chess, Go, Backgammon, Ludo, Sea Battle and others.
It is opt-in, carries no names, and every move is checked on the receiving
console ([src/engine/NearbyPlay.h](../src/engine/NearbyPlay.h),
[docs/BLE_BEACON_SPEC.md](BLE_BEACON_SPEC.md)). Most board games can also be
played by two people passing one console.

**The research it draws on.** A meta-analysis of 148 studies found cooperative
goal structures were associated with higher achievement and better peer
relationships than competitive or individualistic ones (Roseth, Johnson &
Johnson, 2008). Social interaction is one of the four pillars in Hirsh-Pasek
et al. (2015).

**Honest limits.** The games played across consoles are almost all
*competitive* board games, not cooperative ones, so the cooperative-learning
research supports the social setting more than these particular games.

## Games as a medium

Across studies, digital games improved learning compared with non-game
instruction, and well-designed games more so (Clark, Tanner-Smith &
Killingsworth, 2016). A meta-analysis of serious games found gains in
learning and retention, but not that the games were more motivating
(Wouters et al., 2013). Both make the same point Braino tries to follow:
the design of the game matters, not the fact that it is a game.

## Worked examples

Each example names the game's learning objective and which parts of the
engine it uses. The full list of games and what each one builds is in the
[README](../README.md#the-games); intended standards are in
[STANDARDS-ALIGNMENT.md](STANDARDS-ALIGNMENT.md).

| Game | Learning objective | Engine features used |
|---|---|---|
| **Spanish** (vocabulary) | Learn first Spanish words with their article, both ways round | Course ladder and per-player level; deck with missed words brought back; retrieval in both directions; feedback showing the pair and a line of grammar. Wrong options come from the same topic ([src/games/SpanishCourse.h](../src/games/SpanishCourse.h)) |
| **Flags** (geography) | Recognise countries' flags, continent by continent, then capitals | Course ladder; deck with missed flags returned after three others; flags that look alike at this size never offered together ([src/games/FlagCourse.h](../src/games/FlagCourse.h), [src/games/FlagGame.cpp](../src/games/FlagGame.cpp)) |
| **Math** (arithmetic) | Fluent adding and taking away, then carrying, borrowing and missing numbers, with word problems | Course ladder across levels; deck on the small levels and `RecentQuestions` on the large ones; wrong options built from real errors such as a forgotten carry; level-up feedback ([src/games/MathCourse.h](../src/games/MathCourse.h), [src/games/MathGame.cpp](../src/games/MathGame.cpp)) |
| **Odd One** (reasoning) | Find the attribute that does not fit, then hold on to it while other attributes vary | Course ladder; each level adds a distracting attribute, a form of increasing difficulty ([src/games/OddOneCourse.h](../src/games/OddOneCourse.h)) |
| **Sign ABC** (language) | The ASL hand alphabet, taught before it is tested | Teach-then-quiz lessons; per-item mastery (`Progress`) steering review towards missed hands; wrong options drawn from hands already shown ([src/games/SignGame.cpp](../src/games/SignGame.cpp)) |
| **Chess** (logic, social) | Legal moves and planning ahead, against a person or the computer | No course; shows every legal move, which is guidance rather than correction; can be played on two consoles in the room |

## Limitations and open questions

- **No efficacy study.** Nobody has measured whether playing Braino improves
  learning, retention or any outcome. Everything on this page is a rationale
  for the design, not evidence that it works.
- **No outcome data, by design.** Braino collects nothing and sends nothing
  ([PRIVACY.md](../PRIVACY.md)). A study would have to gather its own data,
  with consent, from outside the device: for example tests before and after,
  or reading the on-device Scores and Practice screens with the
  administrator.
- **Parameters are design choices.** The ladder's thresholds, the retry gap
  and the mastery weights were chosen by reasoning and by watching players
  play, not fitted to data.
- **Short-term spacing.** The spacing in Braino is within a session; the
  research's strongest effects are over days and weeks.
- **Mostly recognition.** Most questions are multiple choice.

**An invitation.** If you are an educator or a researcher and would like to
run a study, a classroom pilot or a design review, please
[open an issue](https://github.com/iamankushpandit/Gume/issues) or
[start a discussion](https://github.com/iamankushpandit/Gume/discussions).
The firmware is free, the source is open, and a reviewer can try it on a PC
without any hardware ([CERTIFICATION.md](CERTIFICATION.md#hands-on-access-for-reviewers)).

## References

Every DOI below resolved, and its authors, year, title, journal, volume and
pages were matched against the publisher's deposited record on 3 December
2026. Titles are given as the publisher deposited them.

- Adesope, O. O., Trevisan, D. A., & Sundararajan, N. (2017). Rethinking the use of tests: A meta-analysis of practice testing. *Review of Educational Research, 87*(3), 659–701. <https://doi.org/10.3102/0034654316689306>
- Agarwal, P. K., D'Antonio, L., Roediger, H. L., III, McDermott, K. B., & McDaniel, M. A. (2014). Classroom-based programs of retrieval practice reduce middle school and high school students' test anxiety. *Journal of Applied Research in Memory and Cognition, 3*(3), 131–139. <https://doi.org/10.1016/j.jarmac.2014.07.002>
- Bjork, R. A., & Bjork, E. L. (2020). Desirable difficulties in theory and practice. *Journal of Applied Research in Memory and Cognition, 9*(4), 475–479. <https://doi.org/10.1016/j.jarmac.2020.09.003>
- Bloom, B. S. (1984). The 2 sigma problem: The search for methods of group instruction as effective as one-to-one tutoring. *Educational Researcher, 13*(6), 4–16. <https://doi.org/10.3102/0013189X013006004>
- Brunmair, M., & Richter, T. (2019). Similarity matters: A meta-analysis of interleaved learning and its moderators. *Psychological Bulletin, 145*(11), 1029–1052. <https://doi.org/10.1037/bul0000209>
- Cepeda, N. J., Pashler, H., Vul, E., Wixted, J. T., & Rohrer, D. (2006). Distributed practice in verbal recall tasks: A review and quantitative synthesis. *Psychological Bulletin, 132*(3), 354–380. <https://doi.org/10.1037/0033-2909.132.3.354>
- Cepeda, N. J., Vul, E., Rohrer, D., Wixted, J. T., & Pashler, H. (2008). Spacing effects in learning. *Psychological Science, 19*(11), 1095–1102. <https://doi.org/10.1111/j.1467-9280.2008.02209.x>
- Clark, D. B., Tanner-Smith, E. E., & Killingsworth, S. S. (2016). Digital games, design, and learning. *Review of Educational Research, 86*(1), 79–122. <https://doi.org/10.3102/0034654315582065>
- Corbett, A. T., & Anderson, J. R. (1994). Knowledge tracing: Modeling the acquisition of procedural knowledge. *User Modeling and User-Adapted Interaction, 4*(4), 253–278. <https://doi.org/10.1007/BF01099821> (some indexes give 1995; volume 4 spans both years)
- Dunlosky, J., Rawson, K. A., Marsh, E. J., Nathan, M. J., & Willingham, D. T. (2013). Improving students' learning with effective learning techniques. *Psychological Science in the Public Interest, 14*(1), 4–58. <https://doi.org/10.1177/1529100612453266>
- Hattie, J., & Timperley, H. (2007). The power of feedback. *Review of Educational Research, 77*(1), 81–112. <https://doi.org/10.3102/003465430298487>
- Hirsh-Pasek, K., Zosh, J. M., Golinkoff, R. M., Gray, J. H., Robb, M. B., & Kaufman, J. (2015). Putting education in "educational" apps. *Psychological Science in the Public Interest, 16*(1), 3–34. <https://doi.org/10.1177/1529100615569721>
- Kirschner, P. A., Sweller, J., & Clark, R. E. (2006). Why minimal guidance during instruction does not work: An analysis of the failure of constructivist, discovery, problem-based, experiential, and inquiry-based teaching. *Educational Psychologist, 41*(2), 75–86. <https://doi.org/10.1207/s15326985ep4102_1>
- Kulik, C.-L. C., Kulik, J. A., & Bangert-Drowns, R. L. (1990). Effectiveness of mastery learning programs: A meta-analysis. *Review of Educational Research, 60*(2), 265–299. <https://doi.org/10.3102/00346543060002265>
- Mayer, R. E. (2004). Should there be a three-strikes rule against pure discovery learning? The case for guided methods of instruction. *American Psychologist, 59*(1), 14–19. <https://doi.org/10.1037/0003-066X.59.1.14>
- Rey, G. D. (2012). A review of research and a meta-analysis of the seductive detail effect. *Educational Research Review, 7*(3), 216–237. <https://doi.org/10.1016/j.edurev.2012.05.003>
- Roediger, H. L., III, & Karpicke, J. D. (2006). Test-enhanced learning. *Psychological Science, 17*(3), 249–255. <https://doi.org/10.1111/j.1467-9280.2006.01693.x>
- Rohrer, D., & Taylor, K. (2007). The shuffling of mathematics problems improves learning. *Instructional Science, 35*(6), 481–498. <https://doi.org/10.1007/s11251-007-9015-8>
- Roseth, C. J., Johnson, D. W., & Johnson, R. T. (2008). Promoting early adolescents' achievement and peer relationships: The effects of cooperative, competitive, and individualistic goal structures. *Psychological Bulletin, 134*(2), 223–246. <https://doi.org/10.1037/0033-2909.134.2.223>
- Rowland, C. A. (2014). The effect of testing versus restudy on retention: A meta-analytic review of the testing effect. *Psychological Bulletin, 140*(6), 1432–1463. <https://doi.org/10.1037/a0037559>
- Shute, V. J. (2008). Focus on formative feedback. *Review of Educational Research, 78*(1), 153–189. <https://doi.org/10.3102/0034654307313795>
- VanLehn, K. (2011). The relative effectiveness of human tutoring, intelligent tutoring systems, and other tutoring systems. *Educational Psychologist, 46*(4), 197–221. <https://doi.org/10.1080/00461520.2011.611369>
- Wilson, R. C., Shenhav, A., Straccia, M., & Cohen, J. D. (2019). The Eighty Five Percent Rule for optimal learning. *Nature Communications, 10*, 4646. <https://doi.org/10.1038/s41467-019-12552-4>
- Wisniewski, B., Zierer, K., & Hattie, J. (2020). The power of feedback revisited: A meta-analysis of educational feedback research. *Frontiers in Psychology, 10*, 3087. <https://doi.org/10.3389/fpsyg.2019.03087>
- Wouters, P., van Nimwegen, C., van Oostendorp, H., & van der Spek, E. D. (2013). A meta-analysis of the cognitive and motivational effects of serious games. *Journal of Educational Psychology, 105*(2), 249–265. <https://doi.org/10.1037/a0031311>

### A note on interleaving

Interleaving, mixing problem types rather than practising one type at a
time, improved later test scores in a classroom-style study of maths problems
(Rohrer & Taylor, 2007), but a meta-analysis found the effect depends heavily
on the material and reverses for some, such as word lists (Brunmair & Richter,
2019). Braino mixes question types in its final "all of them mixed" levels.
It does not claim more than that.

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
