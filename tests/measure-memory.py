import argparse
import csv
import ctypes as c
from ctypes import wintypes as w
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

user = c.WinDLL("user32", use_last_error=True)
psapi = c.WinDLL("psapi", use_last_error=True)
kernel = c.WinDLL("kernel32", use_last_error=True)
kernel.OpenProcess.argtypes = [w.DWORD, w.BOOL, w.DWORD]
kernel.OpenProcess.restype = w.HANDLE
kernel.CloseHandle.argtypes = [w.HANDLE]
user.GetForegroundWindow.restype = w.HWND
window_callback = c.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
user.EnumWindows.argtypes = [window_callback, w.LPARAM]
user.GetWindowThreadProcessId.argtypes = [w.HWND, c.POINTER(w.DWORD)]
user.GetWindowTextW.argtypes = [w.HWND, w.LPWSTR, c.c_int]
user.IsWindowVisible.argtypes = [w.HWND]
user.SetForegroundWindow.argtypes = [w.HWND]
user.GetClientRect.argtypes = [w.HWND, c.POINTER(w.RECT)]
user.GetWindowRect.argtypes = [w.HWND, c.POINTER(w.RECT)]
user.ClientToScreen.argtypes = [w.HWND, c.POINTER(w.POINT)]
user.ShowWindow.argtypes = [w.HWND, c.c_int]
user.IsZoomed.argtypes = [w.HWND]

class Memory(c.Structure):
    _fields_ = [("cb", w.DWORD), ("faults", w.DWORD)] + [
        (name, c.c_size_t) for name in (
            "peak", "working_set", "peak_paged", "paged", "peak_nonpaged",
            "nonpaged", "pagefile", "peak_pagefile", "private_bytes"
        )
    ]

psapi.GetProcessMemoryInfo.argtypes = [w.HANDLE, c.POINTER(Memory), w.DWORD]

def find_window(process):
    windows = []
    @window_callback
    def visit(window, _):
        pid = w.DWORD()
        user.GetWindowThreadProcessId(window, c.byref(pid))
        title = c.create_unicode_buffer(64)
        user.GetWindowTextW(window, title, len(title))
        if pid.value == process.pid and title.value == "Bancada de Ótica" and user.IsWindowVisible(window):
            windows.append(window)
        return True

    for _ in range(200):
        user.EnumWindows(visit, 0)
        if windows:
            return windows[0]
        if process.poll() is not None:
            break
        time.sleep(.05)
    raise RuntimeError(f"Janela do jogo indisponivel: {process.poll()}")

def dimensions(window):
    rect = w.RECT()
    if not user.GetClientRect(window, c.byref(rect)):
        raise c.WinError(c.get_last_error())
    return rect.right, rect.bottom

def window_frame(window):
    rect = w.RECT()
    if not user.GetWindowRect(window, c.byref(rect)):
        raise c.WinError(c.get_last_error())
    return rect.left, rect.top, rect.right, rect.bottom

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Executa a campanha de medicao de janelas fixas.")
    parser.add_argument("exe", nargs="?", type=Path,
                        default=Path(__file__).resolve().parents[1] / "bin/x64/Release/BancadaDeOtica.exe")
    args = parser.parse_args()
    script = Path(__file__).with_name("measure-fixed-window.py")
    subprocess.run([sys.executable, str(script), str(args.exe.resolve())], check=True)
