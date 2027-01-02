/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "Commands.h"
#include "FaultFinder.h"
#include "PeopleCommands.h"
#include "PeopleGuides.h"
#include "PeopleGuns.h"
#include "PeopleLooks.h"
#include "PeoplePaint.h"
#include "PeopleSheets.h"
#include "PeopleSticks.h"
#include "PeopleTurning.h"
#include "PeopleWork.h"
#include "RiderSticks.h"
#include "PaintedEveryone.h"


static const SCommand	gasPeopleCommands[] =
{
	{"guide",	1,	MakePeopleGuides,	"<kind> [people...]",	"what somebody's painted over, in scripts/peoplepainted/guides: pairs, heads, paste, poses, arms, lying, starts, turned, runs, walks-behind, walks-in-front, packs or things"},
	{"guides",	0,	MakeOutfitGuides,	"",				"the outfits to paint: scripts/peoplemodels/painted/outfits <n> guide.png"},
	{"painted",	0,	ListPaintedParts,	"",				"how much of each garment was painted the colour it's meant to be"},
	{"finish",	0,	MakePeopleSheets,	"[styles...]",	"every part's sheet in every pose, or only those styles', and PeopleTables.h and .cpp"},
	{"everyone",	0,	PaintEveryone,	"",			"everybody who's painted, from scripts/peoplepainted's pictures to Pictures/People/Painted and PaintingTables.h and .cpp"},
	{"faults",	0,	ListFaults,		"[known | people...]",	"what's wrong with how people walk and run and with their other poses, worst first, in scripts/peoplepainted/made/faults, or whether it finds what's been found by eye"},
	{"look",	0,	ShowPeople,		"[people...]",	"everybody in every pose, walk and run, two people to a picture, in scripts/peoplepainted/made/look"},
	{"close",	3,	ShowClose,		"<scale> <across> <person:pose:step:f|b...>",	"single pictures enlarged, with a ruler every 5 pixels from the feet: made/close.png.  A * after f or b is the figure they were painted over"},
	{"work",	1,	ShowWork,		"<people...>",	"them at everything that's done with the hands at work, as the game draws it, a picture for every two ticks: made/work <movement>.png"},
	{"holding",	2,	ShowHolding,	"<people...>",	"each two of them holding each other, from nearest to furthest apart: made/holding.png"},
	{"turning",	1,	ShowTurning,	"<people...>",	"each of them sitting all twelve ways, as a passenger and as a driver, as the game draws them: made/turning.png.  Then all of them in a bus and a car, with its top off and on, and on a scooter, the first of them driving: made/turning in <vehicle>.png"},
	{"going",	1,	ShowPeopleGoing,	"<people...>",	"each of them all twelve ways as the game draws them, a row to each: standing, with a crate, holding a rail, with their hands in their pockets, and eight steps of a walk, of a walk with a crate and of a run: made/going.png"},
	{"armed",	1,	ShowPeopleArmed,	"<people...>",	"the same with each weapon, giving up, and down while somebody shoots: made/armed.png"},
	{"falling",	1,	ShowPeopleFalling,	"<people...>",	"each of them going down when they're hit, a row to each: standing, the four pictures of the fall and lying on their back, each of the four ways: made/falling.png"},
	{"firing",	1,	ShowPeopleFiring,	"<people...>",	"the same with each gun that flashes, before and as it does: made/firing 0.png and 1"},
	{"sticks",	2,	ShowSticks,		"<pose|gun> <people...>",	"each of them as a stick figure at the true angle of all twelve ways, a row to each step, and where their joints are for PixelLab's skeletons: made/sticks <person> <pose>.png and .txt.  A weapon's Pistol, Shotgun, Automatic, AutomaticLow, Taser, RubberGun, Knife or Pipe, which they hold, and it's drawn by itself too: made/gun <person> <gun>.png"},
	{"riders",	0,	ShowRiderSticks,	"[riders...]",	"the elf lord and lady as stick figures at the true angle of all twelve ways, and their rigs for PixelLab's custom skeletons: lord, lady, both (on one horse), horse, lord-on-foot and lady-on-foot, and lord-mounting, lady-mounting, and lord-stooping and lady-stooping (through a doorway), a row to each of four ways and a column to each step; lord-mounted-walk, lord-mounted-gallop and lord-walk, and the lady's, a row to each of the twelve; and horse-still, lord-mounted-still, lady-mounted-still, lord-still and lady-still, a row to each thing they do standing still: made/riders <rider>.png and .txt.  Then how big they are beside a man and a woman: made/riders sizes.png"},
	{"starts",	1,	ShowStarts,		"<people...>",	"each of them standing, from in front and behind, where the skeletons are, to be painted from: made/start <person> front.png and back"},
	{"changed",	1,	ShowChanged,	"<folder>",		"what isn't as it is on the sheets in a folder, a copy of Pictures/People/Painted, before and after: made/changed"},
	{"cutouts",	0,	ShowCutouts,	"[people...]",	"how they were cut out of what was painted, before they're cut into parts: made/cutouts"},
	{"pale",	0,	ShowPale,		"[people...]",	"them in another skin and hair, where what's wrongly taken for skin shows: made/pale.png"},
	{"skins",	0,	ShowSkins,		"",				"everybody in several skins, and lying, and how far the game's parts are from what was cut out: made/game ....png"},
	{"crowd",	0,	ShowCrowd,		"",				"people put together from each other, and a page of them walking: made/crowd.html"},
	{"packs",	0,	ShowPacks,		"",				"what nobody was painted with on their backs, on somebody: made/packs look.png"},
	{"bare",	0,	CheckSkins,		"",				"who has more skin showing than their figure has"},
	{"scores",	0,	ListScores,		"[people...]",	"how well each take kept to its guide"},
	{"weapons",	0,	MakePeopleWeapons,	"",				"what people are armed with, all twelve ways, and its flashes: Pictures/People/Weapons.png and Flashes.png"},
	{"things",	0,	MakePeopleThings,	"",				"what's carried and what lies about, as it's been painted: Pictures/People/Things.png"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunPeopleCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasPeopleCommands, sizeof(gasPeopleCommands) / sizeof(SCommand), "people ", iArguments, aszArguments);
}

