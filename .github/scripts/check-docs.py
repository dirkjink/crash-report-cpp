#!/usr/bin/env python3
# Copyright (c) 2026 dirkjink
# Distributed under the terms of the MIT License.
# SPDX-License-Identifier: MIT
"""List the pages of the docs site, which the Docs workflow asserts.

In the template cmake-canonical this script also checks the specification and
every rule ID cited. The specification is not copied into this repository
(CONVENTION.md), so that part is left out here.

Usage: python3 .github/scripts/check-docs.py --nav-pages  print the site path
                                                          of every page in the
                                                          nav of mkdocs.yml
       python3 .github/scripts/check-docs.py --self-test  run the built-in case
"""

from __future__ import annotations

import re
import sys
from pathlib import Path


def nav_pages(mkdocs_yml: str) -> list[str]:
    """Site paths of the pages in the nav: "VCPKG.md" -> "VCPKG/index.html".

    Reads the nav block line by line (no YAML parser on the runner); a page
    is a value ending in .md, an external link is no page.
    """
    pages, in_nav = [], False
    for line in mkdocs_yml.splitlines():
        if re.match(r"^\S", line):
            in_nav = line.startswith("nav:")
            continue
        match = re.match(r'^\s*-\s+(?:(?:"[^"]*"|[^:"]+):\s+)?([^\s"#]+\.md)\s*(?:#.*)?$', line)
        if in_nav and match:
            page = match.group(1)[:-3]
            pages.append("index.html" if page == "index" else
                         page[:-5] + "index.html" if page.endswith("/index") else
                         page + "/index.html")
    return pages


def self_test() -> int:
    expected = ["index.html", "spec/index.html", "VCPKG/index.html", "a/b/index.html"]
    nav = nav_pages('site_name: x\nnav:\n  - Start: index.md\n  - Spec:\n'
                    '      - Overview: spec/index.md\n      - "v: x": VCPKG.md  # c\n'
                    '      - a/b.md\n  - Ext: https://example.org/\nother:\n  - c.md\n')
    if nav != expected:
        print(f"docs: self-test failed: {nav}")
        return 1
    print("docs: self-test ok")
    return 0


def main(argv: list[str]) -> int:
    if argv == ["--self-test"]:
        return self_test()
    if argv == ["--nav-pages"]:
        print("\n".join(nav_pages(Path("mkdocs.yml").read_text(encoding="utf-8"))))
        return 0
    print(__doc__.split("\n\n")[-1], file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
