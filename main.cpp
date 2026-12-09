// ============================================================================
// Worick B. Slyness — Hardware Display Brightness & Gamma Controller (C++17)
// Built with KiraThorneUI
// ============================================================================
#include "KiraThorneUI.h"
#include <commctrl.h>
#include <commdlg.h>
#include <array>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>

constexpr UINT WM_TRAYICON  = WM_APP + 1;
constexpr UINT ID_TRAY_OPEN = 1001;
constexpr UINT ID_TRAY_EXIT = 1002;

struct AppState {
    float brightness   = 0.85f;
    float gamma        = 1.00f;
    bool  startWithWin = false;
    NOTIFYICONDATAW nid{};
    KTUI::Context* ui  = nullptr;
};

static AppState g_app;

void SaveSettingsToRegistry() {
    HKEY hKey = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Worick-B.Slyness", 0, nullptr,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
        DWORD bVal = static_cast<DWORD>(std::round(g_app.brightness * 100.0f));
        DWORD gVal = static_cast<DWORD>(std::round(g_app.gamma * 100.0f));
        RegSetValueExW(hKey, L"Brightness", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&bVal), sizeof(bVal));
        RegSetValueExW(hKey, L"Gamma", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&gVal), sizeof(gVal));
        RegCloseKey(hKey);
    }
}

void LoadSettingsFromRegistry() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Worick-B.Slyness", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD val = 0, sz = sizeof(val);
        if (RegQueryValueExW(hKey, L"Brightness", nullptr, nullptr, reinterpret_cast<BYTE*>(&val), &sz) == ERROR_SUCCESS) {
            g_app.brightness = std::clamp(val / 100.0f, 0.30f, 1.00f);
        }
        sz = sizeof(val);
        if (RegQueryValueExW(hKey, L"Gamma", nullptr, nullptr, reinterpret_cast<BYTE*>(&val), &sz) == ERROR_SUCCESS) {
            g_app.gamma = std::clamp(val / 100.0f, 0.50f, 2.20f);
        }
        RegCloseKey(hKey);
    }

    HKEY hRun = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hRun) == ERROR_SUCCESS) {
        g_app.startWithWin = (RegQueryValueExW(hRun, L"Worick-B.Slyness", nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS);
        RegCloseKey(hRun);
    }
}

void SetStartWithWindows(bool enable) {
    HKEY hRun = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hRun) == ERROR_SUCCESS) {
        if (enable) {
            std::array<wchar_t, MAX_PATH> exeBuf{};
            GetModuleFileNameW(nullptr, exeBuf.data(), static_cast<DWORD>(exeBuf.size()));
            std::wstring cmd = L"\"";
            cmd += exeBuf.data();
            cmd += L"\" --minimized";
            RegSetValueExW(hRun, L"Worick-B.Slyness", 0, REG_SZ,
                           reinterpret_cast<const BYTE*>(cmd.c_str()),
                           static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
        } else {
            RegDeleteValueW(hRun, L"Worick-B.Slyness");
        }
        RegCloseKey(hRun);
    }
}

void ApplyDisplayGamma(float brightness, float gamma) {
    HDC hDC = GetDC(nullptr);
    if (!hDC) return;

    std::array<std::array<WORD, 256>, 3> ramp{};
    for (size_t i = 0; i < 256; ++i) {
        float norm = static_cast<float>(i) / 255.0f;
        float corr = std::pow(norm, 1.0f / gamma);
        int val = static_cast<int>(std::round(corr * 65535.0f * brightness));
        WORD clamped = static_cast<WORD>(std::clamp(val, 0, 65535));
        ramp.at(0).at(i) = clamped;
        ramp.at(1).at(i) = clamped;
        ramp.at(2).at(i) = clamped;
    }

    SetDeviceGammaRamp(hDC, ramp.data());
    ReleaseDC(nullptr, hDC);
}

bool ExportPresetDialog(HWND owner) {
    std::array<wchar_t, MAX_PATH> fileBuf{};
    std::wstring defaultName = L"preset_slyness.ini";
    std::copy(defaultName.begin(), defaultName.end(), fileBuf.begin());

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Predefinicao Slyness (*.ini)\0*.ini\0";
    ofn.lpstrFile = fileBuf.data();
    ofn.nMaxFile = static_cast<DWORD>(fileBuf.size());
    ofn.lpstrDefExt = L"ini";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (!GetSaveFileNameW(&ofn)) return false;

    std::ofstream out(fileBuf.data(), std::ios::trunc);
    if (!out.is_open()) return false;

    std::array<char, 128> textBuf{};
    std::snprintf(textBuf.data(), textBuf.size(), "[Worick-B.Slyness]\nBrightness=%.2f\nGamma=%.2f\n",
                  g_app.brightness, g_app.gamma);
    out << textBuf.data();
    return true;
}

bool ImportPresetDialog(HWND owner) {
    std::array<wchar_t, MAX_PATH> fileBuf{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Predefinicao Slyness (*.ini)\0*.ini\0";
    ofn.lpstrFile = fileBuf.data();
    ofn.nMaxFile = static_cast<DWORD>(fileBuf.size());
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&ofn)) return false;

    std::ifstream in(fileBuf.data());
    if (!in.is_open()) return false;

    std::string line;
    bool loadedAny = false;
    while (std::getline(in, line)) {
        if (line.rfind("Brightness=", 0) == 0) {
            g_app.brightness = std::clamp(std::stof(line.substr(11)), 0.30f, 1.00f);
            loadedAny = true;
        } else if (line.rfind("Gamma=", 0) == 0) {
            g_app.gamma = std::clamp(std::stof(line.substr(6)), 0.50f, 2.20f);
            loadedAny = true;
        }
    }
    return loadedAny;
}

void InitTrayIcon(HWND hwnd) {
    g_app.nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_app.nid.hWnd = hwnd;
    g_app.nid.uID = 1;
    g_app.nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_app.nid.uCallbackMessage = WM_TRAYICON;
    g_app.nid.hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    std::wstring tip = L"Worick B. Slyness — Brilho & Gama";
    std::copy(tip.begin(), tip.end(), std::begin(g_app.nid.szTip));
    Shell_NotifyIconW(NIM_ADD, &g_app.nid);
}

void ShowContextMenu(HWND hwnd) {
    POINT pt{};
    GetCursorPos(&pt);
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_OPEN, L"Abrir Slyness");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Sair (Restaurar Tela)");
    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);
}

LRESULT CALLBACK AppSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
    switch (msg) {
        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE);
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_LBUTTONUP || lParam == WM_LBUTTONDBLCLK) {
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
                if (g_app.ui) g_app.ui->RequestRedraw(true);
            } else if (lParam == WM_RBUTTONUP) {
                ShowContextMenu(hwnd);
            }
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_TRAY_OPEN) {
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
                if (g_app.ui) g_app.ui->RequestRedraw(true);
            } else if (LOWORD(wParam) == ID_TRAY_EXIT) {
                ApplyDisplayGamma(1.0f, 1.0f);
                Shell_NotifyIconW(NIM_DELETE, &g_app.nid);
                DestroyWindow(hwnd);
            }
            return 0;

        case WM_HOTKEY: {
            bool changed = false;
            if (wParam == 1 && g_app.brightness > 0.30f) {
                g_app.brightness = std::max(0.30f, g_app.brightness - 0.05f);
                changed = true;
            } else if (wParam == 2 && g_app.brightness < 1.00f) {
                g_app.brightness = std::min(1.00f, g_app.brightness + 0.05f);
                changed = true;
            } else if (wParam == 3 && g_app.gamma > 0.50f) {
                g_app.gamma = std::max(0.50f, g_app.gamma - 0.05f);
                changed = true;
            } else if (wParam == 4 && g_app.gamma < 2.20f) {
                g_app.gamma = std::min(2.20f, g_app.gamma + 0.05f);
                changed = true;
            }
            if (changed) {
                ApplyDisplayGamma(g_app.brightness, g_app.gamma);
                SaveSettingsToRegistry();
                if (g_app.ui && IsWindowVisible(hwnd)) g_app.ui->RequestRedraw(true);
            }
            return 0;
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR lpCmdLine, int) {
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Worick-B.Slyness_SingleInstance_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;

    LoadSettingsFromRegistry();
    ApplyDisplayGamma(g_app.brightness, g_app.gamma);

    KTUI::Context ui;
    g_app.ui = &ui;
    ui.minW = 350;
    ui.minH = 310;
    ui.EnableThemePersistence(L"Worick-B.Slyness");

    HICON hAppIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1));
    if (!ui.Create("Worick-B.Slyness", 370, 340, hAppIcon)) return 1;

    if (lpCmdLine && std::string_view(lpCmdLine).find("--minimized") != std::string_view::npos) {
        ShowWindow(ui.hwnd, SW_HIDE);
    }

    InitTrayIcon(ui.hwnd);
    SetWindowSubclass(ui.hwnd, AppSubclassProc, 1, 0);

    RegisterHotKey(ui.hwnd, 1, MOD_CONTROL | MOD_ALT, VK_DOWN);
    RegisterHotKey(ui.hwnd, 2, MOD_CONTROL | MOD_ALT, VK_UP);
    RegisterHotKey(ui.hwnd, 3, MOD_CONTROL | MOD_ALT, VK_LEFT);
    RegisterHotKey(ui.hwnd, 4, MOD_CONTROL | MOD_ALT, VK_RIGHT);

    ui.Run([&](KTUI::Context& ctx) {
        if (auto panel = ctx.Panel("Controle de Hardware (GPU LUT)")) {
            std::array<char, 64> labelBuf{};
            int pct = static_cast<int>(std::round(g_app.brightness * 100.0f));
            std::snprintf(labelBuf.data(), labelBuf.size(), "Brilho: %d%%", pct);
            ctx.Text(labelBuf.data(), true);
            if (ctx.SliderFloat(g_app.brightness, 0.30f, 1.00f, -1, 24)) {
                ApplyDisplayGamma(g_app.brightness, g_app.gamma);
                SaveSettingsToRegistry();
            }
            ctx.SetTooltip("Atalho: Ctrl + Alt + Seta Cima/Baixo");

            ctx.Spacing(4);

            std::snprintf(labelBuf.data(), labelBuf.size(), "Gama: %.2f", g_app.gamma);
            ctx.Text(labelBuf.data(), true);
            if (ctx.SliderFloat(g_app.gamma, 0.50f, 2.20f, -1, 24)) {
                ApplyDisplayGamma(g_app.brightness, g_app.gamma);
                SaveSettingsToRegistry();
            }
            ctx.SetTooltip("Atalho: Ctrl + Alt + Seta Esquerda/Direita");

            ctx.Separator();

            if (ctx.ToggleSwitch("Iniciar com o Windows", g_app.startWithWin)) {
                SetStartWithWindows(g_app.startWithWin);
                ctx.Toast(g_app.startWithWin ? "Ativado na inicializacao!" : "Removido da inicializacao.");
            }
        }

        int presetAction = ctx.ButtonRow({ "Importar Preset", "Exportar Preset" }, 28);
        if (presetAction == 0 && ImportPresetDialog(ui.hwnd)) {
            ApplyDisplayGamma(g_app.brightness, g_app.gamma);
            SaveSettingsToRegistry();
            ctx.Toast("Predefinicao importada!", ctx.style.success);
        } else if (presetAction == 1 && ExportPresetDialog(ui.hwnd)) {
            ctx.Toast("Predefinicao exportada!", ctx.style.success);
        }

        ctx.ThemeSwitcherButton(155, 28);
        ctx.SameLineRight(120);
        if (ctx.Button("Restaurar 100%", 120, 28, ctx.style.secondaryBtn, ctx.style.secondaryBtnHover)) {
            g_app.brightness = 1.00f;
            g_app.gamma = 1.00f;
            ApplyDisplayGamma(g_app.brightness, g_app.gamma);
            SaveSettingsToRegistry();
            ctx.Toast("Brilho e Gama restaurados!");
        }

        ctx.AutoResizeWindowHeight(290);
    });

    ApplyDisplayGamma(1.0f, 1.0f);
    Shell_NotifyIconW(NIM_DELETE, &g_app.nid);
    if (hMutex) CloseHandle(hMutex);
    return 0;
}
