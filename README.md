# Slyness

A lightweight, zero-overhead **hardware display brightness and gamma controller** for Windows, written in modern **C++23** and powered by [**KiraThorneUI**](https://github.com).

Unlike traditional screen dimmers that draw a black semi-transparent overlay on top of your desktop (causing FPS drops, fullscreen game conflicts, and un-dimmed popup menus), **Slyness** modifies the GPU Look-Up Table (**LUT**) directly via the native Windows `SetDeviceGammaRamp` API.

## ✨ Features

- **Hardware-Level Dimming (GPU LUT):** Zero FPS impact, works in exclusive fullscreen games, and dims the entire screen including the taskbar, context menus, and cursor.
- **Cable & GPU Agnostic:** Works on AMD, NVIDIA, and Intel GPUs over DVI-I, VGA, HDMI, or DisplayPort—even when DDC/CI monitor communication is unavailable.
- **True Gamma Curve Control:** Exponential gamma correction alongside linear brightness adjustment.
- **System Tray Resident:** Minimizes cleanly to the notification area (`X` hides to tray) with single-instance protection.
- **Global Hotkeys:** Adjust brightness and gamma on the fly without leaving your game or active window.
- **Windows Registry Persistence:** Automatically saves settings and themes per user (`HKCU\Software\Slyness`) with optional **Start with Windows** (`--minimized`).
- **Preset Import / Export:** Save and load `.ini` display profiles with one click.

## ⌨️ Global Hotkeys

| Shortcut | Action |
| :--- | :--- |
| `Ctrl + Alt + Down` | Decrease **Brightness** (-5%) |
| `Ctrl + Alt + Up` | Increase **Brightness** (+5%) |
| `Ctrl + Alt + Left` | Decrease **Gamma** (-0.05) |
| `Ctrl + Alt + Right` | Increase **Gamma** (+0.05) |
