#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Site pages that are a document in the repository, rendered.

The privacy policy and the learning-design write-up are each written once, as
Markdown in the repository, and published on the site from that one copy. A
policy kept twice -- once in PRIVACY.md and once in a page template -- is two
policies, and on the day they disagree the one a reader believes is wrong.

So the page is the document. This renders the small subset of Markdown those
documents use (headings, paragraphs, lists, pipe tables, fenced code, links,
emphasis) and nothing more, because a renderer that guesses is how a page
quietly shows something different from the file. Anything it does not know
how to render stops the build instead.

A relative link in the document is checked to name a file that exists and is
turned into a link to that file on GitHub, so a page on the site never points
at a path that only made sense inside the repository.

    python tools/doc_pages.py            check every page's document
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# (output page, source document, title, description). The order is the order
# they are linked in.
PAGES = (
    ("privacy.html", "PRIVACY.md", "Braino! privacy policy",
     "What Braino stores, what it sends, and how to erase it -- the privacy "
     "policy, built from an audit of the code."),
    ("learning.html", os.path.join("docs", "RESEARCH.md"),
     "Braino! learning design",
     "The learning research behind Braino's shared engine: spaced practice, "
     "retrieval, adaptive levels, feedback, and its limits."),
    ("design.html", os.path.join("docs", "DESIGN.md"),
     "How Braino! works inside",
     "Braino's system design: one C++ source for ESP32 boards, handhelds and "
     "televisions, without a framebuffer or a heap, with sandboxed games from "
     "a card."),
)


class DocError(Exception):
    pass


def _escape(text):
    return (text.replace("&", "&amp;").replace("<", "&lt;")
                .replace(">", "&gt;").replace('"', "&quot;"))


def _slug(text):
    text = re.sub(r"<[^>]+>", "", text).lower()
    text = re.sub(r"[^a-z0-9 -]", "", text)
    return re.sub(r"[ ]+", "-", text.strip())


def _link_target(url, source, repo, problems):
    """An absolute URL or an anchor is kept; a relative path must exist."""
    if re.match(r"^(https?:|mailto:|#)", url):
        return url
    path, _, anchor = url.partition("#")
    base = os.path.dirname(os.path.join(ROOT, source))
    full = os.path.normpath(os.path.join(base, path))
    if not os.path.exists(full):
        problems.append("%s links %s, which does not exist" % (source, url))
        return url
    rel = os.path.relpath(full, ROOT).replace(os.sep, "/")
    kind = "tree" if os.path.isdir(full) else "blob"
    target = "%s/%s/main/%s" % (repo, kind, rel)
    return target + ("#" + anchor if anchor else "")


def _inline(text, source, repo, problems):
    # Code spans first, kept away from every other rule.
    spans = []

    def keep(m):
        spans.append("<code>%s</code>" % _escape(m.group(1)))
        return "\x00%d\x00" % (len(spans) - 1)

    text = re.sub(r"`([^`]+)`", keep, text)
    links = []

    def link(m):
        label, url = m.group(1), m.group(2)
        href = _link_target(url, source, repo, problems)
        links.append((label, href))
        return "\x01%d\x01" % (len(links) - 1)

    text = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", link, text)

    # <https://...> is a link that is its own label, kept as it is written.
    def address(m):
        spans.append('<a href="%s" rel="noopener">%s</a>' % ((_escape(m.group(1)),) * 2))
        return "\x00%d\x00" % (len(spans) - 1)

    text = re.sub(r"<(https?://[^\s<>]+)>", address, text)
    html = _escape(text)
    html = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", html)
    html = re.sub(r"(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])", r"<em>\1</em>", html)
    html = re.sub(r"(?<![\w])_(?!\s)(.+?)(?<!\s)_(?![\w])", r"<em>\1</em>", html)
    html = html.replace(" -- ", " &mdash; ")

    def unlink(m):
        label, href = links[int(m.group(1))]
        inner = _inline(label, source, repo, problems)
        ext = ' rel="noopener"' if href.startswith("http") else ""
        return '<a href="%s"%s>%s</a>' % (_escape(href), ext, inner)

    html = re.sub(r"\x01(\d+)\x01", unlink, html)
    return re.sub(r"\x00(\d+)\x00", lambda m: spans[int(m.group(1))], html)


def _cells(line):
    line = line.strip()
    if line.startswith("|"):
        line = line[1:]
    if line.endswith("|"):
        line = line[:-1]
    # A pipe inside a code span is part of the cell.
    cells, buf, code = [], "", False
    for ch in line:
        if ch == "`":
            code = not code
        if ch == "|" and not code:
            cells.append(buf.strip())
            buf = ""
        else:
            buf += ch
    cells.append(buf.strip())
    return cells


def render(markdown, source, repo):
    """Markdown -> (title, html). Raises DocError listing every problem."""
    problems = []
    figures = 0
    markdown = re.sub(r"<!--.*?-->", "", markdown, flags=re.S)
    lines = markdown.split("\n")
    out = []
    title = None
    i = 0
    para = []

    def flush():
        if para:
            out.append("<p>%s</p>" % _inline(" ".join(para), source, repo, problems))
            del para[:]

    while i < len(lines):
        line = lines[i]
        stripped = line.strip()
        if not stripped:
            flush()
            i += 1
            continue
        if stripped.startswith("```"):
            flush()
            block = []
            i += 1
            while i < len(lines) and not lines[i].strip().startswith("```"):
                block.append(lines[i])
                i += 1
            i += 1
            out.append("<pre><code>%s</code></pre>" % _escape("\n".join(block)))
            continue
        m = re.match(r"^(#{1,4})\s+(.*)$", stripped)
        if m:
            flush()
            level = len(m.group(1))
            inner = _inline(m.group(2), source, repo, problems)
            if level == 1 and title is None:
                title = re.sub(r"<[^>]+>", "", inner)
            out.append('<h%d id="%s">%s</h%d>'
                       % (level, _slug(inner), inner, level))
            i += 1
            continue
        if re.match(r"^(-{3,}|\*{3,})$", stripped):
            flush()
            out.append("<hr>")
            i += 1
            continue
        if stripped.startswith("|") and i + 1 < len(lines) and \
                re.match(r"^\|?\s*:?-{3,}", lines[i + 1].strip()):
            flush()
            head = _cells(stripped)
            i += 2
            rows = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                rows.append(_cells(lines[i]))
                i += 1
            html = ['<div class="table"><table><thead><tr>']
            html += ["<th>%s</th>" % _inline(c, source, repo, problems) for c in head]
            html.append("</tr></thead><tbody>")
            for row in rows:
                if len(row) != len(head):
                    problems.append("%s: a table row has %d cells, its head %d: %s"
                                    % (source, len(row), len(head), "|".join(row)))
                html.append("<tr>%s</tr>" % "".join(
                    "<td>%s</td>" % _inline(c, source, repo, problems) for c in row))
            html.append("</tbody></table></div>")
            out.append("".join(html))
            continue
        m = re.match(r"^([-*]|\d+\.)\s+(.*)$", stripped)
        # In a paragraph only "1." begins a list, as on GitHub: a date or a
        # year can land at the start of a wrapped line.
        if m and para and m.group(1)[0].isdigit() and m.group(1) != "1.":
            m = None
        if m and not line.startswith("    "):
            flush()
            ordered = m.group(1)[0].isdigit()
            items = []
            while i < len(lines):
                cur = lines[i]
                mm = re.match(r"^([-*]|\d+\.)\s+(.*)$", cur.strip())
                if mm and not cur.startswith("  "):
                    items.append([mm.group(2)])
                elif cur.strip() and cur.startswith("  ") and items:
                    items[-1].append(cur.strip())
                elif not cur.strip():
                    # A blank line ends the list unless the next line is
                    # another item of it.
                    nxt = lines[i + 1] if i + 1 < len(lines) else ""
                    if not re.match(r"^([-*]|\d+\.)\s+", nxt.strip()) or nxt.startswith("  "):
                        break
                else:
                    break
                i += 1
            tag = "ol" if ordered else "ul"
            out.append("<%s>%s</%s>" % (tag, "".join(
                "<li>%s</li>" % _inline(" ".join(item), source, repo, problems)
                for item in items), tag))
            continue
        if stripped.startswith(">"):
            flush()
            quote = []
            while i < len(lines) and lines[i].strip().startswith(">"):
                quote.append(lines[i].strip()[1:].strip())
                i += 1
            out.append("<blockquote><p>%s</p></blockquote>"
                       % _inline(" ".join(quote), source, repo, problems))
            continue
        # A picture on a line of its own: one of docs/design/'s diagrams, which
        # gen_site.py copies beside the pages.
        m = re.match(r"^!\[([^\]]+)\]\((design/[a-z0-9-]+\.svg)\)$", stripped)
        if m:
            flush()
            if not os.path.isfile(os.path.join(ROOT, os.path.dirname(source), m.group(2))):
                problems.append("%s: no picture %s" % (source, m.group(2)))
            # Every diagram has a number and says what it shows, on the line
            # under it: "*Figure 3. What it shows.*"
            figures += 1
            under = lines[i + 1].strip() if i + 1 < len(lines) else ""
            caption = re.match(r"^\*Figure (\d+)\. (.+)\*$", under)
            if not caption or int(caption.group(1)) != figures:
                problems.append("%s: under %s there must stand '*Figure %d. What it shows.*'"
                                % (source, m.group(2), figures))
                i += 1
                continue
            out.append('<figure class="art"><img src="%s" alt="%s" width="860" loading="lazy">'
                       '<figcaption><b>Figure %d.</b> %s</figcaption></figure>'
                       % (m.group(2), _escape(m.group(1)), figures, _escape(caption.group(2))))
            i += 2
            continue
        if stripped.startswith("<"):
            problems.append("%s: raw HTML is not rendered: %s" % (source, stripped[:60]))
        para.append(stripped)
        i += 1
    flush()
    if title is None:
        problems.append("%s has no top-level heading" % source)
    if problems:
        raise DocError("\n".join(problems))
    return title, "\n".join(out)


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as handle:
        return handle.read()


# Rendered on every check: some Markdown, and the page it has to make.
SAMPLES = (
    ("Checked on 3 December\n2026. Titles are as given.\n\n- One\n- Two",
     "<p>Checked on 3 December 2026. Titles are as given.</p>\n"
     "<ul><li>One</li><li>Two</li></ul>"),
    ("Two steps:\n1. One\n2. Two",
     "<p>Two steps:</p>\n<ol><li>One</li><li>Two</li></ol>"),
    ("See <https://doi.org/10.1/a_b_c>.",
     '<p>See <a href="https://doi.org/10.1/a_b_c" rel="noopener">'
     'https://doi.org/10.1/a_b_c</a>.</p>'),
)


def validate(repo="https://github.com/iamankushpandit/Gume"):
    """Every page's document renders, every relative link resolves, and the
    samples come out as they should."""
    problems = []
    for markdown, page in SAMPLES:
        made = render("# Sample\n\n" + markdown, "a sample", repo)[1].split("\n", 1)[1]
        if made != page:
            problems.append("tools/doc_pages.py: %r is rendered as %s, not %s"
                            % (markdown, made, page))
    for _, source, _, _ in PAGES:
        if not os.path.exists(os.path.join(ROOT, source)):
            problems.append("%s is published on the site but does not exist" % source)
            continue
        try:
            render(read(source), source.replace(os.sep, "/"), repo)
        except DocError as error:
            problems.extend(str(error).splitlines())
    return problems


def main():
    problems = validate()
    for problem in problems:
        print("ERROR: " + problem)
    if not problems:
        print("OK: %d document page(s) render, every relative link resolves."
              % len(PAGES))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
