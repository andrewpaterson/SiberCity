# SiberCity

An isometric city of people who live, work and get about in it, for the PC. It needs CommonLibraries checked out beside
it (`../CommonLibraries`): read `../CommonLibraries/CLAUDE.md` first, for the house style of code, building, testing and
how sessions share a checkout. This file is the city's own setting and look, which everything drawn, named or simulated
has to agree with.

## The setting

- **Computers stopped in the late 1970s, and everything else went on into a cyberpunk future** (the user, 2026-12-31).
  It's what computers can do that stopped: they're big, hot, slow, wired and shared, one machine for many people. How
  bulky the electronics are is important to the theme.
- So there are: mainframes, tape and disk packs, punched cards, teletypes and line printers; terminals with a small green
  or amber tube and text; home computers for hobbyists; seven-segment, nixie and lamp displays, dials, toggle switches and
  push buttons; tills with keys; telephones and radios with wires, dials and aerials; cassettes, records and reels.
- Arcade games are blocks or thin lines in one or a few flat colours, with few things moving. They're our own, never a
  copy of a real game.
- There aren't: flat or touch screens, mobile phones, an internet, barcode scanners or self-service tills, holograms,
  shaded or 3D computer graphics, or software that's clever.
- Whatever isn't a computer may be of the future: vehicles, buildings, materials, medicine, weapons, neon, clothes, and
  drones that the big shared computers run.
- No prosthetics. What's worn is chunky instead.

## The look

- It's dusk: blue-green, dark and dull. Buildings are metal and concrete, not brick, with pipes, fans, cables, louvres
  and walkways. Only signs, lamps and lit rooms are bright, in a little cyan, pink and orange, so that neon stands out.
- Neon is thick in shopping and nightlife streets, with some in housing and little round works and parks.
- People are realistically proportioned, with small heads and long legs, 48 pixels high. Clothes are dull, and each
  person has one bright colour. Hair is natural.
- Things are chunky, with dull bodies and one lit part or one accent each. Vehicles have a dark outline.
- The concept art is in `Pictures/Concept`, and its 43 colours are in `SiberCityInitialPlan.txt`, "The theme and the look".
- What's to be painted in PixelLab goes on `PixelLabList.txt` as it's found. Trees don't: TreeBuilder draws them.

## Where the rest is

- The `*Plan.txt` files are each a piece of work with its decisions: the `Status:` line says whether it's finished.
  A finished one is a record, not a list of what's to be done.
- `Tools/`: PaintCity makes the pictures, MakeCity a city's file, TreeBuilder the trees, WatchPeople films people,
  TrafficStress looks for vehicles that touch, DrawingChecks compares and times what's drawn, SavedCityDay checks that a
  full-size city that's been loaded goes on as if it had never been saved, MeasureCity runs a city for some days and says
  how it gets on, and RunSuites runs the test suites that are named side by side.
- The saved city, and what to do when something's added to the simulation:
  `Libraries/SiberCityLib/Docs/sibercity/saved-city.md`. Whenever what's saved changes, `CITY_SAVED_VERSION` is one more.
- `SiberCityLinux.py` builds and runs it on Linux, and `SiberCityWindows.py` builds it on Windows.
  `SiberCityWindowsPackage.py` builds it on Windows and packs it in a zip for another computer: if the program comes to
  read a file from somewhere new, that goes in its list.
