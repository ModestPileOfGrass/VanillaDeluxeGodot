#!/usr/bin/env python3
"""Tries a finished package the way a stranger would: other folder, empty user folder, no developer tools.

Usage: try_out.py ZIP_OR_FOLDER --rom FILE --work FOLDER (--runner COMMAND | --headless) [--only NAMES]
  --work FOLDER      scratch folder. The game is unpacked to a path with spaces and other letters inside it
  --runner COMMAND   put before the game for runs with a picture, for example a program that uses a hidden desktop.
  --headless         no pictures: tests that need one do not count then
Tests: first (choose the ROM, enter 1-1, move, close), again (starts without asking, the save is there), save (a used save
stays the same), sound, keys (F11, F8), minigame, deluxe (a coin and a block change), bare (no graphics
libraries), beside (a ROM beside the program),
opengl (the older renderer), memory (one minute in 1-1), crash (the game's process is ended: message and crash note), kill
(the program is ended by force: no process stays), quick (closed during the start), broken (no core process, folder without write access). Prints size, start time and memory. Needs the ROM of the player.
"""
import argparse
import ctypes as C
import ctypes.wintypes as W
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
EXE = "Vanilla Deluxe.exe"
k = C.WinDLL("kernel32", use_last_error=True)
k.OpenProcess.restype = W.HANDLE
k.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
k.CloseHandle.argtypes = k.TerminateProcess.argtypes = None


class ENTRY(C.Structure):
    _fields_ = [("size", W.DWORD), ("usage", W.DWORD), ("pid", W.DWORD), ("heap", C.c_size_t), ("module", W.DWORD),
                ("threads", W.DWORD), ("parent", W.DWORD), ("priority", W.LONG), ("flags", W.DWORD), ("exe", W.WCHAR * 260)]


class MEMORY(C.Structure):
    _fields_ = [("cb", W.DWORD), ("faults", W.DWORD)] + [(n, C.c_size_t) for n in ("peak", "now", "a", "b", "c", "d", "pagefile", "peak_pagefile")]


def processes(folder):
    """{pid: (program name, memory in MB)} of the programs that run from this folder."""
    k.CreateToolhelp32Snapshot.restype = W.HANDLE
    snap, e, out = W.HANDLE(k.CreateToolhelp32Snapshot(2, 0)), ENTRY(), {}
    e.size = C.sizeof(e)
    more = k.Process32FirstW(snap, C.byref(e))
    while more:
        if e.exe.lower() in (EXE.lower(), "nsmb_core.exe"):
            h = W.HANDLE(k.OpenProcess(0x1000, False, e.pid))
            if h.value:
                name, n = C.create_unicode_buffer(1024), W.DWORD(1024)
                k.QueryFullProcessImageNameW(h, 0, name, C.byref(n))
                m = MEMORY(cb=C.sizeof(MEMORY))
                k.K32GetProcessMemoryInfo(h, C.byref(m), C.sizeof(m))
                if name.value.lower().startswith(str(folder).lower()):
                    out[e.pid] = (e.exe, m.pagefile >> 20, m.now >> 20)
                k.CloseHandle(h)
        more = k.Process32NextW(snap, C.byref(e))
    k.CloseHandle(snap)
    return out


def end_process(pid):
    h = W.HANDLE(k.OpenProcess(1, False, pid))
    k.TerminateProcess(h, 1)
    k.CloseHandle(h)


# ---------------------------------------------------------------- the DS save, see scripts/ui/data/save_vault.gd
FILES = (2, 7, 12)      # block numbers of the three files


def checksum(data):
    s = sum(b"Mario2d\0")
    for v in data:
        s = (s << 1 & 0xfffe | s >> 15 & 1) ^ v
    return s & 0xffff


def read_block(save, number, size):
    for half in (0, 0x1000):
        at = half + number * 0x80
        if save[at + 2:at + 10] == b"Mario2d\0" and struct.unpack_from("<H", save, at)[0] == checksum(save[at + 10:at + 10 + size]):
            return bytes(save[at + 10:at + 10 + size])
    return None


def write_block(save, number, data):
    for half in (0, 0x1000):
        at = half + number * 0x80
        save[at:at + 10 + len(data)] = struct.pack("<H", checksum(data)) + b"Mario2d\0" + data


class Try:
    def __init__(self, o):
        self.o, self.problems = o, []
        self.base = o.work.resolve() / "Spiel für Öl & 日本"
        shutil.rmtree(self.base, ignore_errors=True)
        self.home, self.game, self.out = self.base / "Zuhause", self.base / "das Spiel", self.base / "out"
        self.user = self.home / "AppData" / "Roaming" / "VanillaDeluxe"
        self.out.mkdir(parents=True)
        (self.home / "AppData" / "Roaming").mkdir(parents=True)
        (self.home / "Temp").mkdir()
        if o.package.suffix == ".zip":
            zipfile.ZipFile(o.package).extractall(self.base / "unpacked")
            next((self.base / "unpacked").iterdir()).rename(self.game)
        else:
            shutil.copytree(o.package, self.game)
        shutil.copyfile(HERE / "tests" / "robot.gd", self.base / "robot.gd")
        self.robot = '[autoload]\n\nRobot="*%s"\n' % (self.base / "robot.gd").as_posix()
        (self.game / "override.cfg").write_text(self.robot, encoding="utf-8")
        self.rom = self.base / "mein Spiel é.nds"
        shutil.copyfile(o.rom, self.rom)

    def environment(self, robot, **more):
        """What a program sees on a PC without any developer tool."""
        root = os.environ["SystemRoot"]
        return dict(SystemRoot=root, windir=root, SystemDrive=os.environ["SystemDrive"], PATH=rf"{root}\System32;{root}", TEMP=str(self.home / "Temp"),
                    TMP=str(self.home / "Temp"), USERPROFILE=str(self.home), APPDATA=str(self.home / "AppData" / "Roaming"),
                    LOCALAPPDATA=str(self.home / "AppData" / "Local"), USERNAME="Åsa Muster", COMPUTERNAME="MUSTER-PC",
                    NUMBER_OF_PROCESSORS=os.environ.get("NUMBER_OF_PROCESSORS", "4"), ComSpec=rf"{root}\System32\cmd.exe",
                    VD_ROBOT=robot, VD_ROBOT_ROM=str(self.rom), VD_ROBOT_OUT=str(self.out), VD_MUTE="1", VD_NO_USB="1",
                    SDL_JOYSTICK_HIDAPI="0", **more)

    def run(self, robot, picture=True, watch=None, timeout=240, more=(), kills=False):
        """Runs the game with a robot plan. watch(self, processes) is called about 5 times per second."""
        (self.out / "robot.log").unlink(missing_ok=True)
        cmd = [str(self.game / EXE), "--audio-driver", "Dummy", *more]
        env = self.environment(robot)
        if "sound" in robot:
            del env["VD_MUTE"]      # the silent driver of the engine is still in place
        if not picture or self.o.headless:
            cmd.append("--headless")
        else:
            cmd = [*self.o.runner.split(), "--timeout", str(timeout), "--", *cmd]
        p = subprocess.Popen(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x08004000, cwd=self.home)
        text = []
        reader = threading.Thread(target=lambda: text.append(p.stdout.read().decode("utf-8", "replace")), daemon=True)
        reader.start()
        most, end = {}, time.time() + timeout + (1500 if picture else 0)      # a hidden desktop has a queue
        while p.poll() is None and time.time() < end:
            now = processes(self.base)
            for exe, memory, held in now.values():
                most[exe] = max(most.get(exe, (0, 0)), (memory, held))
            if watch:
                watch(self, now)
            time.sleep(0.2)
        if p.poll() is None:
            for pid in processes(self.base):
                end_process(pid)
            p.kill()
            self.bad("the game did not end in time")
        time.sleep(1.0)
        left = processes(self.base)
        for pid in left:
            self.bad(f"process {left[pid][0]} is still there after the end")
            end_process(pid)
        reader.join(2)
        self.text = "".join(text)
        told = re.findall(r"^\[hidden\].* exit (\d+)", self.text, re.M)     # the runner's own code is only the last byte
        code = (int(told[-1]) if told else p.returncode or 0) & 0xffffffff
        if "TIMED OUT" in self.text:
            self.bad("the program did not end by itself")
        elif code and not kills:      # The game's own log may still say that all went well
            self.bad(f"the program {'crashed at its end' if code >= 0x80000000 else 'ended with an error'}, code {code:08X}")
        log = self.out / "robot.log"
        self.log = log.read_text(encoding="utf-8", errors="replace") if log.exists() else ""
        return self.log, most

    def bad(self, text):
        print("  PROBLEM:", text, flush=True)
        self.problems.append(text)

    def want(self, ok, text):
        if ok:
            print("  ok:", text, flush=True)
        else:
            self.bad("not true: " + text)

    # ------------------------------------------------------------ tests
    def first(self):
        log, most = self.run("rom level move close")
        print("   " + log.strip().replace("\n", "\n   "))
        self.want("FAILED" not in log and "closing" in log, "the ROM was taken, 1-1 was entered, Mario moved")
        self.want("renderer: vulkan, forward_plus" in (self.user / "reports" / "log.txt").read_text(encoding="utf-8"), "the Forward+ renderer with Vulkan is used")
        for exe, (memory, held) in most.items():
            print(f"  memory: {exe} {memory} MB used, {held} MB of it in RAM at that moment")
        self.want((self.user / "rom" / "nsmb.nds").exists(), "the ROM is remembered")
        saves = [p for p in self.user.rglob("*") if p.is_file() and "sav" in p.name]
        self.want(saves, "a save exists: " + ", ".join(p.relative_to(self.user).as_posix() for p in saves))
        report = (self.user / "reports" / "log.txt").read_text(encoding="utf-8")
        print("   log: " + report.strip().replace("\n", "\n        "))
        self.want("closed normally" in report and not (self.user / "reports" / "running.txt").exists(), "closed normally")
        self.want("ERROR" not in report, "no error in the log")

    def again(self):
        log, _ = self.run("level close")
        self.want("FAILED" not in log and "closing" in log, "started without asking for the ROM, 1-1 was entered")
        self.want("game did not start" not in (self.user / "reports" / "log.txt").read_text(encoding="utf-8"), "the save was accepted")

    def save(self):
        """A used save with known contents must be the same after every start, also when the game was played."""
        path = next((p for p in (self.user / "saves" / "vanilla" / "nsmb.sav", self.user / "core" / "save.bin") if p.exists()), None)
        if not path:
            return self.bad("there is no save to begin with")
        good, whole = path.read_bytes(), bytearray(path.read_bytes())
        self.want(len(whole) == 8192, f"{path.name} has the size of a DS save")
        for number, block in enumerate(FILES):
            data = bytearray(read_block(whole, block, 584) or bytes(584))
            struct.pack_into("<IIIIII", data, 0, 0x30303037, struct.unpack_from("<I", data, 4)[0] | 1, struct.unpack_from("<I", data, 8)[0],
                             37 + number, 81 + number, 123450 + number)      # version, used, flags, lives, coins, score
            write_block(whole, block, data)
        wanted = [read_block(whole, b, 584) for b in FILES]
        for p in path.parent.glob(path.name + "*"):
            p.unlink()
        path.write_bytes(whole)
        for robot in ("wait=5 close", "level close", "level move close", "wait=5 close"):
            log, _ = self.run(robot, picture=False)
            found = path.read_bytes() if path.exists() else b""
            same = [read_block(found, b, 584) == w for b, w in zip(FILES, wanted)]
            told = ["not readable" if (d := read_block(found, b, 584)) is None else "lives %d coins %d score %d" % struct.unpack_from("<III", d, 12) for b in FILES]
            self.want(all(same) and "FAILED" not in log, f'the used save is unchanged after "{robot}": ' + ", ".join(told))
        path.write_bytes(good)

    def sound(self):
        log, _ = self.run("level sound close", picture=False)
        found = re.findall(r"loudest.*", log)
        self.want(found and "FAILED" not in log, "the music of 1-1 is played: " + (found or ["nothing"])[0])

    def keys(self):
        log, _ = self.run("online level keys close")
        self.want("FAILED" not in log and "closing" in log, "F11 and F8 work: " + " / ".join(re.findall(r"(?:F11|F8): .*", log)))
        self.want(re.search(r"online: [2-9] servers", log), "the settings for playing between two homes are in the package")
        self.want("ERROR" not in (self.user / "reports" / "log.txt").read_text(encoding="utf-8"), "no error in the log")

    def minigame(self):
        log, _ = self.run("minigame close")
        print("   " + log.strip().replace("\n", "\n   "))
        self.want("FAILED" not in log and re.search("game: scene (minigame|other)", log), "a minigame starts")  # see mini_game.png

    def beside(self):
        """Only for --start simple: a ROM beside the program is taken without a question."""
        away = self.base / "other user"
        self.user.rename(away)
        shutil.copyfile(self.rom, self.game / "x.nds")
        log, _ = self.run("level close", picture=False)
        self.want("level: scene level" in log, "a ROM beside the program is taken")
        (self.game / "x.nds").unlink()
        shutil.rmtree(self.user)
        away.rename(self.user)

    def opengl(self):
        log, _ = self.run("level move close", more=("--rendering-driver", "opengl3"))
        report = (self.user / "reports" / "log.txt").read_text(encoding="utf-8")
        print("   " + log.strip().replace("\n", "\n   ") + "\n   log: " + (re.findall(r"graphics: .*", report) or ["no graphics line"])[0])
        for line in [x for x in report.splitlines() if "ERROR" in x or "stopped" in x or "answer" in x][:8]:
            print("   log: " + line.strip())
        self.want("FAILED" not in log and "closing" in log, "plays with the OpenGL renderer")
        self.want("ERROR" not in report, "no error in the log")

    def memory(self):
        """One minute in 1-1. The numbers must not grow all the time."""
        rows, sizes = [], []

        def write_down(_, now):
            if now and (not rows or time.time() - rows[-1] >= 10):
                rows.append(time.time())
                sizes.append(sum(used for _, used, _ in now.values()))
                print(f"   {rows[-1] - rows[0]:4.0f} s  " + "  ".join(f"{exe} {used} MB" for exe, used, _ in now.values()), flush=True)
        log, _ = self.run("level wait=60 close", watch=write_down)
        print("   " + log.strip().replace("\n", "\n   "))
        half = sizes[len(sizes) // 2:]
        self.want(len(half) > 2 and max(half) - min(half) < 200, f"the memory stays the same in the second half (between {min(half, default=0)} and {max(half, default=0)} MB)")
        self.want(sizes and max(sizes) < 3500, f"less than 3500 MB are used ({max(sizes, default=0)} MB)")

    def crash(self):
        def end_core(_, now):
            if "ready to die" in ((self.out / "robot.log").read_text(errors="replace") if (self.out / "robot.log").exists() else ""):
                for pid, (exe, *_) in now.items():
                    if exe == "nsmb_core.exe":
                        end_process(pid)
        log, _ = self.run("level die close", watch=end_core)
        self.want("message:" in log, "a message is shown: " + (re.findall(r"message: (.*)", log) or ["none"])[0])
        self.note("the crash note")

    def note(self, what):
        notes = sorted((self.user / "reports").glob("crash-*.txt"))
        self.want(notes, f"{what} was written")
        if notes:
            text = notes[-1].read_text(encoding="utf-8")
            print("   | " + "\n   | ".join(text.splitlines()[:14]))
            for word in ("Åsa", "Muster", "MUSTER", "Zuhause", "das Spiel", "Users\\", "Users/"):
                self.want(word not in text, f"{what} does not hold {word!r}")

    def kill(self):
        for p in (self.user / "reports").glob("crash-*.txt"):
            p.unlink()

        def end_game(_, now):
            names = {exe: pid for pid, (exe, *_) in now.items()}
            if "game runs" in ((self.out / "robot.log").read_text(errors="replace") if (self.out / "robot.log").exists() else "") and len(names) == 2:
                end_process(names[EXE])
        self.run("level wait=20 close", picture=False, watch=end_game, kills=True)  # run() reports a process that stays
        self.run("close", picture=False)
        self.note("the note about a session that did not close")

    def bare(self):
        """Without the two graphics libraries: the game plays, only the low delay modes are missing."""
        away = self.base / "graphics"
        away.mkdir()
        names = [n for n in ("nsmb_gfx.windows.x86_64.dll", "nsmb_vk_layer.dll") if (self.game / n).exists()]
        self.want(len(names) == 2, "both graphics libraries are in the package")
        for n in names:
            (self.game / n).rename(away / n)
        log, _ = self.run("level move close")
        self.want("FAILED" not in log and "closing" in log, "plays without the graphics libraries")
        for n in names:
            (away / n).rename(self.game / n)

    def deluxe(self):
        """In Deluxe a collected coin and a hit block must look different afterwards."""
        log, _ = self.run("deluxe close", timeout=600)
        print("   " + log.strip().replace("\n", "\n   "))
        self.want("FAILED" not in log and "closing" in log, "coins and blocks change in Deluxe")

    def quick(self):
        """Closed while it still starts: the program must end every time."""
        slow = 0
        for i in range(8):
            before = len(self.problems)
            self.run(f"wait={i * 0.25} close", picture=False, timeout=40)
            slow += len(self.problems) > before
        self.want(not slow, f"closing during the start ends the program ({slow} of 8 times it stayed)")

    def broken(self):
        core, away = self.game / "nsmb_core.exe", self.base / "away.exe"
        core.rename(away)
        self.run("wait=6 close", picture=False)
        report = (self.user / "reports" / "log.txt").read_text(encoding="utf-8")
        self.want("nsmb_core.exe: MISSING" in report and "closed normally" in report, "without nsmb_core.exe the game says so and closes")
        away.rename(core)
        # A game folder without write access, like C:\Program Files
        subprocess.run(["icacls", str(self.game), "/deny", "*S-1-1-0:(OI)(CI)(WD,AD)"], capture_output=True, creationflags=0x08000000)
        try:
            log, _ = self.run("level close", picture=False)
            self.want("level: scene level" in log, "works in a folder without write access")
        finally:
            subprocess.run(["icacls", str(self.game), "/remove:d", "*S-1-1-0"], capture_output=True, creationflags=0x08000000)


PARTS = ("first", "again", "save", "sound", "keys", "minigame", "deluxe", "bare", "beside", "opengl", "memory", "crash", "kill", "quick", "broken")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("package", type=Path)
    p.add_argument("--rom", type=Path, required=True)
    p.add_argument("--work", type=Path, required=True)
    p.add_argument("--runner", default="")
    p.add_argument("--only")
    p.add_argument("--headless", action="store_true")
    o = p.parse_args()
    unknown = set((o.only or "first").split(",")) - set(PARTS)
    if unknown:
        p.error("There is no part called " + ", ".join(sorted(unknown)))
    if not o.runner and not o.headless:
        p.error("Give --runner COMMAND for tests with a picture, or --headless for tests without one. The game's window is never opened on your screen.")
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    if o.package.suffix == ".zip":
        print(f"zip: {o.package.stat().st_size / 1e6:.1f} MB")
    t = Try(o)
    files = [f for f in t.game.rglob("*") if f.is_file()]
    print(f"folder: {sum(f.stat().st_size for f in files) / 1e6:.1f} MB")
    for name in PARTS:
        if not o.only or name in o.only.split(",") or name == "first":
            print(name + ":", flush=True)
            getattr(t, name)()
    print("FAILED, %d problems" % len(t.problems) if t.problems else "OK")
    sys.exit(bool(t.problems))


if __name__ == "__main__":
    main()
