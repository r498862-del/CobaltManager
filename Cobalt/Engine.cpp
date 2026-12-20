#include "Cobalt.h"

static bool EnablePriv(LPCWSTR priv) {
    HANDLE hTok;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hTok)) return false;
    TOKEN_PRIVILEGES tp = {0}; tp.PrivilegeCount = 1; tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    bool ok = LookupPrivilegeValueW(NULL, priv, &tp.Privileges[0].Luid) && AdjustTokenPrivileges(hTok, FALSE, &tp, sizeof(tp), NULL, NULL);
    CloseHandle(hTok);
    return ok && (GetLastError() == ERROR_SUCCESS);
}

static DWORD GetPid(const wchar_t* name) {
    DWORD pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe = { sizeof(pe) };
        if (Process32FirstW(snap, &pe)) {
            do { if (_wcsicmp(pe.szExeFile, name) == 0) { pid = pe.th32ProcessID; break; } } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
    }
    return pid;
}

bool AcquireTrustedInstaller() {
    if (g_TiToken != NULL) return true;
    EnablePriv(SE_DEBUG_NAME); EnablePriv(SE_IMPERSONATE_NAME);
    DWORD sysPid = GetPid(L"winlogon.exe");
    if (!sysPid) return false;
    HANDLE hSys = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, sysPid);
    if (!hSys) return false;
    HANDLE hSysTok = NULL, hDupSys = NULL;
    if (OpenProcessToken(hSys, TOKEN_DUPLICATE | TOKEN_QUERY, &hSysTok)) {
        DuplicateTokenEx(hSysTok, MAXIMUM_ALLOWED, NULL, SecurityImpersonation, TokenImpersonation, &hDupSys);
        SetThreadToken(NULL, hDupSys); CloseHandle(hSysTok);
    }
    CloseHandle(hSys);

    SC_HANDLE scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (scm) {
        SC_HANDLE svc = OpenServiceW(scm, L"TrustedInstaller", SERVICE_START | SERVICE_QUERY_STATUS);
        if (svc) {
            StartServiceW(svc, 0, NULL);
            for (int i = 0; 25 > i; ++i) { SERVICE_STATUS ss; if (QueryServiceStatus(svc, &ss) && ss.dwCurrentState == SERVICE_RUNNING) break; Sleep(100); }
            CloseServiceHandle(svc);
        }
        CloseServiceHandle(scm);
    }

    DWORD tiPid = GetPid(L"TrustedInstaller.exe");
    if (tiPid) {
        HANDLE hTi = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, tiPid);
        if (hTi) {
            HANDLE hRaw = NULL;
            if (OpenProcessToken(hTi, TOKEN_DUPLICATE | TOKEN_ASSIGN_PRIMARY | TOKEN_QUERY, &hRaw)) {
                DuplicateTokenEx(hRaw, MAXIMUM_ALLOWED, NULL, SecurityImpersonation, TokenPrimary, &g_TiToken);
                CloseHandle(hRaw);
            }
            CloseHandle(hTi);
        }
    }
    if (hDupSys) CloseHandle(hDupSys);
    g_HasTI = (g_TiToken != NULL);
    return g_HasTI;
}

void RunCmdTI(const std::wstring& cmd) {
    if (cmd.empty()) return;
    std::wstring full = L"cmd.exe /c " + cmd;
    STARTUPINFOW si = { sizeof(si) }; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {0};
    if (g_TiToken && CreateProcessWithTokenW(g_TiToken, 0, NULL, &full[0], CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 4000); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); return;
    }
    if (CreateProcessW(NULL, &full[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 4000); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
}

void WriteDwordTI(HKEY root, const std::string& key, const std::string& val, DWORD data) {
    HKEY hKey;
    if (RegCreateKeyExA(root, key.c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        RegSetValueExA(hKey, val.c_str(), 0, REG_DWORD, (const BYTE*)&data, sizeof(DWORD)); RegCloseKey(hKey); return;
    }
    std::string pfx = (root == HKEY_LOCAL_MACHINE) ? "HKLM\\" : "HKCU\\";
    std::wstring c = L"reg add \"" + std::wstring(pfx.begin(), pfx.end()) + std::wstring(key.begin(), key.end()) +
                     L"\" /v \"" + std::wstring(val.begin(), val.end()) + L"\" /t REG_DWORD /d " + std::to_wstring(data) + L" /f >nul 2>&1";
    RunCmdTI(c);
}

void WriteStrTI(HKEY root, const std::string& key, const std::string& val, const std::string& data) {
    HKEY hKey;
    if (RegCreateKeyExA(root, key.c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &hKey, NULL) == ERROR_SUCCESS) {
        RegSetValueExA(hKey, val.c_str(), 0, REG_SZ, (const BYTE*)data.c_str(), (DWORD)data.size() + 1); RegCloseKey(hKey);
    }
}