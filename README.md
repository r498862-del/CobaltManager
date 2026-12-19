New-Item -ItemType Directory -Path "C:\CobaltManager" -Force | Out-Null
$utf8 = New-Object System.Text.UTF8Encoding $false

$r1 = @'
<div align="center">

# 💠 C O B A L T M A N A G E R &nbsp;`v1.3`

**Automated Windows 10/11 Kernel Optimizer & `.LBAX` Playbook Engine**

'@
[IO.File]::WriteAllText("C:\CobaltManager\README.md", $r1.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 1 / 10" -ForegroundColor Cyan
$r2 = @'
[![Release](https://shields.io)]([(https://github.com/r498862-del/CobaltManager/releases/tag/CBL1.3version)](https://github.com/r498862-del/CobaltManager/releases/tag/CBL1.3version))
[![Playbook](https://shields.io)](https://github.com)
[![Token](https://shields.io)](https://github.com)
[![OS](https://shields.io)](https://github.com)

[**⬇ CobaltManager.exe**](https://github.com) • [**📦 Playbook v1.3**](https://github.com) • [**🌐 Website**](https://github.io)

</div>

---

'@
[IO.File]::AppendAllText("C:\CobaltManager\README.md", $r2.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 2 / 10" -ForegroundColor Cyan
$r3 = @'
## ⚡ Architecture & Pipeline

**CobaltManager** is a native C++20/Win32 deployment engine built for competitive gaming. All tweaks and themes are parsed dynamically from `.lbax` packages:

`[ 1. LOAD .LBAX ] -> [ 2. PRESET ] -> [ 3. CUSTOM TWEAKS ] -> [ 4. TI DEPLOY ] -> [ 5. COMPLETE ]`

'@
[IO.File]::AppendAllText("C:\CobaltManager\README.md", $r3.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 3 / 10" -ForegroundColor Cyan
$r4 = @'
### 🔥 Core Features
* 🛡️ **TrustedInstaller Access** — Escalates process tokens to modify protected kernel and service keys.
* 📦 **Dynamic .LBAX Parser** — Loads `tweaks.db` directly from archive packages (17 tweaks in v1.2, 42 tweaks in v1.3).
* 🔒 **Locked Sequential Flow** — Custom Tweaks unlock strictly after choosing a base preset.
* 🎨 **Auto Theme & Logs** — Applies Cobalt v1.3 desktop wallpaper, exports logs, and builds rollback scripts.

---

'@
[IO.File]::AppendAllText("C:\CobaltManager\README.md", $r4.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 4 / 10" -ForegroundColor Cyan
$r5 = @'
## 🎮 Playbook Profiles

* **01. ESPORTS ZERO-LATENCY** — Applies all 42 kernel tweaks and disables Defender & forced updates.
* **02. COMPETITIVE PRO** — Tunes CPU, GPU, Input, and 128-Tick networking while keeping Defender active.
* **03. BALANCED KERNEL** — Boosts thread scheduling, removes telemetry, and eliminates UI delays.

---

'@
[IO.File]::AppendAllText("C:\CobaltManager\README.md", $r5.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 5 / 10" -ForegroundColor Cyan
$r6 = @'
## 📂 Directory Layout (`C:\CobaltManager`)

* `Packages\` — Stores backup copies of loaded `.lbax` archives.
* `Extracted\` — Unpacked database (`tweaks.db`), config (`playbook.cfg`), and theme assets.
* `Logs\` — Timestamped execution report (`deploy_log_v1.3.txt`).
* `Rollback\` — One-click `Restore_Windows_Defaults.bat` script.

---

'@
[IO.File]::AppendAllText("C:\CobaltManager\README.md", $r6.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 6 / 10" -ForegroundColor Cyan
$r7 = @'
## 🚀 Quick Start

1. Download **CobaltManager.exe** and **Cobalt_Playbook_v1.3.lbax** from [CobaltManager Releases](https://github.com "r498862-del CobaltManager releases").
2. Run **CobaltManager.exe** as Administrator and load your `.lbax` package.
3. Pick a base preset, review individual tweaks, click **Deploy**, and reboot your PC.

<div align="center">
  <sub>Native C++20 & Win32 GDI • Maintained by r498862-del</sub>
</div>
'@
[IO.File]::AppendAllText("C:\CobaltManager\README.md", $r7.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 7 / 10 — README.md готов!" -ForegroundColor Green
$c1 = @'
# 💠 CobaltManager v1.3 (`CBL1.3version`) — Release Notes

### 🚀 Architectural Changes
* **External .LBAX Database** — Decoupled tweaks from the binary; `CobaltManager.exe` parses `tweaks.db` dynamically from loaded packages.
* **Offline-First Workflow** — Replaced remote API fetching on Stage 1 with direct local `.lbax` loading and automatic backup to `Packages\`.

'@
[IO.File]::WriteAllText("C:\CobaltManager\CHANGELOG.md", $c1.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 8 / 10" -ForegroundColor Cyan
$c2 = @'
### ⚡ Kernel & System Updates
* **Expanded 42-Tweak Suite** — Added CPU quantum (`0x26`), `bcdedit` Dynamic Tick & HPET bypass, GPU `HAGS=2`, `DWM MPO` disable, and 16-packet HID queues.
* **Auto Rollback & Logs** — Generates `Restore_Windows_Defaults.bat` and saves full session logs in `Logs\deploy_log_v1.3.txt`.
* **Windows 11 26H2 Theme Support** — Extracts and applies the embedded Cobalt v1.3 wallpaper natively.

'@
[IO.File]::AppendAllText("C:\CobaltManager\CHANGELOG.md", $c2.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 9 / 10" -ForegroundColor Cyan
$c3 = @'
### 📦 Release Assets
1. **CobaltManager.exe** — Standalone static C++20 executable.
2. **Cobalt_Playbook_v1.3.lbax** — 42-tweak Playbook archive with embedded desktop wallpaper.
'@
[IO.File]::AppendAllText("C:\CobaltManager\CHANGELOG.md", $c3.TrimStart("`r","`n"), $utf8)
Write-Host "[OK] 10 / 10 — CHANGELOG.md готов!" -ForegroundColor Green
