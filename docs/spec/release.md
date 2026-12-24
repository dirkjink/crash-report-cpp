# Release

Rules for releases: versions, the release assets, the SBOM and the
provenance. Keywords and the rule format: [specification](index.md). How
to make a release and how to verify one is in the
[releasing guide](../guide/releasing.md).

## Versions

### REL-1: A release is the workspace at a tag {#rel-1}

A release MUST be the whole workspace at a tag `vX.Y.Z` on a commit of
`main`. A pre-release tag `vX.Y.Z-rc.N` releases the version `X.Y.Z`.

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Making a release](../guide/releasing.md#making)

### REL-2: One version in three places {#rel-2}

The version of the tag, the `VERSION` of the top-level `project()` and
`version-semver` in `vcpkg.json` ([DEP-5](dependencies.md#dep-5)) MUST
be equal. They MUST be set by a pull request before the tag is made.

- *Enforced by:* [release](enforcement.md#release)
- *Rationale:* [Making a release](../guide/releasing.md#making)

### REL-3: Packages keep their own versions {#rel-3}

A package MUST keep its own version in its `project()` call, independent
of the workspace's. It MUST raise it when its API changes, the major
version when the API breaks compatibility, and while the major version is
0, the minor version: the installed package configuration accepts only
versions that semantic versioning calls compatible (`SameMajorVersion`,
during 0.x `SameMinorVersion`, [CMK-14](cmake.md#cmk-14)).

- *Enforced by:* [review](enforcement.md#review)
- *Rationale:* [Making a release](../guide/releasing.md#making)

## Assets

### REL-4: Three assets {#rel-4}

The release workflow MUST attach exactly these assets to a release, named
with the full version of the tag without `v`:

1. `<repo>-<version>.tar.gz`, the source archive: the workspace and the
   contents of every submodule at the tag, below the prefix
   `<repo>-<version>/` (`.github/scripts/source-archive.sh`);
2. `<repo>-<version>.spdx.json`, the SBOM ([REL-6](#rel-6));
3. `<repo>-<version>.intoto.jsonl`, the provenance of both
   ([REL-7](#rel-7)).

- *Enforced by:* [release](enforcement.md#release)
- *Rationale:* [Making a release](../guide/releasing.md#making)

### REL-5: A reproducible source archive {#rel-5}

The source archive MUST be reproducible: its file times MUST come from
git (the tagged commit's time for the workspace's files, each submodule's
recorded commit's time for its files), it MUST be compressed without a
name or time stamp (`gzip -n`), and the same tag MUST give the same
bytes. The release workflow MUST build it twice and compare the
bytes. Without submodules, it MUST equal
`git archive --format=tar --prefix=<repo>-<version>/ <tag> | gzip -9n`.

- *Enforced by:* [release](enforcement.md#release)
- *Rationale:* [Reproducibility](../guide/releasing.md#reproducibility)

### REL-6: The SBOM {#rel-6}

The SBOM MUST be one SPDX 2.3 document, built by
`.github/scripts/vcpkg-sbom.py` from vcpkg's SPDX files: the workspace,
with the version of the top-level `project()`, contains its packages,
each with the version of its own `project()`, and depends on every vcpkg
port that ships. vcpkg's helper ports, host-only build tools and
test-only features MUST be left out. The same commit MUST give the same
bytes.

- *Enforced by:* [release](enforcement.md#release) (builds it);
  [review](enforcement.md#review)
- *Rationale:* [The SBOM](../guide/vcpkg.md#sbom)

### REL-7: Signed provenance {#rel-7}

The provenance MUST be an SLSA provenance of exactly the uploaded assets,
signed via Sigstore by the SLSA generator. The generator MAY be referenced
by its tag instead of a commit SHA: its trusted builder supports only tag
references.

- *Enforced by:* [release](enforcement.md#release)
- *Rationale:* [Verifying the provenance](../guide/releasing.md#provenance)

## Former IDs

| Former ID | Where | Now |
| --- | --- | --- |
| Making a release | `docs/RELEASE.md` | REL-1 to REL-4 |
| Reproducibility | `docs/RELEASE.md` | REL-5 |
| Verifying the provenance | `docs/RELEASE.md` | REL-7 |
| SBOM | `docs/VCPKG.md` | REL-6 |
