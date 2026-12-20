# CobaltManager v1.4

Native C++20/Win32 kernel optimization engine and dynamic `.lbax` playbook deployer for Windows 10 and Windows 11 (including 26H2).

## Downloads
- **Application**: [CobaltManager.exe (Release CBL1.4version)](https://github.com/r498862-del/CobaltManager/releases/tag/CBL1.3version)
- **Playbook Package**: [Cobalt_Playbook_v1.4.lbax (59 Tweaks + 2K Theme)](https://github.com/r498862-del/CobaltManager/releases/tag/Cobalt_Playbook.lbax)
- **Website**: [Official Project Page](https://symphonious-blini-e7e6da.netlify.app/)

## What's New in v1.4
- **UI Settings Panel (`⚙`)**: Top-left settings menu allowing instant theme switching (**Cobalt**, **Obsidian**, **Arctic**) and toggling 60 FPS animations and stage transitions.
- **59 Kernel & Esports Optimizations**: Expanded `.lbax` database adding PCIe GPU & USB xHCI MSI Mode, `GlobalTimerResolutionRequests=1` (0.5ms–1.0ms timer), `CSRSS` High Priority, `C-States` disable, and `LLMNR`/`NetBIOS` removal.
- **Authentic Esports Pro Profile**: `01. ESPORTS PRO (FACEIT / LAN)` selectively applies tournament-safe tweaks while preserving compatibility with kernel anti-cheats (FACEIT AC / Vanguard).
- **2K Playbook Wallpaper (`2560×1440`)**: Embedded high-resolution Cobalt v1.4 desktop theme applied automatically on deployment.

## Sequential Pipeline
`[ 1. LOAD .LBAX ] -> [ 2. PRESET ] -> [ 3. CUSTOM TWEAKS (59) ] -> [ 4. TI DEPLOY ] -> [ 5. COMPLETE ]`

## Workspace Layout (`C:\CobaltManager`)
- `Packages\` — Backup copies of loaded `.lbax` playbook packages.
- `Extracted\` — Unpacked database (`tweaks.db`), config (`playbook.cfg`), and 2K wallpaper.
- `Logs\` — Timestamped session execution report (`deploy_log_v1.4.txt`).
- `Rollback\` — One-click `Restore_Windows_Defaults.bat` recovery script.

## Quick Start
1. Download `CobaltManager.exe` and `Cobalt_Playbook_v1.4.lbax` from the direct links above.
2. Run `CobaltManager.exe` as Administrator and load `Cobalt_Playbook_v1.4.lbax`.
3. Select your base preset, review individual tweaks in Step 3, click **Deploy**, and reboot.
