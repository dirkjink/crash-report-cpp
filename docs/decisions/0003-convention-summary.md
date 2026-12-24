# 0003: A one-page summary of the conventions

**Status:** accepted and implemented on 2026-12-19. Amends decision
record [0002](0002-docs-structure.md), D5.

## Context

Decision record 0002 dissolved `CONVENTION.md` (D5): its rules went to the
specification, its reasons to the guide. The specification has more than 150
rules in ten files. A project that takes over this structure, and a
newcomer to it, has no page that shows the most important conventions at a
glance; the README gives the layout and the quick start only, and
`CONTRIBUTING.md` the procedure.

## Decision

`CONVENTION.md` in the repository root is a one-page summary of the most
important conventions, by area of the specification. It follows D1 of
0002:

- it states no rule of its own: each line sums up rules in at most one
  sentence and cites their IDs, linked to the spec; where it and the
  specification differ, the specification applies;
- it gives no reasons and copies no configuration file; it links to the
  guide and to the files;
- it uses none of the keywords of the specification in capitals.

It names the example packages (`libcrash_report`, `crash_report`), so that
`adopt-template.py` turns it into the summary of the adopted project. The
Docs workflow copies it to the site like `SECURITY.md`.

The "Former IDs" tables keep translating the section numbers of the
dissolved `CONVENTION.md`; the summary says so, since it carries the same
name but no section numbers.

## Consequences

- A rule that is added, changed or withdrawn and belongs to the most
  important ones changes the summary as well. The documentation check
  (REPO-7) reports a cited ID that does not exist or is withdrawn; whether
  a line still matches its rule is a matter of review.
- D5 of 0002 stays in force for everything else: the rules and reasons of
  the former `CONVENTION.md` stay in the spec and the guide.

## Rejected options

| Option | Reason |
| --- | --- |
| No summary (0002, D5 as it was) | An adopted project starts with more than 150 rules and no overview |
| A summary in the README | The README introduces the template and its quick start; the conventions would make it twice as long |
| A summary page in `docs/spec/` | The spec holds rules only; a summary there would be a second, non-normative copy among normative pages |
| Another name than `CONVENTION.md` | The name says what it is, and downstream projects know it; the former section numbers are translated by the "Former IDs" tables, not by the file |
