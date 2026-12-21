#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <tlhelp32.h>
#include <shellapi.h>
#include <commdlg.h>
#include <winreg.h>
#include <ctime>
#include <cmath>
#include <string>
#include <vector>
#include <cstdio>
#include <algorithm>

enum TweakKind { TK_DWORD = 0, TK_SZ = 1, TK_CMD = 2 };

struct KernelTweak {
    int id;
    int cat; // 1=CPU, 2=PWR, 3=GPU, 4=INP, 5=NET, 6=MEM/SYS
    std::wstring name;
    std::wstring desc;
    TweakKind kind;
    HKEY root;
    std::string subKey;
    std::string valName;
    DWORD onDw, offDw;
    std::string onStr, offStr;
    std::wstring onCmd, offCmd;
    int presetMask; // 1=Esports Only, 3=Competitive Pro (VIP/PRO), 7=Free/Balanced
    bool selected;
};

struct PresetInfo {
    int id;
    std::wstring title;
    std::wstring desc;
    int bitMask;
    bool disableDefender;
    bool pauseUpdates;
    bool requiresPro;
};

struct UIBtn { int id, x, y, w, h; };
struct GridParticle { float x, y, speed, size; };

extern int g_Stage, g_SelectedPreset, g_CurrentTaskIndex, g_CatFilter, g_Scroll, g_W, g_H, g_MX, g_MY;
extern int g_ThemeMode, g_SelectedPlan, g_ProDaysLeft;
extern float g_Progress, g_AnimTime, g_StageSlide, g_ModalAnim;
extern bool g_IsProcessing, g_HasTI, g_SearchActive, g_EnableAnim, g_ShowSettings, g_ShowSubModal, g_KeyInputActive, g_IsPro;
extern HANDLE g_TiToken;
extern HWND g_Hwnd;
extern std::wstring g_StatusText, g_PlaybookPath, g_SearchText, g_CpuName, g_GpuName, g_KeyInputText, g_PaymentUrl;
extern std::vector<PresetInfo> g_Presets;
extern std::vector<KernelTweak> g_Tweaks, g_ActiveQueue;
extern std::vector<std::wstring> g_Logs;
extern std::vector<UIBtn> g_Buttons;
extern std::vector<GridParticle> g_Particles;

bool AcquireTrustedInstaller();
void RunCmdTI(const std::wstring& cmd);
void WriteDwordTI(HKEY root, const std::string& key, const std::string& val, DWORD data);
void WriteStrTI(HKEY root, const std::string& key, const std::string& val, const std::string& data);

void CheckSavedSubscription();
bool ActivateSubscriptionKey(const std::wstring& keyInput);
void OpenCheckoutPage(int planIdx);

void InitPresetsAndTweaks();
void SelectLocalPlaybook();
void ApplyPresetToCustomStage(int presetIdx);
void StartDeployingSelectedTweaks();
void StepExecution();
void PaintCobaltUI(HDC hdc);