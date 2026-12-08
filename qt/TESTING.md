# Fedora Qt test RPM handoff

## Artifact and current test boundary

This is an **unofficial, local, CDM-disabled Qt shell preview**. Its purpose is
to check the installed development identity, launcher, Qt window, navigation,
sandbox, and anonymous startup on Fedora KDE Plasma. It is not a protected
playback build. Do **not** sign in or attempt a full subscription track on this
RPM, and do not copy or use a Chrome, Electron, or other application's CDM.
No independent rights-cleared CDM source for this Qt app has been established.

The exact Fedora 45 x86_64 RPM was built from committed Git revision
`6308b94b30b9cf45cbd036fbf4cad60a0eda0117`:

```text
apple-music-aaha-qt-dev-0.1.0-1.git6308b94.fc45.x86_64.rpm
SHA-256: 8afce403bc4158ed89c5b8522707b41b664d9bcfd43c32eb06d59afbcf6193a4
```

After transferring this exact RPM privately to the Fedora workstation, run
from its directory:

```bash
rpm_file=./apple-music-aaha-qt-dev-0.1.0-1.git6308b94.fc45.x86_64.rpm
printf '%s  %s\n' '8afce403bc4158ed89c5b8522707b41b664d9bcfd43c32eb06d59afbcf6193a4' "$rpm_file" | sha256sum -c -
rpm -qpi "$rpm_file"
rpm -qpl "$rpm_file"
sudo dnf install "$rpm_file"
```

Record `cat /etc/fedora-release`, `uname -m`, `echo "$XDG_SESSION_TYPE"`, and
`rpm -q qt6-qtbase qt6-qtwebengine` for the test environment. In a normal KDE
Wayland session, launch **Apple Music (AAHA Qt Preview)** from the application
menu or run `apple-music-aaha-qt-dev`. Confirm the separate preview launcher,
generic icon, Qt window, and anonymous page navigation. Close the window and
confirm the process exits. If the shell fails, record only a coarse symptom
(for example, "blank window" or "launcher not found"). The `--smoke-about-blank`
option offers a no-account startup check.

To remove only the installed test package:

```bash
sudo dnf remove apple-music-aaha-qt-dev
```

Package removal does not delete the separate Qt profile under
`~/.local/share/Adam And His Agents/apple-music-aaha-qt-dev` or its cache under
`~/.cache/Adam And His Agents/apple-music-aaha-qt-dev`. The Electron profile at
`~/.config/Apple Music` is outside this package's install and removal path.

## Conditional account test for a later build

Only after AAHA establishes and reviews an independent rights-cleared CDM
source and use path, and produces a **new reviewed CDM-enabled RPM** with its
own revision and checksum, run the subscription test on that new installed
build. Verify its checksum before installation. Then:

1. Sign in once through the provider page in the new Qt profile. Do not enter
   credentials in a terminal, issue, log, or chat.
2. Play one full catalog subscription track from start through completion.
3. Fully quit the Qt app and confirm its process has exited.
4. Restart the same installed build and check whether the account remains
   signed in.

Do not treat an anonymous preview, a generic DRM probe, or partial playback as
the full-track result. If the CDM rights gate is still unresolved, mark the
account test **blocked** and keep the strategy validation task open.

## Privacy-safe result template

```text
Artifact filename and SHA-256:
Git revision:
Fedora release / architecture / Wayland or other session:
Qt base and WebEngine RPM versions:
Preview launcher/window/navigation: pass / fail; coarse symptom:
Sandbox or startup observation, if checked: pass / fail; coarse symptom:
CDM rights-cleared build available: yes / no (current RPM: no)
One-time sign-in on later reviewed build: pass / fail / not run
Full catalog track to completion on later reviewed build: pass / fail / not run
Full process restart and signed-in state on later reviewed build: pass / fail / not run
```

Share no credentials, cookies, account tokens, full URLs, stream or license
URLs, personal library data, or track names. Report only the artifact checksum,
environment versions, pass/fail results, and coarse symptoms.
