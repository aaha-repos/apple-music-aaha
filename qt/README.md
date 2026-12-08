# Apple Music Qt development build

This is an unofficial, separate Qt test build for Fedora KDE Plasma. It uses
Qt Widgets and Qt WebEngine to display the provider's web player. It does not
replace the existing Electron release or claim protected playback works.

## Build on Fedora

On Fedora 45 x86_64, install the system Qt development packages and build tools:

```bash
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtwebengine-devel strace
cmake -S qt -B build/qt -G Ninja -DBUILD_TESTING=ON
cmake --build build/qt
ctest --test-dir build/qt --output-on-failure
```

`strace` enables the CTest blank-page process-flag check. The build itself does
not require it.

Run from the repository root in a normal Fedora KDE Plasma session:

```bash
build/qt/apple-music-aaha-qt-dev
```

The optional anonymous startup check loads only `about:blank` and exits after
the page finishes loading:

```bash
QT_QPA_PLATFORM=offscreen build/qt/apple-music-aaha-qt-dev --smoke-about-blank
```

## Local Fedora test RPM

The separate development RPM is a **CDM-disabled Qt shell preview**. Build it
from a committed revision; the script archives that exact Git tree, uses a
user-owned RPM topdir under `~/.cache/aaha-rpmbuild` by default, and prints the
RPM path and SHA-256:

```bash
sudo dnf install rpm-build
qt/packaging/build-local-rpm.sh HEAD
```

An extracted Fedora `rpmbuild` binary can be selected with `AAHA_RPMBUILD`.
The script locates its sibling RPM helpers when they are unpacked outside
`/usr`. This is a local, unsigned test package; it installs the unique
`apple-music-aaha-qt-dev` executable and
`com.adamandhisagents.applemusic.qtdev.desktop` launcher with the system
`audio-x-generic` icon. It does not install the Electron launcher, icon,
profile, or a CDM. This preview RPM requires the exact reviewed Fedora 45
`qt6-qtwebengine-6.11.2-4.fc45` runtime; a different host build requires guard
revalidation and a new RPM, not a Qt downgrade. See [TESTING.md](TESTING.md)
for the exact artifact checksum, Fedora install/removal steps, and the
conditional owner account-test checklist.
That checksum applies to the prebuilt RPM named there; a fresh build from
`HEAD` has its own printed revision and checksum.

## Sign-in data and privacy

The Qt build starts with a fresh, named WebEngine profile. When the later
account test is cleared, the owner should expect to sign in once through the
Apple web page. By default its persistent storage is at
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
This test build clears inherited `QTWEBENGINE_DISABLE_SANDBOX` and
`QTWEBENGINE_REMOTE_DEBUGGING` settings and replaces inherited
`QTWEBENGINE_CHROMIUM_FLAGS` before Qt starts. The replacement contains no
`--no-sandbox` or remote-debugging option. Do not disable the sandbox or
enable remote debugging for signed-in use. With the app running, find a
`QtWebEngineProcess` renderer
using `ps -eo pid,args` and check `/proc/<renderer-pid>/status` for
`Seccomp: 2`, which confirms an active seccomp filter. If the sandbox prevents
startup or the renderer has no filter, record that finding instead of disabling
the sandbox. A blank-page smoke pass establishes startup only.

[Qt documents](https://doc.qt.io/qt-6.11/qtwebengine-features.html#html5-drm)
technical discovery of a system-installed Widevine CDM, but that is not an
authorized route for this test build. At startup the app forces
`--widevine-path=/dev/null/aaha-widevine-disabled`. In the exact
[Qt WebEngine 6.11.2 implementation](https://raw.githubusercontent.com/qt/qtwebengine/v6.11.2/src/core/content_client_qt.cpp),
a nonempty path prevents the usual Chrome, Firefox, and system search; the
nonexistent path cannot register a CDM. Qt's
[startup flag handling](https://raw.githubusercontent.com/qt/qtwebengine/v6.11.2/src/core/web_engine_context.cpp)
makes this app-set environment value override inherited Chromium flags and
`--webEngineArgs`. The URL request interceptor cannot stop Qt's native CDM
filesystem scan. This temporary guard also discards other inherited Chromium
flags; report graphics issues without bypassing it. Reverify this
source-dependent guard and the effective
WebEngine process flags whenever Qt WebEngine is upgraded.

The app has no CDM updater and ships no CDM. Google's
[Widevine LICENSE](https://chromium.googlesource.com/chromium/src/+/refs/heads/main/third_party/widevine/LICENSE)
requires a separate license agreement for CDM use. Technical discovery of a
Chrome-installed CDM does not establish permission to load it in this Qt app.
No independently authorized Qt CDM path has been established. Never copy or
bundle a CDM from another application's private data. Protected playback
remains unverified while this guard is active. Resolve the rights and technical
gate before a full Apple Music track test on the installed build; a generic DRM
check would not substitute for that test.
