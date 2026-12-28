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
#include "PeopleCommands.h"
#include "PeoplePaint.h"
#include "PeopleSheets.h"


static const SCommand	gasPeopleCommands[] =
{
	{"guides",	0,	MakeOutfitGuides,	"",				"the outfits to paint: scripts/peoplemodels/painted/outfits <n> guide.png"},
	{"painted",	0,	ListPaintedParts,	"",				"how much of each garment was painted the colour it's meant to be"},
	{"finish",	0,	MakePeopleSheets,	"[styles...]",	"every part's sheet in every pose, or only those styles', and PeopleTables.h and .cpp"},
	{"things",	0,	MakePeopleThings,	"",				"what's carried and what lies about, before it's painted: Pictures/People/Things.png"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunPeopleCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasPeopleCommands, sizeof(gasPeopleCommands) / sizeof(SCommand), "people ", iArguments, aszArguments);
}

