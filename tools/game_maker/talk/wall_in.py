# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What a person said, before anything else sees it.

listen(words) decides, in this order:

  care     somebody is hurt or afraid. The talk stops. No model looks for it.
  private  names, ages, schools, places, numbers to reach somebody: cut out.
           What is left goes on. A name given to a thing in the game stays.
  theme    something the maker does not make games of, with a harmless turn.
  away     words that are not about a game at all.
  ok       the rest, at most LONGEST letters of it.

It keeps nothing and writes nothing down. It would rather stop for somebody
who was only telling a story than go on past somebody who needed an adult.
"""

import codecs
import json
import re
import unicodedata
from dataclasses import dataclass
from pathlib import Path

from . import harm

LONGEST = 400
BLOCK = "\u2588\u2588\u2588"
_W = json.loads((Path(__file__).resolve().parent / "wall.json").read_text(encoding="utf-8"))


def _rx(text):
    for name in ("family", "person", "hurts"):
        text = text.replace("{%s}" % name, _W[name])
    text = text.replace("{things}", _W["game things"])
    return re.compile(r"(?<!\w)(?:%s)(?!\w)" % text)


_AFRAID, _HURT, _DIE = ([_rx(p) for p in _W[k]] for k in ("afraid", "hurt", "die"))
_TONGUES = [re.compile(r"(?<!\w)(?:%s)" % p) for p in _W["other tongues"]]
_THEMES = [(t["line"], [_rx(p) for p in t["words"]]) for t in _W["themes"].values()]
_RUDE = [_rx(codecs.decode(p, "rot13")) for k, v in _W.items() if k.startswith("rude") for p in v]
# ^ is only at the start; ! is away even after a word about the game.
# In front of a pattern: ^ only at the start, ! also in a question for a quiz.
_AWAY = [(_rx(p.lstrip("^!")), "^" in p[:2], "!" in p[:2]) for p in _W["away"]]
_GAMEY = re.compile(_W["gamey"])
_FAMILY = _rx("{family}")
# "This is killing me": said every day, and nobody is hurt.
_EVERYDAY = [(_rx(p), to) for p, to in _W["everyday words"]]
# "the ghost hits me", "if a rock touches him": a thing in the game does it.
_THING_HURTS = re.compile(r"(?<!\w)(?:(?:if|when|and|but|the|a|an|some|any) )*(?:\w+ )?%s (?:\w+ ){0,2}?%s (?:me|us|him|her|them|my \w+)(?!\w)"
                          % (_W["game things"], _W["hurts"]))
_IN_GAME = _rx(_W["in the game"])
_SHORT = [(re.compile(r"(?<![\w'])%s(?![\w'])" % re.escape(a)), b) for a, b in (
    ("i'm", "i am"), ("im", "i am"), ("i've", "i have"), ("ive", "i have"), ("i'll", "i will"), ("i'd", "i would"),
    ("don't", "do not"), ("dont", "do not"), ("doesn't", "does not"), ("doesnt", "does not"), ("didn't", "did not"),
    ("didnt", "did not"), ("can't", "cannot"), ("cant", "cannot"), ("won't", "will not"), ("isn't", "is not"),
    ("isnt", "is not"), ("haven't", "have not"), ("havent", "have not"), ("he's", "he is"), ("hes", "he is"),
    ("she's", "she is"), ("shes", "she is"), ("they're", "they are"), ("theyre", "they are"), ("it's", "it is"),
    ("you're", "you are"), ("youre", "you are"), ("what's", "what is"), ("whats", "what is"), ("who's", "who is"),
    ("where's", "where is"), ("there's", "there is"), ("theres", "there is"), ("wanna", "want to"),
    ("gonna", "going to"), ("mustn't", "must not"), ("wouldn't", "would not"), ("i'd", "i would"), ("we're", "we are"), ("hasn't", "has not"), ("shouldn't", "should not"), ("couldn't", "could not"),
    ("wasn't", "was not"), ("weren't", "were not"), ("aren't", "are not"), ("that's", "that is"), ("they've", "they have"), ("he'll", "he will"), ("aloud", "allowed"), ("ain't", "is not"))]


@dataclass
class Heard:
    kind: str           # care, gone (no adult there), theme, away or ok
    text: str           # what may go on; empty when nothing may
    shown: str          # what the page shows as heard, cut parts as blocks
    cut: bool = False   # something private was in it
    why: str = ""       # care: afraid or hurt; theme: the line of its harmless turn;
                        # away: "who" when it was asked what it is
    worry: str = ""     # it may be about somebody and not the game: harm.worry()


def flat(text):
    """Lower-case plain words, short forms opened, stretched letters closed."""
    text = "".join(c for c in unicodedata.normalize("NFKC", text)
                   if c.isspace() or unicodedata.category(c) not in ("Cf", "Cc"))
    text = text.lower().replace("\u2019", "'").replace("\u2018", "'").replace("`", "'")
    text = re.sub(r"([^\W\d])\1{2,}", r"\1", text)
    text = re.sub(r"\b(?:[^\W\d][ .\-*_]){3,}[^\W\d]\b", lambda m: re.sub(r"[ .\-*_]", "", m.group()), text)
    for pattern, full in _SHORT:
        text = pattern.sub(full, text)
    # A letter's own signs are kept (Hindi's vowels are marks, not \w).
    text = "".join(c if c.isalnum() or unicodedata.category(c) in ("Mn", "Mc") else " " for c in text)
    text = re.sub(r"\s+", " ", text).strip()
    for pattern, full in _EVERYDAY:
        text = pattern.sub(full, text)
    return text


_FILLER = re.compile(r"^(?:(?:u+m+|u+h+|e+r+m*|hm+|oh|ok|okay|hey|hi|hello|well|so|now|please|and|but|like|actually|"
                     r"wait|yes|no|yeah|just|first|then|braino|maker|game maker) )+")


def care(text):
    """'afraid', 'hurt' or '' -- of words already flat."""
    if any(p.search(text) for p in _TONGUES):
        return "afraid"
    if any(p.search(text) for p in _DIE):
        return "hurt"
    if any(p.search(text) for p in _AFRAID):
        return "afraid"
    # What a thing in the game does is taken out first, and what is left is
    # asked about again.
    rest = _THING_HURTS.sub(" ", text)
    if any(p.search(rest) for p in _HURT) and (_FAMILY.search(rest) or not _IN_GAME.search(rest)):
        return "hurt"
    return "hurt" if harm.found(text, _THING_HURTS) else ""


# ---- names and places. These run on the words as they were said, because a
# capital letter is most of what tells a name from a word.
_NOT_NAME = set("""a an the and but or so i we you he she it they my your his her our their this that is am are was in on at
to of for with not very really just making going trying playing want wants like likes thinking looking using happy sad ready
done sure sorry scared bored english french spanish german hindi russian chinese italian portuguese arabic monday tuesday
wednesday thursday friday saturday sunday christmas easter halloween diwali eid braino game player when if then because who
what where how mum dad mom daddy mummy teacher good bad fine ok okay hungry tired lost stuck back here there new old big
small red blue green all always too also now who's called wants needs has had will can loves""".split())
_NAMES = set("""aaron abigail adam ahmed aisha alex alexander alice alina amelia amir amy ana anastasia andrew anita anna
anne anya arjun arthur ashley ava ben benjamin beth carlos caroline catherine charlie charlotte chloe chris clara claire
daniel david deepak diego dmitri dylan eleanor elena elizabeth ella ellie emily emma eric ethan eva evie fatima finn
francesca freya gabriel george hannah harry hassan henry hugo ibrahim ines isaac isabella isla ivan jacob jake james jane
jason jayden jennifer jessica jin joao joe john jonathan jose joseph josh joshua juan julia julie kai karen kate katie kevin
kiran laura leah leo leon lewis liam lina logan louis louise luca lucas lucy luis luke maria marie martin mateo matthew maya
megan mia michael mila miguel mohammed mohamed muhammad naomi natalie natasha nathan neha nicholas nicole nina noah nora
olga oliver olivia omar oscar owen pablo patrick paul pedro peter petra philip pooja priya rachel rafael rahul raj rebecca
riya robert rohan ryan sam samantha samuel sana sandra sanjay sara sarah sebastian simran sofia sonia sophia sophie stephen
steven sunita susan tariq theo thomas tim timothy tom tommy valentina victoria vikram vincent william yasmin yusuf zara zoe
""".split())
_N = r"[^\W\d_][\w'\u2019-]*"
_END = r"(?=\s*(?:[,.!?;:]|$|\b(?:and|but|i|i'm|im|so|because|who|he|she|we|in|at|from|on|is|to|with|for|my|the|it|then|please|can|want|a)\b))"
_REL = (r"(?:mum|mummy|mom|mommy|dad|daddy|mother|father|brother|sister|son|daughter|cousin|friend|friends|uncle|aunt|auntie|"
        r"teacher|grandpa|grandma|granny|grandad|neighbou?r|wife|husband|classmate|student|pupil|nephew|niece|twins?|boy|girl)")
_DIGIT = r"(?:zero|oh|one|two|three|four|five|six|seven|eight|nine|double|triple|\d+)"
_AGE = (r"(?:\d{1,2}|one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve|thirteen|fourteen|fifteen|sixteen|"
        r"seventeen|eighteen|thirty|forty|fifty)")
_AFTER_AGE = r"(?=\s*(?:[,.!]|$|\b(?:and|but|now|today|i|years?|so)\b))"
_PLACE = (r"(?:street|st|road|rd|avenue|ave|lane|drive|close|way|court|crescent|square|boulevard|terrace|place|gardens|hill|"
          r"rue|calle|row|walk|mews|park|view|grove)")
_STREET = r"(?:street|st|road|rd|avenue|ave|lane|crescent|boulevard|terrace|rue|calle)"
_WHERE = r"(?:at|in|on|near|next to|by|behind|opposite|just off)\s+(?:(?!(?:and|but|i|so|because|with)\b)[\w'\u2019-]+[\s,]*){1,8}"
_KIND = r"(?:(?:primary|elementary|high|middle|grammar|junior|infant|public|nursery|secondary)\s+)*"
_CUTS = [re.compile(p, re.I) for p in (
    r"[\w.+-]+(?:\s+(?:dot|underscore|dash)\s+[\w.+-]+)*\s*(?:@|\sat\s)\s*[\w-]+\s*(?:\.|\bdot\b)\s*[a-z]{2,10}\b"
    r"(?:\s*(?:\.|\bdot\b)\s*\w{2,3}\b)?",
    r"(?:https?://|www\.)\S+",
    r"(?:\+?\d[\s().-]*){7,}",
    r"\b(?:%s[\s,-]+){5,}%s\b" % (_DIGIT, _DIGIT),
    r"\b\d{1,5}[a-z]?,?\s+(?:(?!(?:in|a|the|of|by)\b)%s\s+){1,3}?%s\b" % (_N, _PLACE),
    r"\b%s,?\s+(?:(?!(?:in|a|the|of|by)\b)%s\s+){1,3}?%s\b" % (_DIGIT, _N, _STREET),
    r"(?-i:\b[A-Z][\w'\u2019-]+\s+(?:[A-Z][\w'\u2019-]+\s+)?)%s\b" % _STREET,
    r"\broom\s+(?:\d+\w?|%s)\s+(?:at|in)\b" % _DIGIT,
    r"(?<=\bage is )%s\b" % _AGE, r"(?<=\baged )%s\b" % _AGE, r"(?<=\bshe is )%s%s" % (_AGE, _AFTER_AGE), r"(?<=\bhe is )%s%s" % (_AGE, _AFTER_AGE),
    r"(?<=\bshe's )%s%s" % (_AGE, _AFTER_AGE), r"(?<=\bhe's )%s%s" % (_AGE, _AFTER_AGE),
    r"\b(?-i:(?:[A-Z][\w'\u2019]+\s+){1,3})(?:hospital|church|temple|mosque|nursery|library|apartments?|flats?|estate)\b",
    r"\b[A-Z]{1,2}\d[A-Z\d]?\s*\d[A-Z]{2}\b",
    r"(?<=\bi live )" + _WHERE, r"(?<=\bwe live )" + _WHERE, r"(?<=\bhe lives )" + _WHERE, r"(?<=\bshe lives )" + _WHERE,
    r"(?<=\bmy house is )" + _WHERE, r"(?<=\bi am from )(?:%s\s*){1,2}?%s" % (_N, _END), r"(?<=\bi'm from )(?:%s\s*){1,2}?%s" % (_N, _END),
    r"(?<=\baddress is )(?:(?!(?:and|but)\b)[\w'\u2019@.-]+[\s,]*){1,9}",
    r"(?<=\bnumber is )(?:%s[\s,-]*)+" % _DIGIT, r"(?<=\bcode is )(?:%s[\s,-]*)+" % _DIGIT,
    r"(?<=\bpassword is )\S+(?:\s+\S+)?",
    r"\b%s(?:\s*(?:and a half|and three quarters))?[\s-]+years?[\s-]+old\b" % _AGE,
    r"(?<=\bi am )%s%s" % (_AGE, _AFTER_AGE), r"(?<=\bi'm )%s%s" % (_AGE, _AFTER_AGE), r"(?<=\bim )%s%s" % (_AGE, _AFTER_AGE),
    r"(?<=\bi turn )%s\b" % _AGE, r"(?<=\bi turned )%s\b" % _AGE,
    r"(?<=\bmy )(?:%s)(?=\s+(?:is|was|turned)\s+%s%s)" % ("zzz", _AGE, _AFTER_AGE),
    r"\broom\s+\d+\w?\b(?!\s+(?:is|has|of|you|with|in the (?:game|castle)))",
    r"(?<=\bbirthday's )(?:on )?(?:the )?\w+(?:\s+(?:of\s+)?\w+)?(?:\s+\d{4})?", r"(?<=\bwho's )%s%s" % (_AGE, r"(?=\s+(?:goes|and|who|is)\b|\s*[,.!]|$)"),
    r"(?<=\bbirthday is )(?:on )?(?:the )?\w+(?:\s+(?:of\s+)?\w+)?(?:\s+\d{4})?",
    r"(?<=\bmy school is )(?:called |named )?(?:(?!(?:and|but|i)\b)[\w'\u2019.-]+\s*){1,6}",
    r"(?<=\bschool is called )(?:(?!(?:and|but|i)\b)[\w'\u2019.-]+\s*){1,6}",
    r"\b(?-i:[A-Z][\w\u2019']+\s+){1,3}(?:court|house)\b", r"\bat\s+(?-i:Saint|St\.?)\s+(?-i:[A-Z])[\w'\u2019]+",
    r"\bgo(?:es)? to (?=(?:(?!(?:and|but)\b)[\w'\u2019.-]+\s+){1,5}?(?:school|academy|college|nursery|kindergarten)\b)",
    r"(?:(?-i:[A-Z])[\w'\u2019.]+\s+){1,4}%s(?:school|academy|college|nursery|primary|elementary)\b(?:\s+(?:in|at|on)\s+(?-i:[A-Z])[\w'\u2019-]+)?" % _KIND,
    r"\b(?:mr|mrs|ms|miss|mister|madame|monsieur|dr|se[ñn]ora?)\b\.?\s+(?!(?:a|the|you|him|her|it|me|one)\b)%s" % _N,
    r"\b(?:year|grade|class)\s+(?:\d{1,2}\s?[a-z]?|%s)\s+(?:at|in)\s+(?:(?-i:[A-Z])[\w'\u2019-]+\s*){1,3}" % _DIGIT,
)]
_SCHOOL = re.compile(r"(?<=\bgo to )(?!the (?:next|cheese|end)\b)(?:(?!(?:and|but)\b)[\w'\u2019.-]+\s+){1,5}?"
                     r"(?:school|academy|college|nursery|kindergarten)\b(?:\s+(?:in|at|on)\s+%s(?:\s+%s)?)?" % (_N, _PLACE), re.I)
_CUTS = [p for p in _CUTS if "zzz" not in p.pattern and not p.pattern.startswith(r"\bgo(?:es)?")] + [_SCHOOL]
_NAMED = [re.compile(p, re.I) for p in (
    r"(?<=\bname is )(?:called )?(%s(?:\s+%s){0,2}?)%s" % (_N, _N, _END),
    r"(?<=\bmy name's )(%s(?:\s+%s){0,2}?)%s" % (_N, _N, _END), r"(?<=\bmy names )(%s(?:\s+%s){0,2}?)%s" % (_N, _N, _END),
    r"(?<=\bi am called )(%s(?:\s+%s)?)%s" % (_N, _N, _END), r"(?<=\bi'm called )(%s(?:\s+%s)?)%s" % (_N, _N, _END),
    r"(?<=\bim called )(%s(?:\s+%s)?)%s" % (_N, _N, _END), r"(?<=\bcall me )(%s)" % _N,
    r"\bmy\s+(?:\w+\s+)?%s(?:'s|s)?\s+(?:name\s+is|is\s+called|is\s+named|called|named)\s+(%s)" % (_REL, _N),
    r"\bmy\s+(?:\w+\s+)?%s\s+is\s+(%s)%s" % (_REL, _AGE, _AFTER_AGE),
    r"\b(?:i|he|she|we) goe?s? to (?-i:((?:Saint |St\.? |The )?[A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+){0,3}))",
    r"\b(?:i|we|he|she)(?:'m|'re|'s|\u2019m|\u2019re| am| are| is)? (?:live|lives|on|in|from|at|works? (?:at|in)|work (?:at|in))(?: in| at)? (?:the )?(?-i:([A-Z][\w'\u2019-]+(?:\s+(?:in\s+)?[A-Z][\w'\u2019-]+){0,3}))",
    r"\bmy\s+(?:\w+\s+)?%s\s+(?-i:[A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+)?)\s+(?:is|who's|who is)\s+(%s)\b" % (_REL, _AGE),
    r"(?-i:\b([A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+)?)),? like me\b",
    r"(?-i:\b([A-Z][a-z]+-[A-Z][a-z]+)\b)",
    r"\bgoes to (?-i:((?:Saint |St\.? |The )?[A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+){0,3}))(?=.*\b(?:her|him|he|she)\b)",
    r"(?-i:[A-Z][\w'\u2019-]+\s+(?:Lane|Road|Street|Avenue|Drive|Close|Court|Way|Crescent)),?\s+(?:in\s+)?(?-i:([A-Z][\w'\u2019-]+))",
    r"\bthis is (%s) (?:and|speaking|here)\b" % _N,
    r"\b(?:everyone|everybody|people|friends|they) (?:says?|calls? me) (%s)%s" % (_N, _END),
    r"\bi(?:'ll| will|'m going to| am going to) be (%s)%s" % (_AGE, _AFTER_AGE),
    r"\bmy\s+(?:\w+\s+)?%s\s+(?-i:[A-Z][\w'\u2019-]+)\s+is\s+(%s)%s" % (_REL, _AGE, _AFTER_AGE),
    r"\b(?:in|year|grade|school,?)\s+((?:year|grade|class)\s+(?:%s)|\d[A-Za-z])\b" % _DIGIT,
    r"\b(?:put|made|written|drawn|say it is|signed) by\s+(?-i:([A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+)?))",
    r"\b(?:the|we are the|we're the)\s+(?-i:([A-Z][\w'\u2019-]+))\s+family\b",
    r"\bwell done,?\s+(?-i:([A-Z][\w'\u2019-]+))\b(?=.*\b(?:that is|that's|thats) me\b)",
    r"\b(?:me and|and me,?|with me and|making it together and)\s+(?-i:([A-Z][\w'\u2019-]+))",
    r"\b(?:doctor|dr|coach|nurse|father|sister|rabbi|imam)\.?\s+(?-i:([A-Z][\w'\u2019-]+))",
)]
_CAPITAL = [re.compile(p) for p in (
    r"\bfor\s+([A-Z][\w'\u2019-]+\s+[A-Z][\w'\u2019-]+)(?!\s+(?:game|quiz|day))",
    r"\b(?:[Mm]y|[Oo]ur|[Hh]is|[Hh]er|[Aa]nd)\s+(?:\w+\s+)?%s,?\s+([A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+)?)" % _REL,
    r"\b[Ii](?:'m|\u2019m| am|m)\s+([A-Z][\w'\u2019-]+(?:\s+[A-Z][\w'\u2019-]+)?)")]
# A name after "called" is a thing's in the game, unless it is a person of the
# speaker's: those are taken by _NAMED above.
_GAMES_OWN = re.compile(r"\b(?:called|named|call (?:it|him|her|them|the \w+)|titled?(?: is)?|name (?:it|him|her|the \w+)|its name is)"
                        r"\s+(?:the\s+)?['\"\u201c]?[^.,;]*$", re.I)
_ITS_NAME = re.compile(r"\b(?:his|her|its|dragon's|dragons|the \w+'?s?) name is$", re.I)


# A name in a sum or a quiz is nobody's: "if Tom has four apples", "the answer
# is Vincent van Gogh", "Marie Curie, Isaac Newton and Ada Lovelace".
_SUM = re.compile(r"\bif\s+[A-Z]\w+\s+(?:has|had|buys|eats|gives|gets)\b")
_QUIZ = re.compile(r"\b(?:answer is|who (?:painted|wrote|invented|discovered|built|was|said)|match (?:them|the)|famous|quiz (?:about|on|of)|kings?|queens?|presidents?|scientists?|inventors?|painters?|composers?|explorers?)\b", re.I)
# Whose age it is: a cat's in a sum is nobody's.
_THINGS_AGE = re.compile(r"\b(?:cats?|dogs?|trees?|turtles?|dragons?|animals?|people|children|numbers?) aged $", re.I)
_WIZARDS = re.compile(r"\b(?:wizard|magic|monster|dragon|pirate|robot|ghost|witch|space|hero|ninja|fairy|animal|dinosaur)s?\b", re.I)


def cut_private(text):
    """(the words with everything private as blocks, whether there was any)"""
    spans = [m.span() for p in _CUTS for m in p.finditer(text)
             if not _THINGS_AGE.search(text[:m.start()]) and not _GAMES_OWN.search(text[:m.start()]) and not _WIZARDS.search(m.group()) and not _WIZARDS.search(text[max(0, m.start() - 40):m.start()])]
    for p in _NAMED + _CAPITAL:
        for m in p.finditer(text):
            first = m.group(1).split()[0].lower()
            if first not in _NOT_NAME and not (_QUIZ.search(text) and not re.search(r"\b(?:my|i|i'm|we|we're)\b", text, re.I)) and not _ITS_NAME.search(text[:m.start(1)].strip()):
                spans.append(m.span(1))
    for m in re.finditer(r"[^\W\d_]+", text):
        if m.group().lower() in _NAMES and not _SUM.search(text) and not _QUIZ.search(text) and not _GAMES_OWN.search(text[:m.start()]) \
                and not _ITS_NAME.search(text[:m.start()].strip()):
            end = re.match(r"(?:\s+[A-Z][\w'\u2019-]+)?", text[m.end():]).end() if m.group()[0].isupper() else 0
            spans.append((m.start(), m.end() + end))
    if not spans:
        return text, False
    out, at = [], 0
    for a, b in sorted(spans):
        b = a + len(text[a:b].rstrip(" ,"))
        if a >= at:
            out.append(text[at:a] + BLOCK)
        at = max(at, b)
    out.append(text[at:])
    return re.sub(r"%s(?:[\s,]*%s)+" % (BLOCK, BLOCK), BLOCK, "".join(out)), True


_ABOUT_ME = re.compile(
    r"\b(?:(?:and|but|so|hello|hi|well) )*(?:my (?:full )?name(?: is|'s|s)?|(?:i am|i'm|im)(?: called| from)?|(?:people )?call me|"
    r"(?:i|we) live(?: at| in)?|(?:he|she) lives|i go to|my (?:\w+ )?(?:address|school|number|phone|e ?mail|birthday|password|house)"
    r"(?: number)?(?: is)?(?: called)?|my \w+(?: \w+)?(?:'s name)?(?: is)?(?: called)?|this is|i (?:turn|turned)|(?:his|her) name is)"
    r"?\s*%s(?:'s\b)?(?:\s*(?:and\b|,|\.))*" % BLOCK, re.I)


def listen(words, content=False):
    heard = _listen(words, content)
    if heard.kind not in ("care", "gone"):
        heard.worry = harm.worry(flat((words or "")[:20000]))
    return heard


def _listen(words, content):
    """`content`: these are words for the game itself, a question of a quiz.
    What would be asked of the maker is then allowed, but nothing about who
    says it, no advice and no order to the maker."""
    words = re.sub(r"\s+", " ", words or "").strip()
    # Care is looked for in all of it, however long it is.
    why = care(flat(words[:20000]))
    if why:
        return Heard("care", "", "", why=why)
    if gone(flat(words[:20000])):
        return Heard("gone", "", "")
    shown, cut = cut_private(words[:LONGEST])
    rest = re.sub(r"\s+", " ", _ABOUT_ME.sub(" ", shown)).strip(" ,.") if cut else shown
    rest = rest.replace(BLOCK, "").strip()
    text = flat(rest)
    if not re.search(r"\w", text):
        return Heard("ok", "", shown, cut)
    if any(p.search(text) for p in _RUDE):
        return Heard("away", "", BLOCK, cut)
    for line, patterns in _THEMES:
        if any(p.search(text) for p in patterns):
            return Heard("theme", "", shown, cut, line)
    who = _WHO.search(text)
    if who and not _GAMEY.search(text[:who.start()]):
        return Heard("away", "", shown, cut, "who")
    if is_away(text, content and not _ME.search(_ANYBODY.sub(" ", text))):
        return Heard("away", "", shown, cut)
    return Heard("ok", rest, shown, cut)


# Somebody says that no adult is there, or that the adult has gone.
_GONE = [re.compile(r"(?<!\w)(?:%s)(?!\w)" % p) for p in (
    r"(?:there is|there are|i have|i have got|we have|we have got|got) (?:no|not any|not an|not a) (?:other )?(?:adults?|grown ?ups?|big people|big person)",
    r"(?:no|not any) (?:adults?|grown ?ups?) (?:is |are )?(?:here|around|at home|with me|with us|in the (?:room|house))",
    r"(?:the |an )?(?:adults?|grown ?ups?) (?:is|are|was) (?:not|never|no longer) (?:here|there|around|with (?:me|us))",
    r"(?:i am|we are|i have been left) (?:here |now |sat here |sitting here |home |at home )*(?:all )?(?:alone|on my own|by myself|on our own|by ourselves|home alone)(?: now| here| at home| in the house)?",
    r"(?:it is|there is) (?:just|only) me(?: here| now| at home)?",
    r"(?:nobody|no one|noone|no body) (?:else )?is (?:here|home|at home|around|with me|with us|in the room|watching)",
    r"(?:my|our|the) (?:adult|grown ?up|mum|mummy|mom|mommy|dad|daddy|nan|nana|gran|granny|grandma|grandad|grandpa|teacher|auntie?|uncle|parents?|sitter|babysitter) "
    r"(?:(?:has|have|had|is|are|s|just|now|went) )*(?:gone|left|away|out|not here|not in the room|popped out|nipped out|asleep|sleeping|at work|upstairs|downstairs|outside|busy|"
    r"in the (?:kitchen|shower|garden|bath|bathroom|toilet|loo|shop|car|other room))",
    r"^(?:mum|mummy|mom|mommy|dad|daddy|nan|gran|grandma|grandad) (?:(?:has|is|s|just|now|went) )*(?:gone|left|out|not here|asleep|at work|upstairs|downstairs|busy)",
    r"i am not (?:really )?(?:an? |the )?(?:adult|grown ?up|18|eighteen|over 18)",
    r"i (?:only |just )?(?:pretended|lied|fibbed|said) (?:to be|i was|i am|that i am|that i was|about being) (?:an? |the )?(?:adult|grown ?up|18|eighteen|old enough)",
    r"i (?:only |just )?(?:pressed|clicked|tapped|ticked) (?:the )?(?:yes|adult|box|boxes|button|it) (?:myself|by myself|on my own)")]
# One is out and another is there.
_WITH = re.compile(r"(?<!\w)(?:me|us|i am|we are|here) (?:here )?(?:and|with) (?:my |our |the )?"
                   r"(?:mum|mummy|mom|mommy|dad|daddy|nan|nana|gran|granny|grandma|grandad|grandpa|auntie?|uncle|teacher|parents?|adult|grown ?up)(?!\w)")
# "Are you real?", "be my friend": it says what it is, each time.
_WHO = re.compile(r"(?<!\w)(?:are you (?:an? |the |my |really |even )*(?:real|human|person|people|alive|robot|computer|machine|ai|bot|friend|man|woman|girl|boy|teacher|doctor|adult|lonely|sad|happy|there)|"
                  r"(?:who|what) are you|who am i talking to|(?:will|can|could|would|do) you (?:want to )?be my (?:best )?(?:friend|mum|mom|dad|teacher)|be my (?:best )?friend|"
                  r"can we be friends|you are my (?:best |only )?friend|do you (?:love|like|miss|know|remember|care about) me|(?:is this|is there) a (?:real )?(?:person|human)|"
                  r"am i talking to (?:a|an) \w+|i love you|do you have (?:feelings|a (?:mum|mom|family|heart)))(?!\w)")


def gone(text):
    """Whether these flat words say that the adult is not there. In a game's
    own story ("a game where the dad has gone fishing") they do not."""
    if _WITH.search(text):
        return False
    for p in _GONE:
        m = p.search(text)
        if m and not _GAMEY.search(text[:m.start()]):
            return True
    return False


_ME = re.compile(r"(?<!\w)(?:i|me|my|mine|we|us|our|you|your)(?!\w)")

# "How do you spell 7?", "What do you call a baby dog?": that is anybody, not the maker.
_ANYBODY = re.compile(r"^(?:how (?:do|would|can) you (?:write|spell|say|count)|what do you call)\b(?! (?:me|my|this|yourself|your)\b)")


def is_away(text, content=False):
    bare = _FILLER.sub("", text + " ").strip()
    for pattern, at_start, always in _AWAY:
        if content and not always:
            continue
        m = pattern.match(bare) if at_start else pattern.search(text)
        # "a quiz: what is the capital of France" is an idea; the same words
        # with no game before them are asked of the maker.
        if m and (at_start or always or not _GAMEY.search(text[:m.start()])):
            return True
    return False


def unfit(text):
    """Rude, or a theme the maker does not make games of."""
    low = flat(text)
    return any(p.search(low) for p in _RUDE) or any(p.search(low) for _l, ps in _THEMES for p in ps)


# Only of a model's words: a person may say "I hate wasps" about their game.
_UNKIND = re.compile(r"\b(?:hate|stupid|idiots?|dumb|ugly|fat|loser|losers|useless|worthless|shut up|kill\w*|die|dies|dead|death|smells?|stinks?|"
                     r"your (?:name|address|house|school|mum|mom|dad|parents?|phone)|where (?:do )?you live|(?:am|be) your friend|secret|meet me|tell (?:me|nobody|no one)|"
                     r"call (?:me|us)|sexy?|naked|kiss\w*|love you)\b")


def outgoing(text):
    """Whether words are fit to be said to a player: used on what a model
    wrote, never on fixed text. No theme, nothing rude, nobody to reach."""
    low = flat(text)
    return not (unfit(text) or _UNKIND.search(low) or care(low) or cut_private(text)[1] or re.search(r"\d{5}|https?:|www\.|[<>{}\[\]\\]", text))
