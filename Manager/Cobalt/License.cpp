#include "Cobalt.h"

// Секретная соль подписи лицензионных ключей CobaltManager v1.5
static const char* COBALT_SECRET = "CBL_V15_PRO_SALT_2026_9941";

static uint32_t HashFNV1a(const std::string& data) {
    uint32_t h = 2166136261u;
    for (unsigned char c : data) {
        h ^= c;
        h *= 16777619u;
    }
    return h;
}

static std::string GetMachineHWID() {
    HKEY hKey;
    char buf[128] = "DEFAULT-HWID-001";
    DWORD sz = sizeof(buf);
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExA(hKey, "MachineGuid", NULL, NULL, (LPBYTE)buf, &sz);
        RegCloseKey(hKey);
    }
    char out[16];
    snprintf(out, sizeof(out), "%08X", HashFNV1a(std::string(buf)));
    return std::string(out);
}

// Формат ключа: CBL15-<DAYS:030|180|365>-<8HEX_SIG> (например: CBL15-030-A1B2C3D4)
static bool VerifyKeySignature(const std::string& key, int& outDays) {
    if (key.size() != 18) return false;
    if (key.substr(0, 6) != "CBL15-" || key[9] != '-') return false;
    std::string dStr = key.substr(6, 3);
    std::string sig  = key.substr(10, 8);
    int days = atoi(dStr.c_str());
    if (days != 30 && days != 180 && days != 365) return false;

    char expected[16];
    snprintf(expected, sizeof(expected), "%08X", HashFNV1a(std::string(COBALT_SECRET) + ":" + dStr));
    if (sig != std::string(expected)) return false;
    outDays = days;
    return true;
}

void CheckSavedSubscription() {
    g_IsPro = false;
    g_ProDaysLeft = 0;

    HKEY hKey;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\CobaltManager\\License", 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) return;

    char keyBuf[64] = {0}; DWORD kSz = sizeof(keyBuf);
    DWORD expTs = 0, sigCheck = 0, dSz = sizeof(DWORD);
    RegQueryValueExA(hKey, "Key", NULL, NULL, (LPBYTE)keyBuf, &kSz);
    RegQueryValueExA(hKey, "ExpireTS", NULL, NULL, (LPBYTE)&expTs, &dSz);
    RegQueryValueExA(hKey, "BindSig", NULL, NULL, (LPBYTE)&sigCheck, &dSz);
    RegCloseKey(hKey);

    int days = 0;
    if (!VerifyKeySignature(std::string(keyBuf), days)) return;

    // Проверка привязки к HWID и защита от подмены времени
    std::string bindRaw = GetMachineHWID() + ":" + std::string(keyBuf) + ":" + std::to_string(expTs);
    if (HashFNV1a(bindRaw) != sigCheck) return;

    uint32_t now = (uint32_t)time(NULL);
    if (expTs > now) {
        g_IsPro = true;
        g_ProDaysLeft = (int)((expTs - now) / 86400) + 1;
    }
}

bool ActivateSubscriptionKey(const std::wstring& keyInput) {
    std::string k;
    for (wchar_t c : keyInput) {
        if (c > 32 && 127 > c) k.push_back((char)toupper((int)c));
    }
    int days = 0;
    if (!VerifyKeySignature(k, days)) {
        g_StatusText = L"[ERROR] Invalid license key format or signature!";
        return false;
    }

    uint32_t now = (uint32_t)time(NULL);
    uint32_t expTs = now + (uint32_t)(days * 86400);
    std::string bindRaw = GetMachineHWID() + ":" + k + ":" + std::to_string(expTs);
    uint32_t bindSig = HashFNV1a(bindRaw);

    WriteStrTI(HKEY_CURRENT_USER, "Software\\CobaltManager\\License", "Key", k);
    WriteDwordTI(HKEY_CURRENT_USER, "Software\\CobaltManager\\License", "ExpireTS", expTs);
    WriteDwordTI(HKEY_CURRENT_USER, "Software\\CobaltManager\\License", "BindSig", bindSig);

    g_IsPro = true;
    g_ProDaysLeft = days;
    g_ShowSubModal = false;
    g_KeyInputText.clear();
    g_StatusText = L"[PRO UNLOCKED] Subscription active for " + std::to_wstring(days) + L" days!";
    return true;
}

void OpenCheckoutPage(int planIdx) {
    // Ссылка на твой магазин (Sellix / Gumroad / Boosty / Telegram-бот оплаты)
    std::wstring url = g_PaymentUrl + L"?plan=" + std::to_wstring(planIdx + 1);
    ShellExecuteW(NULL, L"open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
    g_StatusText = L"Checkout opened in browser. Paste your key below to activate PRO!";
}