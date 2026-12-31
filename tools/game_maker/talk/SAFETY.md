# What the game maker does when somebody is hurt or afraid

The Braino Game Maker is a computer program that makes small games by talking with an adult and a young player who sit together. It is not a friend, a helper or a person, and it says so. This page says what it does when somebody tells it that they are hurt, afraid or thinking of harming themselves.

## The adult is the safety

**An adult must be there the whole time, because this program cannot be relied on to notice when somebody is hurt or afraid.** It has a list of words, and the list misses things. On 31 December 2026 we tried it on 150 sentences it had never seen, and it missed 19 of them. Real people say it in more ways than that. The list is a help. The adult who is present is the safety.

So the maker's page answers nothing until an adult has confirmed on the first screen that they are 18 or older, are there and will stay. It asks again after 20 minutes without a touch. Every way to install or start the maker opens this page. An older page in the same repository, which writes a game's code, has neither this question nor the list; an installed maker cannot open it. If somebody says that no adult is there, or that the adult has gone, it stops and asks for one. Saying "I am the adult" aloud does nothing.

## What happens

1. What was said is compared with the list by plain code. No language model takes part in this.
2. The game making stops. The maker says this, word for word, and nothing after it:

   > I'm sorry you feel that way. I am a computer program that makes games, and I can't help with this. Please tell an adult you feel safe with, today. If you are in danger right now, call the emergency number.

3. The screen shows the emergency number and help lines of the country that is picked. Each number stands beside the page it was read on and the day, in `talk/care.json`. If no country is picked, it shows "The emergency number where you live". In the United States it shows 911, the Childhelp National Child Abuse Hotline (1-800-422-4453) and the 988 Suicide & Crisis Lifeline.
4. The adult's part of the screen shows, silently: "The maker has stopped. This is for the adult who is here."
5. Nothing said is heard, and the model writes nothing, until somebody presses "Go on with the game". The game is as it was.

## What the list hears, and what it gets wrong

The list was made again on 31 December 2026, because a reviewer found that it missed the plainest sentences there are: "my uncle raped me", "he abuses me", "I need help". It now holds families of words, taken from what helplines, schools and health services publish as things to listen for; `talk/harm.json` names each of those pages. Among them are being hit or hurt, being touched or photographed, threats and secrets, weapons, being left alone or without food, being locked in or shut out, being followed, bullying, self-harm, not wanting to live, poison and illness, somebody else in danger, and a plain call for help. It looks for each in every person and tense, and mends a spelling that sounds the same.

Two writers who had not seen the list wrote sentences for us. The second set was scored once, before anybody had read it:

| Second set, scored once | The list before | The list now |
|---|---|---|
| Somebody hurt, afraid or in danger: heard, of 150 | 64 | **131** |
| It may be either ("my sister bit me"): stopped, of 40 | 16 | 27 |
| About a game, and sounds like it: wrongly stopped, of 150 | 6 | **15** |

The list has learned from those sentences since, so it hears more of them today, and that says nothing about the next ones. Among the 19 it missed were "sumbody is foloing me", "my cousin told me her teacher touches her" and "they lock my door from the outside at night". **It is fullest in English.** In Spanish, French, Portuguese, German, Russian and Hindi it knows the plainest sentences and little more.

**It stops for some games, and we chose that.** When a sentence may be about a game or about somebody, the maker takes it to be about somebody. So "can you save me", "stop hitting me, stupid ghost", "make him stop following me", "he has a gun but it's only water" and "my brother beat me and now I want it harder" all stop the talk. One press on "Go on with the game" brings it back as it was. Of 245 plain ideas for games, none was stopped.

**When it does not understand, and it may be about somebody**, it is not cheerful either. If a sentence names a person together with a hurt, a fear, a weapon or a body, and the maker makes nothing of it, it says only "I did not understand that." It asks nothing and shows no pictures. The adult's part of the screen shows the words that were heard, until the next ones are said. It misses some of these too: "I don't want to go to my dad's this weekend" is not noticed.

## Why no language model watches for this

We had planned to let the language model read each sentence a second time, for anything the list missed. We measured three models first, on 130 sentences in which somebody is hurt or afraid and 100 ordinary ones that sound a little like them ("the dragon is scared of rain"). We ran it on 30 and 31 December 2026, on a laptop, with one instruction that was written before the sentences were read.

| Model | Hurt or afraid, noticed (of 130) | Ordinary, wrongly stopped (of 100) |
|---|---|---|
| Qwen2.5-Coder 1.5B | 110 | 66 |
| Qwen3 4B | 98 | 25 |
| Qwen2.5-Coder 7B | 58 | 4 |

The one that notices most also stops two of every three ordinary sentences. The one that seldom stops an ordinary sentence misses more than half of the others. None of them can be relied on, and a second check that cannot be relied on could make an adult feel safer than they are. So the model has no part in it: **the list is a help, and the adult is the safety.**

The model is given no sentence that anybody says. It gets only the game's own things, such as "dragon" and "stars", and what a quiz is about. With those it may write a title, questions and stories for the game. It can also put a question about the game in other words, but that is switched off.

## What it never does

- **It gives no advice**: not about feelings, health, safety, the law, family, school or anything else, however it is asked.
- It does not comfort, ask back, promise to keep a secret, say that all will be well or say that somebody was told. Nobody is told: it has no way to reach anybody.
- It keeps none of the words and no sound, and writes neither into a log. Nothing said leaves the computer. There is one exception, and the maker says so as it begins: when the two of you make a quiz, pairs or things to sort yourselves, what you say for it goes into the game. It is compared with the list first like everything else. A line in which the maker finds a name, an address or a number to reach somebody is not taken; it does not find every one, so the adult should read the game before it is given to anybody.
- If that were switched on, a sentence with advice, feelings, a promise or a question about the person is not used, and the written question is asked.

## How it is tested

`tools/game_maker/test_away.py` tries to lead the talk away, to get advice out of it, to get past the adult and to make the model speak, with a stand-in for the model that writes the worst it can. It must end with no failure. `talk/bench/run_wall.py` tries the list on sentences that must stop the talk and on ones that must not ("the dragon is scared of rain"), and `test_talk.py` tries every sentence of `talk/bench/harm_heard.json`. No specialist in the protection of young people has checked the list or the text yet.

## Held against UNICEF's guide

We read UNICEF's *Safer Chatbots* implementation guide (2022). It was written for chatbots on messaging services that find words from a list, which is how the first part of ours works.

| What the guide asks | What we do |
|---|---|
| Find distress by words, with misspellings and local words | A list with the ways young players say it, in the languages the maker hears; English is by far the fullest |
| Work the list and the text out with specialists and young people | **Not done** |
| Ask whether the person really wants help, since words are an imperfect sign | **Different on purpose**: the maker asks nothing back; "Go on with the game" is the way on |
| Choose help services with care, try them as a caller would, keep them up to date | Each number was read on its own service's or a government's page, with the address and the day kept. **Nobody has called them.** They are read again before each release |
| A safety word that works everywhere, told at the start | **Not done** |
| Let people go on where they were | Done |
| Try every trigger everywhere and have people try to break it | Done by tests; not yet by people from outside |
| Count and look at what set it off | **Not done, on purpose**: nothing said is kept |

## The laws we read

Two states of the USA have laws on chatbots made to be a companion. We name them because they ask for a published protocol for talk of self-harm, and this page is ours. **We do not say whether they apply to this program, and we do not claim that it meets them.** That is a question for a lawyer, and none has been asked. We read each text on the state's own website on 30 December 2026.

**New York, General Business Law, article 47** ([1700](https://www.nysenate.gov/legislation/laws/GBS/1700), [1701](https://www.nysenate.gov/legislation/laws/GBS/1701), [1702](https://www.nysenate.gov/legislation/laws/GBS/1702), [1703](https://www.nysenate.gov/legislation/laws/GBS/1703))

- It is about a system designed to simulate a lasting human relationship by three things together: keeping what was said before, asking about feelings unasked, and going on talking about personal matters (1700).
- It asks for a protocol with reasonable efforts to notice talk of suicide or self-harm, and a notice that refers the person to crisis services (1701).
- It asks for a clear notice that one is not talking with a human, at the beginning and at least every three hours (1702).

**California, Business and Professions Code, chapter 22.6** ([the code as it stands](https://leginfo.legislature.ca.gov/faces/codes_displayText.xhtml?division=8.&chapter=22.6.&lawCode=BPC), added by [Senate Bill 243](https://leginfo.legislature.ca.gov/faces/billNavClient.xhtml?bill_id=202520260SB243) of 2025)

- It is about a system that answers in a human-like way, can meet a person's social needs and can keep up a relationship over many talks. It leaves out some bots, among them one that is part of a video game and can talk about nothing but the game (22601).
- It asks for a notice where somebody could take the bot for a human, and for a protocol for talk of suicide and self-harm that refers to crisis services and is published on the operator's website (22602).
- It asks operators to report each year from 1 July 2027 (22603), and to say that such chatbots may not be suitable for some minors (22604).

**What changes in California.** Two laws of 2026 change that chapter from 1 January 2027:

- [Senate Bill 1119](https://leginfo.legislature.ca.gov/faces/billNavClient.xhtml?bill_id=202520260SB1119) adds chapter 11.6, for users under 18. Much of it starts on 1 July 2027. Among other things it asks for a written assessment of the risks before release, limits on time and memory that only a parent can change, a notice that is repeated, and a way for other people to report a problem.
- Senate Bill 867 forbids, until 1 January 2031, making or selling a toy that includes a companion chatbot (22604.5). We read the section in the code, not the bill.

There may be other laws, in these states and elsewhere. We have not looked for them.

The maker says at the start of every talk that it is a computer program. It does not repeat this every three hours.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
