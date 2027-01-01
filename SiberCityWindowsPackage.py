#!/usr/bin/env python3
"""Build SiberCity on Windows and pack it in a zip that runs on another Windows computer, with nothing to install there.

  python SiberCityWindowsPackage.py           build, then write ../build/SiberCityWindows/SiberCity-Windows.zip
  python SiberCityWindowsPackage.py FILE.zip  build, then write that

The program finds its pictures, font and input files by where they are from the folder it runs in, so they're in the zip as they are
in the repositories.  "Play SiberCity.cmd" starts it there, as a screen saver (--screensaver).
"""

import argparse
import glob
import os
import subprocess
import sys
import zipfile

import SiberCityWindows

REPO = SiberCityWindows.REPO
COMMON = os.path.normpath(os.path.join(REPO, "..", "CommonLibraries"))
PACKAGE = "SiberCity-Windows"
DEFAULT = os.path.normpath(os.path.join(REPO, "..", "build", "SiberCityWindows", PACKAGE + ".zip"))
RUN_FOLDER = "SiberCity/SiberCity/SiberCity"     # In the package, where the program is too.
REPOSITORY_FILES = [                             # The repository, its folder in the package, and what's taken of it.
    (REPO, "SiberCity", ["Pictures", "SiberCity/SiberCity/Resources"]),
    (COMMON, "CommonLibraries", ["Libraries/WinInputLib/xml", "Libraries/InputLib/xml"]),   # The first includes the second.
    (REPO, "", ["LICENSE", "COPYING"]),
]

LAUNCHER = """@echo off
rem It begins with the screen saver on: press S to stop it, or take --screensaver out of the line below.
start "" /D "%~dp0{folder}" "%~dp0{folder}\\SiberCity.exe" --screensaver %*
"""

README = """SiberCity for Windows 10 or 11, 64-bit. Nothing needs installing.

Copy this whole folder anywhere that can be written to, and double-click "Play SiberCity.cmd".
Keep the folders as they are: the program finds its pictures, font and input files by where they are beside it.
It needs a processor with AVX2 (most since about 2013 to 2015).

It begins as a screen saver, going somewhere else in the city each minute.  Press S to stop it, and H for the other keys.

Built from SiberCity {city} and CommonLibraries {common}.
"""


def git(repo, *arguments):
    return subprocess.run(["git", "-C", repo] + list(arguments), check=True, capture_output=True, encoding="utf-8").stdout


def repository_files(repo, path):
    """What git has or would take, and not what's been deleted, nor what's made and ignored."""
    names = git(repo, "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", path).split("\0")
    return sorted({name for name in names if name and os.path.isfile(os.path.join(repo, name))})


def runtime_files():
    """Those of the Visual C++ runtime's DLLs that the program asks for."""
    redist = os.path.join(SiberCityWindows.find_visual_studio(), "VC", "Redist", "MSVC")
    with open(SiberCityWindows.EXECUTABLE, "rb") as file:
        program = file.read().lower()
    files = {}
    for path in sorted(glob.glob(os.path.join(glob.escape(redist), "14.*", "x64", "Microsoft.VC142.*", "*.dll"))):
        name = os.path.basename(path)
        if b"\0" + name.lower().encode() + b"\0" in program:
            files[name] = path      # The newest's, which comes last.
    if "vcruntime140.dll" not in files:
        sys.exit(f"The Visual C++ runtime's DLLs aren't in {redist}.")
    return files


def write_text(package, name, text):
    package.writestr(f"{PACKAGE}/{name}", text.replace("\n", "\r\n"), zipfile.ZIP_DEFLATED)


def pack(destination):
    os.makedirs(os.path.dirname(destination), exist_ok=True)
    part = destination + ".part"        # So that a zip that's there is a whole one.
    with zipfile.ZipFile(part, "w", zipfile.ZIP_DEFLATED, strict_timestamps=False) as package:    # Some files are dated 1970.
        for repo, folder, paths in REPOSITORY_FILES:
            for path in paths:
                files = repository_files(repo, path)
                if not files:
                    sys.exit(f"There's no {path} in {repo}.")
                for name in files:
                    package.write(os.path.join(repo, name), "/".join(filter(None, [PACKAGE, folder, name])))
        package.write(SiberCityWindows.EXECUTABLE, f"{PACKAGE}/{RUN_FOLDER}/SiberCity.exe")
        for name, path in runtime_files().items():
            package.write(path, f"{PACKAGE}/{RUN_FOLDER}/{name}")
        write_text(package, "Play SiberCity.cmd", LAUNCHER.format(folder=RUN_FOLDER.replace("/", "\\")))
        write_text(package, "README.txt", README.format(city=git(REPO, "describe", "--always", "--dirty").strip(),
                                                        common=git(COMMON, "describe", "--always", "--dirty").strip()))
        count = len(package.namelist())
    os.replace(part, destination)
    print(f"{destination}: {count} files, {os.path.getsize(destination) / 1e6:.0f} MB")


def main():
    parser = argparse.ArgumentParser(description="Build SiberCity on Windows and pack it for another computer.")
    parser.add_argument("zip", nargs="?", default=DEFAULT, help="the file to write (default: %(default)s)")
    options = parser.parse_args()
    SiberCityWindows.build()
    pack(os.path.abspath(options.zip))


if __name__ == "__main__":
    main()
