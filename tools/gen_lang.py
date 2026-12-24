# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Turn lang/*.po into what the firmware reads.

    python3 tools/gen_lang.py --sync    # add new strings to the .po files
    python3 tools/gen_lang.py           # write the tables and the glyphs

--sync needs only Python. Writing the tables needs HarfBuzz and FreeType.
On Linux they are the system's (Ubuntu: libharfbuzz0b, libfreetype6). Where
the system has none -- Windows, macOS -- tools/game_maker supplies both, and
the tables come out byte for byte the same:

  * HarfBuzz through the uharfbuzz wheel's Python API (WheelShaper), since
    it links HarfBuzz in and exports none of its C functions. Its shaping of
    every translated string was compared with Ubuntu's and is identical.
  * FreeType as tools/game_maker/ftraster: 2.13.2 built from source, without
    HarfBuzz, to WebAssembly, named by $GEN_LANG_FTRASTER ("<node>|<js>").
    Not a FreeType wheel: freetype-py's is built with HarfBuzz, which changes
    how the auto-hinter fits Devanagari, and a third of the glyphs came out a
    pixel different from Ubuntu's -- tables CI would then reject.

They are called directly, so
there is nothing to install with pip.

It writes five files, all committed:

    src/ui/LangStrings.cpp     the boards' translations, encoded
                               (ui/LangTable.h): the system screens only
    src/ui/LangGlyphs.cpp      the letters the panel's fonts lack, as bits
    host/src/HostLangStrings.cpp  the same for Linux and Android, with every
    host/src/HostLangGlyphs.cpp   game's words as well, compiled there in
                                  place of the two above
    host/src/HostLangGlyphs.h  which shape of the PC build's typeface each
                               of the host's private codes is

HOW HINDI GETS DRAWN. Devanagari cannot be drawn letter by letter: consonants
fuse, and the short i is written after its consonant and drawn before it.
That is a shaper's job, and a shaper does not fit on an ESP32. So the shaping
is done here: each word goes through HarfBuzz, and what comes out -- a glyph
and how far it is nudged -- is given a private code, the same wherever it
recurs. The string the firmware holds is the finished row of shapes, left to
right, and drawing it is drawing letters.

THE TYPEFACE is GNU FreeSans (GPL-3.0-or-later with the font exception),
host/fonts/FreeSans-Braino.ttf, the one the PC build draws all its text in.
Its README says where it came from and what was changed.
"""

import argparse
import ctypes as C
import os
import re
import sys
import unicodedata

import lang_catalog as catalog
import lang_font5x7
from check_licenses import header_for

ROOT = catalog.ROOT
FONT = os.path.join(ROOT, "host", "fonts", "FreeSans-Braino.ttf")
BLOCK = 8                        # LANG_BLOCK
PAGE = 64                        # LangText::PAGE_CODES
PRIVATE = 0xE000
PRIVATE_MAX = 512

# The panel's fonts, smallest first, and what each is drawn with here.
#
# `latin` is FreeSans' size in pixels an em at which its capitals are as tall
# as the panel font's: 10 rows in font 2 and 18 in font 4. Font 1 is drawn by
# hand (lang_font5x7.py). `baseline` is the row under a capital's foot.
#
# `hindi` is bigger than the letters beside it on purpose. Devanagari at font
# 1's eight rows is a smear; 13 pixels an em is the smallest at which every
# conjunct in these strings can still be told apart, and it needs 16 rows.
# `hindi_base` hangs it so that its body sits level with the Latin beside it
# and it runs over the cell about as far above as below.
SIZES = [
    dict(font=1, cell=8, baseline=7, latin=None, hindi=13, hindi_base=8),
    dict(font=2, cell=16, baseline=13, latin=14, hindi=15, hindi_base=12),
    dict(font=4, cell=26, baseline=19, latin=24.7, hindi=24, hindi_base=19),
]

# Cyrillic letters the panel's own fonts already have.
ALIASES = dict(zip("АВЕКМНОРСТХаеорсух", "ABEKMHOPCTXaeopcyx"))

# In the firmware whatever the strings use, so that a network's name or a
# string a later branch adds does not come out with holes in it.
ALWAYS = ("ÁÉÍÓÚÜÑáéíóúüñ¿¡ÀÂÆÇÈÊËÎÏÔŒÙÛŸàâæçèêëîïôœùûÿ«»°—–·×äöÄÖìòÌÒ"
          "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя")

# Typographic characters with a plain form the panel's fonts have.
PLAIN = {"’": "'", "‘": "'", "“": '"', "”": '"', "…": "...", " ": " ", " ": " "}

DEVANAGARI = re.compile(r"[ऀ-ॿ‌‍]+")


# ---- the font libraries ---------------------------------------------------

P = C.c_void_p


def load_library(*names, required=True):
    for name in names:
        if not name:
            continue
        try:
            return C.CDLL(name)
        except OSError:
            pass
    if not required:
        return None
    sys.exit("gen_lang: %s is not installed -- on Linux, apt install libharfbuzz0b "
             "libfreetype6; on Windows or macOS, run it from tools/game_maker, which "
             "supplies both" % names[0])


class ProcessRaster:
    """FreeType in another process ($GEN_LANG_FTRASTER: tools/game_maker's
    ftraster), asked exactly what Raster asks its library."""

    def __init__(self, spec, path):
        import subprocess
        node, js = spec.split("|", 1)
        self.proc = subprocess.Popen([node, js, path], stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, text=True, bufsize=1)
        self.indices = {}

    def _ask(self, line):
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        answer = self.proc.stdout.readline().strip()
        if not answer or answer == "err":
            sys.exit("gen_lang: the rasteriser could not answer %r" % line)
        return answer

    def index(self, code):
        if code not in self.indices:
            self.indices[code] = int(self._ask("i %d" % code))
        return self.indices[code]

    def glyph(self, index, pixels):
        w, h, left, top, advance, *bits = self._ask("g %d %r" % (index, pixels)).split(" ")
        w, h = int(w), int(h)
        bits = bits[0] if bits else ""
        rows = [[int(bits[y * w + x]) for x in range(w)] for y in range(h)]
        return rows, int(left), int(top), int(advance)


class GlyphInfo(C.Structure):
    _fields_ = [(n, C.c_uint32) for n in ("codepoint", "mask", "cluster", "var1", "var2")]


class GlyphPosition(C.Structure):
    _fields_ = [(n, C.c_int32) for n in ("x_advance", "y_advance", "x_offset", "y_offset")] + [
        ("var", C.c_uint32)]


class WheelShaper:
    """The same shaping through uharfbuzz, HarfBuzz's own Python binding, for
    a system with no libharfbuzz to load. Same calls, same order, same
    answer as Shaper."""

    def __init__(self, path):
        import uharfbuzz as hb
        self.hb = hb
        with open(path, "rb") as f:
            face = hb.Face(f.read())
        self.units = face.upem
        self.font = hb.Font(face)

    def shape(self, text):
        hb = self.hb
        buffer = hb.Buffer()
        buffer.add_utf8(text.encode("utf-8"))   # clusters in bytes, as Shaper's are
        buffer.guess_segment_properties()
        buffer.language = "hi"
        hb.shape(self.font, buffer)
        return [(i.codepoint, i.cluster, p.x_advance, p.x_offset, p.y_offset)
                for i, p in zip(buffer.glyph_infos, buffer.glyph_positions)]


class Shaper:
    """HarfBuzz on one font: text in, (glyph, cluster, advance, dx, dy) out."""

    @staticmethod
    def pick(path):
        """The system's HarfBuzz where there is one, else the wheel's."""
        if load_library("libharfbuzz.so.0", "libharfbuzz.0.dylib", required=False):
            return Shaper(path)
        try:
            return WheelShaper(path)
        except ImportError:
            load_library("libharfbuzz.so.0")   # says what to install
            raise

    def __init__(self, path):
        hb = self.hb = load_library("libharfbuzz.so.0", "libharfbuzz.0.dylib")
        for name in ("blob_create_from_file", "face_create", "font_create", "buffer_create",
                     "language_from_string", "buffer_get_glyph_infos",
                     "buffer_get_glyph_positions"):
            getattr(hb, "hb_" + name).restype = P
        face = hb.hb_face_create(P(hb.hb_blob_create_from_file(path.encode())), 0)
        self.units = hb.hb_face_get_upem(P(face))
        self.font = P(hb.hb_font_create(P(face)))
        self.language = P(hb.hb_language_from_string(b"hi", -1))

    def shape(self, text):
        hb = self.hb
        buffer = P(hb.hb_buffer_create())
        data = text.encode("utf-8")
        hb.hb_buffer_add_utf8(buffer, data, len(data), 0, len(data))
        hb.hb_buffer_guess_segment_properties(buffer)
        hb.hb_buffer_set_language(buffer, self.language)
        hb.hb_shape(self.font, buffer, None, 0)
        n = C.c_uint()
        infos = C.cast(hb.hb_buffer_get_glyph_infos(buffer, C.byref(n)), C.POINTER(GlyphInfo))
        spots = C.cast(hb.hb_buffer_get_glyph_positions(buffer, C.byref(n)),
                       C.POINTER(GlyphPosition))
        out = [(infos[i].codepoint, infos[i].cluster, spots[i].x_advance, spots[i].x_offset,
                spots[i].y_offset) for i in range(n.value)]
        hb.hb_buffer_destroy(buffer)
        return out


class FtVector(C.Structure):
    _fields_ = [("x", C.c_long), ("y", C.c_long)]


class FtGeneric(C.Structure):
    _fields_ = [("data", P), ("finalizer", P)]


class FtBitmap(C.Structure):
    _fields_ = [("rows", C.c_uint), ("width", C.c_uint), ("pitch", C.c_int),
                ("buffer", C.POINTER(C.c_ubyte)), ("num_grays", C.c_ushort),
                ("pixel_mode", C.c_ubyte), ("palette_mode", C.c_ubyte), ("palette", P)]


class FtSlot(C.Structure):
    _fields_ = [("library", P), ("face", P), ("next", P), ("glyph_index", C.c_uint),
                ("generic", FtGeneric), ("metrics", C.c_long * 8), ("linear_h", C.c_long),
                ("linear_v", C.c_long), ("advance", FtVector), ("format", C.c_int),
                ("bitmap", FtBitmap), ("left", C.c_int), ("top", C.c_int)]


class FtFace(C.Structure):
    _fields_ = [("num_faces", C.c_long), ("face_index", C.c_long), ("face_flags", C.c_long),
                ("style_flags", C.c_long), ("num_glyphs", C.c_long), ("family", C.c_char_p),
                ("style", C.c_char_p), ("num_sizes", C.c_int), ("sizes", P),
                ("num_charmaps", C.c_int), ("charmaps", P), ("generic", FtGeneric),
                ("bbox", C.c_long * 4), ("units", C.c_ushort), ("ascender", C.c_short),
                ("descender", C.c_short), ("height", C.c_short), ("max_w", C.c_short),
                ("max_h", C.c_short), ("ul_pos", C.c_short), ("ul_thick", C.c_short),
                ("glyph", C.POINTER(FtSlot))]


class Raster:
    """FreeType on one font, one bit a pixel. The automatic hinter is what
    makes it work: it puts every Devanagari letter's head line on the same row
    and gives every stem a whole number of pixels."""

    FLAGS = 4 | 8 | 0x20 | 2 << 16   # RENDER, NO_BITMAP, FORCE_AUTOHINT, TARGET_MONO

    @staticmethod
    def pick(path):
        """The system's FreeType where there is one, else $GEN_LANG_FTRASTER."""
        spec = os.environ.get("GEN_LANG_FTRASTER")
        if load_library("libfreetype.so.6", "libfreetype.6.dylib", required=False) or not spec:
            return Raster(path)
        return ProcessRaster(spec, path)

    def __init__(self, path):
        ft = self.ft = load_library("libfreetype.so.6", "libfreetype.6.dylib")
        library = P()
        ft.FT_Init_FreeType(C.byref(library))
        self.face = C.POINTER(FtFace)()
        if ft.FT_New_Face(library, path.encode(), 0, C.byref(self.face)) != 0:
            sys.exit("gen_lang: cannot open %s" % path)

    def index(self, code):
        return self.ft.FT_Get_Char_Index(self.face, C.c_ulong(code))

    def glyph(self, index, pixels):
        """(rows of 0 and 1, columns right of the pen, rows above the
        baseline, advance in pixels)"""
        self.ft.FT_Set_Char_Size(self.face, 0, C.c_long(round(pixels * 64)), 72, 72)
        if self.ft.FT_Load_Glyph(self.face, index, self.FLAGS) != 0:
            sys.exit("gen_lang: glyph %d will not load" % index)
        slot = self.face.contents.glyph.contents
        b = slot.bitmap
        rows = [[b.buffer[y * b.pitch + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(b.width)]
                for y in range(b.rows)]
        return rows, slot.left, slot.top, round(slot.advance.x / 64)


# ---- text to codes --------------------------------------------------------

class Codes:
    """The private codes: one for each shape-and-nudge Hindi needs."""

    # Nudges are kept to this many thousandths of an em, a third of a pixel
    # at the largest size, so that a mark a hair further right is not a
    # second glyph in flash.
    STEP = 15

    def __init__(self, shaper, raster):
        self.shaper, self.raster = shaper, raster
        self.shapes = {}             # (glyph, dx, dy, advance) -> private number
        self.words = {}              # (private numbers) -> the Hindi word they spell
        self.pairs = set()           # neighbours inside one syllable
        self.before = set()          # glyphs drawn with the one before them
        for code in (*range(0x900, 0x904), *range(0x93A, 0x950), 0x951, 0x952, 0x962, 0x963):
            if code not in (0x93D, 0x93F):
                self.before.add(raster.index(code))
        self.before.discard(0)
        self.after = {raster.index(0x93F)}   # the short i

    def word(self, text):
        out = []
        last = None
        for glyph, cluster, advance, dx, dy in self.shaper.shape(text):
            if glyph == 0:
                raise ValueError("the typeface has no shape for part of %r" % text)
            q = lambda v: round(v / self.STEP) * self.STEP
            shape = (glyph, q(dx), q(dy), advance)
            number = self.shapes.setdefault(shape, len(self.shapes))
            if advance == 0:
                self.before.add(glyph)
            if last and last[1] == cluster:
                self.pairs.add((last[0], glyph))
            last = (glyph, cluster)
            out.append(PRIVATE + number)
        self.words.setdefault(tuple(c - PRIVATE for c in out), text)
        return out

    def text(self, text):
        """`text` as the codes LangText::next() will read."""
        text = unicodedata.normalize("NFC", text)
        for fancy, plain in PLAIN.items():
            text = text.replace(fancy, plain)
        out = []
        at = 0
        for m in DEVANAGARI.finditer(text):
            out += [ord(c) for c in text[at:m.start()]] + self.word(m.group(0))
            at = m.end()
        return out + [ord(c) for c in text[at:]]

    def glue(self):
        """LANG_PRIVATE_GLUE: which neighbour each code is drawn with. A pair
        inside a syllable whose second half stands on its own has a first that
        does not -- a half consonant."""
        after = self.after | {a for a, b in self.pairs if b not in self.before}
        return [(1 if s[0] in self.before else 0) | (2 if s[0] in after else 0)
                for s in self.shapes]


def encode(codes, page):
    """Codes to the bytes LangText::next() reads."""
    out = bytearray()
    for code in codes:
        if code in page:
            out.append(0x80 | page[code])
        elif code >= PRIVATE:
            n = code - PRIVATE
            out += bytes((0xF8 | n >> 6, 0x80 | n & 0x3F))
        else:
            out += chr(code).encode("utf-8")
    return bytes(out)


def page_for(strings):
    """The PAGE codes a byte each saves the most on."""
    saved = {}
    for codes in strings:
        for code in codes:
            if code >= 0x80:
                saved[code] = saved.get(code, 0) + (
                    1 if code < 0x800 or code >= PRIVATE else 2)
    best = sorted(saved, key=lambda c: (-saved[c], c))[:PAGE]
    return {code: i for i, code in enumerate(sorted(best))}


# ---- the launcher's order ---------------------------------------------------

def filed_under(code, text):
    """The letter a title is filed under in the launcher's A to Z."""
    first = unicodedata.normalize("NFD", text)[0].upper()
    if code == "hi":
        # The vowels share one stop and the few titles in Latin letters
        # another: Hindi has more first letters than the rail has room for at
        # a size a finger or the d-pad can hit (LetterRail::MIN_PITCH).
        if "ऄ" <= first <= "औ":
            return "अ"
        return first if "क" <= first <= "ह" else "#"
    if first == "Е" or (code == "ru" and "А" <= first <= "Я"):
        return first
    return first if "A" <= first <= "Z" else "#"


def sort_entries(code, translated):
    """{title: "012Я"}: each title's place among them all and its letter."""
    def order(text):
        text = text.upper()
        if code == "hi":
            return text
        if code == "ru":
            return text.replace("Ё", "Е￿")
        return "".join(c for c in unicodedata.normalize("NFD", text)
                       if not unicodedata.combining(c))

    all_titles = catalog.titles()
    text_of = {t: translated.get(("", t)) or t for t in all_titles}

    def key(t):
        letter = filed_under(code, text_of[t])
        # Russian titles that stay in Latin letters come last, and '#' after
        # them.
        latin = code == "ru" and "A" <= letter <= "Z"
        # Two titles can share a translation; the English title settles them,
        # or the order would be the set's, which changes with Python's hash
        # seed from one run to the next.
        return (2 if letter == "#" else (1 if latin else 0), letter, order(text_of[t]), t)

    ranked = sorted(set(all_titles), key=key)
    return {t: "%03d%s" % (i, filed_under(code, text_of[t])) for i, t in enumerate(ranked)}


# ---- writing ----------------------------------------------------------------

BANNER = """/* GENERATED by tools/gen_lang.py from %s. Do not edit.
 * Inputs: %s */
"""


def c_string(data):
    """Bytes as a C string literal. Octal, whose three digits always end."""
    out = []
    for b in data:
        c = chr(b)
        if c in '"\\':
            out.append("\\" + c)
        elif 0x20 <= b < 0x7F:
            out.append(c)
        else:
            out.append("\\%03o" % b)
    return '"%s"' % "".join(out).replace("??", "?\\?")


def numbers(values, per_line=16, form="%d"):
    values = [form % v for v in values]
    return "\n".join("    " + ", ".join(values[i:i + per_line]) + ","
                     for i in range(0, len(values), per_line))


def write(path, text):
    with open(os.path.join(ROOT, path), "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


# Two sets of tables from the same .po files. The boards carry the system
# screens' strings alone: every game's words in four languages is about 150 KB
# more, and the app partition had 49 KB left (docs/LANGUAGES.md). Linux and
# Android carry every string; host/cmake/BrainoSources.cmake compiles their
# pair in place of the boards' (tools/check_platforms.py, REPLACED_OUTRIGHT).
SETS = [
    dict(name="the boards", keys=lambda keys: catalog.device_keys(keys),
         strings="src/ui/LangStrings.cpp", glyphs="src/ui/LangGlyphs.cpp", host_glyphs=None),
    dict(name="Linux and Android", keys=lambda keys: keys,
         strings="host/src/HostLangStrings.cpp", glyphs="host/src/HostLangGlyphs.cpp",
         host_glyphs="host/src/HostLangGlyphs.h"),
]


def generate():
    every = catalog.wanted()
    for one in SETS:
        print("%s:" % one["name"])
        write_set(one["keys"](every), one)


def write_set(keys, one):
    shaper, raster = Shaper.pick(FONT), Raster.pick(FONT)
    codes = Codes(shaper, raster)

    per_language = {}
    all_keys = set(keys) | {("sort", t) for t in catalog.titles()}
    for code, name in catalog.LANGUAGES:
        _, entries = catalog.read_po(code)
        for e in entries:
            # printf() reads the translation with the English's arguments: a
            # %s where it wrote %u is a crash on the device, not a typo.
            if e.text and catalog.placeholders(e.text) != catalog.placeholders(e.english):
                sys.exit("gen_lang: lang/%s.po: %r needs %s, in that order, and %r has %s"
                         % (code, e.english, catalog.placeholders(e.english) or "no placeholder",
                            e.text, catalog.placeholders(e.text) or "none"))
        translated = {e.key: e.text for e in entries if e.text and e.key in keys}
        for title, filed in sort_entries(code, translated).items():
            translated[("sort", title)] = filed
        per_language[code] = {
            key: codes.text(text) for key, text in translated.items()
            if text != key[1]}
    hindi_name = codes.text("हिन्दी")
    if len(codes.shapes) > PRIVATE_MAX:
        sys.exit("gen_lang: %d Hindi shapes, and LangText has room for %d"
                 % (len(codes.shapes), PRIVATE_MAX))

    hashes = {}
    for key in all_keys:
        h = catalog.hash_of(*key)
        if h in hashes:
            sys.exit("gen_lang: %r and %r have one hash" % (key, hashes[h]))
        hashes[h] = key
    order = [hashes[h] for h in sorted(hashes)]

    # ---- strings
    digest = catalog.digest()
    out = [header_for(".cpp"), BANNER % ("the .po files in lang/", digest),
           '#include "ui/LangTable.h"\n', "#include \"ui/LangText.h\"\n",
           "const uint16_t LANG_STRING_COUNT = %d;" % len(order),
           "const uint32_t LANG_HASHES[] = {",
           numbers([catalog.hash_of(*k) for k in order], 8, "0x%08xu"), "};\n",
           "const char LANG_HINDI_NAME[] = %s;\n" % c_string(encode(hindi_name, {})),
           "namespace {\n"]
    sizes = {}
    for code, name in catalog.LANGUAGES:
        strings = per_language[code]
        page = page_for(strings.values())
        table = sorted(page, key=page.get)
        pool, blocks, at = [], [], 0
        for i, key in enumerate(order):
            data = encode(strings.get(key, []), page)
            if i % BLOCK == 0:
                blocks.append(at)
            at += len(data) + 1
            # The English, for whoever reads a diff of this file.
            english = key[1].replace("\n", " ").replace("*/", "* /").replace("\\", "/")
            pool.append("    %s // %s" % (c_string(data + b"\0"), english))
        sizes[code] = at + 4 * len(blocks) + 2 * PAGE
        out += ["/* %s */" % name,
                "constexpr uint16_t PAGE_%s[LangText::PAGE_CODES] = {" % code.upper(),
                numbers(table + [0] * (PAGE - len(table)), 12, "0x%04x"), "};",
                "constexpr uint32_t BLOCKS_%s[] = {" % code.upper(), numbers(blocks, 12), "};",
                "constexpr char POOL_%s[] =" % code.upper(), "\n".join(pool), "    ;\n"]
    out += ["}  // namespace\n", "const LangStrings LANG_STRINGS[] = {"]
    for code, _ in catalog.LANGUAGES:
        u = code.upper()
        out.append("    {POOL_%s, BLOCKS_%s, PAGE_%s, %s},"
                   % (u, u, u, "true" if code == "hi" else "false"))
    out.append("};")
    write(one["strings"], "\n".join(out) + "\n")

    # ---- glyphs
    used = {c for strings in per_language.values() for text in strings.values()
            for c in text if 0x80 <= c < PRIVATE}
    unicode_codes = sorted(used | {ord(c) for c in ALWAYS})
    missing = [chr(c) for c in unicode_codes
               if chr(c) not in ALIASES and (raster.index(c) == 0
                                             or lang_font5x7.rows(chr(c)) is None)]
    if missing:
        sys.exit("gen_lang: no glyph for %s -- add it to tools/lang_font5x7.py and the font, "
                 "or write it another way" % " ".join(missing))
    bits = bytearray()
    placed = {}

    def place(rows):
        """Offset of these rows in the bit pool, sharing equal pictures."""
        packed = bytearray((sum(len(r) for r in rows) + 7) // 8)
        for i, bit in enumerate(b for r in rows for b in r):
            if bit:
                packed[i >> 3] |= 0x80 >> (i & 7)
        packed = bytes(packed)
        if packed not in placed:
            placed[packed] = len(bits)
            bits.extend(packed)
        return placed[packed]

    def trimmed(rows, x, top):
        """Without empty edges: (rows, x, top)."""
        while rows and not any(rows[0]):
            rows, top = rows[1:], top + 1
        while rows and not any(rows[-1]):
            rows = rows[:-1]
        while rows and not any(r[0] for r in rows):
            rows, x = [r[1:] for r in rows], x + 1
        while rows and not any(r[-1] for r in rows):
            rows = [r[:-1] for r in rows]
        return rows, x, top

    tables, above, below = [], [], []
    for size in SIZES:
        table = []
        for code in unicode_codes:
            letter = chr(code)
            if letter in ALIASES:
                table.append((0, 0, 0, 0, 0, 0, "'%s'" % ALIASES[letter], letter))
                continue
            if size["latin"] is None:
                rows, x, top, advance = lang_font5x7.rows(letter), 0, 0, 6
            else:
                rows, x, up, advance = raster.glyph(raster.index(code), size["latin"])
                top = size["baseline"] - up
            rows, x, top = trimmed(rows, x, top)
            table.append((place(rows), len(rows[0]), len(rows), x, top, advance, "0", letter))
        low = high = 0
        for glyph, dx, dy, advance in codes.shapes:
            scale = size["hindi"] / shaper.units
            rows, x, up, _ = raster.glyph(glyph, size["hindi"])
            rows, x, top = trimmed(rows, x + round(dx * scale),
                                   size["hindi_base"] - up - round(dy * scale))
            if rows:
                low, high = min(low, top), max(high, top + len(rows) - size["cell"])
            table.append((place(rows), len(rows[0]) if rows else 0, len(rows), x, top,
                          round(advance * scale), "0", ""))
        tables.append(table)
        above.append(-low)
        below.append(high)
    if len(bits) > 0xFFFF:
        sys.exit("gen_lang: the glyph pool has outgrown 16-bit offsets")

    glue = codes.glue()
    out = [header_for(".cpp"),
           BANNER % ("host/fonts/FreeSans-Braino.ttf (GNU FreeFont, GPL-3.0-or-later)\n"
                     " * and tools/lang_font5x7.py", digest),
           '#include "ui/LangTable.h"\n',
           "const uint16_t LANG_PRIVATE_COUNT = %d;" % len(glue),
           "const uint8_t LANG_PRIVATE_GLUE[] = {", numbers(glue, 32), "};\n",
           "const uint16_t LANG_CODE_COUNT = %d;" % len(unicode_codes),
           "const uint16_t LANG_CODES[] = {", numbers(unicode_codes, 12, "0x%04x"), "};\n",
           "const uint8_t LANG_TALL_ABOVE[LANG_FONTS] = {%s};" % ", ".join(map(str, above)),
           "const uint8_t LANG_TALL_BELOW[LANG_FONTS] = {%s};\n" % ", ".join(map(str, below)),
           "namespace {\n"]
    for size, table in zip(SIZES, tables):
        out.append("constexpr LangGlyph FONT_%d[] = {" % size["font"])
        for i in range(0, len(table), 4):
            out.append("    " + " ".join("{%d,%d,%d,%d,%d,%d,%s}," % g[:7]
                                         for g in table[i:i + 4]))
        out.append("};\n")
    out += ["}  // namespace\n",
            "const LangGlyph* const LANG_GLYPHS[LANG_FONTS] = {FONT_1, FONT_2, FONT_4};\n",
            "const uint8_t LANG_GLYPH_BITS[] = {", numbers(bits, 20, "0x%02x"), "};"]
    write(one["glyphs"], "\n".join(out) + "\n")
    if one["host_glyphs"] is None:
        report(keys, per_language, order, sizes, tables, bits, glue, unicode_codes, codes, above, below)
        return

    # ---- the PC build's
    out = [header_for(".h"), BANNER % ("host/fonts/FreeSans-Braino.ttf", digest),
           "#pragma once\n", "#include <cstdint>\n",
           "/* The shape of the embedded typeface each private code is, in font units:",
           " * the PC build draws Hindi from the outlines, at its own resolution. */",
           "struct HostLangGlyph { uint16_t glyph; int16_t dx, dy, advance; };\n",
           "constexpr int HOST_LANG_HINDI_PX[3] = {%s};      // an em, at fonts 1, 2 and 4"
           % ", ".join(str(s["hindi"]) for s in SIZES),
           "constexpr int HOST_LANG_HINDI_BASE[3] = {%s};    // the baseline's row in the cell\n"
           % ", ".join(str(s["hindi_base"]) for s in SIZES),
           "constexpr HostLangGlyph HOST_LANG_GLYPHS[] = {"]
    shapes = list(codes.shapes)
    for i in range(0, len(shapes), 6):
        out.append("    " + " ".join("{%d,%d,%d,%d}," % (g, dx, dy, adv)
                                     for g, dx, dy, adv in shapes[i:i + 6]))
    out.append("};")
    write(one["host_glyphs"], "\n".join(out) + "\n")
    write_words(one["glyphs"], codes.words)
    report(keys, per_language, order, sizes, tables, bits, glue, unicode_codes, codes, above, below)


def write_words(glyphs, words):
    """HostLangUtf8's table: every Hindi word the strings use, as the run of
    private codes it is drawn as and the UTF-8 it was shaped from. A phone is
    sent UTF-8 and shapes it itself; the codes are what tr() hands back.
    Sorted by the codes, for a binary search, and appended to the host's
    glyphs file: the boards have no phones to send it to."""
    ordered = sorted(words.items())
    shapes, shapes_at, text_at, size = [], [], [], 0
    for codes_of, word in ordered:
        shapes_at.append(len(shapes))
        shapes.extend(codes_of)
        text_at.append(size)
        size += len(word.encode("utf-8"))
    shapes_at.append(len(shapes))
    text_at.append(size)
    pool = ["    %s" % c_string(word.encode("utf-8")) for _, word in ordered]
    out = ["", "/* HostLangUtf8.h: each Hindi word, as the private codes it is drawn as and as UTF-8. */",
           '#include "HostLangUtf8.h"\n',
           "const uint32_t HOST_LANG_WORD_COUNT = %d;" % len(ordered),
           "const uint32_t HOST_LANG_WORD_SHAPES_AT[] = {", numbers(shapes_at, 12), "};",
           "const uint16_t HOST_LANG_WORD_SHAPES[] = {", numbers(shapes or [0], 16), "};",
           "const uint32_t HOST_LANG_WORD_TEXT_AT[] = {", numbers(text_at, 12), "};",
           "const char HOST_LANG_WORD_TEXT[] =", "\n".join(pool or ['    ""']), "    ;"]
    with open(os.path.join(ROOT, glyphs), "a", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(out) + "\n")
    print("Hindi words for the phones: %d, %d bytes of UTF-8" % (len(ordered), size))


def report(keys, per_language, order, sizes, tables, bits, glue, unicode_codes, codes, above, below):
    shapes = codes.shapes
    shared = 4 * len(order)
    glyph_bytes = len(bits) + 8 * sum(len(t) for t in tables) + len(glue) + 2 * len(unicode_codes)
    print("strings: %d, %d bytes of keys" % (len(order), shared))
    for code, name in catalog.LANGUAGES:
        done = sum(1 for k in keys if per_language[code].get(k))
        print("  %-8s %6d bytes, %d of %d differ from the English"
              % (name, sizes[code], done, len(keys)))
    print("glyphs: %d Unicode, %d Hindi shapes, %d bytes at three sizes (%d of them ink)"
          % (len(unicode_codes), len(shapes), glyph_bytes, len(bits)))
    print("Hindi runs over the cell by %s rows above and %s below" % (above, below))
    print("total: %d bytes" % (shared + sum(sizes.values()) + glyph_bytes))


HEADER = """# Braino! in {name}.
#
# MACHINE-DRAFTED, AND WAITING FOR A READER. These translations were drafted
# with an AI tool and no {name} speaker has been through them yet. Every entry
# marked "fuzzy" is such a draft: it is used on the device as it stands, and
# taking the mark off is how you say you have read it and it is right. Poedit
# opens this file and shows them as "Needs work".
#
# The words are for young players: short, plain, informal. docs/LANGUAGES.md
# has the rest -- how wide a string may be, what %s and %d are for."""


def sync():
    """Give every .po the strings the source asks for now, in its order."""
    keys = catalog.wanted()
    for code, name in catalog.LANGUAGES:
        header, entries = catalog.read_po(code)
        have = {e.key: e for e in entries}
        new = [have.get(key) or catalog.Entry(*key) for key in keys]
        dropped = [e for e in entries if e.key not in keys]
        catalog.write_po(code, name, header or (header_for(".po") + "#\n"
                                                + HEADER.replace("{name}", name)), new, keys)
        print("%s: %d strings, %d without a translation, %d dropped, %d drafts"
              % (code, len(new), sum(not e.text for e in new), len(dropped),
                 sum(e.draft for e in new)))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--sync", action="store_true",
                        help="bring the .po files' strings up to date with the source")
    if parser.parse_args().sync:
        sync()
    else:
        generate()


if __name__ == "__main__":
    main()
