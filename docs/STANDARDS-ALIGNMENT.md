# Standards alignment (self-assessed, intended)

> **Self-assessed, intended alignment.** Nobody outside this project has
> reviewed this mapping. It says which published standard each game is
> *intended to support*, not that playing the game meets that standard or has
> been shown to. No game here has been evaluated against any standard by a
> third party, and none is certified or endorsed by the bodies that publish
> them.

This page lists every game with its subject area, the learning objective it
is designed around, and a *candidate* mapping to:

- **Common Core State Standards** for Mathematics and for English Language
  Arts (CCSS),
- the **Next Generation Science Standards** (NGSS),
- the **C3 Framework** for social studies,
- and, for the platform as a whole, the **ISTE Standards for Students**.

## How the codes were checked

Every code below was read on the publisher's own page on 3 December 2026,
and the codes for Crossword, Botany, Human Body and Animals on 23 December
2026:

- Common Core Mathematics, content standards by grade and domain, and the
  Standards for Mathematical Practice:
  [thecorestandards.org/Math](https://www.thecorestandards.org/Math/).
- Common Core English Language Arts, Language and Reading Foundations:
  [thecorestandards.org/ELA-Literacy](https://www.thecorestandards.org/ELA-Literacy/).
- NGSS performance expectations:
  [nextgenscience.org](https://www.nextgenscience.org/).
- The C3 Framework, revised edition:
  [socialstudies.org (PDF)](https://www.socialstudies.org/sites/default/files/c3/c3-framework-for-social-studies-rev0617.pdf).

Codes are written in short form: `2.NBT.A.2` is Common Core's
`CCSS.Math.Content.2.NBT.A.2`, and `L.K.1.a` is `CCSS.ELA-Literacy.L.K.1.a`.
`MP1` is Mathematical Practice 1. Where no published standard fits, the row
says so rather than stretching one. A code marked `TODO(verify)` was not
checked and must not be quoted until it is.

The list of games is not restated as a number here: the
[README's game tables](../docs/guide/02-01-what-each-game-is-and-what-it-builds.md#the-games) and the app registry
([src/engine/AppRegistry.cpp](../src/engine/AppRegistry.cpp)) are the source
of truth, and a game added there needs a row added here.

## Numbers and early maths

| Game | Subject | Intended learning objective | Candidate standards |
|---|---|---|---|
| Counting | Maths | Count a set one-to-one, see small quantities at a glance, read tens and ones, skip-count | `K.CC.A.1`, `K.CC.B.4`, `K.CC.B.5`, `1.NBT.B.2`, `2.NBT.A.2` |
| Fingers | Maths | Recognise and show numbers to ten on two hands; partners of ten; counting on and back | `K.CC.B.5`, `K.OA.A.4`, `1.OA.C.5` |
| Shape Arith | Maths | Add and take away with countable objects, through zero and across ten | `K.OA.A.1`, `K.OA.A.2`, `1.OA.C.6` |
| Number Line | Maths | Model adding and taking away as movement; bridge through ten; round; negative numbers | `1.OA.C.5`, `2.MD.B.6`, `3.NBT.A.1`, `6.NS.C.6` |
| Math | Maths | Fluent addition and subtraction facts, carrying and borrowing, missing numbers, word problems | `1.OA.C.6`, `1.OA.D.8`, `2.OA.A.1`, `2.OA.B.2`, `2.NBT.B.5`, `2.NBT.B.7` |
| Multiply | Maths | Fluent multiplication facts; division as the inverse; missing factors | `3.OA.A.4`, `3.OA.B.6`, `3.OA.C.7` |
| Fractions | Maths | Connect a written fraction to an amount; compare, find equivalents, add like denominators | `1.G.A.3`, `3.NF.A.1`, `3.NF.A.3`, `4.NF.A.1`, `4.NF.A.2`, `4.NF.B.3` |
| Money | Maths | Recognise coin and note values; count amounts and give change | `2.MD.C.8` (US dollar only; the other currencies have no Common Core equivalent) |
| Percent | Maths | Percent as part of a whole; percent of a number | `6.RP.A.3.c` |
| Sorting | Maths | Order whole numbers, negatives, decimals and fractions by size | `2.NBT.A.4`, `4.NBT.A.2`, `4.NF.A.2`, `4.NF.C.7`, `6.NS.C.7` |
| Roman | Maths | Read and write Roman numerals; contrast with place value | None in Common Core; supports place value (`2.NBT.A.1`) only by contrast |
| Pencil Math | Maths | Written column methods for adding, taking away, multiplying and dividing | `2.NBT.B.7`, `4.NBT.B.4`, `4.NBT.B.5`, `4.NBT.B.6`, `5.NBT.B.5` |

## World knowledge

| Game | Subject | Intended learning objective | Candidate standards |
|---|---|---|---|
| Flags | Geography | Recognise countries' flags and their capitals, continent by continent | C3 has no indicator on flags or national symbols. Place identification: `D2.Geo.2.K-2`, `D2.Geo.3.3-5` (loose fit) |
| US States | Geography | Name each state's capital and postal code | `D2.Geo.3.3-5` (loose fit) |
| State Flags | Geography | Recognise state flags and capitals | As Flags: no symbols indicator in C3 |
| State Maps | Geography | Recognise states by their outline | `D2.Geo.2.3-5`, `D2.Geo.3.3-5` |
| Calendar | Maths / everyday | Days and months as cycles; days in a month and a year | None found in Common Core |
| Time | Maths | Read an analogue clock; say the time in words and 24-hour form; elapsed time | `1.MD.B.3`, `2.MD.C.7`, `3.MD.A.1` |
| Space | Science | The Sun, Moon and planets; patterns of day, year and seasons; scale of the solar system | `1-ESS1-1`, `1-ESS1-2`, `5-ESS1-1`, `5-ESS1-2`, `MS-ESS1-1`, `MS-ESS1-3`. Its levels on the layers of the atmosphere match no NGSS performance expectation |
| Spanish | World language | First Spanish vocabulary, with articles, both ways round | Outside CCSS, NGSS and C3. `TODO(verify): ACTFL World-Readiness Standards mapping, not checked` |
| Elements | Science | Find elements on the periodic table; names, symbols, states, groups | `5-PS1-1` (matter is made of particles), `MS-PS1-1` (loose fit; the game teaches the table, not molecular models) |
| Botany | Science | Parts of a plant and what each does; what plants need; seeds, pollen and life cycles; making food from light; food chains | `K-LS1-1`, `2-LS2-1`, `2-LS2-2`, `3-LS1-1`, `4-LS1-1`, `5-LS1-1`, `5-LS2-1`, `MS-LS1-4`, `MS-LS1-6` (a loose fit: the game explains photosynthesis in simple words and does not ask a player to model it). Its levels on plant groups and on plants in our lives match no NGSS performance expectation |
| Human Body | Science | The senses; where the organs and the main bones are and what they do; muscles, joints, breathing, the heart and digestion; how the brain and nerves carry a message; staying healthy | `K-LS1-1`, `4-LS1-1`, `4-LS1-2`, `MS-LS1-3`, `MS-LS1-8`. Naming organs and bones matches no NGSS performance expectation, and staying healthy is health education, outside CCSS, NGSS and C3 |
| Body Systems | Science | What each system of the body does; the ways air, blood, food, water and a message go, step by step; which systems work together to run, eat, keep cool or fight a germ | `4-LS1-1`, `4-LS1-2`, `MS-LS1-3`, `MS-LS1-8`. Hormones match no NGSS performance expectation by name |
| Animals | Science | The animal groups; babies and parents; body parts and their jobs; what animals eat and where they live; camouflage, migration and hibernation; food chains, life cycles; endangered animals | `K-LS1-1`, `K-ESS3-1`, `1-LS1-2`, `1-LS3-1`, `2-LS4-1`, `3-LS1-1`, `3-LS2-1`, `3-LS4-3`, `4-LS1-1`, `4-LS1-2`, `5-LS2-1`, `5-ESS3-1` (loose fit, for keeping animals safe). Sorting animals into groups matches no NGSS performance expectation |
| Circuits | Science | Closed loops, conductors and insulators, series and parallel, Ohm's law | `4-PS3-2`, `4-PS3-4`, `2-PS1-1` (conductors as a property of materials). No NGSS expectation covers series and parallel circuits or Ohm's law |
| Piano | Music | Name the notes of one octave and play freely | Outside CCSS, NGSS and C3 |
| Chess | Logic | Plan, reason about legal moves, think ahead | `MP1`, `MP7` |
| Sea Battle | Logic | Deduce a hidden position from hits and misses | `MP1`, `MP2` |
| Likho | Handwriting, world language | Form the letters, vowel signs and first words of Hindi, stroke by stroke | Common Core does not include writing Hindi |
| Cursive | Handwriting | Form joined-up letters and words with correct stroke order | Common Core does not include cursive handwriting |
| Ludo | Maths / logic | Count on; weigh risk in moves | `K.CC.A.2`, `MP1` |
| Backgammon | Maths / logic | Add dice; choose between moves under the rules | `1.OA.C.6`, `MP1` |
| Mirabble | Literacy / maths | Spell words; add tile scores | `L.2.2.d`, `2.NBT.B.5` |
| Go | Logic | Reason about territory and liberties | `MP1`, `MP7` |
| Mancala | Maths / logic | Count on to predict where a move ends | `K.CC.A.2`, `MP1` |
| Vepoly | Maths | Keep a running money total; weigh cost against future gain | `2.NBT.B.5`, `MP1` |
| Sign ABC | Language | The American Sign Language hand alphabet | Outside CCSS, NGSS and C3 |

## Logic, memory and attention

| Game | Subject | Intended learning objective | Candidate standards |
|---|---|---|---|
| Cinnamon | Attention | Hold and repeat a sequence, forwards and backwards | No content standard; a general cognitive skill |
| Memory | Attention | Visual working memory; match related pairs | No content standard |
| Odd One | Reasoning | Find the attribute that does not fit while others vary | `1.G.A.1` (defining against non-defining attributes, for its shape levels), `MP7` |
| Mix Bag | Reasoning | The quizzes' own questions, mixed, each at the player's level in its quiz | Those of the quiz each question comes from |
| Shapes | Maths | Name shapes in any orientation; count sides; concave and convex | `K.G.A.2`, `K.G.B.4`, `1.G.A.1`, `2.G.A.1` |
| Color Mix | Art / science | Predict colour mixes, in paint and in light | Outside CCSS; no NGSS expectation on colour mixing |
| Microku | Logic | Constraint reasoning on small grids | `MP1`, `MP7` |
| Slide | Logic | Plan several moves ahead | `MP1` |
| Maze | Motor / planning | Fine motor control and route planning | No content standard |
| Whack | Attention | Reaction time and visual scanning | No content standard |
| Tic-Tac-Toe | Logic | Take turns and block | `MP1` |
| Trace | Handwriting | Form printed letters, digits and words with correct strokes | `L.K.1.a`, `L.1.1.a`, `RF.K.1.d` |
| GRE Words | Vocabulary | Advanced vocabulary: meaning, use in context, look-alikes | `L.11-12.4`, `L.11-12.6` |
| Crossword | Literacy | Read a short clue and spell its answer from a few letters, with crossing letters as a check | `L.K.2.d`, `L.1.2.d`, `L.1.5.b` (each clue defines a word by its kind and one feature: "A pet that barks."), `RF.1.4` |
| Word Search | Literacy | Scan for known words; read words in every direction | `L.2.2.d` (loose fit) |
| Dice | Maths | A randomiser for board games | `7.SP.C.5`, `7.SP.C.6` (only as a prompt for discussion; the game teaches nothing on its own) |
| Coin Flip | Maths | Fair choice; best-of-n is not one toss | `7.SP.C.5`, `7.SP.C.7` (as above) |
| Mosaic | Maths / logic | Plan a turn ahead; weigh a sure score against a later one | `MP1` |

## The platform and the ISTE Standards for Students

The ISTE Standards for Students describe what a learner does with
technology, so they fit the platform as a whole better than any one game.
This is the same kind of self-assessment as the tables above, with the same
caveat: it says what the design is *intended* to support. Standard names
and indicator numbers were read on ISTE's own page; see
[CERTIFICATION.md](CERTIFICATION.md#iste-seal) for the link and the date.

| ISTE Standard for Students | Where Braino is intended to support it | Where it does not |
|---|---|---|
| **1.1 Empowered Learner** | `1.1.b` Customized Learning Environments: each player has their own level in each course, and Practice lets a player pick any level and repeat it ([src/engine/Course.h](../src/engine/Course.h), [src/engine/PracticeLog.h](../src/engine/PracticeLog.h)). `1.1.c` Feedback to Improve Practice: every answer is marked at once, and missed questions come back | `1.1.a` Learning Goals: players do not set goals or reflect on them |
| **1.3 Knowledge Constructor** | `1.3.d` Explore Real-World Issues, loosely: Circuits, where a circuit is built and its behaviour observed rather than picked from a list | `1.3.a`–`1.3.c`: Braino does not teach research or evaluating sources, and has no web access |
| **1.5 Computational Thinker** | `1.5.c` Decompose Problems and `1.5.d` Algorithmic Thinking: Pencil Math's step-by-step written methods, Circuits' debugging of a circuit that does not work, and planning in Microku, Slide, Chess and Go | No programming activity; nothing on data sets (`1.5.b`) |
| **1.7 Global Collaborator** (partly) | `1.7.c` Project Teams, loosely: two to four consoles in the same room can play one game together ([src/engine/NearbyPlay.h](../src/engine/NearbyPlay.h)) | Play is local only, by design: there is no online play with anybody outside the room |
| **1.2 Digital Citizen** (indirectly) | `1.2.d` Digital Privacy is modelled rather than taught: the device collects nothing ([PRIVACY.md](../PRIVACY.md)) | Nothing in the games teaches digital citizenship |

Indicator codes and names were read on
[ISTE's Standards for Students page](https://iste.org/standards/iste-standards-for-students)
on 3 December 2026. Quote the indicator's full text from that page, not the
paraphrases here, in any application.

## Gaps worth knowing

- Several games map to no content standard at all, and that is stated
  rather than filled. They are there for attention, motor practice or play.
- A standard listed here is the *nearest published fit*. A game covers some
  of a standard's content, rarely all of it, and none has been checked by a
  teacher or a reviewer against the standard's full text.
- No standard is mapped for a grade a player must be in. Braino has no idea
  of age or grade: a player's level moves with their answers.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
