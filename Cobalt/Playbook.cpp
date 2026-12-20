#include "Cobalt.h"
#include <sstream>

static void WriteFileLog(const std::wstring& line) {
    CreateDirectoryW(L"C:\\CobaltManager\\Logs", NULL);
    FILE* f = _wfopen(L"C:\\CobaltManager\\Logs\\deploy_log_v1.4.txt", L"a, ccs=UTF-8");
    if (f) { fwprintf(f, L"%ls\n", line.c_str()); fclose(f); }
}

static void AddLog(const std::wstring& s) {
    g_Logs.push_back(s);
    if (g_Logs.size() > 11) g_Logs.erase(g_Logs.begin());
    WriteFileLog(s);
}

static std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, NULL, 0);
    std::wstring res(sz - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &res[0], sz);
    return res;
}

static void ParseTweaksFromExtractedLbax() {
    g_Tweaks.clear();
    FILE* f = _wfopen(L"C:\\CobaltManager\\Extracted\\tweaks.db", L"rb");
    if (!f) return;

    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::string raw(len, '\0');
    fread(&raw[0], 1, len, f);
    fclose(f);

    char delim = (raw.find('^') != std::string::npos) ? '^' : '|';
    std::istringstream stream(raw);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        std::vector<std::string> p;
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, delim)) p.push_back(item);
        if (p.size() < 11) continue;

        try {
            KernelTweak tw;
            tw.id = std::stoi(p[0]);
            tw.cat = std::stoi(p[1]);
            tw.name = Utf8ToWide(p[2]);
            tw.desc = Utf8ToWide(p[3]);
            tw.root = (p[5] == "HKLM") ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
            tw.subKey = p[6];
            tw.valName = p[7];
            tw.onDw = 0; tw.offDw = 0;
            tw.selected = false;

            if (p[4] == "DWORD") {
                tw.kind = TK_DWORD;
                tw.onDw = (DWORD)std::stoul(p[8]);
                tw.offDw = (DWORD)std::stoul(p[9]);
                tw.presetMask = std::stoi(p[10]);
            } else if (p[4] == "SZ") {
                tw.kind = TK_SZ;
                tw.onStr = p[8];
                tw.offStr = p[9];
                tw.presetMask = std::stoi(p[10]);
            } else if (p[4] == "CMD") {
                tw.kind = TK_CMD;
                tw.onCmd = Utf8ToWide(p[10]);
                tw.presetMask = (p.size() >= 12) ? std::stoi(p[11]) : 7;
            }
            g_Tweaks.push_back(tw);
        } catch (...) { continue; }
    }
}

void InitPresetsAndTweaks() {
    g_Presets = {
        {0, L"01. ESPORTS PRO (FACEIT / LAN)", L"Authentic Pro config: MSI Mode, 1:1 Raw Input, TSC Timer, Anti-Cheat Safe", 1, true, true},
        {1, L"02. COMPETITIVE RANKED", L"Full CPU/GPU/128-Tick Network optimization while keeping Windows Defender ON", 2, false, true},
        {2, L"03. BALANCED KERNEL", L"Clean thread scheduler boost, telemetry removal, and zero UI delay", 4, false, false}
    };
    g_Tweaks.clear();
}

static void ExtractAndLoadLbax(const std::wstring& lbaxPath) {
    CreateDirectoryW(L"C:\\CobaltManager", NULL);
    CreateDirectoryW(L"C:\\CobaltManager\\Packages", NULL);
    CreateDirectoryW(L"C:\\CobaltManager\\Extracted", NULL);
    CreateDirectoryW(L"C:\\CobaltManager\\Logs", NULL);
    CreateDirectoryW(L"C:\\CobaltManager\\Rollback", NULL);

    FILE* rb = _wfopen(L"C:\\CobaltManager\\Rollback\\Restore_Windows_Defaults.bat", L"w");
    if (rb) {
        fprintf(rb, "@echo off\n");
        fprintf(rb, "echo [CobaltManager v1.4] Restoring default Windows services and kernel settings...\n");
        fprintf(rb, "sc config WinDefend start= auto\nsc start WinDefend\n");
        fprintf(rb, "sc config SysMain start= auto\nsc start SysMain\n");
        fprintf(rb, "sc config DiagTrack start= auto\nsc start DiagTrack\n");
        fprintf(rb, "reg delete \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows Defender\" /v DisableAntiSpyware /f\n");
        fprintf(rb, "reg add \"HKLM\\SYSTEM\\CurrentControlSet\\Control\\PriorityControl\" /v Win32PrioritySeparation /t REG_DWORD /d 2 /f\n");
        fprintf(rb, "bcdedit /deletevalue disabledynamictick\n");
        fprintf(rb, "bcdedit /deletevalue useplatformclock\n");
        fprintf(rb, "echo Restore completed! Please reboot your PC.\npause\n");
        fclose(rb);
    }

    size_t slash = lbaxPath.find_last_of(L"\\/");
    std::wstring fileName = (slash != std::wstring::npos) ? lbaxPath.substr(slash + 1) : L"Cobalt_Playbook_v1.4.lbax";
    std::wstring savedPkg = L"C:\\CobaltManager\\Packages\\" + fileName;
    if (_wcsicmp(lbaxPath.c_str(), savedPkg.c_str()) != 0) {
        CopyFileW(lbaxPath.c_str(), savedPkg.c_str(), FALSE);
    }

    DeleteFileW(L"C:\\CobaltManager\\Extracted\\tweaks.db");
    DeleteFileW(L"C:\\CobaltManager\\Extracted\\playbook.cfg");
    DeleteFileW(L"C:\\CobaltManager\\Extracted\\Cobalt_v1.4_Official.png");

    std::wstring zipTmp = L"C:\\CobaltManager\\Extracted\\active_pkg.zip";
    CopyFileW(lbaxPath.c_str(), zipTmp.c_str(), FALSE);
    RunCmdTI(L"powershell -NoProfile -Command \"Expand-Archive -Path '" + zipTmp + L"' -DestinationPath 'C:\\CobaltManager\\Extracted' -Force\"");
    DeleteFileW(zipTmp.c_str());

    ParseTweaksFromExtractedLbax();
    g_PlaybookPath = savedPkg;
}

void SelectLocalPlaybook() {
    wchar_t buf[MAX_PATH] = {0};
    OPENFILENAMEW ofn = { sizeof(ofn) }; ofn.hwndOwner = g_Hwnd;
    ofn.lpstrFilter = L"Cobalt Playbook (*.lbax)\0*.lbax\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = buf; ofn.nMaxFile = MAX_PATH; ofn.Flags = OFN_FILEMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        ExtractAndLoadLbax(buf);
        if (g_Tweaks.empty()) {
            g_StatusText = L"Error: Selected .lbax does not contain tweaks.db!";
        } else {
            g_Stage = 1;
            if (g_EnableAnim) g_StageSlide = 1.0f;
            g_StatusText = L"Loaded Playbook (" + std::to_wstring(g_Tweaks.size()) + L" tweaks parsed). Select preset.";
        }
        InvalidateRect(g_Hwnd, NULL, FALSE);
    }
}

void ApplyPresetToCustomStage(int presetIdx) {
    g_SelectedPreset = presetIdx;
    const auto& pr = g_Presets[presetIdx];
    int count = 0;
    for (auto& tw : g_Tweaks) {
        tw.selected = ((tw.presetMask & pr.bitMask) != 0);
        if (tw.selected) count++;
    }
    g_CatFilter = 0; g_Scroll = 0; g_SearchText.clear();
    g_Stage = 2;
    if (g_EnableAnim) g_StageSlide = 1.0f;
    g_StatusText = L"Preset '" + pr.title + L"' loaded (" + std::to_wstring(count) + L" / " + std::to_wstring(g_Tweaks.size()) + L" tweaks).";
    InvalidateRect(g_Hwnd, NULL, FALSE);
}

void StartDeployingSelectedTweaks() {
    DeleteFileW(L"C:\\CobaltManager\\Logs\\deploy_log_v1.4.txt");
    g_ActiveQueue.clear();
    for (const auto& tw : g_Tweaks) if (tw.selected) g_ActiveQueue.push_back(tw);

    g_Logs.clear(); g_CurrentTaskIndex = 0; g_Progress = 0.0f; g_IsProcessing = true; g_Stage = 3;
    if (g_EnableAnim) g_StageSlide = 1.0f;
    g_StatusText = L"Deploying " + std::to_wstring(g_ActiveQueue.size()) + L" tweaks from Playbook...";
    AddLog(L"[INIT] CobaltManager v1.4 // Escalating to NT AUTHORITY\\TrustedInstaller...");
    AcquireTrustedInstaller();
    AddLog(g_HasTI ? L"[OK] Security Token: TrustedInstaller Acquired" : L"[OK] Security Token: Administrator Active");
    InvalidateRect(g_Hwnd, NULL, FALSE);
}

void StepExecution() {
    if (!g_IsProcessing || g_Stage != 3) return;

    if (g_CurrentTaskIndex < (int)g_ActiveQueue.size()) {
        const auto& tw = g_ActiveQueue[g_CurrentTaskIndex];
        AddLog(L"[PLAYBOOK] Applying: " + tw.name);
        if (tw.kind == TK_DWORD) WriteDwordTI(tw.root, tw.subKey, tw.valName, tw.onDw);
        else if (tw.kind == TK_SZ) WriteStrTI(tw.root, tw.subKey, tw.valName, tw.onStr);
        else if (tw.kind == TK_CMD) RunCmdTI(tw.onCmd);

        g_CurrentTaskIndex++;
        g_Progress = (float)g_CurrentTaskIndex / (float)(g_ActiveQueue.size() + 1);
    } else {
        const auto& pr = g_Presets[g_SelectedPreset];
        if (pr.disableDefender) {
            AddLog(L"[SEC] Disabling Windows Defender via TrustedInstaller...");
            WriteDwordTI(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows Defender", "DisableAntiSpyware", 1);
            RunCmdTI(L"sc config WinDefend start= disabled && sc stop WinDefend");
        }
        if (pr.pauseUpdates) {
            AddLog(L"[UPD] Blocking Windows Update forced reboots...");
            WriteDwordTI(HKEY_LOCAL_MACHINE, "SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsUpdate\\AU", "NoAutoRebootWithLoggedOnUsers", 1);
        }
        const wchar_t* wp14 = L"C:\\CobaltManager\\Extracted\\Cobalt_v1.4_Official.png";
        const wchar_t* wp13 = L"C:\\CobaltManager\\Extracted\\Cobalt_v1.3_Official.png";
        const wchar_t* wpApply = (GetFileAttributesW(wp14) != INVALID_FILE_ATTRIBUTES) ? wp14 : wp13;
        if (GetFileAttributesW(wpApply) != INVALID_FILE_ATTRIBUTES) {
            AddLog(L"[THEME] Applying Cobalt v1.4 Playbook wallpaper...");
            WriteStrTI(HKEY_CURRENT_USER, "Control Panel\\Desktop", "WallpaperStyle", "10");
            WriteStrTI(HKEY_CURRENT_USER, "Control Panel\\Desktop", "TileWallpaper", "0");
            SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, (PVOID)wpApply, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
        }
        g_Progress = 1.0f; g_IsProcessing = false; g_Stage = 4;
        if (g_EnableAnim) g_StageSlide = 1.0f;
        g_StatusText = L"Playbook v1.4 deployment complete! System reboot required.";
    }
    InvalidateRect(g_Hwnd, NULL, FALSE);
}