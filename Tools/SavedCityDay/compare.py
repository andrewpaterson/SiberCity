#!/usr/bin/env python3
"""Does a full-size city that's been saved and loaded go the same way as if it had never been?

  compare.py BUILD                 three cities: two for a whole day, and one for an hour with all of it watched
  compare.py BUILD CITY...         these, each SEED,HOUR:MINUTE,TICKS,HOURS or SEED,HOUR:MINUTE,TICKS,HOURS,watched
  compare.py BUILD CITY --look T   the minute up to tick T of one of them, tick by tick and byte by byte

BUILD is the build folder that build.sh was given.  A city's people begin at HOUR:MINUTE, it's saved TICKS ticks later, and HOURS is how long it goes
on after that.  Each is run by two processes at once, one that saves it and goes on and one that loads it, and stops at the first difference.
What they said is in BUILD/SavedCityDay, a folder for each city.  It ends with 1 if any city differs or can't be run.
"""

import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import threading
import time

CITIES = ["2,17:00,607,24", "3,12:00,1009,24", "1,7:30,1421,1,watched"]     # Saved in the middle of a minute, two of them in a rush hour.
TICKS_IN_MINUTE = 30    # CityUnits.h's.
TELLS_EVERY = 60        # Seconds.
STOP = threading.Event()


class Failed(Exception):
    pass


def read_city(text):
    found = re.fullmatch(r"(\d+),(\d+):(\d\d),(\d+),(\d+)(,watched)?", text)
    if not found:
        raise argparse.ArgumentTypeError(f"'{text}' isn't SEED,HOUR:MINUTE,TICKS,HOURS[,watched]")
    seed, hour, minute, ticks, hours = (int(part) for part in found.groups()[:5])
    return {"name": text, "seed": seed, "minute": hour * 60 + minute, "ticks": ticks, "hours": hours, "watched": found.group(6) is not None}


def clock(city, tick):
    minute = city["minute"] + tick // TICKS_IN_MINUTE
    return f"tick {tick}, {minute // 60 % 24:02}:{minute % 60:02}"


class Run:
    """One of the two, which says what it is in its folder's said.txt."""

    def __init__(self, program, mode, folder, saved, city, until, threads, look):
        os.makedirs(folder)
        self.mode, self.folder, self.lines, self.rest = mode, folder, [], ""
        self.said = os.path.join(folder, "said.txt")
        with open(self.said, "w") as out, open(os.path.join(folder, "errors.txt"), "w") as errors:
            self.process = subprocess.Popen(["nice", "-n", "15", program, mode, saved, str(city["seed"]), str(city["minute"]), str(city["ticks"]),
                                             str(until), str(threads), str(int(city["watched"])), str(look)], cwd=folder, stdout=out, stderr=errors)
        self.file = open(self.said)

    def read(self):
        """What it's said since.  Only whole lines, as it may be in the middle of one."""
        ended = self.process.poll() is not None     # Before it's read, or the last of it could be missed.
        text = self.rest + self.file.read()
        whole, _, self.rest = text.rpartition("\n")
        self.lines += [line for line in whole.split("\n") if re.match(r"ready|\d", line)]
        if ended and self.process.returncode != 0:
            raise Failed(f"{self.mode} ended with {self.process.returncode}: " + (self.errors() or f"see {self.folder}"))
        return ended

    def errors(self):
        with open(os.path.join(self.folder, "errors.txt"), errors="replace") as file:
            return " ".join(line.strip() for line in file if line.startswith("goeson:"))

    def stop(self):
        if self.process.poll() is None:
            self.process.kill()
        self.process.wait()
        self.file.close()


def parts(line):
    tick, *said = line.split()
    return int(tick), dict(part.split("=") for part in said)


def first_byte(old, new):
    """Where two files begin to differ, or None."""
    with open(old, "rb") as first, open(new, "rb") as second:
        a, b = first.read(), second.read()
    if a == b:
        return None
    return next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b))), len(a), len(b)


def look_at(tick, differ, saver, loader):
    found = []
    for name in differ:
        files = [os.path.join(run.folder, f"{tick}.{name}") for run in (saver, loader)]
        if all(os.path.isfile(file) for file in files):
            where = first_byte(*files)
            if where:
                found.append(f"    {name}: from byte {where[0]}, of {where[1]} saved and {where[2]} loaded")
    return found


def compare(program, top, city, threads, look):
    """What's to be said of a city, and whether it's the same."""
    folder = os.path.join(top, re.sub(r"\W+", "-", city["name"]))
    shutil.rmtree(folder, ignore_errors=True)
    saved = os.path.join(folder, "City")
    until = look or city["ticks"] + city["hours"] * 60 * TICKS_IN_MINUTE
    began = told = time.time()
    saver, loader, at = Run(program, "save", os.path.join(folder, "saved"), saved, city, until, threads[0], look), None, 1
    try:
        while True:
            if STOP.is_set():
                raise Failed("stopped")
            ended = saver.read()
            if loader is None:
                if not saver.lines:
                    time.sleep(0.2)
                    continue
                loader = Run(program, "load", os.path.join(folder, "loaded"), saved + " refused", city, until, threads[1], look)
            ended = loader.read() and ended
            for at in range(at, min(len(saver.lines), len(loader.lines))):
                (tick, one), (other, two) = parts(saver.lines[at]), parts(loader.lines[at])
                if (tick, list(one)) != (other, list(two)):
                    raise Failed(f"they said different things at ticks {tick} and {other}")
                differ = [name for name in one if one[name] != two[name]]
                if differ:
                    said = [f"DIFFERS: {city['name']} at {clock(city, tick)}, {tick - city['ticks']} ticks after it was saved: {', '.join(differ)}"]
                    said += look_at(tick, differ, saver, loader)
                    if not look:
                        said.append(f"    compare.py BUILD {city['name']} --look {tick}   says at which tick and byte")
                    return "\n".join(said + [f"    {run.errors()}" for run in (saver, loader) if run.errors()]), False
                at += 1
            if ended:
                if not (len(saver.lines) == len(loader.lines) == at) or at < 2:
                    raise Failed("they didn't say as much as each other")
                said = f"the same: {city['name']}, until {clock(city, until)}, {at - 1} times compared, {time.time() - began:.0f} s"
                return "\n".join([said] + [f"    {run.errors()}" for run in (saver, loader) if run.errors()]), True
            if time.time() - told > TELLS_EVERY and at > 1:
                told = time.time()
                print(f"  {city['name']}: the same until {clock(city, parts(saver.lines[at - 1])[0])}, of {until}", flush=True)
            time.sleep(0.5)
    except Failed as failed:
        return f"FAILED: {city['name']}: {failed}", False
    finally:
        for run in (saver, loader):
            if run:
                run.stop()
        for name in ("City", "City refused"):
            shutil.rmtree(os.path.join(folder, name), ignore_errors=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("build", metavar="BUILD")
    parser.add_argument("cities", metavar="CITY", nargs="*", type=read_city)
    parser.add_argument("--look", type=int, default=0, metavar="T")
    parser.add_argument("--threads", default="1,6", metavar="N,M", help="of the one that saves and the one that loads (default: 1,6)")
    options = parser.parse_args()
    top = os.path.join(os.path.abspath(options.build), "SavedCityDay")
    program = os.path.join(top, "goeson")
    if not os.path.isfile(program):
        sys.exit(f"There's no {program}: run build.sh {options.build} first.")
    threads = options.threads.split(",")
    if len(threads) != 2 or not all(part.isdigit() and int(part) > 0 for part in threads):
        sys.exit("--threads is two numbers, as 1,6.")
    cities = options.cities or [read_city(text) for text in CITIES]
    if options.look and (len(cities) != 1 or options.look < cities[0]["ticks"]):
        sys.exit("--look is for one city, and a tick from when it was saved.")
    with concurrent.futures.ThreadPoolExecutor(len(CITIES)) as pool:
        runs = [pool.submit(compare, program, top, city, threads, options.look) for city in cities]
        same = True
        try:
            for run in concurrent.futures.as_completed(runs):
                text, alike = run.result()
                print(text, flush=True)
                same = same and alike
        except KeyboardInterrupt:
            STOP.set()      # Each stops its own two.
            print("stopped")
            same = False
    sys.exit(0 if same else 1)


if __name__ == "__main__":
    main()
