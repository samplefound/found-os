# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Sample Found
"""A notice is the chip over the header for a moment (Context::notice). It is held in UiState::notice
(src/melodee/shell/ui_state.h), and a longer one is cut on the unit. Every string literal a notice(...) call is
given has to fit, counted in bytes after its escapes, as the buffer counts them (an en dash takes three).
Notices built from names and numbers are not checked here: keep their fixed words short."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
FOLDERS = [ROOT / "src", ROOT / "core/src"]
CALL = re.compile(r"(?<![\w])notice\s*\(")
ESCAPES = {"n": b"\n", "t": b"\t", "r": b"\r", "0": b"\0", '"': b'"', "'": b"'", "\\": b"\\", "?": b"?"}


def notice_room():
    """The characters a notice holds: its buffer less the terminating zero."""
    header = (ROOT / "src/melodee/shell/ui_state.h").read_text()
    return int(re.search(r"char notice\[(\d+)\]", header).group(1)) - 1


def decode(body):
    """A C++ string literal's body as the bytes it holds."""
    out, i = bytearray(), 0
    while i < len(body):
        if body[i] != "\\":
            out += body[i].encode(); i += 1; continue
        n = body[i + 1]
        if n == "x":
            digits = re.match(r"[0-9a-fA-F]+", body[i + 2:]).group(0)
            out.append(int(digits, 16) & 0xFF); i += 2 + len(digits)
        elif n in "1234567":
            digits = re.match(r"[0-7]{1,3}", body[i + 1:]).group(0)
            out.append(int(digits, 8)); i += 1 + len(digits)
        else:
            out += ESCAPES.get(n, n.encode()); i += 2
    return bytes(out)


def blank_comments(text):
    """The text with its comments as spaces (newlines kept, so lines still count), strings left as they are."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i)); i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j])); i = j
        elif c == '"' and i > 0 and text[i - 1] == "R" and (i < 2 or not (text[i - 2].isalnum() or text[i - 2] == "_") or text[i - 2] in "uUL8"):
            delim = text[i + 1:text.index("(", i)]
            j = text.index(")" + delim + '"', i) + len(delim) + 2
            out.append(text[i:j]); i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1]); i = j + 1
        else:
            out.append(c); i += 1
    return "".join(out)


def literals_in_call(text, open_paren):
    """The string literals between a call's parenthesis and its match, adjacent ones joined as the compiler joins
    them: (offset, bytes) each."""
    found, depth, i, joining = [], 0, open_paren, False
    while i < len(text):
        c = text[i]
        if c == '"':
            j = i + 1
            while text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            value = decode(text[i + 1:j])
            if joining: found[-1] = (found[-1][0], found[-1][1] + value)
            else: found.append((i, value))
            i, joining = j + 1, True
            continue
        if c == "'":
            j = i + 1
            while text[j] != "'":
                j += 2 if text[j] == "\\" else 1
            i, joining = j + 1, False
            continue
        if not c.isspace(): joining = False
        if c == "(": depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0: break
        i += 1
    return found


def notice_literals(text):
    """Each literal a notice(...) call in `text` is given: (line, text)."""
    text = blank_comments(text)
    for call in CALL.finditer(text):
        for at, value in literals_in_call(text, call.end() - 1):
            yield text.count("\n", 0, at) + 1, value.decode("utf-8", "replace"), len(value)


def all_notice_literals():
    for folder in FOLDERS:
        for path in sorted(p for p in folder.rglob("*") if p.suffix in (".h", ".cpp")):
            for line, value, size in notice_literals(path.read_text(errors="replace")):
                yield f"{path.relative_to(ROOT)}:{line}", value, size


class NoticeTests(unittest.TestCase):
    def test_notices_fit_the_header(self):
        room = notice_room()
        found = list(all_notice_literals())
        self.assertGreater(len(found), 300, "the scan found too few notices to be reading the source")
        long = [f"{where}: {size} > {room}: \"{value}\"" for where, value, size in found if size > room]
        self.assertEqual(long, [], "notices cut on the unit:\n" + "\n".join(long))

    def test_the_scan_sees_what_it_should(self):
        """The check itself: a long literal is caught in a ternary, joined literals count whole, an en dash counts
        three bytes, and comments and other calls are not read."""
        sample = '\n'.join([
            'c.notice(ui.shift ? "Short" : "This one is far too long for the header chip");',
            'notice("Joined " "literals " "that run on past the end");',
            'notice("Pads C1\\xe2\\x80\\x93" "D#2 and twenty more chars");',
            '// notice("A comment that says something far too long to fit")',
            'printer->note("a log line, as long as it likes, is not a notice at all");',
            'notice(std::string("Fits") + name);',
        ])
        sizes = {line: size for line, _, size in notice_literals(sample) if size > 31}
        self.assertEqual(sorted(sizes), [1, 2, 3])
        self.assertEqual(sizes[3], len("Pads C1-D#2 and twenty more chars") + 2)


if __name__ == "__main__":
    unittest.main()
