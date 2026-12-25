#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pierre de Laguiche
"""Applies the NewName branding on top of the upstream Vorssaint sources.

Upstream's TRADEMARKS.md asks forks to use their own name, icon, bundle
identifier, signing identity and update feed. This script makes the mechanical
part of that change, so it can be re-run after every `git merge upstream/main`:

* the product name inside Swift string literals, plists and .strings files
  (identifiers, comments, source paths and the SPDX copyright lines are kept);
* the official bundle identifiers, the Finder URL scheme and the helper plist.

It is idempotent: running it on already-branded sources changes nothing.
Hand-made changes (build.sh, AppInfo, signing, icon, update feed) live in
normal commits; see FORK.md.
"""
from __future__ import annotations

import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAME_OLD, NAME_NEW = "Vorssaint", "NewName"
ID_OLD, ID_NEW = "com.vorssaint.utils", "io.github.newname"

# The product name as a word of its own: not a path component (Sources/Vorssaint/),
# not part of an identifier (VorssaintDeveloper) and not a domain.
NAME_RE = re.compile(r"(?<![/A-Za-z0-9_.@-])" + NAME_OLD + r"(?=(?:u|e|s)?(?![A-Za-z0-9_/@]))")
# Files whose strings name the official app on purpose.
SKIP_FILES = {
    "Sources/Vorssaint/Core/BundleMigration.swift",  # upstream's own rename; disabled in the fork
    "Tools/fork-rebrand.py",
}


def swift_literals(text: str):
    """Yields (start, end) spans of string-literal contents in Swift source."""
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
        elif text.startswith('"""', i):
            j = i + 3
            while j < n and not text.startswith('"""', j):
                j += 2 if text[j] == "\\" else 1
            yield i + 3, j
            i = j + 3
        elif c == '"':
            j = i + 1
            while j < n and text[j] not in '"\n':
                j += 2 if text[j] == "\\" else 1
            yield i + 1, j
            i = j + 1
        else:
            i += 1


def rebrand_swift(text: str) -> str:
    out, last = [], 0
    for start, end in swift_literals(text):
        out.append(text[last:start])
        out.append(NAME_RE.sub(NAME_NEW, text[start:end]))
        last = end
    out.append(text[last:])
    return "".join(out)


def rebrand_plain(text: str) -> str:
    lines = []
    for line in text.splitlines(keepends=True):
        if "SPDX-License-Identifier" in line or "Copyright (C)" in line:
            lines.append(line)
        else:
            lines.append(NAME_RE.sub(NAME_NEW, line))
    return "".join(lines)


def rebrand_ids(text: str) -> str:
    text = text.replace(ID_OLD, ID_NEW)
    return re.sub(r"vorssaint(-dev)?-new-file", lambda m: "newname" + (m.group(1) or "") + "-new-file", text)


def targets():
    # Scripts only get the identifiers: their names are build variables.
    yield ROOT / "build.sh"
    yield from sorted((ROOT / "Tools").glob("*.sh"))
    for base in ("Sources", "Tests", "Resources"):
        for path in sorted((ROOT / base).rglob("*")):
            if path.is_file() and path.suffix in {".swift", ".plist", ".strings", ".entitlements", ".pl", ".sh", ".py"}:
                yield path


def main() -> int:
    changed = 0
    for path in targets():
        rel = path.relative_to(ROOT).as_posix()
        if rel in SKIP_FILES:
            continue
        original = path.read_text(encoding="utf-8")
        text = rebrand_swift(original) if path.suffix == ".swift" else (
            original if path.suffix in {".sh", ".py"} else rebrand_plain(original))
        text = rebrand_ids(text)
        if text != original:
            path.write_text(text, encoding="utf-8")
            changed += 1
    # The helper's launchd plist is named after the bundle identifier.
    old_helper = ROOT / "Resources" / f"{ID_OLD}.fan-control.plist"
    if old_helper.exists():
        os.replace(old_helper, ROOT / "Resources" / f"{ID_NEW}.fan-control.plist")
        changed += 1
    print(f"fork-rebrand: {changed} file(s) updated")
    return 0


if __name__ == "__main__":
    sys.exit(main())
