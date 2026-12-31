#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How each Hindi letter, matra and word is written: the one table.

Each letter is a list of centre lines, in the order they are written and each
in the direction it is written. They were drawn for this game. The letters'
proportions were measured on GNU FreeFont's FreeSans (GPL-3.0-or-later with
the font exception), the face the Linux builds already draw Hindi in and the
one host/fonts/README.md credits; none of its outlines is in this file.

THE NOTATION. x runs right and y runs UP, 0 is the foot of an upright and
LINE_Y the line on top. A stroke is points "x,y", joined by a smooth curve; a
point ending in "/" is a corner, where the pen turns without being lifted, and
two corners side by side are a straight line. `wide` is how much room the
letter takes beside its neighbour, `line` where its part of the top line
begins (not at 0 for the letters that stand open above: tha, dha, bha, a).
`stem` is the x where a matra above joins it, `foot` where one below does.

THE LINE ON TOP IS THE LAST STROKE, of a letter, a full vowel, a syllable and a
word: the maintainer's rule, for all of them alike. A stroke that begins with
"+" is written after it, and only the dot of Ra and of Rha does.

WHERE THE ORDER AND THE DIRECTION COME FROM. Two videos of teachers who write
by hand, chosen by the maintainer; they win over every sheet.

  The letters: https://www.youtube.com/watch?v=4fAU55LiPo4
  The matras:  https://www.youtube.com/watch?v=XoUBnuiKqRY

A matra is written after its letter, the short i too: in one stroke, from the
top of the letter's upright over to the left and down. The long i the same way,
over to the right. Of the two slants of ai and au the lower one is first, as in
the first video's au; the second video has the upper one first.

WHERE THIS TABLE IS NOT WHAT THE VIDEOS SHOW, on purpose:

  Sha, ri    the slanting bar of the one and the right part of the other are
             written after the line on top there. Here that line is last.
  pha        three strokes there, with the right curve apart. Here a curve is
             one stroke, as the maintainer asked, and as ka has it.
  gha        the pen goes up to the line and down again without being lifted.
             Two runs of dots on one line cannot be followed, so the upright is
             a stroke of its own.
  ru, roo    the sign hangs from the foot of ra there, as from any letter. Here
             it is at ra's side, the form that print has.
  ta, sa     the upright is made longer after the line: a repair, left out.

Before the videos the letters followed the "Hindi Varnamala Letter" worksheets
of RV AppStudios (https://coloring-pages-for-kids.rvappstudios.com/), and most
still agree with them. Nothing was copied out of any of these but the order and
the direction. UNSEEN below is what neither video shows.
"""

import math

LINE_Y = 575
FOOT_Y = 0

# Shapes that several letters share.
_A = ("100,490 170,550 250,573 330,540 360,455 325,375 262,347 195,345/ "
      "270,350 360,318 412,215 385,128 290,95 195,130 110,222 58,310")
_A_LINK = "385,300 470,282 595,300"
_I = ("335,575/ 335,407/ 125,407 88,378 104,320 158,260 215,237 290,252 "
      "350,254 390,200 378,118 315,58 230,38 125,45 76,85 88,122 140,112 "
      "200,45 300,-52 400,-115")
_DA = ("486,575/ 486,407/ 265,407 226,378 242,320 292,260 360,224 430,238 "
       "500,246 536,190 525,110 470,45 385,30 280,62 170,160 66,290")
_RA = "318,575 318,395 290,335 220,313 130,350 60,415/ 210,200 370,10"
_PA = "76,575 76,315 112,236 210,203 300,225 370,285"


def _up(x):
    return "%d,575/ %d,0/" % (x, x)


# key: (strokes, wide, line, stem, foot (x, y))
LETTERS = {
    # --- the consonants, in the rows of the varnamala
    "क": ([_up(384), "292,392 200,408 112,362 77,272 110,187 210,141 310,175 "
           "384,268 450,362 550,404 635,365 664,290 630,190 545,90"],
          749, 0, 384, (384, 0)),
    "ख": (["254,575 254,400 230,338 170,318 110,350 72,412/ 115,295 180,180 "
           "280,95 395,65 520,95 672,160",
           _up(672), "575,428 510,430 440,395 414,330 445,265 515,242 595,262 "
           "672,312"], 780, 0, 672, (672, 0)),
    "ग": (["176,575 176,300 172,250 145,238 100,290 72,342 95,362 176,358",
           _up(415)], 522, 0, 415, (415, 0)),
    "घ": (["125,575 86,520 80,455 112,395 185,358 300,353/ 200,346 136,300 "
           "113,245 140,180 230,147 340,165 482,225",
           _up(482)], 590, 0, 482, (482, 0)),
    "ङ": ([_DA, "590,356/ 618,324/"], 680, 0, 486, (385, 0)),
    "च": (["40,407/ 345,407/ 240,335 182,250 192,185 270,148 375,185 512,290",
           _up(512)], 620, 0, 512, (512, 0)),
    "छ": (["130,575 87,510 80,440 115,362 185,322 270,320/ 190,300 137,235 "
           "130,150 170,70 270,28 390,65 500,150 562,250 562,340 480,394 "
           "402,345 395,270 425,185 470,132",
           "480,575/ 480,394/"], 644, 0, 480, (290, 0)),
    "ज": ([_up(595), "330,385/ 595,385/", "330,385 385,335 410,270 390,185 "
           "300,142 180,210 110,320 68,430"], 703, 0, 595, (595, 0)),
    "झ": ([_I, "387,236 480,217 585,235", _up(585)], 692, 0, 585, (585, 0)),
    "ञ": ([_up(568), "376,262 455,243 568,262", "130,378 220,405 320,370 "
           "372,290 368,190 310,120 220,104 130,135 52,180"],
          680, 0, 568, (568, 0)),
    "ट": (["410,575/ 410,390/ 225,390 145,350 102,240 130,135 210,55 320,30 "
           "430,65 502,130"], 568, 0, 410, (320, 0)),
    "ठ": (["388,575/ 388,378/ 210,378 122,335 78,235 110,130 190,60 290,42 "
           "390,75 452,150 448,250 388,350"], 531, 0, 388, (288, 0)),
    "ड": ([_DA], 611, 0, 486, (385, 0)),
    "ढ": (["392,575/ 392,398/ 205,398 125,360 85,260 110,150 200,60 320,30 "
           "430,65 465,145 440,212 380,232 315,205 297,145 315,85"],
          538, 0, 392, (320, 0)),
    "ण": (["76,575 76,335 110,257 188,232 265,257 300,335 300,575",
           _up(500)], 608, 0, 500, (500, 0)),
    "ड़": ([_DA, "+296,-89/ 324,-121/"], 611, 0, 486, (385, 0)),
    "ढ़": (["392,575/ 392,398/ 205,398 125,360 85,260 110,150 200,60 320,30 "
           "430,65 465,145 440,212 380,232 315,205 297,145 315,85",
           "+256,-89/ 284,-121/"], 538, 0, 392, (320, 0)),
    "त": ([_up(458),
           "458,398/ 185,398 110,378 78,310 105,215 170,120 258,30"], 564, 0, 458, (458, 0)),
    "थ": (["203,415 140,425 92,488 122,553 200,572 290,528 330,440 300,342 "
           "230,294 145,280 60,312/ 95,250 170,185 290,150 400,172 552,265", _up(552)], 660, 420, 552, (552, 0)),
    "द": (["390,575/ 390,407/ 185,407 112,378 78,295 110,190 200,137 330,126 "
           "400,155 410,205 375,222 348,185 375,90 440,-35"],
          500, 0, 390, (395, -10)),
    "ध": (["240,480 228,545 165,575 98,545 78,470 110,390 185,345 320,345/ "
           "220,328 142,285 120,230 150,165 240,138 345,165 483,245",
           _up(483)], 593, 360, 483, (483, 0)),
    "न": ([_up(458), "180,362 180,262 160,232 118,275 74,335 95,362/ "
           "458,362/"], 568, 0, 458, (458, 0)),
    "प": ([_PA, _up(370)], 479, 0, 370, (370, 0)),
    "फ": ([_up(370), "76,575 76,315 112,236 210,203 300,225 370,292 440,355 "
           "520,380 605,345 650,265 620,165 530,70"], 733, 0, 370, (370, 0)),
    "ब": ([_up(384),
           "290,405 200,418 112,370 78,285 110,195 210,153 310,180 384,235",
           "134,356/ 318,222/"], 492, 0, 384, (384, 0)),
    "भ": (["55,448 45,505 75,555 130,573 190,550 212,490 212,240 200,184 "
           "160,205 110,268 130,294/ 468,294/", _up(468)],
          578, 340, 468, (468, 0)),
    "म": (["130,575 130,240 118,184 82,205 36,268 55,294/ 410,294/",
           _up(410)], 518, 0, 410, (410, 0)),
    "य": (["175,575 215,510 222,440 185,362 125,335 60,350/ 95,270 170,210 "
           "260,192 350,215 447,265", _up(447)], 556, 0, 447, (447, 0)),
    "र": ([_RA], 435, 0, 318, (330, 0)),
    "ल": ([_up(548), "548,378 440,362 375,300 322,205/ 352,285 300,350 "
           "220,379 130,350 78,260 100,150 180,72 290,15"],
          656, 0, 548, (548, 0)),
    "व": ([_up(361),
           "270,405 180,418 95,370 58,285 95,195 190,150 290,180 361,225"], 492, 0, 361, (361, 0)),
    "श": (["318,432 230,380 145,400 112,470 145,550 225,573 315,550 358,460 "
           "340,345 275,255 180,215 62,255/ 350,10/", _up(533)],
          646, 0, 533, (533, 0)),
    "ष": (["76,575 76,305 112,226 210,190 300,212 370,272", _up(370),
           "105,545/ 340,285/"], 479, 0, 370, (370, 0)),
    "स": ([_RA, "318,320/ 560,320/", _up(560)], 667, 0, 560, (560, 0)),
    "ह": (["375,575/ 375,407/ 115,407 78,372 98,315 150,258/ 250,256 360,232 "
           "412,170 370,85", "150,256 98,190 90,115 140,35 235,-15 370,-42"],
          486, 0, 375, (280, -60)),
    "क्ष": ([_up(503), "503,385 310,348 178,375 100,440 88,510 135,556 200,562 258,515 245,440 178,375 "
           "90,310 50,225 90,142 170,118 260,130 288,180 250,206 222,165 "
           "250,85 330,22"],
          609, 375, 503, (503, 0)),
    "त्र": ([_up(487), "62,325 170,382 270,410 350,352 455,262",
           "455,262/ 157,85/"],
          600, 0, 487, (487, 0)),
    "ज्ञ": ([_up(560), "560,410/ 125,410 80,380 100,318 160,265 210,255 285,268 340,262 "
           "360,200 330,130 260,96 170,85 90,97 80,135 125,132 200,75 330,-40"], 671, 0, 560, (560, 0)),
    "श्र": ([_up(525), "525,280 400,280 280,350 200,418 155,490 178,555 "
           "235,575 290,558 326,500 285,415 180,352 40,285",
           "415,262/ 168,105/"], 630, 420, 525, (525, 0)),

    # --- the vowels
    "अ": ([_A, _A_LINK, _up(595)], 717, 460, 595, (595, 0)),
    "इ": ([_I], 464, 0, 335, (230, 0)),
    "ई": ([_I, "420,862 320,866 268,820 256,740 280,655 335,575"],
          464, 0, 335, (230, 0)),
    "उ": (["425,575 468,500 468,410 420,338 340,318 245,318/ 370,318 "
           "470,270 510,165 475,75 370,30 270,65 160,200 72,395"],
          582, 0, 425, (370, 0)),
    "ऊ": (["425,575 468,500 468,410 420,338 340,318 245,318/ 370,318 "
           "470,270 510,165 475,75 370,30 270,65 160,200 72,395",
           "492,255 560,305 640,322 712,280 725,200 690,110 630,25"],
          804, 0, 425, (370, 0)),
    "ऋ": ([_up(495), "62,320 180,385 275,406 360,335 450,250", "450,250/ 160,72/",
           "495,270 610,300 705,350 748,400 735,440 700,440 688,400 "
           "735,325 785,230 780,130 720,60 630,32"], 850, 0, 495, (495, 0)),
    "ए": (["76,575/ 76,245/ 330,20 372,-40 345,-85 285,-100",
           "358,575 358,345 335,292 270,258"], 433, 0, 358, (330, -100)),
}

# A matra: where it stands, and its strokes. After and before: measured from
# the matra's own left edge, with its own room. Above and below: measured from
# the letter's stem on the line, or from its foot.
_E = "-232,870/ 0,575/"
_AI = "-290,758/ 0,575/"
_AI2 = "-132,880/ 0,575/"
MATRAS = {
    "ा": ("after", [_up(113)], 226),
    "ि": ("before", [], 226),       # its one stroke is _short_i()
    "ी": ("after", [], 226),        # its one stroke is _long_i()
    "ु": ("below", ["-51,-35 14,5 74,15 144,-15 164,-70 134,-140 14,-175 "
                    "-116,-145 -191,-80 -228,5"], 0),
    "ू": ("below", ["75,-141 20,-179 -60,-189 -125,-164 -142,-94 -105,-24 "
                    "0,1 120,-24 210,-94 248,-179"], 0),
    "ृ": ("below", ["67,2 -20,0 -95,-25 -124,-90 -100,-160 -20,-187 70,-180 "
                    "120,-150"], 0),
    "े": ("above", [_E], 0),
    "ै": ("above", [_AI, _AI2], 0),
    "ो": ("after", [_up(113), "-119,870/ 113,575/"], 226),
    "ौ": ("after", [_up(113), "-177,758/ 113,575/", "-19,880/ 113,575/"],
          226),
    "ं": ("above", ["6,786/ 34,754/"], 0),
    "ँ": ("above", ["-140,820 -115,745 0,692 115,745 140,820",
                    "-14,841/ 14,809/"], 0),
    "ः": ("after", ["96,466/ 124,434/", "96,136/ 124,104/"], 226),
}
# A matra that keeps the line on top going past it. The two dots do not.
NO_LINE = "ः"

# A matra below or beside its letter that its own place does not suit.
# Shapes of their own: the matra's strokes, and how wide the line is.
JOINED = {
    "रु": (["320,335 390,378 450,385 498,340 500,275 450,205 385,180 335,205"], 600),
    "रू": (["300,345 380,330 420,300/",
            "600,245 530,195 445,210 410,290 440,375 540,425 660,375 745,215"], 835),
}
# Moved: (down, how much of its left half is kept), clear of a dot or a tail.
_DOT = {"ु": (165, 1), "ू": (165, 1)}
_TAIL = {"ु": (0, .6)}
MOVED = {"ड़": _DOT, "ढ़": _DOT, "झ": {"ु": (60, .62), "ू": (60, 1)},
         "द": {"ु": (18, 1), "ू": (18, 1), "ृ": (45, 1)},
         "ज्ञ": {"ु": (45, .6), "ू": (20, 1)},
         "त": _TAIL, "ल": _TAIL, "श": _TAIL, "स": _TAIL, "क्ष": _TAIL}

ROWS = [("क वर्ग", "क ख ग घ ङ"), ("च वर्ग", "च छ ज झ ञ"),
        ("ट वर्ग", "ट ठ ड ढ ण ड़ ढ़"), ("त वर्ग", "त थ द ध न"),
        ("प वर्ग", "प फ ब भ म"), ("अंतःस्थ", "य र ल व"),
        ("ऊष्म", "श ष स ह"), ("संयुक्त", "क्ष त्र ज्ञ श्र")]
VOWELS = "अ आ इ ई उ ऊ ऋ ए ऐ ओ औ अं अः"
MATRA_ORDER = [("after", "ा ी ो ौ ः"), ("before", "ि"),
               ("below", "ु ू ृ"), ("above", "े ै ं ँ")]

# The barakhadi: a letter with each of these, one row a letter. Hindi writes no
# matra on nga and nya, and ri on these letters alone.
BARAKHADI = [""] + "ा ि ी ु ू ृ े ै ो ौ ं ः".split()
NO_ROW = "ङ ञ".split()
TAKES_RI = "क ग घ त द ध न प ब भ म व श स ह".split()

# How a letter is read, in letters every platform's fonts have. A capital is the
# tongue curled back: ट is "Ta" and त is "ta". Both were "ta", and so were
# eight more pairs. ं is read "am" and ँ "an" for the same reason.
SOUNDS = dict(zip(
    "क ख ग घ ङ च छ ज झ ञ ट ठ ड ढ ण ड़ ढ़ त थ द ध न प फ ब भ म य र ल व श ष स "
    "ह क्ष त्र ज्ञ श्र अ आ इ ई उ ऊ ऋ ए ऐ ओ औ अं अः".split(),
    "ka kha ga gha nga cha chha ja jha nya Ta Tha Da Dha Na Ra Rha ta tha da "
    "dha na pa pha ba bha ma ya ra la va sha Sha sa ha ksha tra gya shra a aa "
    "i ee u oo ri e ai o au am ah".split()))
MATRA_SOUNDS = dict(zip("ा ि ी ु ू ृ े ै ो ौ ं ँ ः".split(),
                        "aa i ee u oo ri e ai o au am an ah".split()))
# The vowel a matra is the short form of, and the letters it is written on after
# क: each of the three begins a word people know, or ends one.
MATRA_VOWEL = dict(zip("ा ि ी ु ू ृ े ै ो ौ ं ँ ः".split(),
                       "आ इ ई उ ऊ ऋ ए ऐ ओ औ अं अँ अः".split()))
MATRA_ON = {"ा": "म ल न", "ी": "न द ल", "ो": "म त ल", "ौ": "प म न", "ः": "त न छ",
            "ि": "च द म", "ु": "ग स ब", "ू": "फ द भ", "ृ": "ग म व",
            "े": "स म ल", "ै": "प म ब", "ं": "र प ब", "ँ": "ह म ब"}

WORDS_PLAIN = [
    ("घर", "ghar", "house"), ("जल", "jal", "water"), ("फल", "phal", "fruit"),
    ("नल", "nal", "tap"), ("बस", "bas", "bus"), ("वन", "van", "forest"),
    ("रथ", "rath", "chariot"), ("कमल", "kamal", "lotus"),
    ("नमक", "namak", "salt"), ("मटर", "maTar", "peas"),
    ("सड़क", "saRak", "road"), ("कलम", "kalam", "pen"),
    ("शहद", "shahad", "honey"), ("बतख", "batakh", "duck")]
WORDS_MATRA = [
    ("माला", "maala", "necklace"), ("नाव", "naav", "boat"),
    ("नदी", "nadee", "river"), ("पानी", "paanee", "water"),
    ("हाथी", "haathee", "elephant"), ("किताब", "kitaab", "book"),
    ("चिड़िया", "chiRiya", "bird"), ("गुलाब", "gulaab", "rose"),
    ("फूल", "phool", "flower"), ("दूध", "doodh", "milk"),
    ("सेब", "seb", "apple"), ("केला", "kela", "banana"),
    ("पैर", "pair", "foot"), ("मोर", "mor", "peacock"),
    ("तोता", "tota", "parrot"), ("पौधा", "paudha", "plant"),
    ("पतंग", "patang", "kite"), ("चाँद", "chaand", "moon")]

# (what, what is drawn here): no source showed the order of these. A person who
# writes Hindi by hand has the last word on them.
UNSEEN = [
    ("ँ", "After its letter, the bow and then the dot, before the line."),
]


# ---------------------------------------------------------------- geometry

def parse(text):
    """A stroke's text as [(x, y, corner)]."""
    out = []
    for word in text.lstrip("+").split():
        corner = word.endswith("/")
        x, y = word.rstrip("/").split(",")
        out.append((float(x), float(y), corner))
    return out


def _curve(pts, step):
    """A centripetal Catmull-Rom curve through pts."""
    if len(pts) == 2:
        return list(pts)
    first = (2 * pts[0][0] - pts[1][0], 2 * pts[0][1] - pts[1][1])
    last = (2 * pts[-1][0] - pts[-2][0], 2 * pts[-1][1] - pts[-2][1])
    p = [first] + list(pts) + [last]
    out = [pts[0]]
    for i in range(1, len(p) - 2):
        quad = p[i - 1:i + 3]
        t = [0.0]
        for a, b in zip(quad, quad[1:]):
            t.append(t[-1] + max(math.dist(a, b), 1e-6) ** 0.5)
        n = max(2, int(math.dist(quad[1], quad[2]) / step))
        for k in range(1, n + 1):
            u = t[1] + (t[2] - t[1]) * k / n

            def mix(a, b, ta, tb):
                w = (u - ta) / (tb - ta)
                return (a[0] + (b[0] - a[0]) * w, a[1] + (b[1] - a[1]) * w)
            a1 = mix(quad[0], quad[1], t[0], t[1])
            a2 = mix(quad[1], quad[2], t[1], t[2])
            a3 = mix(quad[2], quad[3], t[2], t[3])
            b1 = mix(a1, a2, t[0], t[2])
            b2 = mix(a2, a3, t[1], t[3])
            out.append(mix(b1, b2, t[1], t[2]))
    return out


def polyline(text, step=14):
    """The stroke as points close enough together to look like a curve."""
    pts, out, run = parse(text), [], []
    for i, (x, y, corner) in enumerate(pts):
        run.append((x, y))
        if (corner and len(run) > 1) or i == len(pts) - 1:
            if len(run) > 1:
                piece = _curve(run, step)
                out += piece if not out else piece[1:]
            run = [(x, y)]
    return out


def _short_i(stem):
    """The short i in one stroke: from the top of its letter's upright over to
    the left and down."""
    base = [(610, 575), (510, 725), (400, 800), (240, 835), (130, 790),
            (94, 690), (113, 575)]
    k = (226 + stem - 113) / (610 - 113.0)
    return _curve([(113 + (x - 113) * (k if x > 113 else 1), y)
                   for x, y in base], 14) + [(113, FOOT_Y)]


def _long_i(wide, stem):
    """The long i in one stroke: from the top of its letter's upright, or of its
    short stem where it has none, up, over to the right and down. Measured from
    the matra's own left edge."""
    start = stem - wide
    k = (113 - start) / 273.0
    arch = [(-160, 575), (-200, 710), (-155, 785), (-60, 820), (25, 805), (88, 745), (113, 665), (113, 575)]
    return _curve([(113 + (x - 113) * k, y) for x, y in arch], 14) + [(113, FOOT_Y)]


def syllable(text):
    """(strokes, wide, line) of a letter with or without a matra.

    strokes: [(points, part)], in writing order and without the line on top.
    part is "letter" or "matra", with a "+" when it comes after that line.
    line: the pieces of it, (from, to)."""
    whole = {"आ": "अा", "ऐ": "एे", "ओ": "अो", "औ": "अौ", "ड़": "ड़",
             "ढ़": "ढ़"}
    for k, v in whole.items():
        text = text.replace(k, v)
    base = max((k for k in LETTERS if text.startswith(k)), key=len)
    marks = text[len(base):]
    strokes, wide, start, stem, foot = LETTERS[base]
    left = 0
    letter = [(polyline(s), s[0] == "+") for s in strokes]
    out, before = [], []       # before: what stands there, written after it
    if base + marks in JOINED:
        own, end = JOINED[base + marks]
        return _pack([], letter, [polyline(s) for s in own], 0, (start, end), end)
    end = wide
    for m in marks:
        where, parts, room = MATRAS[m]
        lines = [polyline(s) for s in parts] or [_long_i(wide, stem)]
        if where == "before":
            before = [(_short_i(stem), "matra")]
            left = room
            continue
        if where == "after":
            dx, dy = end, 0
            if m not in NO_LINE:
                stem_now = end + 113
                end += room
                stem = stem_now
            else:
                out += [[(x + dx, y) for x, y in s] for s in lines]
                return _pack(before, letter, out, left, (start, end), end + room)
        elif where == "below":
            dx, dy = foot
            down, keep = MOVED.get(base, {}).get(m, (0, 1))
            dy -= down
            lines = [[(x * keep if x < 0 else x, y) for x, y in s] for s in lines]
        else:
            dx, dy = stem, 0
        out += [[(x + dx, y + dy) for x, y in s] for s in lines]
    return _pack(before, letter, out, left, (start, end), end)


def _pack(before, letter, marks, left, line, wide):
    """The short i stands at 0; all else moves right."""
    got = [([(x + left, y) for x, y in s], "letter" + "+" * late)
           for s, late in letter]
    got += before + [([(x + left, y) for x, y in s], "matra") for s in marks]
    a, b = line
    pieces = [(a + left, b + left)]
    if left:
        pieces = ([(0, b + left)] if a == 0
                  else [(0, left), (a + left, b + left)])
    return got, wide + left, pieces


def say(letter, matra):
    """How a letter with a matra is read: ka and aa give kaa."""
    return SOUNDS[letter][:-1] + MATRA_SOUNDS[matra]


def row(letter):
    """The matras of a letter's row in the barakhadi, the first of them none."""
    return [m for m in BARAKHADI if m != "ृ" or letter in TAKES_RI]


def on_letter(letter, matra):
    """A letter with a matra, for writing the matra only: (matra, letter), each
    a list of strokes. The matra has the piece of the line on top that is over
    it, last; the letter keeps its own."""
    got, wide, line = syllable(letter + matra)
    mine = [s for s, part in got if part == "matra"]
    rest = [s for s, part in got if part.startswith("letter")]
    where, _, room = MATRAS[matra]
    a, b = line[0][0], line[-1][1]
    if where == "after" and matra not in NO_LINE:
        cut = b - room
        mine.append([(cut, LINE_Y), (b, LINE_Y)])
        b = cut
    elif where == "before":
        mine.append([(a, LINE_Y), (room, LINE_Y)])
        line = [(max(p, room), q) for p, q in line if q > room]
    if where == "before":
        rest += [[(p, LINE_Y), (q, LINE_Y)] for p, q in line]
    else:
        rest.append([(a, LINE_Y), (b, LINE_Y)])
    return mine, rest


def meet(letter, matra):
    """A letter, a plus, and the vowel the matra is the short form of:
    (vowel, letter and plus), each a list of strokes."""
    first, wide = write(letter)
    x, y, arm = wide + 170, 270, 75
    rest = [s for s, _ in first] + [[(x - arm, y), (x + arm, y)], [(x, y + arm), (x, y - arm)]]
    return [[(px + x + 170, py) for px, py in s] for s, _ in write(MATRA_VOWEL[matra])[0]], rest


def split(word):
    """The syllables of a word: a letter and the matras on it."""
    word = word.replace("ड़", "ड़").replace("ढ़", "ढ़")
    out = []
    while word:
        base = max((k for k in list(LETTERS) + ["आ", "ऐ", "ओ", "औ"]
                    if word.startswith(k)), key=len)
        n = len(base)
        while n < len(word) and word[n] in MATRAS:
            n += 1
        out.append(word[:n])
        word = word[n:]
    return out


def write(text):
    """Everything of a letter, syllable or word, in the order it is written:
    ([(points, part)], width). part is letter, matra or line. Each letter and
    its matra, then the line on top, one stroke for each stretch without a gap,
    then what comes after that line, left to right."""
    strokes, late, x, pieces = [], [], 0, []
    for syl in split(text):
        got, wide, line = syllable(syl)
        for s, part in got:
            (late if part[-1] == "+" else strokes).append(
                ([(px + x, py) for px, py in s], part.rstrip("+")))
        for a, b in line:
            if pieces and abs(pieces[-1][1] - (a + x)) < 1:
                pieces[-1][1] = b + x
            else:
                pieces.append([a + x, b + x])
        x += wide
    for a, b in pieces:
        strokes.append(([(a, LINE_Y), (b, LINE_Y)], "line"))
    return strokes + late, x
