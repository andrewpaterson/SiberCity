#!/usr/bin/env python3
"""Build SiberCity on Windows (Release x64), with Visual Studio 2019.

  python SiberCityWindows.py                  build
  python SiberCityWindows.py run [-- ARGS]    build, then run it with these arguments
  python SiberCityWindows.py start [-- ARGS]  run it without building

The build is SiberCity/x64/Release/SiberCity.exe and it runs from SiberCity/SiberCity.
JOBS sets how many projects build at once (default: 4, each of which compiles on every core).
SiberCityWindowsPackage.py builds it and packs it for another computer.
"""

import argparse
import os
import subprocess
import sys

NAME = "SiberCity"
REPO = os.path.dirname(os.path.abspath(__file__))
SOLUTION = os.path.join(REPO, "SiberCity", NAME + ".sln")
EXECUTABLE = os.path.join(REPO, "SiberCity", "x64", "Release", NAME + ".exe")
RUN_FOLDER = os.path.join(REPO, "SiberCity", NAME)
VISUAL_STUDIO = "[16.0,17.0)"    # 2019's, which has the projects' toolset (v142).


def find_visual_studio():
    """Its folder, whichever edition it is."""
    finder = os.path.join(os.environ.get("ProgramFiles(x86)", ""), "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if not os.path.isfile(finder):
        sys.exit("Visual Studio 2019 isn't installed, or this isn't Windows (SiberCityLinux.py builds on Linux).")
    found = subprocess.run([finder, "-latest", "-products", "*", "-version", VISUAL_STUDIO, "-property", "installationPath",
                            "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64"], check=True, capture_output=True, text=True)
    if not found.stdout.strip():
        sys.exit("Visual Studio 2019 with its C++ tools isn't installed.")
    return found.stdout.splitlines()[0].strip()


def build():
    msbuild = os.path.join(find_visual_studio(), "MSBuild", "Current", "Bin", "MSBuild.exe")
    command = [msbuild, SOLUTION, "/p:Configuration=Release", "/p:Platform=MSVC-x64", "/m:" + os.environ.get("JOBS", "4"),
               "/nr:false", "/nologo", "/v:m"]
    print("+ " + " ".join(command), flush=True)
    result = subprocess.run(command)
    if result.returncode != 0:
        sys.exit(result.returncode)


def start(arguments):
    if not os.path.isfile(EXECUTABLE):
        sys.exit(f"{EXECUTABLE} isn't built: run 'python SiberCityWindows.py' first.")
    print(f"+ cd {RUN_FOLDER} && {EXECUTABLE} {' '.join(arguments)}", flush=True)
    sys.exit(subprocess.run([EXECUTABLE] + arguments, cwd=RUN_FOLDER).returncode)


def main():
    parser = argparse.ArgumentParser(description=f"Build {NAME} on Windows (Release x64).",
                                     epilog="Arguments after -- are passed to the program.")
    parser.add_argument("command", nargs="?", default="build", choices=["build", "run", "start"])
    parser.add_argument("arguments", nargs=argparse.REMAINDER)
    options = parser.parse_args()
    arguments = options.arguments[1:] if options.arguments[:1] == ["--"] else options.arguments

    if options.command != "start":
        build()
    if options.command != "build":
        start(arguments)


if __name__ == "__main__":
    main()
