#!/usr/bin/env bash
set -euo pipefail

app_path=$1
profile_root=$(mktemp -d)
trap 'rm -rf -- "$profile_root"' EXIT

desktop_name=$(env QT_QPA_PLATFORM=offscreen \
    XDG_DATA_HOME="$profile_root/data" XDG_CACHE_HOME="$profile_root/cache" \
    timeout 10s "$app_path" --smoke-about-blank --print-desktop-file-name)
expected=com.adamandhisagents.applemusic.qtdev

if [[ "$desktop_name" != "$expected" ]]; then
    printf 'Qt desktop file name: expected %s, got %s\n' "$expected" "${desktop_name:-<empty>}" >&2
    exit 1
fi

printf 'Qt desktop file name PASS: %s\n' "$desktop_name"
