#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)

if (( $# > 1 )); then
    echo "usage: $0 [test-rpm]" >&2
    exit 2
fi

if (( $# == 1 )); then
    rpm_path=$1
else
    build_output=$("$repo_root/qt/packaging/build-local-rpm.sh")
    printf '%s\n' "$build_output"
    rpm_path=$(sed -n 's/^RPM: //p' <<<"$build_output" | tail -n 1)
fi

if [[ -z "$rpm_path" || ! -f "$rpm_path" ]]; then
    echo "test RPM does not exist: $rpm_path" >&2
    exit 1
fi

fail() {
    echo "RPM content rejected: $*" >&2
    exit 1
}

package_name=$(rpm -qp --queryformat '%{NAME}' "$rpm_path")
[[ "$package_name" == apple-music-aaha-qt-dev ]] || fail "unexpected package name: $package_name"

file_list=$(rpm -qpl "$rpm_path")
requires=$(rpm -qp --requires "$rpm_path")

for required in \
    /usr/bin/apple-music-aaha-qt-dev \
    /usr/share/applications/com.adamandhisagents.applemusic.qtdev.desktop \
    /usr/share/doc/apple-music-aaha-qt-dev/NOTICE \
    /usr/share/licenses/apple-music-aaha-qt-dev/LICENSE; do
    grep -Fxq "$required" <<<"$file_list" || fail "missing $required"
done

if grep -Eiq '(^|/)(electron([^/]*|/)|libwidevinecdm\.so$|[^/]*favicon[^/]*$|com\.adamandhisagents\.applemusic\.desktop$)|(^|/)\.config/Apple Music(/|$)|^/usr/share/icons(/|$)|^/(home|root)/' <<<"$file_list"; then
    fail "forbidden payload path in RPM file list"
fi
if grep -Eiq 'electron|widevine' <<<"$requires"; then
    fail "Electron or Widevine dependency"
fi

extract_dir=$(mktemp -d)
trap 'rm -rf "$extract_dir"' EXIT
(cd "$extract_dir" && rpm2cpio "$rpm_path" | cpio -id --quiet)

desktop="$extract_dir/usr/share/applications/com.adamandhisagents.applemusic.qtdev.desktop"
for entry in \
    'Exec=apple-music-aaha-qt-dev' \
    'Icon=audio-x-generic' \
    'StartupWMClass=com.adamandhisagents.applemusic.qtdev'; do
    grep -Fxq "$entry" "$desktop" || fail "desktop entry missing: $entry"
done
if grep -Eq '^([[:space:]]*Icon=|[[:space:]]*Exec=).*com\.adamandhisagents\.applemusic(\.desktop)?$' "$desktop"; then
    fail "production desktop identity in launcher"
fi

strings "$extract_dir/usr/bin/apple-music-aaha-qt-dev" \
    | grep -Fq -- '--widevine-path=/dev/null/aaha-widevine-disabled' \
    || fail "CDM discovery guard missing from executable"

echo "RPM content PASS: isolated Qt executable, desktop entry, license, notice, and CDM guard"
