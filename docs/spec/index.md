# Specification

The specification states the rules of this repository: what must hold, so
that a contributor, a reviewer or a check can tell compliance from
violation. It does not explain them. The reasons, the tests behind them and
the procedures are in the [guide](../guide/index.md); why the documentation
is split this way is [decision record 0002](../decisions/0002-docs-structure.md).

## Keywords

The keywords MUST, MUST NOT, REQUIRED, SHALL, SHALL NOT, SHOULD, SHOULD NOT,
RECOMMENDED, NOT RECOMMENDED, MAY and OPTIONAL are to be interpreted as
described in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119) and
[RFC 8174](https://www.rfc-editor.org/rfc/rfc8174) when, and only when,
they appear in all capitals. In lowercase they have their ordinary meaning
and state nothing normative.

## Rule IDs

Every rule has an ID `<AREA>-<n>`: the prefix of its area (below) and a
number counting from 1 within the area, in the order the rules were
assigned. An ID is never reused and never renumbered:

- A rule that no longer applies stays where it is and is marked withdrawn,
  with the date and the reason or the decision record that withdrew it.
- A rule whose meaning changes gets a new ID; the old one is withdrawn.

Code, workflows, scripts and documents cite rules by ID (`LAY-7`), never
by section title or number.

## Rule format

```markdown
### LAY-7: A nested workspace is self-contained {#lay-7}

A package in `workspaces/<name>/` MUST use only packages of the same
nested workspace and ports of that workspace's `vcpkg.json`.

- *Applies to:* packages of nested workspaces
- *Enforced by:* [standalone build](enforcement.md#standalone) (a prefix per
  workspace); [layout checker](enforcement.md#layout) (heuristic)
- *Rationale:* [Nested workspaces](../guide/nested-workspaces.md)
```

- The heading carries the ID, a title and the explicit anchor, the ID in
  lowercase; links to a rule use that anchor, so they survive a changed
  title.
- *Enforced by* links to the checks in [enforcement](enforcement.md) that
  enforce the rule, or to [review](enforcement.md#review) when no
  automated check does.
- *Rationale* links to the guide.

A withdrawn rule keeps its heading and gets one line instead of the rest:

```markdown
### LAY-3: … {#lay-3}

*Withdrawn:* 2027-01-15, replaced by LAY-12 (decision record 0007).
```

## Areas

| Area | Prefix | File | Covers |
| --- | --- | --- | --- |
| Layout | `LAY` | `layout.md` | kinds of directory, packages, workspaces, nested workspaces, special and build directories |
| CMake | `CMK` | `cmake.md` | target-based CMake, file sets, target and export names, generated sources, installation and export, generators, in-source guard |
| Presets | `PRE` | `presets.md` | build policy, the policy file, the set of presets, `VCPKG_ROOT` |
| Testing | `TEST` | `testing.md` | unit, functional and fuzz tests, test switches, rationale blocks |
| Dependencies | `DEP` | `dependencies.md` | `find_package`, FetchContent, submodules, vcpkg, overlay ports; the register of submodules |
| Code | `CODE` | `code.md` | language standards, files, formatting, naming, C++ and C rules, comments |
| Platform code | `PLAT` | `platform.md` | platform directories and the switch between them, the platform configuration header, its flags and tests |
| Quality | `QA` | `quality.md` | warnings, static analysis, sanitizers, coverage, reproducible builds, dependency scan |
| Release | `REL` | `release.md` | version consistency, source archive, SBOM, provenance, release assets |
| Toolset | `TOOL` | `toolset.md` | supported and tested tool versions and platforms |
| Repository | `REPO` | `repository.md` | workflows, the settings of `main`, automated updates, the assessment of the security practices, the specification itself |

## Former IDs

Each area's file ends with a section "Former IDs" that maps the
identifiers used before this specification (R3, C5, V1, submodule rule 7,
`CONVENTION.md` section 5, …) to the rule IDs that replace them. It stays,
so that copies of the old documents in other repositories can be
translated.

## Keeping the structure

`.github/scripts/check-docs.py` checks this specification in the job
"Format, spelling and submodules"
([REPO-7](repository.md#repo-7), [documentation check](enforcement.md#check-docs)):

- every rule heading has the format above, its prefix belongs to the area
  of its file, and its ID occurs once;
- every rule has *Enforced by* and *Rationale*, or is withdrawn;
- every check in [enforcement](enforcement.md) lists exactly the rules that
  name it in their *Enforced by*;
- every rule ID cited in the repository exists, and a withdrawn one is
  cited only by a decision record or in a "Former IDs" section;
- the guide uses none of the keywords above in capitals, outside code.
