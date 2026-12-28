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
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/JSONDocument.h"
#include "SiberCityLib/CityLayout.h"
#include "Commands.h"
#include "Grounds.h"
#include "PythonMath.h"
#include "PlantPictures.h"
#include "Sheet.h"
#include "SlumWalls.h"
#include "TextFiles.h"


#define SLAB_LEFT		8		//Where the one that's used is on its page, the others being what's round it.
#define SLAB_TOP		92
#define SLAB_PAGE_TOP	34		//Where the slabs start under the strip.
#define SLAB_CELLS		24
#define SLAB_REPEATS	3		//How many slabs away what shows at a place could be.
#define SLAB_EDGE		1.6		//Fine cells in from its edge that a painting's wholly shown.

#define CLIFF_LEFT		8		//Where a sheet of walls starts, how many pieces it has and how wide one is.
#define CLIFF_TOP		64
#define CLIFF_WIDE		40
#define CLIFF_PIECES	6
#define CLIFF_EDGE		4.0

#define DEFAULT_SHOWN	.6


static const char* const	gaszSlabs[] =
{
	"stained yard", "rubble ground", "waste ground", "mended asphalt", "wet asphalt", "puddled asphalt", "crazed asphalt", "worn asphalt", "wet cobble", "patched roofing felt", "walked roof gravel",
	"steel roof", "shell roof", "oily water", "neon water",
};


static const char* const	gaszCliffs[] = {"retaining walls", "rock faces", "canal walls"};


#define NUM_SLABS	((int32)(sizeof(gaszSlabs) / sizeof(char*)))
#define NUM_CLIFFS	((int32)(sizeof(gaszCliffs) / sizeof(char*)))


//Which painting of one is used, none if it's 0, and how much of it shows.
struct SGroundTake
{
	int32	iTake;
	float64	fShown;
};


//////////////////////////////////////////////////////////////////////////
//
// How far inside the slab's diamond a pixel is, in fine cells, or less than 0 if it's outside.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetInside(int32 x, int32 y)
{
	float64	fAcross;
	float64	fDown;
	float64	u;
	float64	v;

	fAcross = (x + .5 - SLAB_WIDE / 2) / 5;
	fDown = (y + .5) / 2.5;
	u = (fDown + fAcross) / 2;
	v = (fDown - fAcross) / 2;
	return PyLesser(PyLesser(u, v), PyLesser(SLAB_CELLS - u, SLAB_CELLS - v));
}


//////////////////////////////////////////////////////////////////////////
//
// The pixel of the slab that shows at a place, as it's laid over and over.
//
//////////////////////////////////////////////////////////////////////////
static void FindHome(int32* px, int32* py, int32 x, int32 y)
{
	int32	iAcross;
	int32	iDown;

	for (iAcross = -SLAB_REPEATS; iAcross <= SLAB_REPEATS; iAcross++)
	{
		for (iDown = -SLAB_REPEATS; iDown <= SLAB_REPEATS; iDown++)
		{
			*px = x + (iAcross - iDown) * (SLAB_WIDE / 2);
			*py = y + (iAcross + iDown) * (SLAB_HIGH / 2);
			if ((*px >= 0) && (*px < SLAB_WIDE) && (*py >= 0) && (*py < SLAB_HIGH) && (GetInside(*px, *py) >= 0))
			{
				return;
			}
		}
	}
	*px = PyRemainder(x, SLAB_WIDE);
	*py = PyRemainder(y, SLAB_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool LoadGround(CSheet* pcDest, const char* szFolder, const char* szName, const char* szEnding)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(szFolder);
	szFile.Append(szName)->Append(szEnding);
	bResult = pcDest->LoadWhole(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveGround(CSheet* pcSheet, const char* szFolder, const char* szName, const char* szEnding)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(szFolder);
	szFile.Append(szName)->Append(szEnding);
	bResult = pcSheet->SaveChanged(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawSlabGuide(const char* szName, const char* szStrip)
{
	CSheet	cGuide;
	CSheet	cSlab;
	bool	bResult;
	int32	xSlab;
	int32	ySlab;
	int32	x;
	int32	y;

	bResult = cGuide.StartGuide(szStrip) && LoadGround(&cSlab, PICTURES_FOLDER "Grounds/", szName, " slab.png");
	if (bResult)
	{
		for (y = SLAB_PAGE_TOP; y < GUIDE_SIZE; y++)
		{
			for (x = 0; x < GUIDE_SIZE; x++)
			{
				FindHome(&xSlab, &ySlab, x - SLAB_LEFT, y - SLAB_TOP);
				cGuide.SetPaint(x, y, cSlab.GetPaint(xSlab, ySlab));
			}
		}
		cSlab.Kill();
		bResult = SaveGround(&cGuide, PAINTED_FOLDER "feature ", szName, " guide.png");
	}
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The strip goes over the top of its sheet.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawCliffGuide(const char* szName, const char* szStrip)
{
	CSheet	cGuide;
	CSheet	cStrip;
	bool	bResult;
	int32	x;
	int32	y;

	bResult = cStrip.StartGuide(szStrip) && LoadGround(&cGuide, PICTURES_FOLDER "Facades/", szName, ".png");
	if (bResult)
	{
		for (y = 0; y < GUIDE_STRIP; y++)
		{
			for (x = 0; x < GUIDE_SIZE; x++)
			{
				cGuide.Set(x, y, cStrip.Get(x, y));
			}
		}
		bResult = SaveGround(&cGuide, PAINTED_FOLDER "feature ", szName, " guide.png");
		cGuide.Kill();
	}
	cStrip.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawGuides(int iArguments, char** aszArguments)
{
	bool	bResult;
	int32	i;

	bResult = true;
	for (i = 0; bResult && (i < NUM_SLABS); i++)
	{
		bResult = DrawSlabGuide(gaszSlabs[i], aszArguments[0]);
	}
	for (i = 0; bResult && (i < NUM_CLIFFS); i++)
	{
		bResult = DrawCliffGuide(gaszCliffs[i], aszArguments[0]);
	}
	printf("%d guides\n", bResult ? (int)(NUM_SLABS + NUM_CLIFFS) : 0);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint MixGround(const SPaint& sPainted, const SPaint& sGuide, float64 fPainted)
{
	return Truncate(sPainted.r * fPainted + sGuide.r * (1 - fPainted) + .5, sPainted.g * fPainted + sGuide.g * (1 - fPainted) + .5, sPainted.b * fPainted + sGuide.b * (1 - fPainted) + .5);
}


//////////////////////////////////////////////////////////////////////////
//
// Those of water are left as they were outside the diamond, as they're laid next to other slabs.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNextToOthers(const char* szName)
{
	const char*	szLast;

	szLast = strrchr(szName, ' ');
	szLast = (szLast != NULL) ? szLast + 1 : szName;
	return strcmp(szLast, "water") == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// As it was at the edges, so that one meets the next.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishSlab(const char* szName, CSheet* pcPainted, CSheet* pcGuide, float64 fShown)
{
	CSheet	cSlab;
	bool	bResult;
	bool	bNextToOthers;
	int32	xSlab;
	int32	ySlab;
	int32	x;
	int32	y;

	if (!LoadGround(&cSlab, PICTURES_FOLDER "Grounds/", szName, " slab.png"))
	{
		return false;
	}
	bNextToOthers = IsNextToOthers(szName);
	for (y = 0; y < SLAB_HIGH; y++)
	{
		for (x = 0; x < SLAB_WIDE; x++)
		{
			if (bNextToOthers && (GetInside(x, y) < 0))
			{
				continue;
			}
			FindHome(&xSlab, &ySlab, x, y);
			cSlab.SetPaint(x, y, MixGround(pcPainted->GetPaint(SLAB_LEFT + xSlab, SLAB_TOP + ySlab), pcGuide->GetPaint(SLAB_LEFT + xSlab, SLAB_TOP + ySlab),
				fShown * PyGreater(0, PyLesser(1, GetInside(xSlab, ySlab) / SLAB_EDGE))));
		}
	}
	bResult = SaveGround(&cSlab, PICTURES_FOLDER "Grounds/", szName, " slab.png");
	cSlab.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A black pixel isn't of a wall.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishCliff(const char* szName, CSheet* pcPainted, CSheet* pcGuide, float64 fShown)
{
	CSheet	cWalls;
	SPaint	sGuide;
	bool	bResult;
	int32	iAcross;
	int32	x;
	int32	y;

	if (!LoadGround(&cWalls, PICTURES_FOLDER "Facades/", szName, ".png"))
	{
		return false;
	}
	for (y = CLIFF_TOP; y < GUIDE_SIZE; y++)
	{
		for (x = 0; x < GUIDE_SIZE; x++)
		{
			cWalls.Set(x, y, pcGuide->Get(x, y));
			sGuide = pcGuide->GetPaint(x, y);
			if ((x < CLIFF_LEFT) || (x >= CLIFF_LEFT + CLIFF_PIECES * CLIFF_WIDE) || ((sGuide.r == 0) && (sGuide.g == 0) && (sGuide.b == 0)))
			{
				continue;
			}
			iAcross = (x - CLIFF_LEFT) % CLIFF_WIDE;
			cWalls.SetPaint(x, y, MixGround(pcPainted->GetPaint(x, y), sGuide, fShown * PyLesser(1, Lesser(iAcross, CLIFF_WIDE - 1 - iAcross) / CLIFF_EDGE)));
		}
	}
	bResult = SaveGround(&cWalls, PICTURES_FOLDER "Facades/", szName, ".png");
	cWalls.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FinishGround(const char* szName, bool bSlab, const SGroundTake* psTake)
{
	CSheet	cGuide;
	CSheet	cPainted;
	CChars	szEnding;
	bool	bResult;

	if (!LoadGround(&cGuide, PAINTED_FOLDER "feature ", szName, " guide.png"))
	{
		return false;
	}
	szEnding.Init((psTake->iTake == 0) ? " guide" : " painted");
	if (psTake->iTake > 1)
	{
		szEnding.Append(" ")->Append(psTake->iTake);
	}
	szEnding.Append(".png");
	bResult = LoadGround(&cPainted, PAINTED_FOLDER "feature ", szName, szEnding.Text());
	szEnding.Kill();
	if (bResult)
	{
		bResult = bSlab ? FinishSlab(szName, &cPainted, &cGuide, psTake->fShown) : FinishCliff(szName, &cPainted, &cGuide, psTake->fShown);
		cPainted.Kill();
	}
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// From features.json, [which, how much] by name.
//
//////////////////////////////////////////////////////////////////////////
static void FindTake(SGroundTake* psDest, CJSONDocument* pcTakes, const char* szName)
{
	size	uiTake;

	psDest->iTake = 1;
	psDest->fShown = DEFAULT_SHOWN;
	uiTake = pcTakes->GetMember(pcTakes->GetRoot(), szName);
	if (uiTake != JSON_NONE)
	{
		uiTake = pcTakes->GetFirst(uiTake);
		psDest->iTake = atoi(pcTakes->GetText(uiTake));
		psDest->fShown = atof(pcTakes->GetText(pcTakes->GetNext(uiTake)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool Finish(int iArguments, char** aszArguments)
{
	CJSONDocument	cTakes;
	SGroundTake		sTake;
	bool			bResult;
	int32			i;

	cTakes.Init();
	bResult = ReadJSON(&cTakes, PAINTED_FOLDER "features.json");
	for (i = 0; bResult && (i < NUM_SLABS + NUM_CLIFFS); i++)
	{
		FindTake(&sTake, &cTakes, (i < NUM_SLABS) ? gaszSlabs[i] : gaszCliffs[i - NUM_SLABS]);
		bResult = FinishGround((i < NUM_SLABS) ? gaszSlabs[i] : gaszCliffs[i - NUM_SLABS], i < NUM_SLABS, &sTake);
	}
	cTakes.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawTin(int iArguments, char** aszArguments)
{
	return DrawTinRoofs();
}


static const SCommand	gasGroundCommands[] =
{
	{"grass",	0,	DrawGrass,	"",				"the slabs of grass, with the turf that's painted in " PLANTS_FOLDER},
	{"water",	0,	DrawWater,	"",				"the slabs of the canal's water, drawn"},
	{"tin",		0,	DrawTin,	"",				"the slabs of the slum's roofs, drawn"},
	{"guides",	1,	DrawGuides,	"<strip.png>",	"\"feature <name> guide.png\" of each slab and cliff as it is now, to paint"},
	{"finish",	0,	Finish,		"",				"the slabs and cliffs, from their guides and what's painted.  Which take and how much of it shows is in features.json"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunGroundCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasGroundCommands, sizeof(gasGroundCommands) / sizeof(SCommand), "grounds ", iArguments, aszArguments);
}

