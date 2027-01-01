#!/usr/bin/env python3
"""Builds TestSiberCityLib for Windows on Linux, with Microsoft's compiler under Wine (Release, x64).

  windows.py FOLDER            brings FOLDER's copy of the source up to date, and builds it
  suites.py FOLDER SUITE...    then runs suites of it

Microsoft's build writes among the source, so it has a copy of its own in FOLDER, which has to be empty or made by this.  Only files that
have changed are copied and compiled again.  MSBuild is the one in ~/msvc (msvc-wine's), or --msbuild.  What it wrote is FOLDER/build.txt.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import time

NAME = "TestSiberCityLib"
REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
COPIED = {"SiberCity": ["Libraries", "Tests", "*.props"], "CommonLibraries": ["Libraries", "*.props"]}
KINDS = {".c", ".cpp", ".filters", ".h", ".hpp", ".inl", ".props", ".sln", ".targets", ".vcxproj"}
MARK = "windows.py made this"   # A file in FOLDER that says so.
SHOWN_MOST = 25     # Lines of what's wrong.


def source_files(repo, paths):
    """What git has or would take, and not what's been deleted."""
    found = subprocess.run(["git", "-C", repo, "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--"] + paths,
                           check=True, capture_output=True, text=True).stdout.split("\0")
    return {name for name in found if os.path.splitext(name)[1].lower() in KINDS and os.path.isfile(os.path.join(repo, name))}


def is_same(old, new):
    if not os.path.exists(old):
        return False
    first, second = os.stat(old), os.stat(new)
    if first.st_size != second.st_size:
        return False
    if first.st_mtime == second.st_mtime:
        return True
    with open(old, "rb") as old_file, open(new, "rb") as new_file:
        return old_file.read() == new_file.read()


def bring_up_to_date(folder):
    """How many files were copied, and how many taken away."""
    copied = removed = 0
    for name, paths in COPIED.items():
        repo = os.path.join(os.path.dirname(REPO), name) if name != "SiberCity" else REPO
        copy = os.path.join(folder, name)
        files = source_files(repo, paths)
        for path in files:
            old, new = os.path.join(copy, path), os.path.join(repo, path)
            if not is_same(old, new):
                os.makedirs(os.path.dirname(old), exist_ok=True)
                shutil.copyfile(new, old)     # Its time is now, so that it's compiled again.
                copied += 1
        for place, _, names in os.walk(copy):
            for each in names:
                path = os.path.relpath(os.path.join(place, each), copy)
                if os.path.splitext(each)[1].lower() in KINDS and path not in files:
                    os.unlink(os.path.join(place, each))
                    removed += 1
    return copied, removed


def tidy(line, folder):
    """Without the folder, the project and which of many files was being compiled, so that each fault is only said once."""
    line = re.sub(r" \[[^\[\]]*\.vcxproj\]|\(compiling source file [^)]*\)", "", line)
    return line.replace("Z:" + folder.replace("/", "\\") + "\\", "").strip()


def build(folder, msbuild):
    written = os.path.join(folder, "build.txt")
    # /Z7: the compiler's shared file of debug information doesn't work under Wine.  /MP6: six compilers at once.
    environment = dict(os.environ, WINEDEBUG="-all", _CL_="/Z7 /MP6")
    with open(written, "wb") as file:
        code = subprocess.run([msbuild, NAME + ".sln", "/p:Configuration=Release", "/p:Platform=MSVC-x64", "/nr:false", "/nologo", "/v:m"],
                              cwd=os.path.join(folder, "SiberCity", "Tests", NAME), env=environment, stdin=subprocess.DEVNULL, stdout=file, stderr=subprocess.STDOUT).returncode
    with open(written, encoding="latin-1") as file:
        lines = file.read().replace("\r", "").split("\n")
    wrong = [tidy(line, folder) for line in lines if re.search(r"\berror\b|warning (C|LNK|MSB)\d+", line) and "error C2220" not in line]     # C2220: that the next is taken for an error.
    return code, list(dict.fromkeys(wrong))


def find_program(folder):
    found = [os.path.join(place, NAME + ".exe") for place, _, names in os.walk(os.path.join(folder, "SiberCity", "Tests", NAME)) if NAME + ".exe" in names]
    return max(found, key=os.path.getmtime) if found else None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folder")
    parser.add_argument("--msbuild", default=os.path.expanduser("~/msvc/bin/x64/msbuild160"))
    options = parser.parse_args()
    if not os.access(options.msbuild, os.X_OK):
        parser.error(f"there's no {options.msbuild}")
    folder = os.path.abspath(options.folder)
    mark = os.path.join(folder, MARK)
    if os.path.isdir(folder) and os.listdir(folder) and not os.path.exists(mark):
        parser.error(f"{folder} has something else in it")
    os.makedirs(folder, exist_ok=True)
    open(mark, "w").close()

    copied, removed = bring_up_to_date(folder)
    print(f"{copied} files copied, {removed} taken away", flush=True)
    program = os.path.join(folder, NAME + ".exe")
    if os.path.exists(program):
        os.unlink(program)      # suites.py mustn't run an old one.
    start = time.monotonic()
    code, wrong = build(folder, options.msbuild)
    print("\n".join(wrong[:SHOWN_MOST]) + ("\n" if wrong else "") + f"{len(wrong)} errors and warnings, {time.monotonic() - start:.0f} s", flush=True)
    made = find_program(folder)
    if code != 0 or made is None:
        print(f"NOT BUILT: MSBuild ended with {code}.  What it wrote is in {os.path.join(folder, 'build.txt')}")
        return 1
    shutil.copy2(made, program)
    print(f"built {program}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
