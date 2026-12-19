# CobaltManager

Lightweight Windows 10/11 kernel tuning utility and `.lbax` playbook deployment tool written in C++20 and Win32.

## Downloads
- **Application**: [CobaltManager.exe (Release CBL1.3version)]([https://github.com](https://github.com/r498862-del/CobaltManager/releases/tag/CBL1.3version)
- **Playbook Package**: [Cobalt_Playbook_v1.3.lbax]([https://github.com](https://github.com/r498862-del/CobaltManager/releases/tag/Cobalt_Playbook.lbax)
- **Website**: [Project Page](https://github.io)

## How It Works
CobaltManager reads tweaks, profiles, and desktop themes directly from `.lbax` packages and applies them with `TrustedInstaller` privileges in five sequential steps:
1. **Load Playbook** — Select a local `.lbax` package from disk.
2. **Select Preset** — Pick a base profile (`Esports Zero-Latency`, `Competitive Pro`, or `Balanced Kernel`).
3. **Custom Tweaks** — Review or toggle individual kernel parameters unlocked after Step 2.
4. **Deploy** — Apply registry settings, power plans, and themes automatically.
5. **Complete** — Restart Windows to finalize kernel changes.

## Workspace Folders (`C:\CobaltManager`)
- `Packages\` — Backup copy of the loaded `.lbax` file.
- `Extracted\` — Unpacked database (`tweaks.db`), config, and wallpaper.
- `Logs\` — Session execution log (`deploy_log_v1.3.txt`).
- `Rollback\` — Recovery script (`Restore_Windows_Defaults.bat`).

## Quick Start
1. Download `CobaltManager.exe` and `Cobalt_Playbook_v1.3.lbax`.
2. Run `CobaltManager.exe` as Administrator and load the `.lbax` file.
3. Choose a preset, adjust tweaks if needed, click **Deploy**, and reboot.
