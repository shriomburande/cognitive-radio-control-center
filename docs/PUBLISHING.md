# Publish the repository on GitHub

## Before publishing

Assemble the project using START_HERE.md, verify a fresh desktop build, and
inspect the copied source. The preparation package is not the complete source
tree until the 32 desktop files have been imported. If you have collaborators,
confirm attribution and get any required college/team permission before
publishing. Start with a **private** repository while auditing the files.

The package deliberately does not choose a software license. If you own or
have permission to license all relevant source code, decide with your
collaborators whether to use an appropriate open-source license. Do not assign
a license to third-party code you do not own. Before distributing the DLL
bundle, review the applicable Qt and third-party library license requirements
and notices. Public source availability is not itself a grant of an
open-source license. Official information:

- GitHub licensing: https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository
- Qt licensing: https://www.qt.io/licensing/

## Create the empty remote repository

1. Sign into your own GitHub account.
2. Open https://github.com/new.
3. Name: `cognitive-radio-control-center`.
4. Description: `C++17/Qt ESP32 communication simulator with adaptive virtual channels, serial hardware interface, SQLite and automated validation.`
5. Choose Private for the initial review; switch to Public only when permitted
   and ready.
6. Do not initialize the remote with a README, .gitignore or license. The
   local project already includes documentation and ignore rules.
7. Create repository and copy its HTTPS URL.

## Initialize and push the local repository

Install Git for Windows if needed from https://git-scm.com/download/win. Open
Command Prompt from the assembled repository folder (type cmd in File Explorer's
address bar).

```cmd
git --version
git init -b main
git status --short
```

Configure a commit name and an email you are comfortable exposing. GitHub
provides a private/no-reply commit email in Settings → Emails. Use your own
details; do not enter example placeholders literally.

```cmd
git config user.name "Shriom Burande"
git config user.email "YOUR_GITHUB_NOREPLY_EMAIL"
git add .
git status --short
git diff --cached --name-only
git diff --cached --stat
```

Before committing, verify that the staged files contain all intended source,
docs and tests and no build folders, EXEs, DLLs, ZIP archives, database, private
exports, secrets, real MAC identifiers or personal paths. `.gitignore` is a
guardrail, not a secret scanner; inspect the source and screenshots themselves.
If anything sensitive was staged, unstage it safely and review ignore rules.
Never commit passwords or personal access tokens.

```cmd
git commit -m "Initial release of Cognitive Radio Control Center"
git remote add origin https://github.com/YOUR-USERNAME/cognitive-radio-control-center.git
git push -u origin main
```

Use the HTTPS URL shown on your own GitHub repository. If Git Credential Manager
opens a browser sign-in, authenticate there yourself; do not paste credentials
or one-time codes into chat. If the remote already has files, stop and review
its history rather than force-pushing. If the copied directory already contains
a Git history, inspect it instead of blindly reinitializing.

After push, refresh the GitHub repository, read the README, inspect the file list
and open the Actions tab to confirm the portable test workflow result. A passing
workflow does not certify the GUI or physical hardware.

Official import guide: https://docs.github.com/en/migrations/importing-source-code/using-the-command-line-to-import-source-code/adding-locally-hosted-code-to-github

## Suggested About section

- Topics: cpp, cpp17, qt, qt6, embedded-systems, esp32, esp-now,
  cognitive-radio, simulation, sqlite, cmake, serial-communication.
- Add your own repository URL to your GitHub profile and resume after
  reviewing visibility.

## Add a release

Only after reviewing distribution terms, build and verify the Windows Release
folder. ZIP the full deployment folder (not just the EXE) without private data.
Prefer marking the initial build as a **pre-release** while clean-machine and
physical hardware validation remain pending.

1. Go to the repository's Releases section → Draft a new release.
2. Choose/create tag `v1.0.0-beta.1` pointing to the corresponding tested commit.
3. Title: Cognitive Radio Control Center v1.0.0 beta.
4. Describe the features, observed simulation results and limitations.
5. Attach the validated Windows deployment ZIP as a release asset, not as a
   committed source file. Include any applicable license/notice files.
6. Mark pre-release and publish only after inspecting the release files.

Suggested release note:

> Initial C++/Qt desktop prototype. Includes virtual ESP32 communication,
> channel-quality model, statistical link analysis, local SQLite reports,
> serial hardware-ready interface and automated simulation testing. Tested
> on the author's Windows laptop. A clean-machine launch and physical ESP32
> validation are pending. Firmware operates on fixed channel 1.

## Resume description (accurate scope)

**Cognitive Radio Control Center | C++17, Qt 6, ESP32, SQLite, CMake**

- Developed a nine-module Qt desktop prototype with independent virtual
  ESP32 devices, modeled adaptive channel selection, bidirectional messaging
  and live telemetry.
- Integrated a Qt SerialPort interface, bounded message parsing, local
  SQLite history and CSV/report exports, preparing a separate ESP32 hardware
  path for later validation.
- Implemented and executed a four-scenario virtual validation suite; observed
  95% PDR in the recovery stage and first successful probe after 1.623 s in
  one model run (20 recovery-stage attempts); distributed a Windows Release
  folder on the development laptop.

Do not claim physical radio validation, trained AI, encrypted messaging or
actual adaptive RF hopping until implemented and demonstrated.
