# RunSuites

Runs TestSiberCityLib's suites side by side on Linux, each as a process in a folder of its own, so that they don't write over each other's files
and a build can go on meanwhile.  It's for the few suites that a change can touch; the whole sweep is the Sweep repository's.

From the folder the SiberCity repository and CommonLibraries are in:

    cmake -S SiberCity/Tests/TestSiberCityLib -B build/TestSiberCityLib64Release -DCMAKE_BUILD_TYPE=Release -DBASELIB_64=ON
    cmake --build build/TestSiberCityLib64Release -j
    SiberCity/Tools/RunSuites/suites.py build/TestSiberCityLib64Release TestCityRooms TestCityLoads

It says which passed, and for one that failed the checks that did.  `--all` runs every suite, and `--jobs N` so many at once: 6 if it isn't
given, as some suites have several threads and other sessions use the computer too.  What each suite wrote is in the build folder's `Suites`.

## On Windows

`windows.py` builds the same tests with Microsoft's compiler under Wine, and `suites.py` then runs them there:

    SiberCity/Tools/RunSuites/windows.py build/Windows
    SiberCity/Tools/RunSuites/suites.py build/Windows TestCityRooms TestCityLoads

It needs Wine, and msvc-wine's compiler and MSBuild in `~/msvc`; `--msbuild` is for one that's elsewhere.  The first build takes two or three
minutes.  Microsoft's compiler takes warnings for errors that gcc doesn't have at all, so build with it after any large change.  That it builds is a
real check.  That a suite passes is a good sign and no more, as some of what it runs on is Wine's and not Microsoft's.
