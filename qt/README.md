# Apple Music Qt development build

This is an unofficial, separate Qt test build for Fedora KDE Plasma. It uses
Qt Widgets and Qt WebEngine to display the provider's web player. It does not
replace the existing Electron release or claim protected playback works.

## Build on Fedora

On Fedora 45 x86_64, install the system Qt development packages and build tools:

```bash
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtwebengine-devel
cmake -S qt -B build/qt -G Ninja -DBUILD_TESTING=ON
cmake --build build/qt
ctest --test-dir build/qt --output-on-failure
```

Run from the repository root in a normal Fedora KDE Plasma session:

```bash
build/qt/apple-music-aaha-qt-dev
```

The optional anonymous startup check loads only `about:blank` and exits after
the page finishes loading:

```bash
QT_QPA_PLATFORM=offscreen build/qt/apple-music-aaha-qt-dev --smoke-about-blank
```

## Sign-in data and privacy

The Qt build starts with a fresh, named WebEngine profile, so the owner should
expect to sign in once through the Apple web page. By default its persistent
storage is at
`~/.local/share/Adam And His Agents/apple-music-aaha-qt-dev` and its cache is
at `~/.cache/Adam And His Agents/apple-music-aaha-qt-dev`. If
`XDG_DATA_HOME` or `XDG_CACHE_HOME` is set, the corresponding root replaces
`~/.local/share` or `~/.cache`. These Qt-owned directories are private to the
user (mode 0700). They are separate from the Electron profile at
`~/.config/Apple Music`; this build does not read, copy, or remove Electron
account data or cookies.

Network host diagnostics are **off by default**. For a troubleshooting session,
`AAHA_QT_NETWORK_AUDIT=1 build/qt/apple-music-aaha-qt-dev` writes each first-seen
HTTP(S) hostname once to the terminal. Entries contain only normalized hosts,
not full URLs, paths, queries, credentials, tokens, license request content, or
media bodies. Hostnames can still reveal services visited, so review them before
sharing a log. The Qt build does not apply the Electron request blocklist;
those rules need separate evidence that they preserve Apple authentication
and playback.

## Sandbox and CDM boundary

[Qt WebEngine sandboxes renderer processes by default on supported Linux
systems](https://doc.qt.io/qt-6.11/qtwebengine-platform-notes.html#sandboxing-support).
Before an account test, confirm `QTWEBENGINE_DISABLE_SANDBOX` is unset, that
`QTWEBENGINE_CHROMIUM_FLAGS` does not contain `--no-sandbox`, and that the app
was not started with a `--no-sandbox` argument. Leave remote debugging unset
for signed-in use. With the app running, find a `QtWebEngineProcess` renderer
using `ps -eo pid,args` and check `/proc/<renderer-pid>/status` for
`Seccomp: 2`, which confirms an active seccomp filter. If the sandbox prevents
startup or the renderer has no filter, record that finding instead of disabling
the sandbox. A blank-page smoke pass establishes startup only.

[Qt documents](https://doc.qt.io/qt-6.11/qtwebengine-features.html#html5-drm)
technical discovery of a system-installed Widevine CDM and an optional
`QTWEBENGINE_CHROMIUM_FLAGS=--widevine-path=<authorized-path>` override. This
build sets neither a CDM path nor an updater, and ships no CDM. Google's
[Widevine LICENSE](https://chromium.googlesource.com/chromium/src/+/refs/heads/main/third_party/widevine/LICENSE)
requires a separate license agreement for CDM use. Technical discovery of a
Chrome-installed CDM does not establish permission to load it in this Qt app.
No independently authorized Qt CDM path has been established. Never copy or
bundle a CDM from another application's private data. Without a permitted,
working CDM, protected playback remains unverified; even a generic DRM check
cannot substitute for a full Apple Music track test on the installed build.
