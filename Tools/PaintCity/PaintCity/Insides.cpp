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
#include "SiberCityLib/CityNumbers.h"
#include "Commands.h"
#include "InsideFittings.h"
#include "Insides.h"
#include "PythonMath.h"
#include "Sheet.h"


#define WALL_WIDE		40		//A game cell of wall, a storey high.
#define WALL_HIGH		96
#define WALL_SEEN		84		//Where a wall meets the floor's top: what's under it is never seen.
#define FLOOR_WIDE		80		//A game cell of floor.
#define FLOOR_HIGH		40
#define FLOOR_CELLS		8
#define INSIDE_SHEETS	3
#define WALL_PLACES		6		//On a sheet, and then as many of floors.
#define INSIDE_PLACES	12
#define PLANK_SHADES	64
#define USUALLY_SHOWN	.65
#define KNOB_RED		90		//More than the steel round a painted knob has.


typedef SPaint (*WallFunction)(int32 x, int32 y);
typedef SPaint (*FloorFunction)(float64 u, float64 v);		//In fine cells, east and south.


//A kind of wall or floor.
struct SInsideKind
{
	const char*		szName;
	int32			iSheet;		//From 1, or 0 if it's only drawn.
	int32			iPlace;		//On the sheet.
	WallFunction	fWall;		//One of these is NULL.
	FloorFunction	fFloor;
	float64			fShown;		//How much of its painting is.
	int32			iAgain;		//Which take of what's been painted again is used, or 0 for the first painting.
	int32			iDrawnTop;	//The rows of it that are as they were drawn.
	int32			iDrawnBottom;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawPlaster(int32 x, int32 y)
{
	if (y >= 79)
	{
		return (y > 79) ? Rgb(42, 46, 46) : Rgb(74, 78, 72);
	}
	if (y == 52)
	{
		return Rgb(150, 122, 74);
	}
	if (y < 52)
	{
		return Rgb(106, 110, 96);
	}
	return (y > 53) ? Rgb(68, 86, 80) : Rgb(52, 66, 62);
}


//////////////////////////////////////////////////////////////////////////
//
// Sheets of enamelled steel, with a strip over their joints.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawPanelling(int32 x, int32 y)
{
	if (y >= 78)
	{
		return Rgb(38, 46, 48);
	}
	if ((y == 18) || (y == 50))
	{
		return Rgb(112, 122, 114);
	}
	if ((y == 19) || (y == 51))
	{
		return Rgb(44, 54, 56);
	}
	if (x % 20 < 2)
	{
		return (x % 20 == 0) ? Rgb(46, 56, 58) : Rgb(110, 120, 112);
	}
	return ((x / 20) % 2 != 0) ? Rgb(84, 96, 92) : Rgb(78, 90, 88);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawTiles(int32 x, int32 y)
{
	if (y < 30)
	{
		return Rgb(88, 104, 100);
	}
	if (y < 32)
	{
		return Rgb(190, 146, 84);
	}
	if ((x % 8 == 0) || ((y - 32) % 8 == 0))
	{
		return Rgb(72, 92, 90);
	}
	return ((x / 8 * 7 + (y - 32) / 8 * 5) % 11 != 0) ? Rgb(134, 156, 146) : Rgb(112, 138, 134);
}


//////////////////////////////////////////////////////////////////////////
//
// A pipe goes up it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawConcrete(int32 x, int32 y)
{
	const SPaint	asPipe[] = {Rgb(104, 112, 106), Rgb(84, 94, 92), Rgb(52, 60, 62)};

	if ((58 <= y) && (y < 62))
	{
		return ((x + y) % 10 < 5) ? Rgb(150, 122, 62) : Rgb(40, 44, 46);
	}
	if (y % 24 == 0)
	{
		return Rgb(56, 64, 66);
	}
	if ((6 <= x) && (x < 9))
	{
		return asPipe[x - 6];
	}
	return (((x == 20) || (x == 32)) && ((y % 24 == 4) || (y % 24 == 20))) ? Rgb(50, 58, 60) : Rgb(74, 84, 86);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawSteelSheet(int32 x, int32 y)
{
	const SPaint	asRibs[] = {Rgb(62, 78, 84), Rgb(78, 94, 98), Rgb(88, 104, 106), Rgb(78, 94, 98), Rgb(56, 70, 76)};

	if (y % 32 < 2)
	{
		return Rgb(46, 56, 62);
	}
	return ((y % 32 == 4) && (x % 10 == 5)) ? Rgb(128, 136, 130) : asRibs[x % 5];
}


//////////////////////////////////////////////////////////////////////////
//
// With a blind half down.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawGlazed(int32 x, int32 y)
{
	if (y >= 78)
	{
		return Rgb(40, 48, 50);
	}
	if ((x == 0) || (x == 39) || (y < 2) || (y == 47) || (y == 48))
	{
		return ((y != 48) && (x != 39)) ? Rgb(128, 138, 130) : Rgb(64, 74, 74);
	}
	if (y > 48)
	{
		return (x % 13 != 0) ? Rgb(74, 88, 92) : Rgb(46, 56, 60);
	}
	if (y < 15)
	{
		return (y % 3 == 2) ? Rgb(46, 54, 54) : Rgb(142, 140, 120);
	}
	if ((x == 19) || (x == 20))
	{
		return Rgb(118, 128, 120);
	}
	return ((((x + y) % 34 >= 3) && ((x + y) % 34 <= 5)) || ((x + y) % 34 == 9)) ? Rgb(78, 110, 112) : Rgb(40, 62, 68);
}


//////////////////////////////////////////////////////////////////////////
//
// Dark steel in tall panels, with a lit tube and its glow.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawNeonWall(int32 x, int32 y)
{
	if (y >= 78)
	{
		return Rgb(26, 32, 38);
	}
	if ((y == 20) || (y == 21))
	{
		return (y == 20) ? Rgb(250, 110, 168) : Rgb(196, 70, 128);
	}
	if ((16 <= y) && (y < 26))
	{
		return (fabs(y - 20.5) < 3) ? Rgb(92, 50, 84) : Rgb(66, 50, 74);
	}
	if ((y == 56) || (y == 57))
	{
		return (y == 56) ? Rgb(118, 132, 136) : Rgb(28, 34, 40);
	}
	if (x % 20 < 2)
	{
		return (x % 20 == 0) ? Rgb(24, 30, 36) : Rgb(82, 96, 104);
	}
	if ((y % 28 == 4) && ((x % 20 == 4) || (x % 20 == 16)))
	{
		return Rgb(108, 122, 126);
	}
	return (y < 56) ? Rgb(50, 60, 70) : Rgb(40, 50, 58);
}


//////////////////////////////////////////////////////////////////////////
//
// From the head down; the middle 20 columns are the door: steel, with a wired window and a lamp over it. It slides, so it's no knob or hinges.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawDoor(int32 x, int32 y)
{
	int32	u;

	u = x - 10;
	if ((u < 0) || (u >= 20))
	{
		return Rgb(70, 78, 78);
	}
	if ((u == 0) || (u == 19))
	{
		return Rgb(34, 42, 46);
	}
	if (((y == 33) || (y == 34)) && (6 <= u) && (u < 14))
	{
		return (y == 33) ? Rgb(126, 214, 204) : Rgb(74, 128, 126);
	}
	if ((40 <= y) && (y < 52) && (6 <= u) && (u < 14))
	{
		if ((y == 40) || (y == 51) || (u == 6) || (u == 13))
		{
			return Rgb(38, 46, 50);
		}
		return ((u + y) % 4 != 0) ? Rgb(86, 128, 128) : Rgb(58, 88, 90);
	}
	if ((58 <= y) && (y < 76) && (3 <= u) && (u < 17))
	{
		return ((y == 58) || (y == 75) || (u == 3) || (u == 16)) ? Rgb(54, 64, 68) : Rgb(88, 102, 104);
	}
	if ((y >= 76) && (y < 79))
	{
		return ((u + y) % 6 < 3) ? Rgb(150, 122, 62) : Rgb(40, 44, 46);
	}
	return (y < 79) ? Rgb(78, 92, 96) : Rgb(66, 74, 72);
}


//////////////////////////////////////////////////////////////////////////
//
// A vault's: a slab of steel as wide as any other, with a round door in it that has a brass wheel, a lamp over it and stripes below.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawVaultDoor(int32 x, int32 y)
{
	float64	fOut;
	int32	u;

	u = x - 10;
	if ((u < 0) || (u >= 20))
	{
		return Rgb(70, 78, 78);
	}
	if ((u == 0) || (u == 19))
	{
		return Rgb(28, 34, 40);
	}
	if (y >= 76)
	{
		return ((y < 80) && ((u + y) % 6 < 3)) ? Rgb(150, 122, 62) : Rgb(40, 44, 46);
	}
	if (((y == 38) || (y == 39)) && (6 <= u) && (u < 14))
	{
		return (y == 38) ? Rgb(126, 214, 204) : Rgb(74, 128, 126);
	}
	fOut = sqrt((u - 9.5) * (u - 9.5) + (y - 56.5) * (y - 56.5));
	if (fOut > 9.2)
	{
		return (((u == 2) || (u == 17)) && (y % 7 == 3)) ? Rgb(148, 160, 166) : ((y < 32) ? Rgb(64, 74, 84) : Rgb(84, 96, 106));
	}
	if (fOut > 8)
	{
		return Rgb(32, 40, 46);
	}
	if (fOut > 6)
	{
		return (u + y < 65) ? Rgb(158, 172, 180) : Rgb(118, 132, 140);
	}
	if (fOut > 5.2)
	{
		return Rgb(70, 82, 90);
	}
	if ((fOut > 3.4) || (fOut < 1.3))
	{
		return (fOut > 4.6) ? Rgb(104, 118, 126) : Rgb(196, 158, 88);
	}
	return ((u == 9) || (u == 10) || (y == 56) || (y == 57)) ? Rgb(158, 126, 70) : Rgb(104, 118, 126);
}


//////////////////////////////////////////////////////////////////////////
//
// A lift's, from its head down: two leaves of brushed steel that meet in the middle, and go on past a lift's sides so that a goods lift's wider
// ones are some of the same.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawLiftDoor(int32 x, int32 y)
{
	int32	u;

	u = (x < 20) ? (19 - x) : (x - 20);		//From where they meet.
	if ((u == 0) || (y == 30))
	{
		return Rgb(28, 36, 40);
	}
	if (y >= 82)
	{
		return Rgb(46, 54, 54);
	}
	if (y >= 76)
	{
		return (y == 76) ? Rgb(112, 128, 130) : Rgb(62, 76, 80);
	}
	if (u == 1)
	{
		return Rgb(124, 142, 144);
	}
	if ((40 <= y) && (y < 56) && (3 <= u) && (u < 7))
	{
		return ((y == 40) || (u == 3)) ? Rgb(36, 46, 50) : (((u + y) % 5 == 0) ? Rgb(92, 134, 134) : Rgb(58, 92, 96));
	}
	return (u % 3 == 0) ? Rgb(82, 98, 102) : Rgb(90, 108, 112);
}


//////////////////////////////////////////////////////////////////////////
//
// Two buttons, the upper one lit, at whichever end of the game cell it is.
//
//////////////////////////////////////////////////////////////////////////
static SPaint DrawCallPanel(int32 x, int32 y)
{
	int32	u;

	u = x % 35;
	if ((y < 55) || (y > 64) || (u > 4))
	{
		return Rgb(44, 56, 58);
	}
	if ((1 <= u) && (u < 4) && (57 <= y) && (y < 59))
	{
		return Rgb(112, 220, 206);
	}
	if ((1 <= u) && (u < 4) && (61 <= y) && (y < 63))
	{
		return Rgb(40, 50, 54);
	}
	return Rgb(104, 118, 118);
}


//////////////////////////////////////////////////////////////////////////
//
// Of squares so many fine cells across, one's colour or the other's.
//
//////////////////////////////////////////////////////////////////////////
static SPaint Chequer(float64 u, float64 v, int32 iAcross, const SPaint& sOdd, const SPaint& sEven)
{
	return (((int32)u / iAcross + (int32)v / iAcross) % 2 != 0) ? sOdd : sEven;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from the middle of its square of 4 fine cells, whichever way is farther if bFarther.
//
//////////////////////////////////////////////////////////////////////////
static float64 FromMiddle(float64 u, float64 v, bool bFarther)
{
	u = fabs(PyMod(u, 4) - 2);
	v = fabs(PyMod(v, 4) - 2);
	return bFarther ? PyGreater(u, v) : PyLesser(u, v);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayCarpet(float64 u, float64 v) { return Chequer(u * 2, v * 2, 1, Rgb(62, 76, 92), Rgb(54, 66, 82)); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayPatternedCarpet(float64 u, float64 v)
{
	return (FromMiddle(u, v, false) < .3) ? Rgb(146, 98, 62) : Chequer(u, v, 2, Rgb(112, 66, 50), Rgb(102, 58, 46));
}


//////////////////////////////////////////////////////////////////////////
//
// Each plank as light as it happens to be.
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayWood(float64 u, float64 v)
{
	CPythonRandom	cRandom;
	float64			afShades[PLANK_SHADES];
	int32			iPlank;
	int32			i;

	cRandom.Init(8);
	for (i = 0; i < PLANK_SHADES; i++)
	{
		afShades[i] = cRandom.Uniform(.86, 1.12);
	}
	cRandom.Kill();
	iPlank = (int32)v;
	if ((PyMod(v, 1) < .14) || (PyMod(u + iPlank * 3, 8) < .12))
	{
		return Rgb(44, 34, 30);
	}
	return Times(Rgb(94, 68, 50), afShades[iPlank * 2 % 16 + (int32)floor((u + iPlank * 3) / 8) % 3]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayTiles(float64 u, float64 v)
{
	return ((PyMod(u, 2) < .14) || (PyMod(v, 2) < .14)) ? Rgb(58, 70, 70) : Chequer(u, v, 2, Rgb(112, 126, 118), Rgb(92, 108, 104));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayLino(float64 u, float64 v) { return Chequer(u, v, 1, Rgb(98, 106, 94), Rgb(64, 74, 72)); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayBareFloor(float64 u, float64 v) { return ((PyMod(u, 8) < .16) || (PyMod(v, 8) < .16)) ? Rgb(58, 66, 66) : Rgb(82, 92, 90); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayTreadPlate(float64 u, float64 v)
{
	if ((PyMod(u, 8) < .14) || (PyMod(v, 8) < .14))
	{
		return Rgb(34, 42, 48);
	}
	if ((PyMod(u + v, 1.6) < .34) && (PyMod(u - v, 1.6) < .9) && (((int32)((u - v) / 1.6) + (int32)((u + v) / 1.6)) % 2 != 0))
	{
		return Rgb(116, 130, 134);
	}
	return Rgb(72, 86, 92);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayLitFloor(float64 u, float64 v)
{
	const SPaint	asLights[] = {Rgb(196, 62, 124), Rgb(44, 134, 150), Rgb(60, 58, 104), Rgb(168, 110, 52)};

	if ((PyMod(u, 4) < .3) || (PyMod(v, 4) < .3) || (PyMod(u, 4) > 3.75) || (PyMod(v, 4) > 3.75))
	{
		return Rgb(22, 26, 34);
	}
	return Times(asLights[((int32)u / 4 + (int32)v / 4 * 2) % 4], .92 - .1 * FromMiddle(u, v, true));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint LayRaisedTiles(float64 u, float64 v)
{
	if ((PyMod(u, 4) < .16) || (PyMod(v, 4) < .16))
	{
		return Rgb(54, 64, 66);
	}
	return (((int32)u % 4 == 2) && ((int32)v % 4 == 1) && (PyMod(u * 4, 2) < 1)) ? Rgb(66, 78, 80) : Rgb(128, 140, 134);
}


static const SInsideKind	gasInsides[] =
{
	{"painted plaster",		1,	0,	DrawPlaster,	NULL,				.28,			2,	0,	0},
	{"wall panelling",		1,	1,	DrawPanelling,	NULL,				.3,				2,	0,	0},
	{"wall tiles",			1,	2,	DrawTiles,		NULL,				.35,			1,	0,	0},
	{"bare concrete wall",	1,	3,	DrawConcrete,	NULL,				.4,				2,	0,	0},
	{"steel partition",		1,	4,	DrawSteelSheet,	NULL,				.65,			2,	0,	0},
	{"inside door",			1,	5,	DrawDoor,		NULL,				.8,				2,	0,	0},
	{"carpet",				1,	6,	NULL,			LayCarpet,			USUALLY_SHOWN,	0,	0,	0},
	{"patterned carpet",	1,	7,	NULL,			LayPatternedCarpet,	USUALLY_SHOWN,	0,	0,	0},
	{"wooden floor",		1,	8,	NULL,			LayWood,			USUALLY_SHOWN,	0,	0,	0},
	{"floor tile",			1,	9,	NULL,			LayTiles,			.5,				1,	0,	0},
	{"kitchen lino",		1,	10,	NULL,			LayLino,			.5,				1,	0,	0},
	{"bare floor",			1,	11,	NULL,			LayBareFloor,		USUALLY_SHOWN,	0,	0,	0},
	{"glazed partition",	2,	0,	DrawGlazed,		NULL,				.65,			1,	0,	0},
	{"raised floor tile",	2,	6,	NULL,			LayRaisedTiles,		USUALLY_SHOWN,	0,	0,	0},
	{"neon wall",			3,	0,	DrawNeonWall,	NULL,				USUALLY_SHOWN,	0,	12,	30},
	{"tread plate",			3,	6,	NULL,			LayTreadPlate,		.4,				0,	0,	0},
	{"lit floor",			3,	7,	NULL,			LayLitFloor,		.2,				0,	0,	0},
	{"vault door",			0,	0,	DrawVaultDoor,	NULL,				0,				0,	0,	0},
	{"lift door",			0,	0,	DrawLiftDoor,	NULL,				0,				0,	0,	0},
	{"lift call panel",		0,	0,	DrawCallPanel,	NULL,				0,				0,	0,	0},
};


//////////////////////////////////////////////////////////////////////////
//
// The fine cell under a pixel of a floor: u east, v south. False outside the game cell.
//
//////////////////////////////////////////////////////////////////////////
static bool FindFine(float64* pu, float64* pv, int32 x, int32 y)
{
	float64	fAcross;
	float64	fDown;

	fAcross = (x + .5 - FLOOR_WIDE / 2) / 5;
	fDown = (y + .5) / 2.5;
	*pu = (fDown + fAcross) / 2;
	*pv = (fDown - fAcross) / 2;
	return (*pu >= 0) && (*pu < FLOOR_CELLS) && (*pv >= 0) && (*pv < FLOOR_CELLS);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a kind is on its sheet.
//
//////////////////////////////////////////////////////////////////////////
static void FindPlace(int32* px, int32* py, int32 iPlace)
{
	if (iPlace < WALL_PLACES)
	{
		*px = 4 + iPlace * (WALL_WIDE + 2);
		*py = 32;
	}
	else
	{
		*px = 4 + (iPlace - WALL_PLACES) % 3 * (FLOOR_WIDE + 4);
		*py = 136 + (iPlace - WALL_PLACES) / 3 * (FLOOR_HIGH + 8);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As it's drawn, a little rough. Initialises pcDest, that's clear where there's nothing.
//
//////////////////////////////////////////////////////////////////////////
static void DrawKind(CSheet* pcDest, const SInsideKind* psKind)
{
	CPythonRandom	cRandom;
	float64			u;
	float64			v;
	int32			x;
	int32			y;

	cRandom.Init(psKind->szName);
	if (psKind->fWall != NULL)
	{
		pcDest->Init(WALL_WIDE, WALL_SEEN);
	}
	else
	{
		pcDest->Init(FLOOR_WIDE, FLOOR_HIGH);
	}
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if (psKind->fWall != NULL)
			{
				pcDest->SetPaint(x, y, Times(psKind->fWall(x, y), 1 + cRandom.Uniform(-.05, .05)));
			}
			else if (FindFine(&u, &v, x, y))
			{
				pcDest->SetPaint(x, y, Times(psKind->fFloor(u, v), 1 + cRandom.Uniform(-.05, .05)));
			}
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawGuide(int iArguments, char** aszArguments)
{
	CSheet	cGuide;
	CSheet	cKind;
	CChars	szFile;
	bool	bResult;
	int32	iSheet;
	int32	xPlace;
	int32	yPlace;
	size	ui;

	iSheet = atoi(aszArguments[0]);
	if ((iSheet < 1) || (iSheet > INSIDE_SHEETS))
	{
		printf("there are sheets 1 to %d\n", INSIDE_SHEETS);
		return false;
	}
	bResult = cGuide.StartGuide(aszArguments[1]);
	for (ui = 0; bResult && (ui < sizeof(gasInsides) / sizeof(SInsideKind)); ui++)
	{
		if (gasInsides[ui].iSheet == iSheet)
		{
			DrawKind(&cKind, &gasInsides[ui]);
			FindPlace(&xPlace, &yPlace, gasInsides[ui].iPlace);
			cGuide.Draw(&cKind, xPlace, yPlace);
			cKind.Kill();
		}
	}
	szFile.Init(PAINTED_FOLDER "insides ");
	szFile.Append(iSheet)->Append(" guide.png");
	bResult = bResult && cGuide.SaveChanged(szFile.Text());
	szFile.Kill();
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Rust as steel that's as light; paint that's meant to be bright is left.
//
//////////////////////////////////////////////////////////////////////////
static SPaint MakeSteel(const SPaint& sPaint)
{
	float64	fLight;

	if ((sPaint.r - sPaint.b <= 16) || (sPaint.r <= sPaint.g) || (Greater(sPaint.r, Greater(sPaint.g, sPaint.b)) > 150))
	{
		return sPaint;
	}
	fLight = GetLuminance(sPaint);
	return Truncate(fLight * .92, fLight * 1.02, fLight * 1.03);
}


//////////////////////////////////////////////////////////////////////////
//
// Orange paint made yellow enough not to be a lit window's light (IsWindowLight), or it goes dark when the lights do.
//
//////////////////////////////////////////////////////////////////////////
static SPaint MakeUnlit(const SPaint& sPaint)
{
	if ((sPaint.r < 118) || (sPaint.r - sPaint.b < 62) || (sPaint.r - sPaint.g < 23))
	{
		return sPaint;
	}
	return Rgb(sPaint.r, sPaint.r - 21, sPaint.b);
}


//////////////////////////////////////////////////////////////////////////
//
// How much of a painting shows at a pixel. The edges are as they were drawn, so that one game cell's meet the next's, and of
// a door's only the door itself is painted.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetShown(const SInsideKind* psKind, int32 x, int32 y)
{
	float64	fIn;
	float64	u;
	float64	v;

	if ((y >= psKind->iDrawnTop) && (y < psKind->iDrawnBottom))
	{
		return 0;
	}
	if (psKind->fWall == DrawDoor)
	{
		fIn = Lesser(x - 9, 30 - x);
	}
	else if (psKind->fWall != NULL)
	{
		fIn = Lesser(x, WALL_WIDE - 1 - x) / 4.0;
	}
	else
	{
		FindFine(&u, &v, x, y);
		fIn = PyLesser(PyLesser(u, v), PyLesser(FLOOR_CELLS - u, FLOOR_CELLS - v)) / .8;
	}
	return psKind->fShown * PyGreater(0, PyLesser(1, fIn));
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of it as it is in the end. pcPainted is NULL if it's not been painted.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetFinished(const SInsideKind* psKind, CSheet* pcDrawn, CSheet* pcPainted, int32 x, int32 y)
{
	SPaint	sDrawn;
	SPaint	sPainted;
	float64	fShown;
	int32	xPlace;
	int32	yPlace;

	sDrawn = pcDrawn->GetPaint(x, y);
	if (pcPainted == NULL)
	{
		return sDrawn;
	}
	FindPlace(&xPlace, &yPlace, psKind->iPlace);
	sPainted = pcPainted->GetPaint(xPlace + x, yPlace + y);
	if (psKind->iAgain != 0)
	{
		sPainted = MakeSteel(sPainted);
	}
	fShown = GetShown(psKind, x, y);
	return Truncate(sPainted.r * fShown + sDrawn.r * (1 - fShown), sPainted.g * fShown + sDrawn.g * (1 - fShown), sPainted.b * fShown + sDrawn.b * (1 - fShown));
}


//////////////////////////////////////////////////////////////////////////
//
// It was painted with a knob, and what slides has a grip let into it.
//
//////////////////////////////////////////////////////////////////////////
static void PutDoorGrip(CSheet* pcFinished)
{
	SPaint	sPaint;
	int32	x;
	int32	y;

	for (y = 54; y < 58; y++)
	{
		sPaint = pcFinished->GetPaint(23, y);
		for (x = 24; x < 29; x++)
		{
			if (pcFinished->GetPaint(x, y).r > KNOB_RED)
			{
				pcFinished->SetPaint(x, y, sPaint);
			}
		}
	}
	pcFinished->FillSquare(22, 62, 1, 9, Rgb(9, 13, 17));
	pcFinished->FillSquare(23, 62, 1, 9, Rgb(20, 28, 33));
	pcFinished->FillSquare(22, 71, 2, 1, Rgb(112, 132, 138));
}


//////////////////////////////////////////////////////////////////////////
//
// What's outside a floor's game cell is what's next to it, and what's under a wall is its lowest row.
//
//////////////////////////////////////////////////////////////////////////
static bool FinishKind(const SInsideKind* psKind, CSheet* pcPainted)
{
	CSheet	cDrawn;
	CSheet	cFinished;
	CChars	szFile;
	SPaint	sPaint;
	float64	u;
	float64	v;
	bool	bResult;
	bool	bWall;
	int32	x;
	int32	y;

	bWall = psKind->fWall != NULL;
	DrawKind(&cDrawn, psKind);
	cFinished.Init(bWall ? WALL_WIDE : FLOOR_WIDE, bWall ? WALL_HIGH : FLOOR_HIGH);
	for (y = 0; y < cFinished.GetHeight(); y++)
	{
		for (x = 0; x < cFinished.GetWidth(); x++)
		{
			if (bWall)
			{
				sPaint = GetFinished(psKind, &cDrawn, pcPainted, x, Lesser(y, WALL_SEEN - 1));
			}
			else if (FindFine(&u, &v, x, y))
			{
				sPaint = GetFinished(psKind, &cDrawn, pcPainted, x, y);
			}
			else
			{
				sPaint = GetFinished(psKind, &cDrawn, pcPainted, (x + FLOOR_WIDE / 2) % FLOOR_WIDE, (y + FLOOR_HIGH / 2) % FLOOR_HIGH);
			}
			cFinished.SetPaint(x, y, (psKind->iDrawnBottom > 0) ? sPaint : MakeUnlit(sPaint));
		}
	}
	if (psKind->fWall == DrawDoor)
	{
		PutDoorGrip(&cFinished);
	}
	szFile.Init(bWall ? PICTURES_FOLDER "Insides/" : PICTURES_FOLDER "Grounds/");
	szFile.Append(psKind->szName)->Append(".png");
	bResult = cFinished.SaveChanged(szFile.Text());
	szFile.Kill();
	cFinished.Kill();
	cDrawn.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool Finish(int iArguments, char** aszArguments)
{
	const SInsideKind*	psKind;
	CFileUtil			cFileUtil;
	CSheet				cPainted;
	CChars				szFile;
	bool				bResult;
	bool				bPainted;
	size				ui;

	cFileUtil.TouchDir(PICTURES_FOLDER "Insides");
	bResult = true;
	for (ui = 0; bResult && (ui < sizeof(gasInsides) / sizeof(SInsideKind)); ui++)
	{
		psKind = &gasInsides[ui];
		szFile.Init(PAINTED_FOLDER "insides ");
		szFile.Append(psKind->iSheet);
		if (psKind->iAgain != 0)
		{
			szFile.Append(" again ")->Append(psKind->iAgain)->Append(".png");
		}
		else
		{
			szFile.Append(" painted.png");
		}
		bPainted = (psKind->iAgain != 0) || cFileUtil.Exists(szFile.Text());
		bResult = !bPainted || cPainted.LoadWhole(szFile.Text());
		szFile.Kill();
		if (bResult)
		{
			bResult = FinishKind(psKind, bPainted ? &cPainted : NULL);
			if (bPainted)
			{
				cPainted.Kill();
			}
		}
	}
	return bResult;
}


static const SCommand	gasInsideCommands[] =
{
	{"guide",	2,	DrawGuide,	"<1 to 3> <strip.png>",	"\"insides <n> guide.png\", the walls and floors that are painted on one sheet"},
	{"finish",	0,	Finish,		"",						"a game cell of each kind of wall in Pictures/Insides, and of floor in Pictures/Grounds, from what's painted"},
	{"fittings",	1,	MakeInsideFittings,	"<guides or finish>",	"the cars of an ordinary and a goods lift and a fan in a wall, as the game draws them, and then in Pictures/Insides as they've been painted"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunInsideCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasInsideCommands, sizeof(gasInsideCommands) / sizeof(SCommand), "insides ", iArguments, aszArguments);
}

