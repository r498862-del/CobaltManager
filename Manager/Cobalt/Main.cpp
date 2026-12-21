#include "Cobalt.h"

int g_Stage = 0, g_SelectedPreset = 1, g_CurrentTaskIndex = 0, g_CatFilter = 0, g_Scroll = 0, g_ThemeMode = 0;
int g_SelectedPlan = 1, g_ProDaysLeft = 0;
float g_Progress = 0.0f, g_AnimTime = 0.0f, g_StageSlide = 0.0f, g_ModalAnim = 0.0f;
bool g_IsProcessing = false, g_HasTI = false, g_SearchActive = false, g_EnableAnim = true, g_ShowSettings = false, g_ShowSubModal = false, g_KeyInputActive = false, g_IsPro = false;
HANDLE g_TiToken = NULL; HWND g_Hwnd = NULL;
int g_W = 820, g_H = 520, g_MX = 0, g_MY = 0;
std::wstring g_StatusText = L"CobaltManager v1.5 // Ready";
std::wstring g_PlaybookPath = L"", g_SearchText = L"", g_KeyInputText = L"";
// Укажи здесь свою ссылку на страницу оплаты (Sellix / Gumroad / Boosty / Telegram-бот):
std::wstring g_PaymentUrl = L"https://boosty.to/hopsyfaq";
std::wstring g_CpuName = L"Detecting CPU...", g_GpuName = L"Detecting GPU...";
std::vector<PresetInfo> g_Presets;
std::vector<KernelTweak> g_Tweaks, g_ActiveQueue;
std::vector<std::wstring> g_Logs;
std::vector<UIBtn> g_Buttons;
std::vector<GridParticle> g_Particles;
static int s_StepTick = 0;

static void DetectHW() {
    HKEY hCpu;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_QUERY_VALUE, &hCpu) == ERROR_SUCCESS) {
        wchar_t b[256] = {0}; DWORD sz = sizeof(b);
        if (RegQueryValueExW(hCpu, L"ProcessorNameString", NULL, NULL, (LPBYTE)b, &sz) == ERROR_SUCCESS) {
            g_CpuName = b; while (!g_CpuName.empty() && g_CpuName.front() == L' ') g_CpuName.erase(g_CpuName.begin());
        }
        RegCloseKey(hCpu);
    }
    DISPLAY_DEVICEW dd = { sizeof(dd) };
    if (EnumDisplayDevicesW(NULL, 0, &dd, 0)) g_GpuName = dd.DeviceString;
}

static void PasteClipboardToKey() {
    if (!OpenClipboard(g_Hwnd)) return;
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        wchar_t* psz = (wchar_t*)GlobalLock(hData);
        if (psz) {
            g_KeyInputText = psz;
            if (g_KeyInputText.size() > 24) g_KeyInputText.resize(24);
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();
}

static void HandleClick(int mx, int my) {
    if (g_IsProcessing) return;
    g_SearchActive = false;
    g_KeyInputActive = false;

    for (int i = (int)g_Buttons.size() - 1; i >= 0; --i) {
        const auto& b = g_Buttons[i];
        if (mx >= b.x && (b.x + b.w) >= mx && my >= b.y && (b.y + b.h) >= my) {
            if (b.id == 80) { g_ShowSubModal = !g_ShowSubModal; g_ModalAnim = 1.0f; g_ShowSettings = false; }
            else if (b.id == 89) g_ShowSubModal = false;
            else if (b.id >= 81 && 83 >= b.id && g_ShowSubModal) g_SelectedPlan = b.id - 81;
            else if (b.id == 85 && g_ShowSubModal) OpenCheckoutPage(g_SelectedPlan);
            else if (b.id == 86 && g_ShowSubModal) g_KeyInputActive = true;
            else if (b.id == 87 && g_ShowSubModal) ActivateSubscriptionKey(g_KeyInputText);
            else if (g_ShowSubModal) return; // Блокируем клики по фону, пока открыто окно тарифов
            else if (b.id == 90) g_ShowSettings = !g_ShowSettings;
            else if (b.id == 96) g_ShowSettings = false;
            else if (b.id >= 91 && 93 >= b.id) g_ThemeMode = b.id - 91;
            else if (b.id == 95) g_EnableAnim = !g_EnableAnim;
            else if (b.id == 99 || b.id == 302) PostQuitMessage(0);
            else if (b.id == 98) ShowWindow(g_Hwnd, SW_MINIMIZE);
            else if (b.id == 102 && g_Stage == 0 && !g_ShowSettings) SelectLocalPlaybook();
            else if (b.id >= 200 && 202 >= b.id && g_Stage == 1 && !g_ShowSettings) {
                int pIdx = b.id - 200;
                if (g_Presets[pIdx].requiresPro && !g_IsPro) {
                    g_ShowSubModal = true; g_ModalAnim = 1.0f;
                    g_StatusText = L"[LOCKED] ESPORTS PRO requires an active PRO Subscription!";
                } else {
                    g_SelectedPreset = pIdx;
                }
            }
            else if (b.id == 250 && g_Stage == 1 && !g_ShowSettings) ApplyPresetToCustomStage(g_SelectedPreset);
            else if (b.id >= 400 && 406 >= b.id && g_Stage == 2 && !g_ShowSettings) { g_CatFilter = b.id - 400; g_Scroll = 0; }
            else if (b.id == 450 && g_Stage == 2 && !g_ShowSettings) g_SearchActive = true;
            else if (b.id >= 1000 && 1200 >= b.id && g_Stage == 2 && !g_ShowSettings) {
                int idx = b.id - 1000;
                if (idx >= 0 && (int)g_Tweaks.size() > idx) {
                    bool isProTw = ((g_Tweaks[idx].presetMask & 4) == 0);
                    if (isProTw && !g_IsPro) {
                        g_ShowSubModal = true; g_ModalAnim = 1.0f;
                        g_StatusText = L"[PRO LOCKED] Upgrade to PRO to unlock this elite kernel tweak!";
                    } else {
                        g_Tweaks[idx].selected = !g_Tweaks[idx].selected;
                        g_StatusText = (g_Tweaks[idx].selected ? L"[SELECTED] " : L"[UNSELECTED] ") + g_Tweaks[idx].name;
                    }
                }
            }
            else if (b.id == 500 && g_Stage == 2 && !g_ShowSettings) StartDeployingSelectedTweaks();
            else if (b.id == 301 && g_Stage == 4 && !g_ShowSettings) { RunCmdTI(L"shutdown /r /t 3"); PostQuitMessage(0); }
            InvalidateRect(g_Hwnd, NULL, FALSE); break;
        }
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CLOSE: case WM_DESTROY: KillTimer(hwnd, 1); if (g_TiToken) CloseHandle(g_TiToken); PostQuitMessage(0); return 0;
        case WM_MOUSEWHEEL: {
            if (g_Stage == 2 && !g_ShowSettings && !g_ShowSubModal) {
                int d = GET_WHEEL_DELTA_WPARAM(wParam);
                g_Scroll = (d > 0) ? std::max(0, g_Scroll - 1) : (g_Scroll + 1);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (g_KeyInputActive && g_ShowSubModal && wParam == 'V' && (GetKeyState(VK_CONTROL) & 0x8000)) {
                PasteClipboardToKey();
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            break;
        }
        case WM_CHAR: {
            wchar_t ch = (wchar_t)wParam;
            if (g_KeyInputActive && g_ShowSubModal) {
                if (ch == 8 && !g_KeyInputText.empty()) g_KeyInputText.pop_back();
                else if (ch >= 33 && 126 >= ch && 22 > g_KeyInputText.size()) g_KeyInputText.push_back((wchar_t)towupper(ch));
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (g_SearchActive && g_Stage == 2) {
                if (ch == 8 && !g_SearchText.empty()) g_SearchText.pop_back();
                else if (ch >= 32 && 28 > g_SearchText.size()) g_SearchText.push_back(ch);
                g_Scroll = 0; InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_TIMER: {
            if (g_EnableAnim) {
                g_AnimTime += 0.00833f;
                if (g_StageSlide > 0.001f) g_StageSlide *= 0.78f; else g_StageSlide = 0.0f;
                if (g_ModalAnim > 0.001f) g_ModalAnim *= 0.75f; else g_ModalAnim = 0.0f;
                for (auto& p : g_Particles) {
                    p.y -= p.speed;
                    if (0.0f > p.y) { p.y = (float)g_H; p.x = (float)((rand() % g_W)); }
                }
            } else {
                g_StageSlide = 0.0f; g_ModalAnim = 0.0f;
            }
            if (g_IsProcessing) {
                s_StepTick++;
                if (s_StepTick >= 6) { s_StepTick = 0; StepExecution(); }
            }
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_PAINT: { PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); PaintCobaltUI(hdc); EndPaint(hwnd, &ps); return 0; }
        case WM_MOUSEMOVE: g_MX = LOWORD(lParam); g_MY = HIWORD(lParam); return 0;
        case WM_LBUTTONDOWN: {
            int mx = LOWORD(lParam), my = HIWORD(lParam);
            if (52 >= my && mx > 54 && (g_W - 205) > mx && !g_ShowSubModal) { ReleaseCapture(); SendMessageA(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0); return 0; }
            HandleClick(mx, my); return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
    BOOL adm = FALSE; PSID grp = NULL; SID_IDENTIFIER_AUTHORITY nt = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0,0,0,0,0,0, &grp)) { CheckTokenMembership(NULL, grp, &adm); FreeSid(grp); }
    if (!adm) { char p[MAX_PATH] = {0}; GetModuleFileNameA(NULL, p, MAX_PATH); if ((INT_PTR)ShellExecuteA(NULL, "runas", p, NULL, NULL, SW_SHOWNORMAL) > 32) return 0; }

    for (int i = 0; 45 > i; ++i)
        g_Particles.push_back({(float)(i * 37 % g_W), (float)(i * 53 % g_H), 0.35f + (i % 4) * 0.25f, (i % 3 == 0) ? 3.0f : 2.0f});

    DetectHW();
    CheckSavedSubscription();
    InitPresetsAndTweaks();

    WNDCLASSW wc = {0}; wc.lpfnWndProc = WndProc; wc.hInstance = hInst; wc.lpszClassName = L"CobaltManagerV15Class"; wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    int sx = (GetSystemMetrics(SM_CXSCREEN) - g_W) / 2, sy = (GetSystemMetrics(SM_CYSCREEN) - g_H) / 2;
    g_Hwnd = CreateWindowExW(0, L"CobaltManagerV15Class", L"CobaltManager v1.5", WS_POPUP | WS_VISIBLE, sx, sy, g_W, g_H, NULL, NULL, hInst, NULL);
    SetTimer(g_Hwnd, 1, 8, NULL);
    MSG msg; while (GetMessageW(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return 0;
}