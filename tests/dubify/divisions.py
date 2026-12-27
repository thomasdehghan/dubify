#!/usr/bin/env python3
"""Every division in dubify's sound code says why its divisor cannot be zero.

The FM-1's floating-point unit stops the whole device on a division by zero, and its
compiler computes a division before it has looked at the condition that guards it in the
source ("x > 0 ? a / x : 1" still divides by x when x is 0). So a guard in front of a
division is not enough: the divisor itself has to be unable to be zero. This check reads
the sources and wants, on the line of every division whose divisor is not a plain number
or a constant in capitals, a note of the form

    /* div: why this divisor is never zero */

Run from the repository root:  python3 tests/dubify/divisions.py
"""
import re
import sys

FILES = ["app/dubify/dub.c", "app/dubify/dub_setup.c", "app/dubify/dub_small.h",
         "app/dubify/dubify.c", "app/dubify/techno.inc", "app/dubify/techno_presets.inc", "app/audio_output.c"]
CONSTANT = re.compile(r"""^\s*
    (\((float|int|unsigned)\)\s*)?                       # at most a cast
    ( [0-9][0-9a-fA-FxXuUlL.]*                           # a number
    | [A-Z][A-Z0-9_]*\b(?!\s*\() )                       # or A_CONSTANT (not a call)
    \s*(?=$|[;,)\]}*+\-:?<>=&|!])                         # and that is the whole divisor
    """, re.X)


def code_only(text):
    """The source with comments and strings blanked out, line structure kept."""
    out, i, n = [], 0, len(text)
    while i < n:
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text[i] in "\"'":
            q, j = text[i], i + 1
            while j < n and text[j] != q:
                j += 2 if text[j] == "\\" else 1
            out.append(q + " " * (j - i - 1) + q)
            i = j + 1
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


def main():
    bad = 0
    count = 0
    for path in FILES:
        text = open(path).read()
        raw = text.split("\n")
        code = code_only(text).split("\n")
        for number, (line, original) in enumerate(zip(code, raw), 1):
            if line.lstrip().startswith("#include"):
                continue
            for m in re.finditer(r"/=?", line):
                rest = line[m.end():]
                if CONSTANT.match(rest):
                    continue
                count += 1
                if "div:" not in original:
                    bad += 1
                    print("%s:%d: a division without a note on its divisor:\n    %s" % (path, number, original.strip()[:150]))
    if bad:
        print("%d divisions need a note (/* div: why the divisor is never zero */)" % bad)
        sys.exit(1)
    print("divisions: %d with a divisor that is not a constant, each with its note" % count)


if __name__ == "__main__":
    main()
