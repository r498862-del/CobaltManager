#include "Cobalt.h"

struct ThemeColors { COLORREF bg, glassCard, glassCardHi, specularTop, border, accent, primary, text, muted, waveDeep, waveCrest; };

static ThemeColors GetTheme() {
    if (g_ThemeMode == 1) // iOS 27 Obsidian Glass
        return {RGB(10, 11, 16), RGB(22, 24, 34), RGB(34, 38, 54), RGB(110, 120, 145), RGB(52, 58, 78), RGB(10, 132, 255), RGB(0, 122, 255), RGB(255, 255, 255), RGB(152, 158, 175), RGB(18, 28, 48), RGB(64, 156, 255)};
    if (g_ThemeMode == 2) // iOS 27 Arctic Frost
        return {RGB(8, 18, 30), RGB(16, 36, 58), RGB(24, 56, 88), RGB(125, 225, 255), RGB(34, 118, 156), RGB(50, 173, 230), RGB(0, 145, 213), RGB(245, 252, 255), RGB(160, 215, 238), RGB(12, 48, 78), RGB(56, 189, 248)};
    // 0 = iOS 27 Deep Cobalt Liquid Glass
    return {RGB(6, 12, 26), RGB(14, 26, 54), RGB(22, 44, 92), RGB(115, 195, 255), RGB(38, 86, 178), RGB(56, 189, 248), RGB(10, 132, 255), RGB(248, 250, 252), RGB(156, 182, 224), RGB(12, 36, 86), RGB(56, 189, 248)};
}

// Фирменная карточка iOS 27 Liquid Glass со сквиркл-скруглением и зеркальным верхним бликом (Specular Edge)
static void GlassCard(HDC dc, int x, int y, int w, int h, int rad, COLORREF fill, COLORREF bd, COLORREF specHi, int bw = 1) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen  = CreatePen(PS_SOLID, bw, bd);
    HGDIOBJ oB = SelectObject(dc, br);
    HGDIOBJ oP = SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, rad, rad);

    // Зеркальный световой блик по верхней кромке стекла (эффект iOS 27 Liquid Glass)
    HPEN specPen = CreatePen(PS_SOLID, 1, specHi);
    SelectObject(dc, specPen);
    int inset = rad / 2;
    if (w > inset * 2 + 8) {
        MoveToEx(dc, x + inset, y + 1, NULL);
        LineTo(dc, x + w - inset, y + 1);
    }

    SelectObject(dc, oB);
    SelectObject(dc, oP);
    DeleteObject(br);
    DeleteObject(pen);
    DeleteObject(specPen);
}

// Кнопка-пилюля в стиле iOS 27
static void PillBtn(HDC dc, HFONT f, int id, int x, int y, int w, int h, const wchar_t* txt, COLORREF bg, COLORREF bd, COLORREF spec, COLORREF fg, int rad = 16) {
    g_Buttons.push_back({id, x, y, w, h});
    bool hov = (g_MX >= x && (x + w) >= g_MX && g_MY >= y && (y + h) >= g_MY);
    COLORREF cFill = hov ? RGB(std::min(255, GetRValue(bg) + 18), std::min(255, GetGValue(bg) + 24), std::min(255, GetBValue(bg) + 34)) : bg;
    GlassCard(dc, x, y, w, h, rad, cFill, hov ? RGB(145, 220, 255) : bd, spec, hov ? 2 : 1);
    RECT r = {x, y, x + w, y + h};
    SelectObject(dc, f);
    SetTextColor(dc, fg);
    DrawTextW(dc, txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// Нативный тумблер iOS (Switch ON/OFF)
static void DrawIOSToggle(HDC dc, int x, int y, bool isOn, bool isLocked, COLORREF accentOn) {
    int w = 46, h = 24;
    COLORREF trackFill = isLocked ? RGB(66, 42, 12) : (isOn ? accentOn : RGB(32, 44, 72));
    COLORREF trackBd   = isLocked ? RGB(250, 204, 21) : (isOn ? RGB(145, 225, 255) : RGB(62, 82, 122));
    GlassCard(dc, x, y, w, h, 24, trackFill, trackBd, RGB(180, 230, 255), 1);

    int knobSz = 18;
    int kx = isOn ? (x + w - knobSz - 3) : (x + 3);
    int ky = y + 3;
    HBRUSH knobBr = CreateSolidBrush(isLocked ? RGB(253, 224, 71) : RGB(255, 255, 255));
    HPEN knobPen  = CreatePen(PS_SOLID, 1, RGB(220, 235, 255));
    HGDIOBJ oB = SelectObject(dc, knobBr);
    HGDIOBJ oP = SelectObject(dc, knobPen);
    Ellipse(dc, kx, ky, kx + knobSz, ky + knobSz);
    SelectObject(dc, oB);
    SelectObject(dc, oP);
    DeleteObject(knobBr);
    DeleteObject(knobPen);
}

// Плавные многослойные 3D-волны океана в 120 FPS (без сеток)
static void Draw3DOceanWaves(HDC mem, const ThemeColors& th) {
    int layers = 10;
    int horizonY = (int)(g_H * 0.34f);
    float t = g_AnimTime * 2.1f;

    for (int L = 0; layers > L; ++L) {
        float depth = (float)L / (float)(layers - 1);
        float persp = depth * depth;
        int baseY = horizonY + (int)(persp * (float)(g_H - horizonY + 35));

        int r = (int)(GetRValue(th.bg) * (1.0f - depth * 0.72f) + GetRValue(th.waveDeep) * (depth * 0.92f));
        int g = (int)(GetGValue(th.bg) * (1.0f - depth * 0.72f) + GetGValue(th.waveDeep) * (depth * 0.92f));
        int b = (int)(GetBValue(th.bg) * (1.0f - depth * 0.62f) + GetBValue(th.waveCrest) * (depth * 0.58f));

        const int segs = 88;
        POINT poly[segs + 3];
        for (int s = 0; segs >= s; ++s) {
            float u = (float)s / (float)segs;
            float x = u * (float)g_W;
            float phase = (float)L * 1.15f;
            float dir = (L % 2 == 0) ? 1.0f : -0.85f;

            float w1 = sinf(u * 7.2f + t * dir + phase);
            float w2 = sinf(u * 14.5f - t * 1.35f * dir + phase * 1.7f) * 0.42f;
            float w3 = cosf(u * 25.0f + t * 2.0f + phase * 0.5f) * 0.16f;

            float amp = 5.0f + persp * 22.0f;
            poly[s] = {(LONG)x, (LONG)(baseY + (int)((w1 + w2 + w3) * amp))};
        }
        poly[segs + 1] = {(LONG)g_W, (LONG)g_H};
        poly[segs + 2] = {0, (LONG)g_H};

        HBRUSH waveBr = CreateSolidBrush(RGB(r, g, b));
        HPEN nullPen  = (HPEN)GetStockObject(NULL_PEN);
        HGDIOBJ oB = SelectObject(mem, waveBr);
        HGDIOBJ oP = SelectObject(mem, nullPen);
        Polygon(mem, poly, segs + 3);
        SelectObject(mem, oB);
        SelectObject(mem, oP);
        DeleteObject(waveBr);

        int cr = (int)(r + (GetRValue(th.waveCrest) - r) * (0.16f + depth * 0.32f));
        int cg = (int)(g + (GetGValue(th.waveCrest) - g) * (0.16f + depth * 0.32f));
        int cb = (int)(b + (GetBValue(th.waveCrest) - b) * (0.20f + depth * 0.38f));
        HPEN crestPen = CreatePen(PS_SOLID, (depth > 0.65f) ? 2 : 1, RGB(cr, cg, cb));
        oP = SelectObject(mem, crestPen);
        Polyline(mem, poly, segs + 1);
        SelectObject(mem, oP);
        DeleteObject(crestPen);
    }
}

void PaintCobaltUI(HDC hdc) {
    ThemeColors th = GetTheme();
    HDC mem = CreateCompatibleDC(hdc); HBITMAP bmp = CreateCompatibleBitmap(hdc, g_W, g_H); SelectObject(mem, bmp);
    g_Buttons.clear();

    RECT full = {0, 0, g_W, g_H};
    HBRUSH bgBr = CreateSolidBrush(th.bg);
    FillRect(mem, &full, bgBr); DeleteObject(bgBr);

    if (g_EnableAnim) {
        Draw3DOceanWaves(mem, th);
    }

    SetBkMode(mem, TRANSPARENT);
    HFONT fLogo  = CreateFontW(-19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT fHead  = CreateFontW(-15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT fBtn   = CreateFontW(-13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT fSmall = CreateFontW(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");

    // Внешний зеркальный контур окна в стиле iOS 27
    HPEN outerPen = CreatePen(PS_SOLID, 2, th.border);
    HBRUSH nullBr = (HBRUSH)GetStockObject(NULL_BRUSH);
    SelectObject(mem, outerPen); SelectObject(mem, nullBr);
    Rectangle(mem, 0, 0, g_W - 1, g_H - 1);
    DeleteObject(outerPen);

    // Верхняя стеклянная панель навигации (Navigation Bar iOS 27)
    GlassCard(mem, 16, 12, g_W - 32, 46, 22, th.glassCard, th.border, th.specularTop, 1);

    // Слева: кнопка настроек (круглый стеклянный чип)
    PillBtn(mem, fBtn, 90, 24, 20, 30, 30, L"⚙", g_ShowSettings ? th.primary : th.glassCardHi, th.border, th.specularTop, RGB(255, 255, 255), 30);

    SelectObject(mem, fLogo); SetTextColor(mem, th.text);
    TextOutW(mem, 64, 22, L"CobaltManager", 13);
    SelectObject(mem, fSmall); SetTextColor(mem, th.accent);
    TextOutW(mem, 204, 27, L"v1.5  •  CobaltOS Kernel Engine", 31);

    // Справа: золотая корона подписки (Dynamic Island / Pro Pill)
    int pulseGlow = g_EnableAnim ? (int)(sinf(g_AnimTime * 4.0f) * 18.0f) : 0;
    COLORREF crownBg = g_IsPro ? RGB(16, 62, 48) : RGB(58, 42, 14);
    COLORREF crownBd = g_IsPro ? RGB(52, 211, 153) : RGB(250, 204, 21);
    COLORREF crownFg = g_IsPro ? RGB(110, 231, 183) : RGB(253, 224 + pulseGlow / 2, 71);
    wchar_t crownTxt[64];
    if (g_IsPro) swprintf(crownTxt, 64, L"👑 PRO (%dD)", g_ProDaysLeft);
    else swprintf(crownTxt, 64, L"👑 PRO PASS");
    PillBtn(mem, fSmall, 80, g_W - 196, 20, 106, 30, crownTxt, crownBg, crownBd, RGB(255, 240, 170), crownFg, 30);

    PillBtn(mem, fBtn, 98, g_W - 82, 20, 30, 30, L"—", th.glassCardHi, th.border, th.specularTop, th.text, 30);
    PillBtn(mem, fBtn, 99, g_W - 46, 20, 30, 30, L"✕", RGB(68, 20, 38), RGB(244, 63, 94), RGB(255, 160, 180), RGB(255, 220, 230), 30);

    // iOS Segmented Control для 5 этапов
    GlassCard(mem, 16, 66, g_W - 32, 34, 17, th.glassCard, th.border, th.specularTop, 1);
    const wchar_t* stages[5] = {L"1. Playbook", L"2. Preset", L"3. Custom [Locked]", L"4. Deploying", L"5. Complete"};
    const wchar_t* stagesUnlocked[5] = {L"1. Playbook", L"2. Preset", L"3. Custom Tweaks", L"4. Deploying", L"5. Complete"};

    int segW = (g_W - 44) / 5;
    for (int i = 0; 5 > i; ++i) {
        int sx = 22 + i * segW;
        bool cur = (g_Stage == i), done = (g_Stage > i);
        if (cur) {
            GlassCard(mem, sx, 70, segW - 4, 26, 13, th.primary, th.accent, RGB(185, 235, 255), 1);
        } else if (done) {
            GlassCard(mem, sx, 70, segW - 4, 26, 13, th.glassCardHi, th.border, th.specularTop, 1);
        }
        RECT sr = {sx, 70, sx + segW - 4, 96};
        SelectObject(mem, fSmall);
        SetTextColor(mem, cur ? RGB(255, 255, 255) : (done ? th.accent : th.muted));
        const wchar_t* lbl = (g_Stage >= 2) ? stagesUnlocked[i] : stages[i];
        DrawTextW(mem, lbl, -1, &sr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    int slideOffset = g_EnableAnim ? (int)(g_StageSlide * 50.0f) : 0;
    int bx = 18 + slideOffset, by = 110, bw = g_W - 36;

    if (g_Stage == 0) {
        GlassCard(mem, bx, by, bw, 356, 22, th.glassCard, th.border, th.specularTop, 1);

        wchar_t hwBuf[220];
        swprintf(hwBuf, 220, L"%ls  •  %ls", g_CpuName.c_str(), g_GpuName.c_str());
        SelectObject(mem, fSmall); SetTextColor(mem, th.accent);
        TextOutW(mem, bx + 24, by + 20, hwBuf, (int)wcslen(hwBuf));

        SelectObject(mem, fLogo); SetTextColor(mem, th.text);
        TextOutW(mem, bx + 24, by + 44, L"Load Cobalt Playbook (.lbax)", 28);

        SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
        TextOutW(mem, bx + 24, by + 74, L"Choose a verified .lbax kernel package from your drive to configure presets & tweaks.", 84);

        PillBtn(mem, fHead, 102, bx + 24, by + 118, bw - 48, 64, L"Browse & Load .lbax Playbook File", th.primary, th.accent, RGB(190, 238, 255), RGB(255, 255, 255), 20);

        GlassCard(mem, bx + 24, by + 208, bw - 48, 112, 18, th.glassCardHi, g_IsPro ? RGB(52, 211, 153) : RGB(250, 204, 21), th.specularTop, 1);
        SelectObject(mem, fHead); SetTextColor(mem, g_IsPro ? RGB(110, 231, 183) : RGB(253, 224, 71));
        if (g_IsPro) {
            TextOutW(mem, bx + 42, by + 226, L"👑 CobaltManager PRO Active", 27);
            SelectObject(mem, fSmall); SetTextColor(mem, th.text);
            TextOutW(mem, bx + 42, by + 254, L"All 59 Kernel Tweaks, Esports Pro (FACEIT/LAN) Preset, and MSI Mode are unlocked.", 81);
        } else {
            TextOutW(mem, bx + 42, by + 226, L"👑 Free Tier Active  •  Tap PRO PASS Top-Right to Unlock", 56);
            SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
            TextOutW(mem, bx + 42, by + 254, L"Esports Pro Preset & Elite Latency Tweaks are locked. Unlock full access from $1.99/mo.", 88);
        }
    }
    else if (g_Stage == 1) {
        SelectObject(mem, fHead); SetTextColor(mem, th.text);
        TextOutW(mem, bx + 6, by, L"Select Kernel Optimization Profile", 34);

        for (size_t i = 0; g_Presets.size() > i; ++i) {
            int py = by + 30 + (int)i * 82;
            bool locked = (g_Presets[i].requiresPro && !g_IsPro);
            bool sel = (g_SelectedPreset == (int)i && !locked);
            g_Buttons.push_back({200 + (int)i, bx, py, bw, 72});

            COLORREF cFill = locked ? RGB(32, 20, 30) : (sel ? th.glassCardHi : th.glassCard);
            COLORREF cBord = locked ? RGB(234, 179, 8) : (sel ? th.accent : th.border);
            GlassCard(mem, bx, py, bw, 72, 18, cFill, cBord, th.specularTop, sel ? 2 : 1);

            SelectObject(mem, fHead); SetTextColor(mem, locked ? RGB(250, 204, 21) : (sel ? th.accent : th.text));
            TextOutW(mem, bx + 20, py + 12, g_Presets[i].title.c_str(), (int)g_Presets[i].title.size());

            const wchar_t* badge = locked ? L"🔒 LOCKED (PRO)" : (g_Presets[i].requiresPro ? L"👑 PRO UNLOCKED" : L"✓ AVAILABLE");
            RECT br = {bx + bw - 185, py + 11, bx + bw - 18, py + 33};
            SelectObject(mem, fSmall); SetTextColor(mem, locked ? RGB(253, 224, 71) : RGB(110, 231, 183));
            DrawTextW(mem, badge, -1, &br, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

            SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
            TextOutW(mem, bx + 20, py + 41, g_Presets[i].desc.c_str(), (int)g_Presets[i].desc.size());
        }

        PillBtn(mem, fHead, 250, bx, by + 288, bw, 54, L"Continue to Custom Tweaks  →", th.primary, th.accent, RGB(190, 238, 255), RGB(255, 255, 255), 18);
    }
    else if (g_Stage == 2) {
        const wchar_t* cats[7] = {L"All", L"CPU", L"Power", L"GPU", L"Input", L"Net", L"Mem"};
        for (int c = 0; 7 > c; ++c) {
            bool act = (g_CatFilter == c);
            PillBtn(mem, fSmall, 400 + c, bx + c * 56, by, 52, 28, cats[c],
                act ? th.primary : th.glassCard, act ? th.accent : th.border, th.specularTop, RGB(255, 255, 255), 14);
        }

        int sx = bx + 396, sw = bw - 396;
        g_Buttons.push_back({450, sx, by, sw, 28});
        GlassCard(mem, sx, by, sw, 28, 14, th.glassCard, g_SearchActive ? th.accent : th.border, th.specularTop, 1);
        SelectObject(mem, fSmall); SetTextColor(mem, g_SearchText.empty() ? th.muted : th.text);
        std::wstring sDisp = g_SearchText.empty() ? L"Search tweaks..." : g_SearchText;
        TextOutW(mem, sx + 12, by + 6, sDisp.c_str(), (int)sDisp.size());

        std::vector<int> vis;
        std::wstring qLow = g_SearchText;
        std::transform(qLow.begin(), qLow.end(), qLow.begin(), ::towlower);
        for (size_t i = 0; g_Tweaks.size() > i; ++i) {
            if (g_CatFilter != 0 && g_Tweaks[i].cat != g_CatFilter) continue;
            if (!qLow.empty()) {
                std::wstring n = g_Tweaks[i].name + L" " + g_Tweaks[i].desc;
                std::transform(n.begin(), n.end(), n.begin(), ::towlower);
                if (n.find(qLow) == std::wstring::npos) continue;
            }
            vis.push_back((int)i);
        }

        int maxRows = 6;
        g_Scroll = std::clamp(g_Scroll, 0, std::max(0, (int)vis.size() - maxRows));
        int ry = by + 36;
        for (int r = 0; maxRows > r && (g_Scroll + r) < (int)vis.size(); ++r) {
            int idx = vis[g_Scroll + r];
            const auto& tw = g_Tweaks[idx];
            bool isProTw = ((tw.presetMask & 4) == 0);
            bool twLocked = (isProTw && !g_IsPro);

            g_Buttons.push_back({1000 + idx, bx, ry, bw, 44});
            COLORREF rFill = twLocked ? RGB(28, 18, 28) : (tw.selected ? th.glassCardHi : th.glassCard);
            COLORREF rBord = twLocked ? RGB(180, 130, 20) : (tw.selected ? th.accent : th.border);
            GlassCard(mem, bx, ry, bw, 44, 14, rFill, rBord, th.specularTop, 1);

            SelectObject(mem, fBtn); SetTextColor(mem, twLocked ? RGB(253, 224, 71) : th.text);
            TextOutW(mem, bx + 14, ry + 5, tw.name.c_str(), (int)tw.name.size());

            SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
            TextOutW(mem, bx + 14, ry + 24, tw.desc.c_str(), (int)tw.desc.size());

            // Статус-бейдж PRO + нативный тумблер iOS справа
            if (isProTw) {
                RECT pr = {bx + bw - 145, ry + 11, bx + bw - 68, ry + 33};
                SelectObject(mem, fSmall); SetTextColor(mem, twLocked ? RGB(253, 224, 71) : RGB(110, 231, 183));
                DrawTextW(mem, twLocked ? L"🔒 PRO" : L"👑 PRO", -1, &pr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
            }
            DrawIOSToggle(mem, bx + bw - 60, ry + 10, tw.selected && !twLocked, twLocked, th.primary);

            ry += 48;
        }

        int selCount = 0;
        for (const auto& t : g_Tweaks) if (t.selected) selCount++;
        wchar_t deployTxt[120];
        swprintf(deployTxt, 120, L"Deploy %d Selected Kernel Tweaks  →", selCount);
        PillBtn(mem, fHead, 500, bx, by + 326, bw, 44, deployTxt, th.primary, th.accent, RGB(190, 238, 255), RGB(255, 255, 255), 18);
    }
    else if (g_Stage == 3) {
        SelectObject(mem, fHead); SetTextColor(mem, th.accent);
        TextOutW(mem, bx + 6, by, L"Deploying Kernel Tweaks (TrustedInstaller)...", 45);

        GlassCard(mem, bx, by + 30, bw, 26, 13, th.glassCard, th.border, th.specularTop, 1);
        int fw = (int)(bw * g_Progress);
        if (fw > 14) GlassCard(mem, bx + 2, by + 32, fw - 4, 22, 11, th.primary, th.accent, RGB(195, 240, 255), 1);

        GlassCard(mem, bx, by + 68, bw, 290, 18, th.glassCard, th.border, th.specularTop, 1);
        SelectObject(mem, fSmall); SetTextColor(mem, th.accent);
        int ly = by + 82;
        for (const auto& l : g_Logs) {
            TextOutW(mem, bx + 16, ly, l.c_str(), (int)l.size());
            ly += 20;
        }
    }
    else if (g_Stage == 4) {
        GlassCard(mem, bx, by, bw, 358, 22, th.glassCardHi, th.accent, th.specularTop, 2);
        SelectObject(mem, fLogo); SetTextColor(mem, th.accent);
        TextOutW(mem, bx + 28, by + 30, L"Optimization Successfully Completed", 35);

        SelectObject(mem, fSmall); SetTextColor(mem, th.text);
        TextOutW(mem, bx + 28, by + 72, L"All selected tweaks, MSI interrupts, and themes have been applied.", 66);
        PillBtn(mem, fHead, 301, bx + 28, by + 260, 350, 54, L"Restart System Now", th.primary, th.accent, RGB(190, 238, 255), RGB(255, 255, 255), 18);
        PillBtn(mem, fBtn, 302, bx + 394, by + 260, bw - 422, 54, L"Exit (Restart Later)", th.glassCard, th.border, th.specularTop, th.text, 18);
    }

    // Модальное окно подписки в стиле iOS 27 Sheet
    if (g_ShowSubModal) {
        int mShift = g_EnableAnim ? (int)(g_ModalAnim * 40.0f) : 0;
        int mx = 66, my = 60 + mShift, mw = g_W - 132, mh = 396;
        GlassCard(mem, mx, my, mw, mh, 24, RGB(10, 18, 38), RGB(250, 204, 21), RGB(255, 240, 180), 2);

        SelectObject(mem, fLogo); SetTextColor(mem, RGB(253, 224, 71));
        TextOutW(mem, mx + 26, my + 20, L"👑 CobaltManager PRO Pass", 25);
        PillBtn(mem, fBtn, 89, mx + mw - 46, my + 18, 28, 28, L"✕", RGB(68, 20, 38), RGB(244, 63, 94), RGB(255, 160, 180), RGB(255, 255, 255), 28);

        SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
        TextOutW(mem, mx + 26, my + 52, L"Unlock ESPORTS PRO Preset, MSI Mode (GPU/USB), 0.5ms Timer & all 59 Kernel Tweaks:", 83);

        const wchar_t* pTitles[3] = {L"1 MONTH", L"6 MONTHS (POPULAR)", L"1 YEAR (BEST VALUE)"};
        const wchar_t* pPrice[3]  = {L"$1.99", L"$3.33", L"$9.99"};
        const wchar_t* pSub[3]    = {L"30 Days Full Access", L"180 Days (~$0.55/mo)", L"365 Days (~$0.83/mo)"};

        int cw = (mw - 72) / 3;
        for (int p = 0; 3 > p; ++p) {
            int cx = mx + 26 + p * (cw + 10), cy = my + 82;
            bool pSel = (g_SelectedPlan == p);
            g_Buttons.push_back({81 + p, cx, cy, cw, 116});
            GlassCard(mem, cx, cy, cw, 116, 18, pSel ? RGB(42, 34, 16) : th.glassCard, pSel ? RGB(250, 204, 21) : th.border, th.specularTop, pSel ? 2 : 1);

            RECT r1 = {cx, cy + 12, cx + cw, cy + 32};
            SelectObject(mem, fSmall); SetTextColor(mem, RGB(253, 224, 71));
            DrawTextW(mem, pTitles[p], -1, &r1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            RECT r2 = {cx, cy + 36, cx + cw, cy + 78};
            SelectObject(mem, fLogo); SetTextColor(mem, RGB(255, 255, 255));
            DrawTextW(mem, pPrice[p], -1, &r2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            RECT r3 = {cx, cy + 82, cx + cw, cy + 104};
            SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
            DrawTextW(mem, pSub[p], -1, &r3, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        PillBtn(mem, fHead, 85, mx + 26, my + 210, mw - 52, 42, L"Buy Selected Plan on Boosty  →", RGB(202, 138, 4), RGB(253, 224, 71), RGB(255, 245, 190), RGB(255, 255, 255), 18);

        SelectObject(mem, fSmall); SetTextColor(mem, th.accent);
        TextOutW(mem, mx + 26, my + 266, L"Paste License Key (Ctrl+V) and tap Activate:", 44);

        g_Buttons.push_back({86, mx + 26, my + 288, mw - 184, 36});
        GlassCard(mem, mx + 26, my + 288, mw - 184, 36, 14, th.bg, g_KeyInputActive ? RGB(250, 204, 21) : th.border, th.specularTop, 1);
        RECT kr = {mx + 38, my + 288, mx + mw - 164, my + 324};
        SelectObject(mem, fBtn); SetTextColor(mem, g_KeyInputText.empty() ? th.muted : RGB(255, 255, 255));
        std::wstring kDisp = g_KeyInputText.empty() ? L"CBL15-030-XXXXXXXX" : g_KeyInputText;
        DrawTextW(mem, kDisp.c_str(), -1, &kr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        PillBtn(mem, fBtn, 87, mx + mw - 148, my + 288, 122, 36, L"Activate", RGB(22, 101, 52), RGB(52, 211, 153), RGB(167, 243, 208), RGB(255, 255, 255), 14);

        SelectObject(mem, fSmall); SetTextColor(mem, g_IsPro ? RGB(110, 231, 183) : RGB(253, 224, 71));
        TextOutW(mem, mx + 26, my + 340, g_IsPro ? L"Status: 👑 PRO Active" : L"Status: 🔒 Free Tier (Limited Access)", 37);
    }

    // Всплывающее меню настроек в стиле iOS 27 Popover
    if (g_ShowSettings && !g_ShowSubModal) {
        int sx = 20, sy = 64, sw = 324, sh = 216;
        GlassCard(mem, sx, sy, sw, sh, 20, RGB(10, 20, 42), th.accent, th.specularTop, 2);
        SelectObject(mem, fHead); SetTextColor(mem, th.text);
        TextOutW(mem, sx + 18, sy + 16, L"Appearance & Motion", 19);

        SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
        TextOutW(mem, sx + 18, sy + 46, L"CobaltOS Interface Theme:", 25);

        const wchar_t* tNames[3] = {L"Cobalt", L"Obsidian", L"Arctic"};
        for (int t = 0; 3 > t; ++t) {
            PillBtn(mem, fSmall, 91 + t, sx + 18 + t * 98, sy + 68, 92, 30, tNames[t],
                (g_ThemeMode == t) ? th.primary : th.glassCard, (g_ThemeMode == t) ? th.accent : th.border, th.specularTop, RGB(255, 255, 255), 15);
        }

        TextOutW(mem, sx + 18, sy + 110, L"120 FPS Ocean & Transitions:", 28);
        PillBtn(mem, fBtn, 95, sx + 18, sy + 130, sw - 36, 32,
            g_EnableAnim ? L"Animations: On (120 FPS)" : L"Animations: Off (Static)",
            g_EnableAnim ? th.primary : th.glassCard, th.accent, th.specularTop, RGB(255, 255, 255), 16);

        PillBtn(mem, fSmall, 96, sx + 18, sy + 172, sw - 36, 28, L"Done", th.glassCard, th.border, th.specularTop, th.text, 14);
    }

    // Нижняя пилюля статуса
    GlassCard(mem, 16, g_H - 36, g_W - 32, 24, 12, th.glassCard, th.border, th.specularTop, 1);
    SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
    TextOutW(mem, 30, g_H - 31, g_StatusText.c_str(), (int)g_StatusText.size());

    BitBlt(hdc, 0, 0, g_W, g_H, mem, 0, 0, SRCCOPY);
    DeleteObject(fLogo); DeleteObject(fHead); DeleteObject(fBtn); DeleteObject(fSmall); DeleteObject(bmp); DeleteDC(mem);
}