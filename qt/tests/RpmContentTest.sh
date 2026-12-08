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
rpm_path=$(realpath "$rpm_path")

fail() {
    echo "RPM content rejected: $*" >&2
    exit 1
}

package_name=$(rpm -qp --queryformat '%{NAME}' "$rpm_path")
[[ "$package_name" == apple-music-aaha-qt-dev ]] || fail "unexpected package name: $package_name"

file_list=$(rpm -qpl "$rpm_path")
requires=$(rpm -qp --requires "$rpm_path")
grep -Fxq 'qt6-qtwebengine(x86-64) = 6.11.2-4.fc45' <<<"$requires" \
    || fail "missing exact reviewed Qt WebEngine runtime requirement"

for required in \
    /usr/bin/apple-music-aaha-qt-dev \
    /usr/share/applications/com.adamandhisagents.applemusic.qtdev.desktop \
    /usr/share/doc/apple-music-aaha-qt-dev-0.1.0/NOTICE \
    /usr/share/licenses/apple-music-aaha-qt-dev-0.1.0/LICENSE; do
    grep -Fxq "$required" <<<"$file_list" || fail "missing $required"
done

# This preview installs exactly these four files (plus RPM's doc directories).
# An unexpected payload file fails even if it has an innocuous name.
while IFS= read -r entry; do
    case "$entry" in
        /usr/bin/apple-music-aaha-qt-dev|\
        /usr/share/applications/com.adamandhisagents.applemusic.qtdev.desktop|\
        /usr/share/doc/apple-music-aaha-qt-dev-0.1.0|\
        /usr/share/doc/apple-music-aaha-qt-dev-0.1.0/NOTICE|\
        /usr/share/licenses/apple-music-aaha-qt-dev-0.1.0|\
        /usr/share/licenses/apple-music-aaha-qt-dev-0.1.0/LICENSE) ;;
        *) fail "unexpected payload path: $entry" ;;
    esac
done <<<"$file_list"

if grep -Eiq '(^|/)(electron([^/]*|/)|libwidevinecdm\.so$|[^/]*favicon[^/]*$|com\.adamandhisagents\.applemusic\.desktop$)|(^|/)\.config/Apple Music(/|$)|^/usr/share/icons(/|$)|^/(home|root)/' <<<"$file_list"; then
    fail "forbidden payload path in RPM file list"
fi
if grep -Eiq 'electron|widevine' <<<"$requires"; then
    fail "Electron or Widevine dependency"
fi
for soname in \
    'libc.so.6()(64bit)' \
    'libQt6Widgets.so.6()(64bit)' \
    'libQt6WebEngineWidgets.so.6()(64bit)'; do
    grep -Fq "$soname" <<<"$requires" || fail "missing generated ELF requirement: $soname"
done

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

desktop_name=$(env QT_QPA_PLATFORM=offscreen \
    XDG_DATA_HOME="$extract_dir/data" XDG_CACHE_HOME="$extract_dir/cache" \
    timeout 10s "$extract_dir/usr/bin/apple-music-aaha-qt-dev" \
    --print-desktop-file-name)
[[ "$desktop_name" == com.adamandhisagents.applemusic.qtdev ]] \
    || fail "Qt runtime desktop file name is ${desktop_name:-<empty>}"

env QT_QPA_PLATFORM=offscreen \
    XDG_DATA_HOME="$extract_dir/data" XDG_CACHE_HOME="$extract_dir/cache" \
    timeout 10s "$extract_dir/usr/bin/apple-music-aaha-qt-dev" \
    --smoke-about-blank || fail "packaged Qt WebEngine blank-page smoke failed"
[[ -d "$extract_dir/data/Adam And His Agents/apple-music-aaha-qt-dev" ]] \
    || fail "packaged smoke did not create the isolated Qt profile"

grep -aFq -- '--widevine-path=/dev/null/aaha-widevine-disabled' \
    "$extract_dir/usr/bin/apple-music-aaha-qt-dev" \
    || fail "CDM discovery guard missing from executable"

echo "RPM content PASS: isolated Qt executable, desktop entry, license, notice, and CDM guard"
