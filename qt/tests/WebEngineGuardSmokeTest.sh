#!/usr/bin/env bash
set -euo pipefail

app_path=$1
strace_path=$2
trace_root=$(mktemp -d)
trap 'rm -rf -- "$trace_root"' EXIT

env -u QTWEBENGINE_DISABLE_SANDBOX -u QTWEBENGINE_REMOTE_DEBUGGING \
    QTWEBENGINE_CHROMIUM_FLAGS=--widevine-path=/dev/null/aaha-inherited-unapproved-cdm \
    XDG_DATA_HOME="$trace_root/data" XDG_CACHE_HOME="$trace_root/cache" \
    QT_QPA_PLATFORM=offscreen \
    "$strace_path" -f -e execve -s 500 -o "$trace_root/execve.trace" \
    timeout 10s "$app_path" --smoke-about-blank

if ! grep 'execve.*QtWebEngineProcess' "$trace_root/execve.trace" > "$trace_root/children"; then
    printf '%s\n' 'No Qt WebEngine child process was observed' >&2
    exit 1
fi
if grep -F -- '--widevine-path=/dev/null/aaha-inherited-unapproved-cdm' "$trace_root/children" >&2; then
    printf '%s\n' 'Inherited CDM path reached a Qt WebEngine child' >&2
    exit 1
fi
if grep -F -- '--no-sandbox' "$trace_root/children" >&2; then
    printf '%s\n' 'Sandbox was disabled in a Qt WebEngine child' >&2
    exit 1
fi
if grep -v -F -- '--widevine-path=/dev/null/aaha-widevine-disabled' "$trace_root/children" >&2; then
    printf '%s\n' 'Qt WebEngine child lacked the blocked CDM path' >&2
    exit 1
fi
