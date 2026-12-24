# The repository explained

Why the workflows, the settings of `main`, the automated updates and the
specification's own checks look the way they do. The rules are in the
specification: [repository](../spec/repository.md);
what each check does is in [enforcement](../spec/enforcement.md).

## Workflows {#workflows}

**Actions pinned by commit SHA** ([REPO-1](../spec/repository.md#repo-1)).
A tag such as `v4` can be moved to other code by whoever controls the
action's repository; a commit SHA cannot. A compromised action runs with
the job's token and sees its secrets, so the pin is what keeps a
takeover of an action out of this repository. The comment after the SHA
(`# v7.0.1`) is what Dependabot updates along with it
([maintenance guide](maintenance.md#dependabot)). The SLSA generator is
the exception: its trusted builder verifies itself only when it is
referenced by a tag ([releasing guide](releasing.md#provenance)).

**Read-only tokens** ([REPO-2](../spec/repository.md#repo-2)). Every
workflow starts with read access only; a job that writes asks for it
itself. The release shows why the split matters: the job that builds the
assets installs the vcpkg ports for the SBOM and so runs their build
scripts; it gets no write token, and a separate job uploads what the build job
produced after checking its digests ([releasing
guide](releasing.md#making)). The repository's default token is set to
read-only by `configure-repository.sh`, so a workflow that forgets its
`permissions` block still cannot write.

**`pipefail`** ([REPO-3](../spec/repository.md#repo-3)). Without a
`shell`, GitHub runs a step with `bash -e {0}`, without `-o pipefail`:
in `command | tee log`, a failing `command` leaves the step green.
`defaults.run.shell: bash` makes GitHub run `bash --noprofile --norc -eo
pipefail {0}`. A pipe whose reader stops early (`| head`, `| grep -q`)
can now fail the step through `SIGPIPE`; the workflows write such output
to a file first, or let the producer stop by itself (`find … -print
-quit`).

## Settings of `main` {#settings}

[REPO-4](../spec/repository.md#repo-4) is held twice: by the classic
branch protection and by the ruleset `protect-main`, with the same
required checks. Scorecard can read only the ruleset with the default
token; the classic protection is what `gh pr merge --auto` needs, which
fails on a branch without it.

- **Three required checks.** "Build" passes only when every job of the
  Build workflow passed (the dependency scan excepted); "Build site" and
  "Build site (MkDocs)" build the documentation. The Docs workflow runs on
  every pull request, without a path filter: a required check that a path
  filter skips never reports and blocks the pull request, and a filter
  that misses a file the site depends on lets a broken site through.
- **Bound to GitHub Actions.** A required check accepts only a result
  from the GitHub Actions app, so a commit status that someone else sets
  with the same name does not count.
- **No bypass.** Administrators are bound too. A change that cannot pass
  the checks needs the setting lowered by hand, deliberately and visibly,
  rather than an override that leaves no trace.
- **No required approvals.** The repository has one maintainer, who
  cannot approve their own pull requests. Required approvals would block
  every change; Scorecard counts this as a finding ([below](#scorecard)).
- **The script is the source.** `configure-repository.sh` applies every
  setting and is safe to run again; a setting changed in the web
  interface and not in the script is lost the next time the script runs.

## Scorecard {#scorecard}

OpenSSF Scorecard ([REPO-6](../spec/repository.md#repo-6)) rates the
repository's security practices and publishes the result
(`.github/workflows/scorecard.yml`). It fails nothing: its findings
appear in the repository's Security tab. These are accepted, each for its
reason:

| Finding | Why it stays |
| --- | --- |
| Code-Review | One maintainer: no second person approves a pull request ([settings](#settings)). |
| Branch-Protection (partial) | Required approvals, code owner reviews, stale review dismissal and last push approval need a second reviewer, for the same reason. Branches need not be up to date before the merge: every push to `main` runs every check again (`configure-repository.sh`). |
| Pinned-Dependencies (partial) | The SLSA generator is referenced by its tag ([REPO-1](../spec/repository.md#repo-1)). |
| SAST (partial) | CodeQL skips pull requests that change only documentation ([QA-11](../spec/quality.md#qa-11)); there is no code to analyze. |
| CII-Best-Practices | The repository applies for no OpenSSF best practices badge. |
| Maintained | Reported for the first 90 days of a repository; it resolves itself. |

A new finding is either fixed or added to this table with its reason.

## The specification {#specification}

The specification is checked like code
([REPO-7](../spec/repository.md#repo-7)), by
`.github/scripts/check-docs.py` in the job "Format, spelling and
submodules". A rule that names a check which does not list it, or a check
that lists a rule which does not name it, would leave one side claiming
an enforcement the other denies; a cited rule ID that does not exist
would send the reader nowhere. The keywords in capitals are kept out of
the guide so that a statement in the guide cannot be read as a second,
diverging rule. Why the documentation is split into specification and
guide at all is [decision record 0002](../decisions/0002-docs-structure.md).
