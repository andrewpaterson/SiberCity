#!/usr/bin/env python3
"""Runs test suites of SiberCity's side by side, each as a process in a folder of its own.

  suites.py BUILD SUITE...     those suites
  suites.py BUILD --all        every suite there is
  suites.py BUILD ... --jobs N so many at once (6 if it isn't given)

BUILD is a build folder of TestSiberCityLib's on Linux, or windows.py's folder, whose suites run under Wine.  The program is copied first, so BUILD
can be built again meanwhile.
What each suite wrote is BUILD/Suites/SUITE.txt.  It ends with 1 if a suite failed.
"""

import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import time

NAME = "TestSiberCityLib"
REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
TIME_MOST = 2400    # Seconds.
SHOWN_MOST = 12     # Lines of a suite that failed.


def suite_names():
    """From the program's own table."""
    with open(os.path.join(REPO, "Tests", NAME, NAME, NAME + ".cpp"), encoding="latin-1") as file:
        return re.findall(r"^\s*SUITE\((\w+)\)", file.read(), re.MULTILINE)


def link(target, path):
    if os.path.islink(path):
        os.unlink(path)
    os.symlink(target, path)


def make_folder(folder):
    """One that looks like the repository to the suites: they read ../../../Pictures and ../../../Libraries."""
    repo = os.path.join(folder, "SiberCity")
    os.makedirs(os.path.join(repo, "Tests"), exist_ok=True)
    for name in ("Pictures", "Libraries"):
        link(os.path.join(REPO, name), os.path.join(repo, name))
    link(os.path.join(os.path.dirname(REPO), "CommonLibraries"), os.path.join(folder, "CommonLibraries"))
    return os.path.join(repo, "Tests")


def run(program, tests, folder, suite):
    place = os.path.join(tests, suite, NAME)
    shutil.rmtree(os.path.join(tests, suite), ignore_errors=True)
    os.makedirs(os.path.join(place, "Output"))
    written = os.path.join(folder, suite + ".txt")
    start = time.monotonic()
    with open(written, "wb") as file:
        # BASELIB_BREAK: a check that fails is written down, and doesn't stop the suite.
        try:
            code = subprocess.run((["wine"] if program.endswith(".exe") else []) + [program, suite], cwd=place, stdin=subprocess.DEVNULL, stdout=file, stderr=subprocess.STDOUT,
                                  env=dict(os.environ, BASELIB_BREAK="0", WINEDEBUG="-all"), timeout=TIME_MOST).returncode
        except subprocess.TimeoutExpired:
            code = "took too long"
    seconds = time.monotonic() - start
    log = os.path.join(place, "Log.txt")
    if program.endswith(".exe") and os.path.exists(log):
        shutil.copyfile(log, written)       # Nothing's written to the console on Windows.
    with open(written, encoding="latin-1") as file:
        text = file.read()
    passed = re.findall(r"Total Passed: (\d+)", text)
    failed = re.findall(r"Total Failed: (\d+)", text)
    good = code == 0 and bool(failed) and failed[-1] == "0"
    lines = [line for line in text.split("\n") if re.match(r"Failed: .*\.cpp|Expected:|Actual:", line)]
    return suite, good, passed[-1] if passed else "no", failed[-1] if failed else f"ended with {code}", seconds, lines


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("build")
    parser.add_argument("suites", nargs="*", metavar="suite")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--jobs", type=int, default=6)
    options = parser.parse_args()
    names = suite_names()
    unknown = [suite for suite in options.suites if suite not in names]
    if unknown:
        parser.error("there's no suite " + ", ".join(unknown))
    if bool(options.suites) == options.all:
        parser.error("name the suites, or give --all")
    if options.jobs < 1:
        parser.error("--jobs has to be 1 or more")
    built = os.path.join(options.build, NAME)
    if not os.path.exists(built) and os.path.exists(built + ".exe"):
        built += ".exe"
    if not os.access(built, os.X_OK):
        parser.error(f"{built} isn't built")

    folder = os.path.join(os.path.abspath(options.build), "Suites")
    tests = make_folder(folder)
    program = os.path.join(folder, os.path.basename(built))
    if os.path.exists(program):
        os.unlink(program)
    shutil.copy2(built, program)

    bad = 0
    suites = names if options.all else list(dict.fromkeys(options.suites))
    with concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        for done in concurrent.futures.as_completed([pool.submit(run, program, tests, folder, suite) for suite in suites]):
            suite, good, passed, failed, seconds, lines = done.result()
            print(f"{'passed' if good else 'FAILED'} {suite}: {passed} passed, {failed} failed, {seconds:.0f} s" if failed.isdigit()
                  else f"FAILED {suite}: {failed}, {seconds:.0f} s", flush=True)
            if not good:
                bad += 1
                print("\n".join("  " + line for line in lines[:SHOWN_MOST]), flush=True)
    print(f"{len(suites)} suites, {len(suites) - bad} passed.  What they wrote is in {folder}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
