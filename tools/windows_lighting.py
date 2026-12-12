"""Windows 11 local build helper for the lighting branch."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path("D:/SMRecomp")
SOURCE = ROOT / "source"
BUILD = ROOT / "build"
URL = "https://github.com/BaconBaps/supermetroid.git"
MSYS = Path("C:/msys64")
SHA256 = "12b77c4bc9c1832cee8881244659065ee1d84c70c3d29e6eaf92e6798cc2ca72"


def run(*args, cwd=ROOT):
    subprocess.run(list(map(str, args)), cwd=cwd, check=True)


def valid_rom(data, digest=SHA256):
    if len(data) == 3145728 + 512:
        data = data[512:]
    return len(data) == 3145728 and hashlib.sha256(data).hexdigest() == digest


def choose_rom():
    import tkinter as tk
    from tkinter import filedialog
    window = tk.Tk()
    window.withdraw()
    name = filedialog.askopenfilename(
        title="Select your original Super Metroid (Japan, USA) ROM",
        filetypes=[("SNES ROM", "*.sfc *.smc")])
    window.destroy()
    if not name:
        sys.exit("Selection cancelled.")
    rom = Path(name)
    if rom.stat().st_size > 3146240 or not valid_rom(rom.read_bytes()):
        sys.exit("ROM mismatch. Choose the unmodified Japan/USA release, extracted from any ZIP.")
    return rom


def setup():
    os.environ["PATH"] = str(MSYS / "ucrt64/bin") + os.pathsep + os.environ["PATH"]
    missing = [pkg for cmd, pkg in (("git", "Git.Git"), ("cmake", "Kitware.CMake"),
                                     ("ninja", "Ninja-build.Ninja")) if not shutil.which(cmd)]
    bash = MSYS / "usr/bin/bash.exe"
    if not bash.exists():
        missing.append("MSYS2.MSYS2")
    if missing:
        print("Missing tools:", ", ".join(missing))
        if input("Install with WinGet using default locations? [y/N] ").lower() != "y":
            sys.exit("Install the tools above and retry.")
        for package in missing:
            run("winget", "install", "--exact", "--id", package, "--source", "winget")
        sys.exit("Tools installed. Close this window and double-click Build-Windows.bat again.")
    if not all((MSYS / "ucrt64/bin" / (name + ".exe")).exists()
               for name in ("gcc", "g++", "cargo", "rustc")):
        if input("Install MSYS2 UCRT64 GCC and Rust with pacman? [y/N] ").lower() != "y":
            sys.exit("Compiler setup cancelled.")
        run(bash, "-lc", "pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-rust")


def main():
    ROOT.mkdir(exist_ok=True)
    rom = choose_rom()
    setup()
    if not SOURCE.exists():
        run("git", "clone", "--branch", "main", URL, SOURCE)
    if not (SOURCE / ".git").is_dir() or subprocess.check_output(
            ["git", "remote", "get-url", "origin"], cwd=SOURCE, text=True).strip() != URL:
        sys.exit(f"Unexpected source folder at {SOURCE}. Move it aside and retry.")
    branch = subprocess.check_output(["git", "branch", "--show-current"], cwd=SOURCE, text=True).strip()
    dirty = subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=no"], cwd=SOURCE)
    if branch != "main" or dirty:
        sys.exit(f"Local changes or a different branch in {SOURCE}. Update manually before rebuilding.")
    run("git", "pull", "--ff-only", "origin", "main", cwd=SOURCE)
    run("git", "submodule", "update", "--init", "--recursive", cwd=SOURCE)
    run(sys.executable, "snesrecomp/tools/build_game.py", "--title", ".", "--rom", rom,
        "--build-dir", BUILD, "--cache", ROOT / "cache", "--profile", "release", cwd=SOURCE)
    exe = BUILD / "SuperMetroidSNESRecomp.exe"
    print("Built", exe, flush=True)
    run(exe, cwd=BUILD)


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
