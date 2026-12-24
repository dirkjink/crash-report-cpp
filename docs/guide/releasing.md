# Releasing

How to make a release and how to verify one. The rules are in the
specification: [release](../spec/release.md) (REL-1 to REL-7).

A release is the whole workspace at a tag `vX.Y.Z`
([REL-1](../spec/release.md#rel-1)). The workflow
`.github/workflows/release.yml` attaches three assets to the GitHub
release: the source archive, the SBOM and a signed SLSA provenance
([REL-4](../spec/release.md#rel-4)). For a C++ workspace the source
archive is the published artifact: a vcpkg port or a package build
downloads it.

## Making a release {#making}

1. **Version commit** (by pull request): set the workspace version in the
   top-level `CMakeLists.txt`, `project(crash_report-workspace VERSION X.Y.Z ...)`,
   and in `vcpkg.json` (`version-semver`). The release workflow stops if
   either does not match the tag ([REL-2](../spec/release.md#rel-2)); a
   pre-release tag `vX.Y.Z-rc.N` releases the version `X.Y.Z`. The
   packages keep their own versions in their `project()` calls and raise
   them when their API changes ([REL-3](../spec/release.md#rel-3)): the
   installed package configuration accepts the same major version only
   (`SameMajorVersion`), so a consumer that asks for 1.2 does not get an
   incompatible 2.0; during 0.x, where every minor version may break, the
   same minor version only (`SameMinorVersion`).
2. **Release** on GitHub with the tag `vX.Y.Z` on the merged commit in
   `main`. The workflow builds from the tag:
   - `crash-report-cpp-X.Y.Z.tar.gz`, the source archive: `git archive` of
     the workspace plus the contents of every submodule
     (`.github/scripts/source-archive.sh`; GitHub's own *Source code*
     archives leave submodules empty,
     [submodules guide](submodules.md#source-archive));
   - `crash-report-cpp-X.Y.Z.spdx.json`, the SBOM
     ([vcpkg guide](vcpkg.md#sbom));
   - `crash-report-cpp-X.Y.Z.intoto.jsonl`, the SLSA provenance of both,
     signed via Sigstore by the SLSA generator.

   The names carry the full version of the tag without `v`, for a
   pre-release e.g. `crash-report-cpp-0.1.0-rc.1.tar.gz`; so does the
   prefix inside the archive.

Only the job "Upload" may write to the release, and it runs nothing but
the upload: the job that builds the assets, vcpkg's port builds included,
has a read-only token, and the upload checks the assets against the
digests the provenance names. A failed or missing upload is repeated with
the workflow's manual run (input: the existing tag); it replaces the
assets with identical bytes.

## Reproducibility {#reproducibility}

The archive takes its file times from git: `git archive` gives every
file the time of the tagged commit, and each submodule's files the time
of its recorded commit; `gzip -n` stores no name and no time. The workflow
builds the archive twice and compares the bytes
([REL-5](../spec/release.md#rel-5)). `SOURCE_DATE_EPOCH`, set to the
tagged commit's time, is the creation time of the SBOM. Every copy of the source archive can
be rebuilt and checked against the release asset:

```sh
git switch --detach vX.Y.Z && git submodule update --init --recursive
.github/scripts/source-archive.sh crash-report-cpp-X.Y.Z check.tar.gz && sha256sum check.tar.gz
gh release download vX.Y.Z --pattern '*.tar.gz' --output - | sha256sum
```

Without submodules, the first two lines give the same bytes as
`git archive --format=tar --prefix=crash-report-cpp-X.Y.Z/ vX.Y.Z | gzip -9n`.
That the compiled code is reproducible as well is checked on every pull
request ([QA-2](../spec/quality.md#qa-2), [quality guide](quality.md#reproducible)).

## Verifying the provenance {#provenance}

With [slsa-verifier](https://github.com/slsa-framework/slsa-verifier):

```sh
slsa-verifier verify-artifact crash-report-cpp-X.Y.Z.tar.gz \
  --provenance-path crash-report-cpp-X.Y.Z.intoto.jsonl \
  --source-uri github.com/dirkjink/crash-report-cpp --source-tag vX.Y.Z
```

The provenance lets a consumer verify that an asset was built by this
repository's workflow from this tag, and is what the OpenSSF Scorecard
check Signed-Releases looks for. Because the source archive is
reproducible, it verifies every copy, not only the uploaded one.

The SLSA generator is referenced by its tag, not by a commit SHA like
every other action ([REL-7](../spec/release.md#rel-7)): its trusted
builder supports only tag references. Scorecard's Pinned-Dependencies
check flags this one reference on purpose.
