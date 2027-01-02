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
#include "SiberCityLib/CityNumbers.h"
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

#define PLAIN_FOLDER	"scripts/plainblocks/painted/"
#define STAIR_FOLDER	"scripts/stairs/painted/"

#define FACADE_WIDE		40
#define FACADE_HIGH		48
#define PANE_CELLS		4		//Fine cells across a pane of a glass roof.
#define SLAB_PANES		(SLAB_CELLS / PANE_CELLS)
#define BAR_DARK		150		//A bar between panes has less than this of red, green and blue together.

#define STAIR_PIECE		80		//How wide and high each piece of the stairs' painting is.
#define TREAD_WIDE		80		//A slab of treads: one game cell.
#define TREAD_HIGH		40
#define TREAD_STEP		6		//Rows of a tread's edge to a step.

#define TILE_WIDE		80		//A tile of ground: one game cell.
#define TILE_HIGH		40
#define TILE_CELLS		8
#define GUTTER_ROWS		5		//Of pixels across a gutter, which is a fine cell wide.
#define GUTTER_PIECE	4		//Fine cells to a piece of a road's gutter, as its kerb's are.
#define DRAIN_FROM		2		//Fine cells along its side that a drain is, as CStreetBuilder lays it.
#define DRAIN_TO		5
#define DRAIN_ACROSS	15		//Pixels along it.
#define DRAIN_HOLE		7		//And from one end of a hole in it to the next one's.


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


//How a painting's toned, to go with the city.
struct STone
{
	float64	fBright;
	float64	fColour;		//How much of its colour is left.
	float64	fAdd;
};


//A slab that's cut from a painting of its own.
struct SPlainSlab
{
	const char*	szPainted;
	const char*	szName;
	STone		sTone;
	STone		sDark;			//For what's darker than iDark.
	int32		iDark;
};


//What a flight of stairs is made of.
struct SStairPaint
{
	const char*	szSide;
	const char*	szTread;
	STone		sTone;
	float64		fMarks;			//How much of its marks are left.
	STone		sSide;
};


static const SPlainSlab	gasPlainSlabs[] =
{
	{"gravel",			"gravel",				{1.0, .7, 0},	{1.0, .7, 0},	0},
	{"driven gravel",	"driven gravel",		{.85, .8, 8},	{.85, .8, 8},	0},
	{"glass",			"glass roof",			{.84, .6, 0},	{.84, .6, 0},	0},
	{"old sheet",		"old sheet roof",		{.95, .75, 0},	{.95, .75, 0},	0},
	{"mended sheet",	"mended sheet roof",	{.72, .75, 0},	{.85, .75, 0},	130},
};


//As they are in the painting, from left to right.
static const SStairPaint	gasStairPaints[] =
{
	{"concrete",	"worn concrete",	{.92, .8, 0},	.8,	{.8, .75, 0}},
	{"steel",		"steel",			{.86, .75, 0},	1,	{.9, .75, 0}},
};


//A gutter's pieces, and how bright each row of pixels across one is, from the side of its game cell.
struct SGutterPaint
{
	const char*	szName;
	SPaint		sColour;
	int32		iPiece;			//Fine cells.
	float64		fJoint;			//How bright the joint between two is.
	float64		fUneven;		//How much darker than another a piece of it may be.
	float64		afRows[GUTTER_ROWS];
};


//A road's is pale concrete, in the kerb's shadow where they meet.  An alley's is a worn channel of dark setts with water in the middle.
static const SGutterPaint	gasGutters[] =
{
	{"gutter",			{84, 99, 96, false},	GUTTER_PIECE,	.74,	.08,	{.62, .9, 1, 1.05, .94}},
	{"alley gutter",	{19, 27, 32, false},	1,				.66,	.22,	{1.2, .95, .8, .95, 1.2}},
};


static const float64	gafStepShades[TREAD_STEP] = {1.12, .62, .7, .72, .72, .62};		//A worn nose, and the shadow of it.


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
// Greyer or not, then lighter or darker.
//
//////////////////////////////////////////////////////////////////////////
static SPaint Tone(const SPaint& sPaint, const STone& sTone)
{
	float64	fMiddle;

	fMiddle = (sPaint.r + sPaint.g + sPaint.b) / 3.0;
	return Rgb(ClampByte(PyRound((fMiddle + (sPaint.r - fMiddle) * sTone.fColour) * sTone.fBright + sTone.fAdd)),
		ClampByte(PyRound((fMiddle + (sPaint.g - fMiddle) * sTone.fColour) * sTone.fBright + sTone.fAdd)),
		ClampByte(PyRound((fMiddle + (sPaint.b - fMiddle) * sTone.fColour) * sTone.fBright + sTone.fAdd)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FinishPlainSlab(const SPlainSlab* psSlab)
{
	CSheet	cPainted;
	CSheet	cSlab;
	SPaint	sPaint;
	bool	bResult;
	int32	xSlab;
	int32	ySlab;
	int32	x;
	int32	y;

	if (!LoadGround(&cPainted, PLAIN_FOLDER, psSlab->szPainted, ".png"))
	{
		return false;
	}
	cSlab.Init(SLAB_WIDE, SLAB_HIGH);
	for (y = 0; y < SLAB_HIGH; y++)
	{
		for (x = 0; x < SLAB_WIDE; x++)
		{
			FindHome(&xSlab, &ySlab, x, y);
			sPaint = cPainted.GetPaint(xSlab, ySlab);
			cSlab.SetPaint(x, y, Tone(sPaint, (Greater(sPaint.r, Greater(sPaint.g, sPaint.b)) < psSlab->iDark) ? psSlab->sDark : psSlab->sTone));
		}
	}
	bResult = SaveGround(&cSlab, PICTURES_FOLDER "Grounds/", psSlab->szName, " slab.png");
	cSlab.Kill();
	cPainted.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Which pane of a glass roof a pixel in the slab's diamond is of.
//
//////////////////////////////////////////////////////////////////////////
static void FindPane(int32* puPane, int32* pvPane, int32 x, int32 y)
{
	float64	fAcross;
	float64	fDown;

	fAcross = (x + .5 - SLAB_WIDE / 2) / 5;
	fDown = (y + .5) / 2.5;
	*puPane = (int32)((fDown + fAcross) / 2 / PANE_CELLS);
	*pvPane = (int32)((fDown - fAcross) / 2 / PANE_CELLS);
}


static bool IsBar(const SPaint& sPaint) { return (sPaint.r + sPaint.g + sPaint.b < BAR_DARK) || (sPaint.b >= sPaint.r); }


//////////////////////////////////////////////////////////////////////////
//
// It's painted with a light in its middle, and here each pane is as bright as the others but for a little.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishLitGlass(void)
{
	CSheet	cPainted;
	CSheet	cSlab;
	SPaint	sPaint;
	float64	aafMeans[SLAB_PANES][SLAB_PANES];
	int32	aaiPixels[SLAB_PANES][SLAB_PANES];
	float64	fShade;
	bool	bResult;
	int32	xSlab;
	int32	ySlab;
	int32	u;
	int32	v;
	int32	x;
	int32	y;

	if (!LoadGround(&cPainted, PLAIN_FOLDER, "lit glass", ".png"))
	{
		return false;
	}
	memset(aafMeans, 0, sizeof(aafMeans));
	memset(aaiPixels, 0, sizeof(aaiPixels));
	for (y = 0; y < SLAB_HIGH; y++)
	{
		for (x = 0; x < SLAB_WIDE; x++)
		{
			sPaint = cPainted.GetPaint(x, y);
			if ((GetInside(x, y) >= 0) && !IsBar(sPaint))
			{
				FindPane(&u, &v, x, y);
				aafMeans[u][v] += sPaint.r + sPaint.g + sPaint.b;
				aaiPixels[u][v]++;
			}
		}
	}
	cSlab.Init(SLAB_WIDE, SLAB_HIGH);
	for (y = 0; y < SLAB_HIGH; y++)
	{
		for (x = 0; x < SLAB_WIDE; x++)
		{
			FindHome(&xSlab, &ySlab, x, y);
			sPaint = cPainted.GetPaint(xSlab, ySlab);
			if (IsBar(sPaint))
			{
				cSlab.SetPaint(x, y, Tone(sPaint, {1.2, .6, 6}));
				continue;
			}
			FindPane(&u, &v, xSlab, ySlab);
			fShade = (.35 + .65 * ((sPaint.r + sPaint.g + sPaint.b) / (aafMeans[u][v] / aaiPixels[u][v]))) * (.93 + .05 * ((u * 7 + v * 5) % 4));
			cSlab.SetPaint(x, y, Rgb(ClampByte(PyRound(238 * fShade)), ClampByte(PyRound(152 * fShade)), ClampByte(PyRound(74 * fShade))));
		}
	}
	bResult = SaveGround(&cSlab, PICTURES_FOLDER "Grounds/", "lit glass roof", " slab.png");
	cSlab.Kill();
	cPainted.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A piece of the painting of concrete, whose rows come again after iRows.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishConcrete(CSheet* pcPainted, const char* szName, int32 xFrom, int32 yFrom, int32 iRows, const STone& sTone)
{
	CSheet	cWall;
	bool	bResult;
	int32	x;
	int32	y;

	cWall.Init(FACADE_WIDE, FACADE_HIGH);
	for (y = 0; y < FACADE_HIGH; y++)
	{
		for (x = 0; x < FACADE_WIDE; x++)
		{
			cWall.SetPaint(x, y, Tone(pcPainted->GetPaint(xFrom + x, yFrom + y % iRows), sTone));
		}
	}
	bResult = SaveGround(&cWall, PICTURES_FOLDER "Facades/", szName, ".png");
	cWall.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Its six rows are of eight in the painting.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishConduit(CSheet* pcPainted)
{
	CSheet	cWall;
	bool	bResult;
	int32	x;
	int32	y;

	cWall.Init(FACADE_WIDE, FACADE_HIGH);
	for (y = 0; y < FACADE_HIGH; y++)
	{
		for (x = 0; x < FACADE_WIDE; x++)
		{
			cWall.SetPaint(x, y, Tone(pcPainted->GetPaint(80 + x, 81 + (y % 6) * 8 / 6), {.9, .85, 0}));
		}
	}
	bResult = SaveGround(&cWall, PICTURES_FOLDER "Facades/", "conduit", ".png");
	cWall.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FinishPlain(int iArguments, char** aszArguments)
{
	CSheet	cPainted;
	bool	bResult;
	size	ui;

	bResult = true;
	for (ui = 0; bResult && (ui < sizeof(gasPlainSlabs) / sizeof(SPlainSlab)); ui++)
	{
		bResult = FinishPlainSlab(&gasPlainSlabs[ui]);
	}
	if (!bResult || !FinishLitGlass() || !cPainted.LoadWhole(PLAIN_FOLDER "concrete.png"))
	{
		return false;
	}
	bResult = FinishConcrete(&cPainted, "concrete barrier", 80, 16, FACADE_HIGH / 2, {.72, .7, 0}) &&		//Its 24 rows are the lower half.
		FinishConcrete(&cPainted, "concrete column", 100, 124, FACADE_HIGH, {.9, .85, 0}) &&
		FinishConduit(&cPainted);
	cPainted.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What a piece of a painting is on the whole: each row's, and then theirs, to whole numbers.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetMiddle(CSheet* pcPainted, int32 xFrom, int32 yFrom)
{
	SPaint	sPaint;
	SPaint	sRow;
	SPaint	sAll;
	int32	x;
	int32	y;

	sAll = Rgb(0, 0, 0);
	for (y = 0; y < STAIR_PIECE; y++)
	{
		sRow = Rgb(0, 0, 0);
		for (x = 0; x < STAIR_PIECE; x++)
		{
			sPaint = pcPainted->GetPaint(xFrom + x, yFrom + y);
			sRow = Rgb(sRow.r + sPaint.r, sRow.g + sPaint.g, sRow.b + sPaint.b);
		}
		sAll = Rgb(sAll.r + (sRow.r + STAIR_PIECE / 2) / STAIR_PIECE, sAll.g + (sRow.g + STAIR_PIECE / 2) / STAIR_PIECE, sAll.b + (sRow.b + STAIR_PIECE / 2) / STAIR_PIECE);
	}
	return Rgb((sAll.r + STAIR_PIECE / 2) / STAIR_PIECE, (sAll.g + STAIR_PIECE / 2) / STAIR_PIECE, (sAll.b + STAIR_PIECE / 2) / STAIR_PIECE);
}


//////////////////////////////////////////////////////////////////////////
//
// Nearer to what it is on the whole, so that its marks show less.
//
//////////////////////////////////////////////////////////////////////////
static SPaint Soften(const SPaint& sPaint, const SPaint& sMiddle, float64 fMarks)
{
	return Rgb(PyRound(sMiddle.r + (sPaint.r - sMiddle.r) * fMarks), PyRound(sMiddle.g + (sPaint.g - sMiddle.g) * fMarks), PyRound(sMiddle.b + (sPaint.b - sMiddle.b) * fMarks));
}


//////////////////////////////////////////////////////////////////////////
//
// Its treads, from above, its treads' edges and its side.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishStair(CSheet* pcPainted, const SStairPaint* psStair, int32 iLeft)
{
	CSheet	cTread;
	CSheet	cEdge;
	CSheet	cSide;
	SPaint	sTop;
	SPaint	sSide;
	float64	fAcross;
	float64	fDown;
	bool	bResult;
	int32	u;
	int32	v;
	int32	x;
	int32	y;

	sTop = GetMiddle(pcPainted, iLeft, 0);
	sSide = GetMiddle(pcPainted, iLeft, STAIR_PIECE);
	cTread.Init(TREAD_WIDE, TREAD_HIGH);
	for (y = 0; y < TREAD_HIGH; y++)
	{
		for (x = 0; x < TREAD_WIDE; x++)
		{
			fAcross = (x + .5 - TREAD_WIDE / 2) / (TREAD_WIDE / 2);
			fDown = (y + .5) / (TREAD_HIGH / 2);
			u = (int32)(PyGreater(0, PyLesser(.999, (fDown + fAcross) / 2)) * (STAIR_PIECE / 2));
			v = (int32)(PyGreater(0, PyLesser(.999, (fDown - fAcross) / 2)) * (STAIR_PIECE / 2));
			cTread.SetPaint(x, y, Tone(Soften(pcPainted->GetPaint(iLeft + u, v), sTop, psStair->fMarks), psStair->sTone));
		}
	}
	cEdge.Init(FACADE_WIDE, FACADE_HIGH);
	cSide.Init(FACADE_WIDE, FACADE_HIGH);
	for (y = 0; y < FACADE_HIGH; y++)
	{
		for (x = 0; x < FACADE_WIDE; x++)
		{
			cEdge.SetPaint(x, y, Tone(Tone(Soften(pcPainted->GetPaint(iLeft + x, (y + STAIR_PIECE / 2) % STAIR_PIECE), sTop, psStair->fMarks), psStair->sTone), {gafStepShades[y % TREAD_STEP], 1, 0}));
			cSide.SetPaint(x, y, Tone(Soften(pcPainted->GetPaint(iLeft + 20 + x, STAIR_PIECE + 16 + y), sSide, .8), psStair->sSide));
		}
	}
	bResult = SaveGround(&cTread, PICTURES_FOLDER "Grounds/", psStair->szTread, " stair tread.png") &&
		SaveGround(&cEdge, PICTURES_FOLDER "Facades/", psStair->szTread, " stair tread.png") &&
		SaveGround(&cSide, PICTURES_FOLDER "Facades/side of a ", psStair->szSide, " stair.png");
	cSide.Kill();
	cEdge.Kill();
	cTread.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FinishStairs(int iArguments, char** aszArguments)
{
	CSheet	cPainted;
	bool	bResult;
	int32	i;

	if (!cPainted.LoadWhole(STAIR_FOLDER "materials.png"))
	{
		return false;
	}
	bResult = true;
	for (i = 0; bResult && (i < (int32)(sizeof(gasStairPaints) / sizeof(SStairPaint))); i++)
	{
		bResult = FinishStair(&cPainted, &gasStairPaints[i], i * STAIR_PIECE);
	}
	cPainted.Kill();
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


//////////////////////////////////////////////////////////////////////////
//
// A pixel of a gutter, fAlong its game cell's side and fIn from it, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintGutter(const SGutterPaint* psGutter, float64 fAlong, float64 fIn)
{
	const float64	afMarks[TILE_CELLS] = {0, .7, .2, 1, .4, .1, .8, .3};
	float64			fBright;
	int32			iRow;
	int32			iCell;

	iRow = Lesser((int32)(fIn * GUTTER_ROWS), GUTTER_ROWS - 1);
	iCell = Lesser((int32)fAlong, TILE_CELLS - 1);
	fBright = psGutter->afRows[iRow] * (1 - psGutter->fUneven * afMarks[iCell]);
	if (fmod(fAlong, psGutter->iPiece) < 1.0 / GUTTER_ROWS)
	{
		fBright *= psGutter->fJoint;
	}
	return Times(psGutter->sColour, fBright);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of a drain in a road's gutter, fAlong its side and fIn from it: a grate of cast iron with its holes along the
// kerb, as bars across so small a one are only a smudge.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintDrain(float64 fAlong, float64 fIn)
{
	const SPaint	sIron = {74, 78, 80, false};
	const SPaint	sRust = {92, 70, 54, false};
	const SPaint	sHole = {10, 14, 18, false};
	const float64	afRows[GUTTER_ROWS] = {.66, .86, 1, .9, 1.3};
	int32			iRow;
	int32			iPixel;

	iRow = Lesser((int32)(fIn * GUTTER_ROWS), GUTTER_ROWS - 1);
	iPixel = Lesser(Greater((int32)floor((fAlong - DRAIN_FROM) * DRAIN_ACROSS / (DRAIN_TO - DRAIN_FROM)), 0), DRAIN_ACROSS - 1);
	if ((iRow % 2 == 1) && (iPixel % DRAIN_HOLE != 0))
	{
		return sHole;
	}
	return Times((iPixel / 2 == 4) ? sRust : sIron, afRows[iRow]);
}


//////////////////////////////////////////////////////////////////////////
//
// A tile has a gutter along each of its sides, as a game cell may have one along any of them.  The rest of it is never seen.
// It's a drain's tile if psGutter is NULL.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawGutter(const SGutterPaint* psGutter, const char* szName)
{
	CSheet	cTile;
	float64	fAcross;
	float64	fDown;
	float64	u;
	float64	v;
	float64	fFromU;
	float64	fFromV;
	float64	fAlong;
	float64	fIn;
	bool	bTurned;
	bool	bResult;
	int32	x;
	int32	y;

	cTile.Init(TILE_WIDE, TILE_HIGH);
	for (y = 0; y < TILE_HIGH; y++)
	{
		for (x = 0; x < TILE_WIDE; x++)
		{
			fAcross = (x + .5 - TILE_WIDE / 2) / 5;
			fDown = (y + .5) / 2.5;
			u = fmod((fDown + fAcross) / 2 + TILE_CELLS, TILE_CELLS);		//What's past its corners is the next tile's.
			v = fmod((fDown - fAcross) / 2 + TILE_CELLS, TILE_CELLS);
			fFromU = PyLesser(u, TILE_CELLS - u);
			fFromV = PyLesser(v, TILE_CELLS - v);
			fIn = PyLesser(fFromU, fFromV);
			fAlong = (fFromU < fFromV) ? v : u;
			if (psGutter != NULL)
			{
				cTile.SetPaint(x, y, PaintGutter(psGutter, fAlong, fIn));
				continue;
			}
			bTurned = (fFromU < fFromV) ? (u < TILE_CELLS / 2) : (v >= TILE_CELLS / 2);		//West and south go the other way, as GetSidePlace has them.
			cTile.SetPaint(x, y, PaintDrain(bTurned ? (TILE_CELLS - fAlong) : fAlong, fIn));
		}
	}
	bResult = SaveGround(&cTile, PICTURES_FOLDER "Grounds/", szName, ".png");
	cTile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawGutters(int iArguments, char** aszArguments)
{
	bool	bResult;
	size	ui;

	bResult = true;
	for (ui = 0; bResult && (ui < sizeof(gasGutters) / sizeof(SGutterPaint)); ui++)
	{
		bResult = DrawGutter(&gasGutters[ui], gasGutters[ui].szName);
	}
	return bResult && DrawGutter(NULL, "drain grate");
}


static const SCommand	gasGroundCommands[] =
{
	{"grass",	0,	DrawGrass,	"",				"the slabs of grass, with the turf that's painted in " PLANTS_FOLDER},
	{"water",	0,	DrawWater,	"",				"the slabs of the canal's water, drawn"},
	{"bed",		0,	DrawCanalBed,	"",			"the slabs of the canal's bed and the foot of its walls, as they are with the water out, drawn"},
	{"tin",		0,	DrawTin,	"",				"the slabs of the slum's roofs, drawn"},
	{"gutters",	0,	DrawGutters,	"",			"the tiles of a road's gutter, its drains and an alley's gutter, drawn"},
	{"guides",	1,	DrawGuides,	"<strip.png>",	"\"feature <name> guide.png\" of each slab and cliff as it is now, to paint"},
	{"finish",	0,	Finish,		"",				"the slabs and cliffs, from their guides and what's painted.  Which take and how much of it shows is in features.json"},
	{"plain",	0,	FinishPlain,	"",			"gravel, workshops' glass and sheet roofs, and the motorway's concrete, from what's painted in " PLAIN_FOLDER},
	{"stairs",	0,	FinishStairs,	"",			"the treads and sides of the stairs indoors, from what's painted in " STAIR_FOLDER},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunGroundCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasGroundCommands, sizeof(gasGroundCommands) / sizeof(SCommand), "grounds ", iArguments, aszArguments);
}

