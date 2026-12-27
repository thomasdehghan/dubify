#!/usr/bin/env python3
"""Where the closed sound engine sits in the FM-1's RAM.

    python3 tools/ramlayout.py write  <link map> RAMLAYOUT    record a firmware's picture
    python3 tools/ramlayout.py check  <link map> RAMLAYOUT    compare a build with it

The picture is every piece of the two RAM sections (.ram0_data, .ram0_bss) that does not
come from dubify's own optimised code: the engine library, the C library, the units built
without link-time optimisation, and the marks the linker script sets. Each has to be at the
address, and of the size, it has in the firmware that is confirmed on a real FM-1.

dubify's own code and tables are free to change; what is in front of the engine has to
stay the same size, which the padding in app/dubify/dub.c and dub.h takes care of. The
check prints by how many bytes each of dubify's blocks differs.
"""
import re
import sys


def pieces(path):
    lines = open(path, errors="replace").read().split("\n")
    start = next(i for i, l in enumerate(lines) if l.startswith(".ram0_data "))
    end = next(i for i, l in enumerate(lines) if l.startswith(".boot_info "))
    out, sections = [], {}
    i = start
    while i < end:
        line = lines[i]
        m = re.match(r"^(\.ram0_data|\.ram0_bss)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)", line)
        if m:
            sections[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
        m = re.match(r"^ (\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$", line)
        if m:
            out.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16), m.group(4).strip()))
            i += 1
            continue
        m = re.match(r"^ (\S+)\s*$", line)
        if m and i + 1 < end:
            n = re.match(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$", lines[i + 1])
            if n:
                out.append((m.group(1), int(n.group(1), 16), int(n.group(2), 16), n.group(3).strip()))
                i += 2
                continue
        m = re.match(r"^\s+0x([0-9a-f]+)\s+(\S+) = ", line)
        if m:
            out.append(("=" + m.group(2), int(m.group(1), 16), 0, ""))
        i += 1
    return sections, out


def origin(source):
    """A stable name for where a piece comes from; None for dubify's optimised code."""
    if not source:
        return "linker"
    if "lto-llvm" in source:
        return None
    source = source.replace("\\", "/")
    m = re.search(r"([^/]+\.a\([^)]*\))$", source)
    if m:
        return m.group(1)
    m = re.search(r"obj/\d+_(.+)$", source)          # obj/3_app_board_panel.c.obj: the number may change
    if m:
        return m.group(1)
    return source.split("/")[-1]


def picture(path):
    sections, out = pieces(path)
    rows, own = [], []
    for name, address, size, source in out:
        if name == "*fill*":
            continue
        who = origin(source)
        if who is None:
            own.append((name, address, size))
        else:
            rows.append("%08x %6d %s %s" % (address, size, name, who))
    head = ["%s %08x %d" % (name, a, s) for name, (a, s) in sorted(sections.items())]
    return head, rows, own


def main():
    if len(sys.argv) != 4 or sys.argv[1] not in ("write", "check"):
        sys.exit(__doc__)
    head, rows, own = picture(sys.argv[2])
    if sys.argv[1] == "write":
        with open(sys.argv[3], "w", newline="\n") as f:
            f.write("# The engine's place in the FM-1's RAM, from the firmware confirmed on a real FM-1.\n")
            f.write("# Written by tools/ramlayout.py; every build is checked against it.\n")
            for line in head:
                f.write("section " + line + "\n")
            for name, address, size in own:
                f.write("own %08x %6d %s\n" % (address, size, name))
            for line in rows:
                f.write(line + "\n")
        print("recorded %d pieces" % len(rows))
        return
    want_head, want_rows, want_own = [], [], []
    for line in open(sys.argv[3]):
        line = line.rstrip("\n")
        if not line or line.startswith("#"):
            continue
        if line.startswith("section "):
            want_head.append(line[8:])
        elif line.startswith("own "):
            a, s, n = line[4:].split(None, 2)
            want_own.append((n, int(a, 16), int(s)))
        else:
            want_rows.append(line)
    bad = 0
    for w, h in zip(want_head, head):
        if w != h:
            print("section differs: confirmed %s, this build %s" % (w, h))
            bad += 1
    for (wn, wa, ws), (n, a, s) in zip(want_own, own):
        if (wn, ws) != (n, s) or wa != a:
            print("dubify's block %-22s confirmed %6d bytes at %08x, this build %6d bytes at %08x: %+d bytes"
                  % (n, ws, wa, s, a, s - ws))
    if len(want_own) != len(own):
        print("dubify's blocks: confirmed %d, this build %d" % (len(want_own), len(own)))
    have = set(rows)
    moved = [w for w in want_rows if w not in have]
    extra = [r for r in rows if r not in set(want_rows)]
    if moved or extra or len(want_rows) != len(rows):
        bad += 1
        print("%d of %d pieces are not where they are in the confirmed firmware (%d new or moved here)"
              % (len(moved), len(want_rows), len(extra)))
        for w in moved[:6]:
            print("  confirmed:  " + w)
        for r in extra[:6]:
            print("  this build: " + r)
        if moved and extra:
            shift = int(extra[0].split()[0], 16) - int(moved[0].split()[0], 16)
            print("  the first one is %+d bytes away (%d modulo 8)" % (shift, shift % 8))
    if bad:
        print("RAM picture: DIFFERENT from the confirmed firmware")
        sys.exit(1)
    print("RAM picture: the same as the confirmed firmware (%d pieces, sections %s)" % (len(rows), "; ".join(head)))


if __name__ == "__main__":
    main()
