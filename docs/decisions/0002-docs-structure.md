# 0002: Spec and guide, a documentation structure with rule IDs

**Status:** accepted on 2026-12-18; phases 1 to 6 (section "Phases")
implemented. D5 amended by [0003](0003-convention-summary.md) (a
one-page summary named `CONVENTION.md`). Phase 1 is this record and the move of
the design document of nested workspaces into `docs/decisions/`.

## Context

The documentation covers two different needs in the same documents:

- **Rules:** what must hold, so that a contributor, a reviewer or a check
  can tell compliance from violation.
- **Explanation:** why a rule exists, what was tested, what the
  alternatives cost, and how to do things step by step.

Almost every document mixes both ("**Rule V1** … *Reason (tested):* …").
As a consequence the same rule is written out in several places, each
time with its reasons, and no place says which copy is authoritative:

- the vcpkg rules V1 to V7 in full in the CMake structure guide and in
  `VCPKG.md`;
- the submodule rules 1 to 10 in full in the guide and in `THIRD_PARTY.md`;
- the layout tree in the README, in `project-structure.md` and in the
  guide;
- the build directories in the README and in the guide, the IDE notes
  likewise;
- the presets as JSON in `CONVENTION.md`, appendix C, next to
  `CMakePresets.policy.json` itself.

Introducing nested workspaces (0001) required the same change to rule V1
in two documents and to the layout tree in three. Six numbering schemes
exist side by side: R1 to R8, C1 to C7, V1 to V7, submodule rules 1 to 10,
the section numbers of `CONVENTION.md` and section titles. Code comments
cite all of them, about 90 references in about 30 files, so every
restructuring breaks references.

Broken published URLs and links are acceptable for this project: the
structure follows what is right, not what was published.

## Decisions

### D1: two kinds of document, one placement rule

Every statement is placed by one question: **can it be violated?** Then it
belongs to the **spec**. **Does it help to understand or to do
something?** Then it belongs to the **guide**.

| | Spec (`docs/spec/`) | Guide (`docs/guide/`) |
| --- | --- | --- |
| Purpose | defines what must hold | explains why, and shows how |
| Form | numbered rules with a fixed ID; keywords of RFC 2119 and RFC 8174 (MUST, MUST NOT, SHOULD, SHOULD NOT, MAY); one to three sentences each | prose, examples, recipes, step-by-step procedures, test evidence |
| Per rule | scope, what enforces it, link to its rationale | reasons, tests ("tested"), trade-offs, limits |
| References | to the guide, for the rationale | to rule IDs, never restating a rule as normative |

Two further kinds complete the set:

- **Decision records** (`docs/decisions/`, D4).
- **Generated evidence:** the test-evidence page, the coverage report and
  the API references, as today.

Two consequences remove the duplicates at their root:

1. **A rule exists only in the spec.** Every other place cites its ID.
   Summaries, including the README, give at most one sentence and a link.
2. **Documentation never copies a configuration file.** It cites the file
   (`CMakePresets.policy.json`, `.clang-format`, `.clang-tidy`,
   `.codespellrc`) and explains its choices; the file is the only source
   of its content.

### D2: rule IDs and rule format

**IDs:** `<AREA>-<n>`, `n` counting from 1 per area in the order of first
assignment. An ID is never reused or renumbered. A rule that no longer
applies stays in place, marked "withdrawn" with the date and the reason
or the record that withdrew it; a rule that changes its meaning gets a new
ID and the old one is withdrawn.

| Area | Prefix | Spec file | Covers |
| --- | --- | --- | --- |
| Layout | `LAY` | `spec/layout.md` | kinds of directory, packages, workspaces, nested workspaces, special and build directories |
| CMake | `CMK` | `spec/cmake.md` | target-based CMake, file sets, target and export names, installation and export, generators, in-source guard |
| Presets | `PRE` | `spec/presets.md` | build policy, the policy file, the set of presets, `VCPKG_ROOT` |
| Testing | `TEST` | `spec/testing.md` | unit, functional and fuzz tests, test switches, rationale blocks |
| Dependencies | `DEP` | `spec/dependencies.md` | `find_package`, FetchContent, submodules, vcpkg, overlay ports; the register of submodules as an appendix |
| Code | `CODE` | `spec/code.md` | language standards, files, formatting, naming, C++ and C rules, comments |
| Quality | `QA` | `spec/quality.md` | warnings, static analysis, sanitizers, coverage, reproducible builds, dependency scan |
| Release | `REL` | `spec/release.md` | version consistency, source archive, SBOM, provenance, release assets |
| Toolset | `TOOL` | `spec/toolset.md` | supported and tested tool versions and platforms |

**Format of a rule:**

```markdown
### LAY-7: A nested workspace is self-contained {#lay-7}

A package in `workspaces/<name>/` MUST use only packages of the same
nested workspace and ports of that workspace's `vcpkg.json`.

- *Applies to:* packages of nested workspaces
- *Enforced by:* CI job "Standalone against an installation" (a prefix
  per workspace); `check-layout.cmake` (heuristic)
- *Rationale:* [Nested workspaces](../guide/nested-workspaces.md#self-contained)
```

The explicit anchor `{#lay-7}` keeps links stable when a title changes; it
needs the Markdown extension `attr_list` (not enabled today). *Enforced
by* names a check of `spec/enforcement.md` (D3), the compiler, clang-tidy
with the check's name, or "review" when nothing automated checks it.
Only the uppercase keywords are normative; lowercase "must" in a spec
explains, as in RFC 8174.

**Former numbering:** every spec file ends with a table "Former IDs" that
maps the old identifiers (R3, V1, submodule rule 7, `CONVENTION.md`
section 5) to the new IDs. Downstream copies of the old documents can be
translated with it; it is not removed.

### D3: what enforces a rule is part of the spec

`spec/enforcement.md` lists every automated check with the rule IDs it
enforces: the layout checker, every CI job, the clang-tidy configuration,
the compiler flags of the presets, the scripts (`check-gitlinks.sh`,
`generate-test-catalog.py --check`, `tidy-changed.py`), Dependabot and the
release workflow. Rules enforced by review only are listed there as well.
*Reason:* the template's principle is "prove, don't assume"; the rules
without an automated check are where that principle has gaps, and they
should be visible in one place.

**The layout checker reports rule IDs.** Its findings read
`layout: [LAY-7] <path>: <text>` instead of `[C1]` to `[C7]`; the check
numbers C1 to C7 disappear, and the fixtures expect a rule ID
(`expect: LAY-7`). *Reason:* one numbering scheme; a finding points
directly to the rule it violates.

**Code cites rule IDs.** Comments in CMake files, workflows and scripts
cite `LAY-7`, not "CMake structure guide, section …" or "CONVENTION.md,
section 10". *Reason:* IDs survive every later restructuring.

### D4: decision records in `docs/decisions/`

A decision record documents why a choice was made and which options were
rejected, at the time of the decision: `NNNN-<slug>.md`, numbered in
order, with a status (proposed, accepted, implemented, superseded by
NNNN). Its content is not kept up to date afterwards; only the status and
links to moved targets change. A changed decision gets a new record that
supersedes the old one. The guide explains the current state and may link
to a record for the history.

`docs/design/nested-workspaces.md` becomes
`docs/decisions/0001-nested-workspaces.md`, its content unchanged apart
from the title line and links. Its decision D3 ("rule texts, no decision
record") referred to architecture decision records in the template; this
record introduces them, so later decisions of that kind get a record.

`adopt-template.py` keeps the records: the rules an adopted project
inherits rest on them. An adopted project continues the numbering.

### D5: `CONVENTION.md` is dissolved

Its rules go to `spec/code.md`, `spec/testing.md` and `spec/quality.md`,
its reasons and the explanation of the configuration files to
`guide/code.md`, `guide/testing.md` and `guide/quality.md`; appendices A
to D are removed (D1, consequence 2). GitHub does not evaluate a file of
that name. A short `CONTRIBUTING.md` in the root, which GitHub shows to
contributors, points to the spec and the guide. `SECURITY.md` stays in the
root: GitHub evaluates it.

### D6: the target structure

```
README.md                      what it is, quick start, links to spec and guide
CONTRIBUTING.md                how to contribute; points to spec and guide
SECURITY.md                    unchanged
docs/
├── index.md                   how the documentation is organized; reading paths
├── spec/
│   ├── index.md               keywords, ID scheme, rule format, overview of the areas
│   ├── layout.md  cmake.md  presets.md  testing.md  dependencies.md
│   ├── code.md  quality.md  release.md  toolset.md
│   └── enforcement.md         every automated check and the rules it enforces
├── guide/
│   ├── index.md               reading order by task
│   ├── structure.md           P1204R0 explained: principles, packages, workspace, CMake, presets
│   ├── nested-workspaces.md   creating, extracting, migrating; limits of the checks
│   ├── adding-a-package.md    procedure with rule IDs; replaces the checklists
│   ├── testing.md             unit, functional and fuzz tests explained
│   ├── dependencies.md        choosing a source, find_package, FetchContent
│   ├── submodules.md          submodules explained, recipes
│   ├── vcpkg.md               setup, recipes, SBOM, switching off, why not Conan
│   ├── overlay-ports.md       the overlay ports guide without its rules
│   ├── code.md                reasons of the code conventions, configuration files explained
│   ├── quality.md             clang-tidy in a pull request, sanitizers, coverage
│   ├── ides.md                IDE support
│   ├── releasing.md           making a release, verifying the provenance
│   ├── maintenance.md         changing a tool version, Dependabot, updating pins
│   ├── known-limits.md        known limits and untested points
│   ├── template.md            template only (removed by the adoption)
│   └── migration.md           template only (removed by the adoption)
├── decisions/
│   ├── 0001-nested-workspaces.md
│   └── 0002-docs-structure.md
├── tests/                     generated, as today
└── project/                   generated, now SECURITY.md only
```

`project-structure.md` is removed: a spec of short rules is the summary,
and `spec/index.md` gives the overview. The appendix "Mapping" below
assigns every section of today's documents to its target.

The site navigation follows the tree: Start, Spec, Guide, Decisions,
Evidence. The Docs workflow derives the pages it asserts from
`mkdocs.yml` instead of a list of its own.

### D7: a check keeps the structure

`.github/scripts/check-docs.py`, run by the job "Format, spelling and
submodules" (it also runs for documentation-only changes):

- every rule ID in the spec has the format of D2 and occurs once, with
  its explicit anchor;
- every rule has *Enforced by* and *Rationale*, and every check of
  `spec/enforcement.md` names rules that exist;
- every rule ID cited anywhere in the repository (documents, code,
  workflows, scripts, fixtures) exists, and is not withdrawn unless the
  citing text is a decision record or a "Former IDs" table;
- the guide contains no uppercase RFC 2119 keyword outside code blocks.

*Reason:* without it, the structure decays the way the current one did;
with it, a moved or withdrawn rule cannot leave a dangling citation.

## Phases

Each phase is a pull request that passes on its own: both site builds
with `--strict`, the check of D7 from phase 2 on, the template adoption.
A phase moves a rule and deletes it at its old place in the same commit,
so no rule exists twice at any time, and it updates the citations of
what it moves.

1. **This record;** `docs/design/` becomes `docs/decisions/` (D4).
2. **Scaffolding:** `spec/index.md`, `spec/enforcement.md` (as far as
   rules exist), `guide/index.md`, `attr_list`, the check of D7, the
   navigation, the Docs workflow asserting the pages from `mkdocs.yml`.
3. **Structure:** the CMake structure guide, `project-structure.md` and
   the README's layout, build directories and IDE notes go to `LAY`,
   `CMK`, `PRE` and `TEST` (with `CONVENTION.md`, section 9) and to the
   guides `structure`, `nested-workspaces`, `adding-a-package`, `testing`,
   `ides` and `known-limits`. The layout checker and its fixtures switch
   to rule IDs.
4. **Dependencies:** `THIRD_PARTY.md`, `VCPKG.md`, the overlay ports guide
   and the guide's section on external dependencies go to `DEP` and to the
   guides `dependencies`, `submodules`, `vcpkg` and `overlay-ports`.
5. **Code and quality:** the rest of `CONVENTION.md` goes to `CODE` and
   `QA` and to the guides `code` and `quality`; `CONTRIBUTING.md`.
6. **Toolset, release, template:** `TOOLSET.md`, `RELEASE.md`,
   `TEMPLATE.md` and `MIGRATION.md` go to `TOOL` and `REL` and to the
   guides `releasing`, `maintenance`, `template` and `migration`; the
   README in its final form; `adopt-template.py` and
   `generate-doc-pages.py`; the old files are gone.

## Consequences

- Every rule has one place and one ID; its rationale has one place.
  A change to a rule touches the spec, its guide section if the reasons
  change, and the citations the check of D7 reports.
- The spec states for each rule what enforces it; rules checked by review
  only become visible.
- All document URLs change, and section anchors in the spec become rule
  IDs. Links into the old documents from outside the repository break.
- **Downstream projects** (NewGUI) that copied the guide or
  `CONVENTION.md` keep the old numbering until they take over the new
  structure; the "Former IDs" tables translate. Their own layout-dependent
  tooling is unaffected; the checker's IDs change in phase 3.
- The guide gets longer in places where today a rule carries its reasons
  inline: the reasons stay, the rule is cited.

## Rejected options

| Option | Reason |
| --- | --- |
| Keep the documents, remove duplicates by linking (first proposal) | Moves duplicates between documents, but every document still mixes rule and explanation; which statement is normative stays a judgment of the reader |
| One document per area with a rules part and an explanation part | Keeps rule and reason close, but a reader looking for the rules reads past the explanation, and citations point into long mixed pages; the placement question of D1 still has to be answered per paragraph |
| Diátaxis with four kinds (tutorial, how-to, reference, explanation) | Finer than the need: the template has no tutorial audience, and how-to and explanation are short enough to share pages. Spec and guide map to reference and to how-to plus explanation |
| Keep the old numbering schemes (R, C, V, submodule rules, sections) | Six schemes with overlapping numbers; section numbers change with every restructuring |
| Keep `CONVENTION.md` as a document of its own | It mixes rules and reasons like the others; keeping it would exempt the largest rule set from the structure |
| Keep URLs stable (no renames, no moves) | Not a constraint for this project; it would keep the names that no longer describe the content |

## Appendix: Mapping

Where every section of today's documents goes. "spec" and "guide" name
the target files of D6; a section split between both is split by D1.

| Today | Section | Target |
| --- | --- | --- |
| README | introduction, template note | README |
| README | layout tree | README (top level only); `spec/layout`, `guide/structure` |
| README | Conventions (table) | removed; the rules are in the spec |
| README | Transient directories | `spec/layout`, `guide/structure` |
| README | IDE notes | `guide/ides`; "clang-tidy by hand" to `guide/quality` |
| README | Usage | README (quick start); details in the guides |
| README | CI description | `spec/enforcement`; one sentence in README |
| `CONVENTION.md` | 1 Principles | `guide/code` |
| `CONVENTION.md` | 2 Language standards, compilers, warnings | `spec/code` (standards), `spec/quality` (warnings), `guide/code` |
| `CONVENTION.md` | 3 Files to 8 Comments and documentation | `spec/code`, `guide/code` |
| `CONVENTION.md` | 9 Tests | `spec/testing`, `guide/testing` |
| `CONVENTION.md` | 10 Static analysis and sanitizers | `spec/quality`, `guide/quality` |
| `CONVENTION.md` | Appendices A, B, D (configuration files) | removed; `guide/code` explains the choices and cites the files |
| `CONVENTION.md` | Appendix C (presets) | removed; `spec/presets`, `guide/structure` |
| `CONVENTION.md` | References | `guide/code` |
| `SECURITY.md` | all | unchanged |
| CMake structure guide | Purpose and scope | `guide/structure` (test basis); `spec/index` (scope) |
| CMake structure guide | Principles | `guide/structure`; the rules they imply to `spec/layout`, `spec/cmake`, `spec/presets` |
| CMake structure guide | Directory structure, Package layout, Subdirectories | `spec/layout`, `guide/structure` |
| CMake structure guide | Naming, Headers and file sets, Library package, Program package | `spec/cmake`, `guide/structure` |
| CMake structure guide | Tests | `spec/testing`, `guide/testing` |
| CMake structure guide | Installation and package export, Workspace and dependencies between packages | `spec/cmake`, `spec/layout`, `guide/structure` |
| CMake structure guide | External dependencies, Git submodule, vcpkg | `spec/dependencies`; `guide/dependencies`, `guide/submodules`, `guide/vcpkg` |
| CMake structure guide | Presets and build policy | `spec/presets`, `guide/structure` |
| CMake structure guide | Nested workspaces, Checks, Backward compatibility, Adding a first nested workspace | `spec/layout`, `spec/enforcement`, `guide/nested-workspaces` |
| CMake structure guide | Generators and C++ modules | `spec/cmake`, `guide/structure` |
| CMake structure guide | Transient directories | `spec/layout`, `guide/structure` |
| CMake structure guide | IDE support | `guide/ides` |
| CMake structure guide | Known limits and untested points | `guide/known-limits` |
| CMake structure guide | Checklists | `guide/adding-a-package`, `guide/nested-workspaces` |
| CMake structure guide | Sources | `guide/structure` |
| `project-structure.md` | Layout, Rules in brief | `spec/index`, the spec areas |
| `project-structure.md` | Presets | `spec/presets` |
| `project-structure.md` | Adding code | `guide/adding-a-package` |
| `THIRD_PARTY.md` | Choosing a source, When not to use a submodule | `guide/dependencies` |
| `THIRD_PARTY.md` | Own repositories (`external/`), Rules | `spec/dependencies`, `guide/submodules` |
| `THIRD_PARTY.md` | Inventory | `spec/dependencies` (appendix "Register") |
| `THIRD_PARTY.md` | Recipes | `guide/submodules` |
| `VCPKG.md` | Setup, How it was enabled, What changes, Recipes, Why not Conan, References | `guide/vcpkg` |
| `VCPKG.md` | Rules | `spec/dependencies` |
| `VCPKG.md` | SBOM and vulnerability scan | `spec/quality` (scan), `spec/release` (SBOM), `guide/vcpkg` |
| overlay ports guide | Documenting an overlay port, Review checklist | `spec/dependencies`, `guide/overlay-ports` |
| overlay ports guide | all other sections | `guide/overlay-ports` |
| `TOOLSET.md` | Build tools, Compilers, Code quality and documentation tools, Platforms | `spec/toolset` |
| `TOOLSET.md` | IDEs | `guide/ides` |
| `TOOLSET.md` | Changing a version | `guide/maintenance` |
| `RELEASE.md` | Making a release, Verifying the provenance | `guide/releasing` |
| `RELEASE.md` | Reproducibility | `spec/quality` (build), `spec/release` (assets) |
| `TEMPLATE.md` | Starting a project, Replacing the example code, Changing the template | `guide/template` |
| `TEMPLATE.md` | Keeping up with the template | `guide/maintenance` |
| `MIGRATION.md` | all | `guide/migration`; "Versions" cites `spec/toolset` |
| `docs/index.md` | all | `docs/index.md`, rewritten |
| `docs/design/nested-workspaces.md` | all | `docs/decisions/0001-nested-workspaces.md` |
