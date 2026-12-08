#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)

if (( $# > 1 )); then
    echo "usage: $0 [committed-revision]" >&2
    exit 2
fi

revision=${1:-HEAD}
commit=$(git -C "$repo_root" rev-parse --verify "${revision}^{commit}")
short=${commit:0:7}
git -C "$repo_root" cat-file -e "$commit:qt/packaging/apple-music-aaha-qt-dev.spec"

rpm_build=${AAHA_RPMBUILD:-rpmbuild}
command -v "$rpm_build" >/dev/null || {
    echo "rpmbuild is unavailable: $rpm_build" >&2
    exit 1
}

topdir=${AAHA_RPM_TOPDIR:-${XDG_CACHE_HOME:-$HOME/.cache}/aaha-rpmbuild/apple-music-aaha-qt-dev/$commit}
[[ "$topdir" == /* ]] || {
    echo "RPM topdir must be absolute: $topdir" >&2
    exit 1
}
mkdir -p "$topdir"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
[[ -O "$topdir" ]] || {
    echo "RPM topdir is not owned by this user: $topdir" >&2
    exit 1
}
topdir=$(cd "$topdir" && pwd -P)

git -C "$repo_root" archive --format=tar.gz \
    --prefix=apple-music-aaha-qt-dev-source/ "$commit" \
    > "$topdir/SOURCES/apple-music-aaha-qt-dev-source.tar.gz"
git -C "$repo_root" show "$commit:qt/packaging/apple-music-aaha-qt-dev.spec" \
    > "$topdir/SPECS/apple-music-aaha-qt-dev.spec"

"$rpm_build" -bb \
    --define "_topdir $topdir" \
    --define "source_commit $commit" \
    --define "source_short $short" \
    "$topdir/SPECS/apple-music-aaha-qt-dev.spec"

mapfile -t artifacts < <(find "$topdir/RPMS" -type f -name "apple-music-aaha-qt-dev-0.1.0-1.git${short}*.rpm" | sort)
if (( ${#artifacts[@]} != 1 )); then
    echo "expected exactly one RPM for $commit, found ${#artifacts[@]}" >&2
    exit 1
fi

printf 'Commit: %s\n' "$commit"
printf 'RPM: %s\n' "${artifacts[0]}"
printf 'SHA256: %s\n' "$(sha256sum "${artifacts[0]}" | cut -d ' ' -f 1)"
