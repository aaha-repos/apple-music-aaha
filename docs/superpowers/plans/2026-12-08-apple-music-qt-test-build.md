# Apple Music Qt Test Build Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the first maintained Qt-owned Apple Music wrapper branch and an isolated Fedora test RPM for the owner's full-track and restart validation.

**Architecture:** A Qt Widgets window hosts Apple's web player in Qt WebEngine. Separate policy classes decide top-level navigation, popup handling, profile storage, permissions, and optional host-only diagnostics. The test RPM uses a development app ID/profile and ships no Apple-derived icon or CDM; the existing Electron release remains intact.

**Tech Stack:** C++20, Qt 6.11 Widgets/WebEngineWidgets/Test, CMake/Ninja, Fedora 45, RPM tools.

**Spec:** `docs/superpowers/specs/2026-12-08-apple-music-qt-replacement-design.md`

## Global Constraints

- Start on Fedora 45 x86_64 Plasma Wayland and system Qt 6.11.2. Public qualification later covers each still-supported Fedora KDE release from Fedora 45 onward; x86_64 is required, Xwayland is allowed, and dedicated RHEL/Server/LXQt/Plasma X11 qualification is out of scope.
- Name the development RPM and executable `apple-music-aaha-qt-dev`, desktop ID `com.adamandhisagents.applemusic.qtdev`, and application name `apple-music-aaha-qt-dev`. Version the local test RPM `0.1.0`; do not reuse Electron's app ID, launcher, or `~/.config/Apple Music` profile.
- Keep Electron source, install scripts, profiles, and v0.9.4 release intact. A fresh Qt profile and one-time Apple sign-in are approved.
- Use Qt for the shell and AAHA controls. Load `https://music.apple.com/` as provider content; preserve sandboxing and keep remote debugging off for signed-in use.
- Bundle no Widevine CDM, Apple-derived icon, Apple account data, MusicKit key, or provider media. Release rights, managed DNF channel, and physical workstation qualification are later gates; this plan produces a local test RPM only.
- The owner performs the final subscription full-track/restart test. Never collect or log cookies, tokens, media/license URLs, or personal library content. Do not close the strategy validation task before that evidence exists.
- Existing Electron CI uses Ubuntu and stays unchanged in this plan. Run reviewed Fedora checks locally; plan compliant CI and the managed release channel after playback evidence.

## Review Focus

- A URL such as `apple.com.evil.test`, `http://music.apple.com/`, `javascript:`, or a malformed URL must never be treated as a trusted in-app Apple page; Task 1 pins this with tests.
- A sign-in popup must use the dedicated Qt profile and apply the same navigation policy; Task 3 pins its page/profile construction and popup behavior.
- An unwritable XDG data/cache directory must fail clearly without falling back to the Electron profile; Task 2 pins this with a temporary-directory test.
- Missing CDM must not crash the app or cause sandbox-disabling/reuse of another app's private CDM; Task 4 pins diagnostics and the no-bundling boundary.
- The test RPM must install under its development identity and contain no Electron executable, Apple-derived icon, or CDM; Task 5 inspects the exact RPM file list.

---

## File map

- `qt/CMakeLists.txt`: build targets, system Qt linkage, testing, install destinations.
- `qt/src/NavigationPolicy.{h,cpp}`: pure top-level URL decisions; no WebEngine dependency.
- `qt/src/ProfileFactory.{h,cpp}`: XDG path validation and persistent named WebEngine profile construction.
- `qt/src/ApplePage.{h,cpp}`: QWebEnginePage navigation, popup, and permission hooks using the two policies.
- `qt/src/MainWindow.{h,cpp}` and `qt/src/main.cpp`: Qt-owned shell, profile lifetime, app identity, and load/exit behavior.
- `qt/src/HostDiagnostics.{h,cpp}`: opt-in, host-only request observation and a deny-by-default tracking-host rule retained only after tests.
- `qt/tests/{NavigationPolicy,ProfileFactory,ApplePage,HostDiagnostics}Test.cpp` and `qt/tests/RpmContentTest.sh`: focused QtTest and package-content coverage.
- `qt/packaging/com.adamandhisagents.applemusic.qtdev.desktop`, `qt/packaging/apple-music-aaha-qt-dev.spec`, `qt/packaging/build-local-rpm.sh`: isolated Fedora test packaging.
- `qt/README.md`, `qt/TESTING.md`, `qt/NOTICE`: Fedora build/run instructions, owner-only account test checklist, and exact test-artifact notices.

### Task 1: Build shell and navigation policy

**Files:** Create `qt/CMakeLists.txt`, `qt/src/NavigationPolicy.h`, `qt/src/NavigationPolicy.cpp`, `qt/tests/NavigationPolicyTest.cpp`.

**Interfaces:** Produce `enum class NavigationDisposition { InApp, External, Block };` and `NavigationDisposition classifyTopLevelNavigation(const QUrl &url);`. `ApplePage` in Task 3 consumes this function.

- [ ] **Step 1: Write `NavigationPolicyTest`** asserting HTTPS `music.apple.com`, `appleid.apple.com`, and `icloud.com` are `InApp`; ordinary HTTPS/HTTP other hosts are `External`; lookalike Apple hosts, HTTP Apple hosts, invalid URLs, and active/custom schemes are never `InApp` (unsafe schemes are `Block`).
- [ ] **Step 2: Add minimal CMake/CTest wiring**, run `cmake -S qt -B build/qt -G Ninja -DBUILD_TESTING=ON && cmake --build build/qt && ctest --test-dir build/qt --output-on-failure`; expect compile or test failure before the policy exists.
- [ ] **Step 3: Implement the two policy files** using exact HTTPS host or dot-suffix checks for `apple.com` and `icloud.com`, `about:blank` only as a non-navigation internal exception, and a separate safe-external set of `http`, `https`, `mailto`.
- [ ] **Step 4: Run the same CMake/CTest command**; expect `NavigationPolicyTest` to pass. Run `npm test` to verify the Electron baseline still passes.
- [ ] **Step 5: Commit** the new files with `feat: add Qt navigation policy`.

### Task 2: Dedicated persistent profile

**Files:** Create `qt/src/ProfileFactory.h`, `qt/src/ProfileFactory.cpp`, `qt/tests/ProfileFactoryTest.cpp`; modify `qt/CMakeLists.txt`.

**Interfaces:** Produce `struct ProfilePaths { QString storage; QString cache; };`, `std::optional<ProfilePaths> resolveProfilePaths(QString *error);`, and `QWebEngineProfile *createPersistentProfile(const ProfilePaths &paths, QObject *parent);`. The profile owns no Electron data; Task 3 consumes it.

- [ ] **Step 1: Write `ProfileFactoryTest`** with temporary `XDG_DATA_HOME`/`XDG_CACHE_HOME`: assert both resolved paths are under `apple-music-aaha-qt-dev`, never under `Apple Music`; assert a constructed profile is named, not off-the-record, has the chosen storage/cache paths and `ForcePersistentCookies`.
- [ ] **Step 2: Add a path-failure test using a regular file as a parent component** that expects a nonempty error and no profile creation or fallback when a data/cache path cannot be created; run `ctest --test-dir build/qt --output-on-failure` and expect failure.
- [ ] **Step 3: Implement the factory** using `QStandardPaths` after setting organization/application identity, validate and create private XDG paths before page creation, and set storage, cache, and cookie policy before first use. Do not inspect or migrate the Electron profile.
- [ ] **Step 4: Rebuild and run `ctest --test-dir build/qt --output-on-failure`**; expect profile tests to pass under offscreen Qt. Commit with `feat: isolate persistent Qt profile`.

### Task 3: Runnable Qt window and page

**Files:** Create `qt/src/ApplePage.h`, `qt/src/ApplePage.cpp`, `qt/src/MainWindow.h`, `qt/src/MainWindow.cpp`, `qt/src/main.cpp`, `qt/tests/ApplePageTest.cpp`; modify `qt/CMakeLists.txt`.

**Interfaces:** `ApplePage(QWebEngineProfile *profile, std::function<void(const QUrl &)> openExternal, QObject *parent)` overrides `acceptNavigationRequest(const QUrl &, NavigationType, bool)` and `createWindow(WebWindowType)`. `MainWindow(QWebEngineProfile *profile, QWidget *parent)` owns `QWebEngineView` and loads `https://music.apple.com/`. The executable is `apple-music-aaha-qt-dev`.

- [ ] **Step 1: Write `ApplePageTest`** asserting the page uses the supplied profile, untrusted top-level URLs are not loaded inside it, safe external URLs invoke the injected opener (production uses `QDesktopServices`), unsafe schemes are denied, and a popup page uses the same profile/policy. Use local or in-memory pages; do not sign in or inject scripts into Apple's site.
- [ ] **Step 2: Run the new test**; expect compile/test failure, then implement the page/window/main entry point. Keep the top-level shell Qt, open approved Apple/iCloud content in the Qt view, and deny `QWebEnginePermission` requests unless a later documented need justifies a narrow exception. Qt 6.11 has no Electron-style `mediaKeySystem` permission to grant.
- [ ] **Step 3: Build and run `ctest --test-dir build/qt --output-on-failure`**; expect all tests to pass. Run `QT_QPA_PLATFORM=offscreen timeout 10s build/qt/apple-music-aaha-qt-dev --smoke-about-blank` and verify it initializes profile/window without disabling the sandbox; implement the smoke flag to quit with exit code 0 after the blank page loads; the timeout must not expire.
- [ ] **Step 4: Commit** with `feat: add Qt Apple Music window`.

### Task 4: Privacy diagnostics and CDM boundary

**Files:** Create `qt/src/HostDiagnostics.h`, `qt/src/HostDiagnostics.cpp`, `qt/tests/HostDiagnosticsTest.cpp`, `qt/README.md`; modify `qt/CMakeLists.txt`, `qt/src/main.cpp`.

**Interfaces:** Produce an optional `QWebEngineUrlRequestInterceptor` that records a hostname once when `AAHA_QT_NETWORK_AUDIT=1`. It never records a full URL, query, token, or media body. The app relies on Qt's documented system CDM discovery or an explicitly supplied, independently authorized `QTWEBENGINE_CHROMIUM_FLAGS=--widevine-path=...`; it has no updater or bundled CDM.

- [ ] **Step 1: Write tests** for host extraction, deduplication, and formatting: a URL with query/user info yields only its normalized hostname; no raw URL or token appears in diagnostic output. Test that invalid hosts produce no entry.
- [ ] **Step 2: Run tests and expect failure**; implement the interceptor, then run `ctest --test-dir build/qt --output-on-failure` and expect pass. Keep existing Electron blocklist out of the Qt path until each rule has a test that it does not break required Apple authentication/playback hosts.
- [ ] **Step 3: Run the smoke app with no explicit CDM path** and verify exit code 0, no `--no-sandbox` argument, and no CDM copied into the build output. Then document Fedora packages, build/run commands, how to confirm sandbox stays enabled, why a missing CDM means protected playback remains unverified, and that a CDM must be separately permitted and never bundled/copied from another app's private data. Do not add remote debugging to account-test instructions.
- [ ] **Step 4: Rebuild, run Qt tests and `npm test`**, then commit with `feat: add privacy-safe Qt diagnostics`.

### Task 5: Local Fedora test RPM and owner handoff

**Files:** Create `qt/packaging/com.adamandhisagents.applemusic.qtdev.desktop`, `qt/packaging/apple-music-aaha-qt-dev.spec`, `qt/packaging/build-local-rpm.sh`, `qt/tests/RpmContentTest.sh`, `qt/TESTING.md`, `qt/NOTICE`; modify `qt/CMakeLists.txt`, `qt/README.md`.

**Interfaces:** `qt/packaging/build-local-rpm.sh` builds from an exact committed revision into a user-owned RPM topdir and prints the RPM path and SHA-256. It accepts `AAHA_RPMBUILD` for environments where the Fedora-signed `rpmbuild` binary is unpacked rather than system-installed. The RPM uses `audio-x-generic` and its unique development desktop ID.

- [ ] **Step 1: Write `qt/tests/RpmContentTest.sh`** that rejects an RPM containing `electron`, `libwidevinecdm.so`, the favicon-derived icon, the production desktop ID, or any path under `~/.config/Apple Music`; expect it to fail before the spec/build script exists.
- [ ] **Step 2: Implement CMake install rules, the desktop file, RPM spec, and local build script** with direct CMake/Ninja commands and system Qt dependencies. Avoid `%cmake` macros because this host lacks `cmake-rpm-macros`; build with `rpmbuild -bb` under a user-owned topdir. Include `LICENSE` and a Qt-specific `NOTICE` identifying the unofficial test build. Do not publish the RPM.
- [ ] **Step 3: Commit packaging**, run `AAHA_RPMBUILD=/tmp/aaha-rpmbuild/unpacked/usr/bin/rpmbuild qt/packaging/build-local-rpm.sh` (or use system `rpmbuild`; if the temporary binary is gone, download `rpm-build` from Fedora, verify with `rpm -K`, and extract it with `rpm2cpio`/`cpio`), then inspect `rpm -qpi` and `rpm -qpl` for identity/dependencies/content and run the package-content check. This host's `sudo` and rootless Podman are unavailable, so installing the RPM is part of the owner's Fedora workstation test.
- [ ] **Step 4: Write `qt/TESTING.md`** with exact checksum verification, Fedora install/remove commands, one-time sign-in, one full catalog track through completion, full process restart, signed-in state after restart, a safe result template (artifact checksum, Fedora/Qt versions, pass/fail and coarse symptoms), and an explicit instruction not to share credentials, cookies, stream/license URLs, or personal library data.
- [ ] **Step 5: Run `npm run check`, `npm test`, the Qt build/CTest suite, `git diff --check`, and the RPM content/checksum checks**. Record the commands and outputs in the handoff, then commit the docs with `docs: add Fedora Qt account-test handoff`.

## Completion boundary

Hand the exact local test RPM and checklist to the owner. Do not claim full-track success, close the strategy validation task, publish a release, switch the production launcher, or retire Electron before the owner's signed-in physical-workstation result. If the legitimate CDM path remains unresolved, mark the result as a specific blocker and keep the strategy task open. A later plan covers managed DNF distribution, all supported Fedora KDE releases, release rights, CI, update/removal lifecycle, and final cutover after the playback result is known.
