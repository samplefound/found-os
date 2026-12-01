#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Builds the web page's bundle (src/melodee/web/web_bundle.h).

The device page, the files page, the quickstart and the user guide are HTML pages in the shell of
src/melodee/web/static/shell.html, in the look of Sample Found's FM-1 manual pages (Worn PK, 2026-11-30, from
mockups/found-os-web): every page opens with its number, its headline and two lines (static/ledes.json), and a
docs page lists its parts under the number and shows one at a time. The bundle carries the style sheet, the
script, the page's two typefaces (assets/fonts/oswald, assets/fonts/ibm-plex-mono) and every image the docs show,
so the page needs nothing from the internet. The docs are converted from their Markdown here: headings,
paragraphs, lists, tables, images, links, bold and code, which is all the user docs use. Links between them become
the page's own; links to other files go to the repository on GitHub.

Usage: web_bundle.py OUT.bin
"""
import html
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
STATIC = ROOT / "src/melodee/web/static"
FONTS = ROOT / "assets/fonts"
REPO = "https://github.com/samplefound/found-os/blob/main/"
TYPES = {".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8",
         ".js": "text/javascript; charset=utf-8", ".png": "image/png", ".svg": "image/svg+xml",
         ".woff2": "font/woff2"}


def slug(text):
    """A heading's anchor as GitHub makes it."""
    text = re.sub(r"<[^>]+>", "", text).strip().lower()
    text = re.sub(r"[^\w\- ]", "", text)
    return text.replace(" ", "-")


def page_of(path):
    """The page a docs file is served as, or None."""
    rel = path.relative_to(DOCS).as_posix() if path.is_relative_to(DOCS) else None
    if rel == "QUICKSTART.md":
        return "/docs/quickstart"
    if rel == "GUIDE.md":
        return "/docs/manual"
    if rel and rel.startswith("guide/") and rel.endswith(".md"):
        return "/docs/manual/" + rel[len("guide/"):-3]
    return None


class Converter:
    def __init__(self, source, figs=""):
        self.source = source
        self.figs, self.fig = figs, 0  # the figures' numbers: "09" makes Fig 09.1, 09.2, ...
        self.images = set()
        self.headings = []  # (level, text, id)
        self.ids = {}

    def href(self, target):
        if re.match(r"[a-z]+:", target) or target.startswith("#"):
            return target
        path, _, anchor = target.partition("#")
        resolved = (self.source.parent / path).resolve()
        page = page_of(resolved)
        if page:
            return page + ("#" + anchor if anchor else "")
        return REPO + resolved.relative_to(ROOT).as_posix() + ("#" + anchor if anchor else "")

    def image(self, target):
        resolved = (self.source.parent / target).resolve()
        rel = resolved.relative_to(DOCS / "images").as_posix()
        self.images.add(rel)
        return "/img/" + rel

    def inline(self, text):
        codes = []

        def keep(match):
            codes.append("<code>" + html.escape(match.group(1)) + "</code>")
            return "\x00%d\x00" % (len(codes) - 1)

        text = re.sub(r"`([^`]+)`", keep, text)
        text = html.escape(text, quote=False)
        text = re.sub(r"!\[([^\]]*)\]\(([^)\s]+)\)",
                      lambda m: '<img src="%s" alt="%s" loading="lazy">' % (self.image(m.group(2)), html.escape(m.group(1))), text)
        text = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", lambda m: self.link(m.group(1), m.group(2)), text)
        text = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", text)
        # A button or knob printed on the MPC (SHIFT, K1, PAD BANK): drawn as a key.
        text = re.sub(r"<strong>((?=[^<]*[A-Z])[A-Z0-9][A-Z0-9 +\-/.]*)</strong>", r'<span class="ui">\1</span>', text)
        text = re.sub(r"(?<![\w*])\*(\S(?:.*?\S)?)\*(?![\w*])", r"<em>\1</em>", text)
        return re.sub("\x00(\\d+)\x00", lambda m: codes[int(m.group(1))], text)

    def link(self, label, target):
        target = self.href(html.unescape(target))
        outside = target.startswith("http")
        return '<a href="%s"%s>%s</a>' % (html.escape(target), ' target="_blank" rel="noopener"' if outside else "", label)

    def heading(self, level, text):
        base = slug(text)
        n = self.ids.get(base, 0)
        self.ids[base] = n + 1
        anchor = base if n == 0 else "%s-%d" % (base, n)
        body = self.inline(text)
        self.headings.append((level, body, anchor))
        return '<h%d id="%s">%s</h%d>' % (level, anchor, body, level)

    def table(self, rows):
        def cells(line):
            line = line.strip().strip("|")
            return [c.strip().replace("\\|", "|") for c in re.split(r"(?<!\\)\|", line)]

        head, aligns = cells(rows[0]), cells(rows[1])
        align = ["right" if a.endswith(":") and not a.startswith(":") else "center" if a.startswith(":") and a.endswith(":") else ""
                 for a in aligns]

        def row(tag, values):
            out = []
            for i, v in enumerate(values):
                a = ' style="text-align:%s"' % align[i] if i < len(align) and align[i] else ""
                out.append("<%s%s>%s</%s>" % (tag, a, self.inline(v), tag))
            return "<tr>" + "".join(out) + "</tr>"

        body = "".join(row("td", cells(r)) for r in rows[2:])
        return '<div class="table"><table><thead>%s</thead><tbody>%s</tbody></table></div>' % (row("th", head), body)

    def lists(self, items):
        """items: (indent, ordered, text). Nested by indent."""
        out, stack = [], []  # stack of (indent, tag)
        for indent, ordered, text in items:
            tag = "ol" if ordered else "ul"
            while stack and indent < stack[-1][0]:
                out.append("</li></%s>" % stack.pop()[1])
            if not stack or indent > stack[-1][0]:
                out.append("<%s>" % tag)
                stack.append((indent, tag))
            else:
                out.append("</li>")
            out.append("<li>" + self.inline(text))
        while stack:
            out.append("</li></%s>" % stack.pop()[1])
        return "".join(out)

    def convert(self, text):
        lines = text.split("\n")
        out, i = [], 0
        item = re.compile(r"^( *)([-*]|\d+\.) +(.*)$")
        while i < len(lines):
            line = lines[i]
            if not line.strip():
                i += 1
                continue
            m = re.match(r"^(#{1,6}) +(.*)$", line)
            if m:
                out.append(self.heading(len(m.group(1)), m.group(2).strip()))
                i += 1
                continue
            if re.match(r"^-{3,}\s*$", line):
                out.append("<hr>")
                i += 1
                continue
            if line.startswith("|") and i + 1 < len(lines) and re.match(r"^\|?\s*:?-+", lines[i + 1]):
                rows = []
                while i < len(lines) and lines[i].startswith("|"):
                    rows.append(lines[i])
                    i += 1
                out.append(self.table(rows))
                continue
            if item.match(line):
                items = []
                while i < len(lines):
                    line = lines[i]
                    m = item.match(line)
                    if m:
                        items.append([len(m.group(1)), m.group(2)[0].isdigit(), m.group(3)])
                    elif line.strip() and (line.startswith(" ") or lines[i - 1].strip()):
                        # an item's next line: indented, or straight after it (no blank line between)
                        if lines[i - 1].strip() or line.startswith(" "):
                            items[-1][2] += " " + line.strip()
                    elif not line.strip():
                        nxt = next((l for l in lines[i + 1:] if l.strip()), "")
                        if not (item.match(nxt) or nxt.startswith("  ")):
                            break
                    else:
                        break
                    i += 1
                out.append(self.lists(items))
                continue
            para = []
            while i < len(lines) and lines[i].strip() and not re.match(r"^(#{1,6} |\||-{3,}\s*$)", lines[i]) and not item.match(lines[i]):
                para.append(lines[i].strip())
                i += 1
            body = self.inline(" ".join(para))
            if re.fullmatch(r'<img [^>]+>', body):
                alt = re.search(r'alt="([^"]*)"', body).group(1)
                self.fig += 1
                wide = ' class="wide"' if "/img/guide/" in body else ""
                cap = "<b>Fig %s.%d</b>%s" % (self.figs, self.fig, " &middot; " + alt if alt else "") if self.figs else alt
                out.append('<figure%s><span class="bez">%s</span>%s</figure>' % (wide, body, "<figcaption>%s</figcaption>" % cap if cap else ""))
            else:
                out.append("<p>%s</p>" % body)
        return "\n".join(out)


def nav_lines_out(text):
    """A chapter's "Previous · Contents · Next" lines and the rule before the last: the page draws its own."""
    lines = [l for l in text.split("\n") if not re.match(r"^(Previous:|Next:|\[Contents\])", l.strip())]
    while lines and (not lines[-1].strip() or re.match(r"^-{3,}\s*$", lines[-1])):
        lines.pop()
    return "\n".join(lines)


def chapters():
    """The guide's chapters in GUIDE.md's order: (slug, title, sections)."""
    out = []
    for line in (DOCS / "GUIDE.md").read_text().split("\n"):
        m = re.match(r"^\d+\. \[([^\]]+)\]\(guide/([\w-]+)\.md\)", line)
        if m:
            out.append([m.group(2), m.group(1), []])
        m = re.match(r"^ +- \[([^\]]+)\]\(guide/[\w-]+\.md#([\w-]+)\)", line)
        if m and out:
            out[-1][2].append((m.group(1), m.group(2)))
    return out


LEDES = json.loads((STATIC / "ledes.json").read_text())
TABS = [("device", "Device", "/"), ("files", "Files", "/files"), ("quickstart", "Quickstart", "/docs/quickstart"),
        ("manual", "Manual", "/docs/manual")]


def shell(title, active, main, nxt=None, count=None):
    """A page in the shell: the header's tabs, Next and where you are; main is the page under the header."""
    tabs = "".join('<a class="tab" href="%s"%s><b>%02d</b> %s</a>' % (href, ' aria-current="page"' if key == active else "", n + 1, name)
                   for n, (key, name, href) in enumerate(TABS))
    nx = ('<div class="nx"><a class="btn2" href="%s"><em>Next: %s</em><span>&rarr;</span></a></div>' % (nxt[0], html.escape(nxt[1]))
          if nxt else '<div class="nx none"></div>')
    ct = '<div class="cnt">%s</div>' % count if count else '<div class="cnt none"></div>'
    page = (STATIC / "shell.html").read_text()
    return (page.replace("{{title}}", html.escape(title))
                .replace("{{wordmark}}", (STATIC / "wordmark.svg").read_text().strip())
                .replace("{{tabs}}", tabs).replace("{{next}}", nx).replace("{{count}}", ct)
                .replace("{{main}}", main))


def opener(num, title, key):
    """Opener A, as every FM-1 page has it: the outlined number, the headline (one line: --n shrinks a long one to
    fit), and the page's two lines from ledes.json, the version running filled in by app.js."""
    lines = [html.escape(l).replace("{version}", "<span data-version></span>") for l in LEDES.get(key, [])]
    if key == "device" and lines:  # app.js says so here when the MPC stops answering
        lines[0] = '<span id="device-line">%s</span>' % lines[0]
    lede = '<p class="lede">%s</p>' % "<br>".join(lines) if lines else ""
    return ('<section class="open g"><div class="num"><span>%s</span></div><div class="ttl">'
            '<h1 class="hx" style="--n:%d">%s</h1>%s</div></section>' % (num, len(title), html.escape(title), lede))


def parts_of(body, title):
    """A docs page's parts, split at its h2s: [(label, number, id, html)]. Text before the first h2 is a part of
    its own, named for the page, when it's more than a few lines; otherwise it opens the first part."""
    pieces = re.split(r'(<h2 id="[^"]+">.*?</h2>)', body)
    intro, out = pieces[0].strip(), []
    for i in range(1, len(pieces), 2):
        m = re.match(r'<h2 id="([^"]+)">(.*?)</h2>', pieces[i])
        label = re.sub(r"<[^>]+>", "", m.group(2))
        n = re.match(r"(\d+)\. (.*)", label)
        out.append([n.group(2) if n else label, n and int(n.group(1)), m.group(1), pieces[i] + pieces[i + 1]])
    if not out:
        return [[title, None, "start", intro]]
    if len(re.sub(r"<[^>]+>", "", intro)) > 400:
        out.insert(0, [title, None, "start", intro])
    elif intro:
        out[0][3] = intro + out[0][3]
    return out


def docs_page(num, title, key, body, active, nxt, count, side="", numbered=True):
    parts = parts_of(body, title)
    nav, secs = [], []
    for k, (label, n, anchor, part) in enumerate(parts):
        b = "%02d" % n if n else ("%02d" % (k + 1) if numbered else "")
        nav.append('<a class="part" href="#%s" data-part="%s"%s><b>%s</b><span>%s</span></a>'
                   % (anchor, anchor, ' aria-current="true"' if k == 0 else "", b, html.escape(label)))
        secs.append('<section data-sec="%s"%s%s>%s</section>' % (anchor, ' id="start"' if anchor == "start" else "",
                                                                  ' hidden="until-found"' if k else "", part))
    main = opener(num, title, key) + (
        '<section class="wel docs g"><div class="whats"><div class="parts"><details class="menu" open><summary>%d parts</summary>%s</details>%s'
        '</div></div><div class="shot"><article class="prose">%s<nav class="pager" id="pager"></nav></article></div></section>'
        % (len(parts), "".join(nav), side, "".join(secs)))
    return shell(title + " · Found OS", active, main, nxt, count)


def main():
    out_path = Path(sys.argv[1])
    files, images = {}, set()

    files["/app.css"] = (STATIC / "app.css").read_text()
    files["/app.js"] = (STATIC / "app.js").read_text()
    files["/font/oswald.woff2"] = (FONTS / "oswald/oswald-latin.woff2").read_bytes()
    for w in ("400", "500", "700"):
        files["/font/plex-mono-%s.woff2" % w] = (FONTS / ("ibm-plex-mono/ibm-plex-mono-%s-latin.woff2" % w)).read_bytes()

    parts = chapters()
    files["/"] = shell("Found OS", "device", opener("01", "Device", "device") + (STATIC / "device.html").read_text())
    files["/files"] = shell("Files · Found OS", "files", opener("02", "Files", "files") + (STATIC / "files.html").read_text())

    # Quickstart: its steps are its parts, each numbered as the quickstart numbers it.
    qs = Converter(DOCS / "QUICKSTART.md", "Q")
    body = qs.convert((DOCS / "QUICKSTART.md").read_text())
    body = re.sub(r"^<h1[^>]*>.*?</h1>\n<p>.*?</p>\n<ol>.*?</ol>", "", body, count=1, flags=re.S)  # its own contents list
    files["/docs/quickstart"] = docs_page("03", "Quickstart", "quickstart", body, "quickstart", ("/docs/manual", "Manual"), None,
                                          numbered=False)
    images |= qs.images

    # The manual: its chapters as rows, then a page per chapter.
    guide = Converter(DOCS / "GUIDE.md")
    intro = (DOCS / "GUIDE.md").read_text().split("## Contents")[0]
    intro_html = guide.convert("\n".join(l for l in intro.split("\n") if not l.startswith("# ")))
    bodies, labels = [], []
    for n, (s, title, _) in enumerate(parts):
        conv = Converter(DOCS / "guide" / (s + ".md"), "%02d" % (n + 1))
        body = conv.convert(nav_lines_out((DOCS / "guide" / (s + ".md")).read_text()))
        bodies.append(re.sub(r"^<h1[^>]*>.*?</h1>", "", body, count=1, flags=re.S))
        labels.append([label for label, _, _, _ in parts_of(bodies[-1], title)])
        images |= conv.images
    rows = "".join(
        '<a class="chrow" href="/docs/manual/%s"><span class="n">%02d</span><span><span class="t">%s</span><span class="s">%s</span></span>'
        '<span class="go">&rarr;</span></a>' % (s, n + 1, html.escape(t), html.escape(" · ".join(x for x in labels[n] if x != t)))
        for n, (s, t, _) in enumerate(parts))
    files["/docs/manual"] = shell("Manual · Found OS", "manual",
        opener("04", "Manual", "manual") + '<section class="wel g"><div class="whats"><div class="intro">%s</div></div>'
        '<div class="shot"><div class="chapters-list">%s</div></div></section>' % (intro_html, rows),
        ("/docs/manual/" + parts[0][0], parts[0][1]))
    for n, (s, title, _) in enumerate(parts):
        body = bodies[n]
        side = '<details class="chapters"><summary>All %d chapters</summary>%s</details>' % (len(parts), "".join(
            '<a href="/docs/manual/%s"%s><b>%02d</b>%s</a>' % (ps, ' aria-current="page"' if k == n else "", k + 1, html.escape(pt))
            for k, (ps, pt, _) in enumerate(parts)))
        nxt = ("/docs/manual/" + parts[n + 1][0], parts[n + 1][1]) if n + 1 < len(parts) else None
        files["/docs/manual/" + s] = docs_page("%02d" % (n + 1), title, s, body, "manual", nxt, "%02d/%02d" % (n + 1, len(parts)), side)

    for rel in sorted(images):
        files["/img/" + rel] = (DOCS / "images" / rel).read_bytes()

    blob = bytearray(b"MLWB")
    for path, data in files.items():
        if isinstance(data, str):
            data = data.encode()
        suffix = Path(path).suffix
        kind = TYPES.get(suffix, TYPES[".html"])
        for part in (path.encode(), kind.encode(), data):
            blob += struct.pack("<I", len(part)) + part
    out_path.write_bytes(blob)
    print("web bundle: %d files, %.1f MB" % (len(files), len(blob) / 1e6))


if __name__ == "__main__":
    main()
