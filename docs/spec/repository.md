# Repository

Rules for what surrounds the code: the workflows, how changes reach
`main`, the automated updates, the assessment of the repository's
security practices and the specification itself. Keywords and the rule
format: [specification](index.md). The reasons are in the
[repository guide](../guide/repository.md).

## Workflows

### REPO-1: Actions are pinned by commit SHA {#repo-1}

Every `uses:` of an action or a reusable workflow, in a workflow or a
composite action under `.github/actions/`, MUST name a full commit SHA,
with the version it stands for as a comment. The only exception is the
SLSA generator ([REL-7](release.md#rel-7)).

- *Enforced by:* [OpenSSF Scorecard](enforcement.md#scorecard) (reports
  it); [review](enforcement.md#review)
- *Rationale:* [Workflows](../guide/repository.md#workflows)

### REPO-2: Tokens are read-only unless a job writes {#repo-2}

Every workflow MUST declare `permissions` at the top level with read
access only. A job that writes (uploads a release asset, publishes the
site, uploads analysis results, signs) MUST request the write permission
itself, and only that job. The repository's default token MUST be
read-only.

- *Enforced by:* [OpenSSF Scorecard](enforcement.md#scorecard) (reports
  it); [review](enforcement.md#review)
- *Rationale:* [Workflows](../guide/repository.md#workflows)

### REPO-3: Steps fail on a failing pipe {#repo-3}

Every workflow MUST set `defaults.run.shell: bash`, so that every run step
runs with `-e` and `-o pipefail`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Workflows](../guide/repository.md#workflows)

## Settings

### REPO-4: `main` changes only through checked pull requests {#repo-4}

`main` MUST accept a change only through a pull request whose checks
"Build", "Build site" and "Build site (MkDocs)" from GitHub Actions
passed and whose review conversations are resolved. Force pushes to
`main` and its deletion MUST be refused, and nobody MAY bypass these
settings, administrators included. The settings MUST be applied by
`.github/scripts/configure-repository.sh`; a setting changed by hand MUST
be changed there too.

- *Enforced by:* [branch protection](enforcement.md#branch-protection);
  [OpenSSF Scorecard](enforcement.md#scorecard) (reports it)
- *Rationale:* [Settings](../guide/repository.md#settings)

### REPO-5: Pins are kept current {#repo-5}

Every pinned version that Dependabot can move MUST be proposed for update
weekly: the vcpkg registry baseline of the root and of every nested
workspace in one pull request, the actions, with the steps of
`github/codeql-action` in one pull request, and the Python tools.
Dependabot alerts and security updates MUST be on.

- *Enforced by:* [Dependabot](enforcement.md#dependabot)
- *Rationale:* [Dependabot](../guide/maintenance.md#dependabot)

### REPO-6: The security practices are assessed {#repo-6}

OpenSSF Scorecard MUST assess the repository on every push to `main` and
weekly, and publish its results. A finding MUST be fixed, or accepted
with its reason in the [repository guide](../guide/repository.md#scorecard).

- *Enforced by:* [OpenSSF Scorecard](enforcement.md#scorecard)
- *Rationale:* [Scorecard](../guide/repository.md#scorecard)

## Documentation

### REPO-7: The specification keeps its form {#repo-7}

Every rule MUST have the format, the ID and the parts that the
[specification overview](index.md) prescribes, and every check in
[enforcement](enforcement.md) MUST list exactly the rules that name it.
Every rule ID cited in the repository MUST exist; a withdrawn ID MAY be
cited only by a decision record or in a "Former IDs" section. The guide
MUST NOT use the keywords of the specification in capitals outside code.

- *Enforced by:* [documentation check](enforcement.md#check-docs)
- *Rationale:* [The specification](../guide/repository.md#specification)

## Former IDs

This area has no former IDs: its rules were written for this
specification.
