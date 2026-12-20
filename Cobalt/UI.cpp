#include "Cobalt.h"

struct ThemeColors {
    COLORREF bg, panel, card, cardSel, border, accent, primary, text, muted;
};

static ThemeColors GetTheme() {
    if (g_ThemeMode == 1) // Midnight Obsidian
        return {RGB(8, 9, 13), RGB(14, 16, 22), RGB(20, 23, 32), RGB(32, 38, 56), RGB(55, 65, 81), RGB(96, 165, 250), RGB(37, 99, 235), RGB(243, 244, 246), RGB(156, 163, 175)};
    if (g_ThemeMode == 2) // Arctic Ice
        return {RGB(7, 17, 28), RGB(11, 26, 44), RGB(15, 36, 60), RGB(22, 62, 102), RGB(14, 116, 144), RGB(34, 211, 238), RGB(8, 145, 178), RGB(236, 254, 255), RGB(165, 243, 252)};
    // 0 = Cobalt Blue (Default)
    return {RGB(5, 11, 24), RGB(9, 18, 38), RGB(12, 24, 52), RGB(23, 58, 124), RGB(37, 99, 235), RGB(56, 189, 248), RGB(29, 78, 216), RGB(241, 245, 249), RGB(148, 175, 218)};
}

static void Box(HDC dc, int x, int y, int w, int h, int rad, COLORREF fill, COLORREF bd, int bw = 1) {
    HBRUSH br = CreateSolidBrush(fill); HPEN pen = CreatePen(PS_SOLID, bw, bd);
    HGDIOBJ oB = SelectObject(dc, br); HGDIOBJ oP = SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, rad, rad);
    SelectObject(dc, oB); SelectObject(dc, oP); DeleteObject(br); DeleteObject(pen);
}

static void Btn(HDC dc, HFONT f, int id, int x, int y, int w, int h, const wchar_t* txt, COLORREF bg, COLORREF bd, COLORREF fg) {
    g_Buttons.push_back({id, x, y, w, h});
    bool hov = (g_MX >= x && (x + w) >= g_MX && g_MY >= y && (y + h) >= g_MY);
    Box(dc, x, y, w, h, 8, hov ? RGB(28, 72, 148) : bg, hov ? RGB(125, 211, 252) : bd, hov ? 2 : 1);
    RECT r = {x, y, x + w, y + h}; SelectObject(dc, f); SetTextColor(dc, fg);
    DrawTextW(dc, txt, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void PaintCobaltUI(HDC hdc) {
    ThemeColors th = GetTheme();
    HDC mem = CreateCompatibleDC(hdc); HBITMAP bmp = CreateCompatibleBitmap(hdc, g_W, g_H); SelectObject(mem, bmp);
    g_Buttons.clear();

    RECT full = {0, 0, g_W, g_H};
    HBRUSH bgBr = CreateSolidBrush(th.bg);
    FillRect(mem, &full, bgBr); DeleteObject(bgBr);

    // Фоновая сетка и частицы (рисуются динамически, если анимации включены)
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(11, 24, 48));
    SelectObject(mem, gridPen);
    int offset = g_EnableAnim ? ((int)(g_AnimTime * 22.0f) % 40) : 0;
    for (int x = offset; g_W > x; x += 40) { MoveToEx(mem, x, 0, NULL); LineTo(mem, x, g_H); }
    for (int y = offset; g_H > y; y += 40) { MoveToEx(mem, 0, y, NULL); LineTo(mem, g_W, y); }
    DeleteObject(gridPen);

    if (g_EnableAnim) {
        for (const auto& p : g_Particles) {
            int sz = (int)p.size;
            RECT pr = {(int)p.x, (int)p.y, (int)p.x + sz, (int)p.y + sz};
            HBRUSH pb = CreateSolidBrush(sz > 2 ? th.accent : th.primary);
            FillRect(mem, &pr, pb); DeleteObject(pb);
        }
    }

    SetBkMode(mem, TRANSPARENT);
    HFONT fLogo  = CreateFontW(-19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT fHead  = CreateFontW(-15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT fBtn   = CreateFontW(-13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT fSmall = CreateFontW(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Consolas");

    Box(mem, 8, 8, g_W - 16, g_H - 16, 14, th.panel, th.border, 2);

    // МАЛЕНЬКАЯ КНОПКА НАСТРОЕК СЛЕВА ВВЕРХУ (ID 90)
    Btn(mem, fBtn, 90, 20, 16, 28, 26, L"⚙", g_ShowSettings ? th.primary : th.card, th.accent, RGB(255, 255, 255));

    SelectObject(mem, fLogo); SetTextColor(mem, th.accent);
    TextOutW(mem, 56, 16, L"COBALTMANAGER", 13);
    SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
    TextOutW(mem, 214, 21, L"v1.4 // KERNEL PLAYBOOK ENGINE", 30);

    wchar_t hwBuf[220];
    swprintf(hwBuf, 220, L"CPU: %ls  |  GPU: %ls", g_CpuName.c_str(), g_GpuName.c_str());
    TextOutW(mem, 22, 43, hwBuf, (int)wcslen(hwBuf));

    Btn(mem, fBtn, 98, g_W - 72, 16, 28, 26, L"_", th.card, th.border, th.text);
    Btn(mem, fBtn, 99, g_W - 40, 16, 28, 26, L"X", RGB(52, 16, 36), RGB(225, 29, 72), RGB(254, 205, 211));

    // 5 ЭТАПОВ С ПЛАВНЫМ ПРОГРЕСС-ПОЛЗУНКОМ
    const wchar_t* stages[5] = {L"1. PLAYBOOK", L"2. PRESET", L"3. CUSTOM [LOCKED]", L"4. DEPLOYING", L"5. COMPLETE"};
    const wchar_t* stagesUnlocked[5] = {L"1. PLAYBOOK", L"2. PRESET", L"3. CUSTOM TWEAKS", L"4. DEPLOYING", L"5. COMPLETE"};

    for (int i = 0; 5 > i; ++i) {
        int sx = 22 + i * 156;
        bool cur = (g_Stage == i), done = (g_Stage > i);
        COLORREF fill = cur ? th.primary : (done ? th.cardSel : th.card);
        COLORREF bord = cur ? th.accent : (done ? th.border : RGB(24, 45, 88));
        COLORREF tcol = cur ? RGB(255, 255, 255) : (done ? th.accent : th.muted);
        Box(mem, sx, 62, 150, 28, 6, fill, bord, cur ? 2 : 1);
        RECT sr = {sx, 62, sx + 150, 90}; SelectObject(mem, fSmall); SetTextColor(mem, tcol);
        const wchar_t* lbl = (g_Stage >= 2) ? stagesUnlocked[i] : stages[i];
        DrawTextW(mem, lbl, -1, &sr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    // Плавное горизонтальное смещение при переходе между пунктами (если анимации включены)
    int slideOffset = g_EnableAnim ? (int)(g_StageSlide * 55.0f) : 0;
    int bx = 22 + slideOffset, by = 102, bw = g_W - 44;

    if (g_Stage == 0) {
        Box(mem, bx, by, bw, 358, 10, th.card, th.border, 1);
        SelectObject(mem, fHead); SetTextColor(mem, th.text);
        TextOutW(mem, bx + 22, by + 24, L"STEP 1: LOAD COBALT PLAYBOOK (.LBAX)", 36);

        SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
        TextOutW(mem, bx + 22, by + 54, L"Select a verified .lbax playbook package from your drive to load kernel tweaks & themes.", 86);
        TextOutW(mem, bx + 22, by + 74, L"Once loaded, CobaltManager will smoothly transition to Preset Selection.", 72);

        Btn(mem, fHead, 102, bx + 22, by + 125, bw - 44, 68, L"BROWSE & LOAD .LBAX PLAYBOOK FILE", th.primary, th.accent, RGB(255, 255, 255));

        Box(mem, bx + 22, by + 230, bw - 44, 88, 8, th.bg, th.border, 1);
        SelectObject(mem, fSmall); SetTextColor(mem, th.accent);
        TextOutW(mem, bx + 36, by + 246, L"COBALTMANAGER v1.4 ENGINE:", 26);
        SetTextColor(mem, th.muted);
        TextOutW(mem, bx + 36, by + 268, L"Supports 59-tweak v1.4 playbooks, Esports Pro hardware profiles, and 2K desktop themes.", 86);
    }
    else if (g_Stage == 1) {
        SelectObject(mem, fHead); SetTextColor(mem, th.text);
        TextOutW(mem, bx, by, L"STEP 2: SELECT KERNEL OPTIMIZATION PRESET", 41);

        for (size_t i = 0; g_Presets.size() > i; ++i) {
            int py = by + 32 + (int)i * 80;
            bool sel = (g_SelectedPreset == (int)i);
            g_Buttons.push_back({200 + (int)i, bx, py, bw, 70});
            Box(mem, bx, py, bw, 70, 8, sel ? th.cardSel : th.card, sel ? th.accent : th.border, sel ? 2 : 1);

            SelectObject(mem, fHead); SetTextColor(mem, sel ? th.accent : th.text);
            TextOutW(mem, bx + 18, py + 11, g_Presets[i].title.c_str(), (int)g_Presets[i].title.size());

            SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
            TextOutW(mem, bx + 18, py + 39, g_Presets[i].desc.c_str(), (int)g_Presets[i].desc.size());
        }

        Btn(mem, fHead, 250, bx, by + 286, bw, 54, L"CONFIRM PRESET & UNLOCK STEP 3 (CUSTOM TWEAKS) ->", th.primary, th.accent, RGB(255, 255, 255));
    }
    else if (g_Stage == 2) {
        const wchar_t* cats[7] = {L"ALL", L"CPU", L"PWR", L"GPU", L"INP", L"NET", L"MEM"};
        for (int c = 0; 7 > c; ++c) {
            bool act = (g_CatFilter == c);
            Btn(mem, fSmall, 400 + c, bx + c * 54, by, 50, 26, cats[c],
                act ? th.primary : th.card, act ? th.accent : th.border, RGB(255, 255, 255));
        }

        int sx = bx + 382, sw = bw - 382;
        g_Buttons.push_back({450, sx, by, sw, 26});
        Box(mem, sx, by, sw, 26, 6, th.bg, g_SearchActive ? th.accent : th.border, 1);
        SelectObject(mem, fSmall); SetTextColor(mem, g_SearchText.empty() ? th.muted : th.text);
        std::wstring sDisp = g_SearchText.empty() ? L"Search kernel tweaks (click & type)..." : (L"> " + g_SearchText);
        TextOutW(mem, sx + 10, by + 6, sDisp.c_str(), (int)sDisp.size());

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
        int ry = by + 34;
        for (int r = 0; maxRows > r && (g_Scroll + r) < (int)vis.size(); ++r) {
            int idx = vis[g_Scroll + r];
            const auto& tw = g_Tweaks[idx];
            g_Buttons.push_back({1000 + idx, bx, ry, bw, 44});
            Box(mem, bx, ry, bw, 44, 7, tw.selected ? th.cardSel : th.card, tw.selected ? th.accent : th.border, 1);

            SelectObject(mem, fBtn); SetTextColor(mem, th.text);
            TextOutW(mem, bx + 12, ry + 5, tw.name.c_str(), (int)tw.name.size());

            SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
            TextOutW(mem, bx + 12, ry + 24, tw.desc.c_str(), (int)tw.desc.size());

            Box(mem, bx + bw - 74, ry + 10, 62, 24, 6, tw.selected ? th.primary : th.bg, tw.selected ? th.accent : th.border, 1);
            RECT tr = {bx + bw - 74, ry + 10, bx + bw - 12, ry + 34};
            SelectObject(mem, fSmall); SetTextColor(mem, RGB(255, 255, 255));
            DrawTextW(mem, tw.selected ? L"ON" : L"OFF", -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            ry += 48;
        }

        int selCount = 0;
        for (const auto& t : g_Tweaks) if (t.selected) selCount++;
        wchar_t deployTxt[120];
        swprintf(deployTxt, 120, L"DEPLOY %d SELECTED KERNEL TWEAKS (TRUSTEDINSTALLER) ->", selCount);
        Btn(mem, fHead, 500, bx, by + 324, bw, 44, deployTxt, th.primary, th.accent, RGB(255, 255, 255));
    }
    else if (g_Stage == 3) {
        SelectObject(mem, fHead); SetTextColor(mem, th.accent);
        TextOutW(mem, bx, by, L"STEP 4: DEPLOYING KERNEL TWEAKS (NT AUTHORITY\\TRUSTEDINSTALLER)...", 66);

        Box(mem, bx, by + 30, bw, 28, 8, th.card, th.border, 1);
        int fw = (int)(bw * g_Progress);
        if (fw > 6) Box(mem, bx + 2, by + 32, fw - 4, 24, 6, th.primary, th.accent, 1);

        Box(mem, bx, by + 70, bw, 288, 8, th.bg, th.border, 1);
        SelectObject(mem, fSmall); SetTextColor(mem, th.accent);
        int ly = by + 82;
        for (const auto& l : g_Logs) {
            TextOutW(mem, bx + 12, ly, l.c_str(), (int)l.size());
            ly += 20;
        }
    }
    else if (g_Stage == 4) {
        Box(mem, bx, by, bw, 358, 10, th.cardSel, th.accent, 2);
        SelectObject(mem, fLogo); SetTextColor(mem, th.accent);
        TextOutW(mem, bx + 24, by + 26, L"KERNEL DEPLOYMENT SUCCESSFULLY COMPLETED", 40);

        SelectObject(mem, fSmall); SetTextColor(mem, th.text);
        TextOutW(mem, bx + 24, by + 68, L"All selected kernel tweaks, MSI interrupts, and network parameters have been applied.", 85);
        TextOutW(mem, bx + 24, by + 92, L"A system restart is required for kernel-level changes to take full effect.", 74);

        Btn(mem, fHead, 301, bx + 24, by + 260, 360, 54, L"RESTART SYSTEM NOW", th.primary, th.accent, RGB(255, 255, 255));
        Btn(mem, fBtn, 302, bx + 400, by + 260, bw - 424, 54, L"EXIT (RESTART LATER)", th.card, th.border, th.text);
    }

    // ВСПЛЫВАЮЩЕЕ ОКНО НАСТРОЕК (ПРИ НАЖАТИИ НА КНОПКУ ⚙ СЛЕВА ВВЕРХУ)
    if (g_ShowSettings) {
        int sx = 20, sy = 48, sw = 320, sh = 210;
        Box(mem, sx, sy, sw, sh, 10, th.bg, th.accent, 2);
        SelectObject(mem, fHead); SetTextColor(mem, th.accent);
        TextOutW(mem, sx + 16, sy + 14, L"COBALTMANAGER SETTINGS", 22);

        SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
        TextOutW(mem, sx + 16, sy + 44, L"Interface Theme:", 16);

        const wchar_t* tNames[3] = {L"Cobalt", L"Obsidian", L"Arctic"};
        for (int t = 0; 3 > t; ++t) {
            Btn(mem, fSmall, 91 + t, sx + 16 + t * 98, sy + 64, 92, 28, tNames[t],
                (g_ThemeMode == t) ? th.primary : th.card, (g_ThemeMode == t) ? th.accent : th.border, RGB(255, 255, 255));
        }

        TextOutW(mem, sx + 16, sy + 106, L"UI & Stage Transition Animations:", 33);
        Btn(mem, fBtn, 95, sx + 16, sy + 126, sw - 32, 32,
            g_EnableAnim ? L"ANIMATIONS: ENABLED (60 FPS)" : L"ANIMATIONS: DISABLED (STATIC)",
            g_EnableAnim ? th.primary : th.card, th.accent, RGB(255, 255, 255));

        Btn(mem, fSmall, 96, sx + 16, sy + 168, sw - 32, 26, L"CLOSE SETTINGS", th.card, th.border, th.muted);
    }

    Box(mem, 22, g_H - 36, g_W - 44, 22, 6, th.card, th.border, 1);
    SelectObject(mem, fSmall); SetTextColor(mem, th.muted);
    TextOutW(mem, 32, g_H - 31, g_StatusText.c_str(), (int)g_StatusText.size());

    BitBlt(hdc, 0, 0, g_W, g_H, mem, 0, 0, SRCCOPY);
    DeleteObject(fLogo); DeleteObject(fHead); DeleteObject(fBtn); DeleteObject(fSmall); DeleteObject(bmp); DeleteDC(mem);
}