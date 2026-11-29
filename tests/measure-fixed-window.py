"""Measure the experimental fixed-window build at its native client size."""
import argparse
import csv
import ctypes as c
from ctypes import wintypes as w
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "bin" / "wide"
spec = importlib.util.spec_from_file_location("memory", ROOT / "tests" / "measure-memory.py")
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
m.user.SetProcessDpiAwarenessContext(c.c_void_p(-4))
m.user.PostMessageW.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
m.user.IsIconic.argtypes = [w.HWND]
m.user.AdjustWindowRectEx.argtypes = [c.POINTER(w.RECT), w.DWORD, w.BOOL, w.DWORD]
m.user.AdjustWindowRectEx.restype = w.BOOL


def framed_client_size(width, height):
    frame = w.RECT(0, 0, width, height)
    if not m.user.AdjustWindowRectEx(c.byref(frame), 0x00CF0000, False, 0):
        raise c.WinError(c.get_last_error())
    return width - (frame.right - frame.left - width), height - (frame.bottom - frame.top - height)


def send(window, message, param, data):
    if not m.user.PostMessageW(window, message, param, data):
        raise c.WinError(c.get_last_error())


def key(window, code):
    scan = m.user.MapVirtualKeyW(code, 0)
    send(window, 0x100, code, (scan << 16) | 1)
    time.sleep(.08)
    send(window, 0x101, code, (scan << 16) | (3 << 30) | 1)
    time.sleep(.16)


def gesture(window, start, end=None):
    width, height = m.dimensions(window)
    scale = min(width / 1280, height / 720)

    def packed(x, y):
        return round(x * scale + (width - 1280 * scale) / 2) | (round(y * scale + (height - 720 * scale) / 2) << 16)

    send(window, 0x200, 0, packed(*start))
    send(window, 0x201, 1, packed(*start))
    end = end or start
    for i in range(1, 9):
        x, y = (a + (b-a)*i/8 for a, b in zip(start, end))
        send(window, 0x200, 1, packed(x, y))
        time.sleep(.012)
    send(window, 0x202, 0, packed(*end))
    time.sleep(.25)


def board_point(x, y):
    scale = min(878 / 720, 462 / 352)
    return round(32 + (x - 40) * scale), round(110 + (y - 106) * scale)


def assert_clean_log(log):
    normalized = log.lower()
    retry_warning = "falha temporaria ao salvar o recorde; novas tentativas agendadas."
    retry_success = "recorde salvo apos nova tentativa."
    if retry_warning in normalized:
        assert retry_success in normalized, log
        normalized = normalized.replace(retry_warning, "").replace(retry_success, "")
    assert not any(k in normalized for k in ("falha", "indisponivel", "silencio")), log


def run(executable, name, run_id, size, work, writer, guides_off=False):
    style = "borderless" if name == "work-borderless" else "framed"
    with tempfile.TemporaryDirectory(prefix="wide-record-") as profile:
        arguments = [str(executable)] if name == "default-work" else [
            str(executable), style, *map(str, size)
        ]
        proc = subprocess.Popen(arguments,
                                cwd=executable.parent, creationflags=subprocess.CREATE_NO_WINDOW,
                                env=dict(os.environ, LOCALAPPDATA=profile), stderr=subprocess.PIPE)
        handle = m.kernel.OpenProcess(0x0410, False, proc.pid)
        try:
            window = m.find_window(proc)
            time.sleep(.8)
            frame = m.window_frame(window)
            assert m.dimensions(window) == size, (name, frame, m.dimensions(window), size)
            if name.startswith("work-") or name == "default-work":
                assert frame == work, (name, frame, work)
            def sample(stage):
                mem = m.Memory()
                mem.cb = c.sizeof(mem)
                if not m.psapi.GetProcessMemoryInfo(handle, c.byref(mem), mem.cb):
                    raise c.WinError()
                writer.writerow([name, run_id, proc.pid, *size, stage, *m.dimensions(window),
                                 int(bool(m.user.IsIconic(window))), mem.working_set, mem.peak, mem.private_bytes])
                if mem.peak >= 100_000_000:
                    raise AssertionError(f"Pico de memoria excedeu o limite: {mem.peak} bytes em {stage}")
                return mem.peak
            peak = sample("menu")
            gesture(window, (640, 315))
            if guides_off:
                key(window, ord("G"))
            time.sleep(2)
            sample("campanha")
            gesture(window, (235, 675), board_point(290, 330))
            key(window, 81)
            sample("espelho_fase1")
            record = Path(profile) / "BancadaDeOtica" / "recorde.txt"

            def wait_for_record(score):
                deadline = time.monotonic() + 10
                while time.monotonic() < deadline:
                    try:
                        if record.read_text().strip() == str(score):
                            return
                    except (FileNotFoundError, PermissionError):
                        # O gravador pode estar substituindo o arquivo neste instante.
                        pass
                    time.sleep(.05)
                raise AssertionError(f"Recorde de {score} pontos nao foi salvo apos o teste")

            gesture(window, (1097, 670))
            wait_for_record(175)
            gesture(window, (640, 445))
            gesture(window, (235, 675), board_point(255, 330))
            key(window, 81)
            gesture(window, (660, 675), board_point(390, 195))
            sample("espelhos_fase2")
            gesture(window, (1097, 670))
            wait_for_record(350)
            sample("campanha_350")
            gesture(window, (640, 445))
            gesture(window, (235, 675), board_point(380, 280))
            sample("lente_fase3")
            gesture(window, (1097, 670))
            wait_for_record(525)
            sample("campanha_525")
            gesture(window, (640, 445))
            gesture(window, (235, 675), board_point(355, 280))
            sample("lente_fase4")
            gesture(window, (1097, 670))
            wait_for_record(700)
            peak = max(peak, sample("campanha_700"))
            key(window, ord("M"))
            key(window, ord("M"))
            key(window, 120)
            gesture(window, board_point(85, 320), board_point(145, 290))
            sample("emissor_arrastado")
            gesture(window, (1185, 179))
            gesture(window, (542, 631))
            gesture(window, (690, 631))
            peak = max(peak, sample("sandbox_15_raios_lentes"))
            key(window, 120)
            m.user.ShowWindow(window, 6)
            time.sleep(.45)
            assert m.user.IsIconic(window)
            sample("minimizada")
            m.user.ShowWindow(window, 9)
            time.sleep(.65)
            assert not m.user.IsIconic(window) and m.window_frame(window) == frame
            assert m.dimensions(window) == size
            peak = max(peak, sample("restaurada"))
            send(window, 0x10, 0, 0)
            assert proc.wait(timeout=6) == 0
            log = proc.stderr.read().decode(errors="replace")
            assert "resize_ack" not in log and "sandbox_exit emitter=" in log and "emitter=85,320" not in log, log
            assert_clean_log(log)
            restarted = subprocess.Popen(arguments, cwd=executable.parent,
                                         creationflags=subprocess.CREATE_NO_WINDOW,
                                         env=dict(os.environ, LOCALAPPDATA=profile), stderr=subprocess.PIPE)
            try:
                restarted_window = m.find_window(restarted)
                send(restarted_window, 0x10, 0, 0)
                assert restarted.wait(timeout=6) == 0
                restart_log = restarted.stderr.read().decode(errors="replace")
                assert "record_loaded=700" in restart_log, restart_log
                assert_clean_log(restart_log)
            finally:
                if restarted.poll() is None:
                    restarted.terminate()
                    restarted.wait()
            (OUT / f"{name}-{run_id}.log").write_text(log + restart_log)
            print(f"pico observado: {peak} bytes; recorde apos reinicio: 700; limite: 100000000 bytes", flush=True)
            return frame
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait()
            m.kernel.CloseHandle(handle)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", nargs="?", type=Path, default=OUT / "BancadaDeOtica.exe")
    parser.add_argument("--config", choices=("960", "1280", "1600", "work-framed",
                                               "work-borderless", "default-work"))
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--output", type=Path, default=OUT / "medicoes.csv")
    parser.add_argument("--guides-off", action="store_true", help="Desliga os guias com G na primeira fase.")
    args = parser.parse_args()
    if args.runs < 1:
        parser.error("--runs deve ser pelo menos 1")
    executable = args.executable.resolve(strict=True)
    args.output = args.output.resolve()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    OUT.mkdir(parents=True, exist_ok=True)
    rect = w.RECT()
    assert m.user.SystemParametersInfoW(48, 0, c.byref(rect), 0)
    work = (rect.left, rect.top, rect.right, rect.bottom)
    ww, wh = rect.right-rect.left, rect.bottom-rect.top
    framed_size = framed_client_size(ww, wh)
    choices = {"960": (960,540), "1280": (1280,720), "1600": (1600,900),
               "work-framed": framed_size, "work-borderless": (ww, wh),
               "default-work": framed_size}
    all_names = ["960", "1280", "1600", "work-framed", "work-borderless", "default-work"]
    names = [args.config] if args.config else all_names
    with args.output.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(("config","execucao","pid","largura_criada","altura_criada","etapa","largura_cliente","altura_cliente","minimizada","working_set","pico_working_set","private_bytes"))
        for n in range(args.runs):
            for name in names[n:]+names[:n]:
                frame = run(executable, name, n+1, choices[name], work, writer, args.guides_off)
                print(name, n+1, choices[name], frame, flush=True)
                f.flush()
    (OUT / "geometria.json").write_text(json.dumps({"work":work,"sizes":choices},indent=2))


if __name__ == "__main__":
    main()


