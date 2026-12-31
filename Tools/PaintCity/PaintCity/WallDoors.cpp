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
#include <string.h>
#include "SiberCityLib/CityNumbers.h"
#include "PythonMath.h"
#include "WallDoors.h"


#define DOOR_TOP			190		//Where the game's openings are on a sheet: what's in them slides, and nothing else does.
#define DOOR_BOTTOM			243
#define DOOR_FRAME_TOP		184
#define SINGLE_LEFT			138
#define SINGLE_RIGHT		157
#define SINGLE_CELL			9
#define SINGLE_GLASS_CELL	8
#define STEEL_LEFT			48		//Of a double door's frame, a cell wide.
#define GLASS_LEFT			168
#define DOUBLE_LEAF			5		//From there to its left leaf, to where the two meet, and to what's right of the right one.
#define DOUBLE_SEAM			20
#define DOUBLE_JAMB			35
#define TUBE_TOP			171		//The lamp over it, as it was painted.
#define TUBE_BOTTOM			179
#define TUBE_LEFT			55
#define TUBE_WIDE			26
#define GRIP_TOP			211
#define GRIP_HIGH			9
#define GRIP_ROUND			3		//How much over and under a grip is made plain.
#define GRIP_PLAIN			6		//How far over it the steel is that's put there.
#define LATCH_TOP			210		//What a latch at the left of a single door was painted in.
#define LATCH_HIGH			13
#define LATCH_WIDE			10


enum EDoorGrips
{
	DG_Painted,		//As they were painted.
	DG_Narrow,		//Recessed ones, over whatever was painted there, and so much to each side.
	DG_Wide,
};


//Where a double door is in a painting, as what's painted isn't quite where its guide had it.
struct SPaintedDouble
{
	int32		iFrameLeft;		//The frame, with the dark line inside it.
	int32		iInnerLeft;
	int32		iLeafLeft;
	int32		iSeam;
	int32		iLeafRight;
	int32		iInnerRight;
	int32		iFrameRight;
	int32		iFrameTop;
	int32		iTop;
	int32		iBottom;
	int32		iSideTop;		//What of the frame's sides is used: where there are no hinges.
	int32		iSideBottom;
	EDoorGrips	eGrips;
};


struct SPaintedLeaf
{
	int32		iLeft;
	int32		iTop;
	int32		iRight;
	int32		iBottom;
	EDoorGrips	eGrips;
	bool		bLatch;			//There's something painted at its left that's to go.
};


struct SDoorPainting
{
	SPaintedDouble	sSteel;
	SPaintedDouble	sGlass;
	SPaintedLeaf	sSingle;
};


//Which painting each of a style's three sheets has its doors from, and how light its single one is.
struct SDoorLook
{
	int32	iSteel;
	int32	iGlass;
	int32	iSingle;
	float64	fLight;
};


struct SDoorStyle
{
	const char*		szName;
	int32			iWasLeft;		//The line round the leaf its single door had, or 0 if that's where the game's is.
	int32			iWasTop;
	int32			iWasRight;
	bool			bHood;			//Its lamp hung over that.
	bool			bGlass;			//The single one is of glass.
	int32			iGlassTube;		//Where the lamp over the glass one was painted.
	SDoorPainting	asPaintings[DOOR_PAINTINGS];
	SDoorLook		asLooks[3];
};


static const SDoorStyle	gasDoorStyles[] =
{
	{
		"concrete slab", 0, 0, 0, false, false, 175,
		{
			{{37, 42, 43, 68, 92, 93, 98, 181, 188, 241, 188, 241, DG_Narrow}, {164, 169, 170, 189, 209, 210, 215, 181, 188, 241, 188, 241, DG_Painted}, {136, 188, 156, 241, DG_Narrow, false}},
			{{36, 42, 43, 66, 89, 90, 96, 172, 182, 241, 182, 241, DG_Painted}, {166, 172, 173, 192, 211, 212, 218, 171, 180, 241, 180, 241, DG_Painted}, {118, 180, 143, 241, DG_Painted, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, .85}, {1, 2, 1, .85}},
	},
	{
		"glass tower", 135, 187, 160, false, true, 175,
		{
			{{47, 51, 52, 69, 86, 87, 91, 183, 188, 243, 190, 243, DG_Wide}, {167, 172, 173, 188, 204, 205, 209, 183, 188, 243, 190, 243, DG_Wide}, {137, 189, 158, 243, DG_Wide, false}},
			{{44, 49, 50, 68, 85, 86, 91, 179, 185, 243, 190, 243, DG_Wide}, {168, 172, 173, 188, 202, 203, 207, 183, 189, 243, 190, 243, DG_Painted}, {137, 189, 157, 243, DG_Painted, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, 1}, {1, 2, 1, .85}},
	},
	{
		"rusted sheet", 135, 186, 160, false, false, 175,
		{
			{{43, 46, 48, 67, 86, 89, 92, 184, 188, 243, 201, 228, DG_Wide}, {166, 169, 170, 189, 208, 209, 212, 184, 188, 243, 201, 228, DG_Wide}, {138, 190, 157, 243, DG_Wide, true}},
			{{41, 43, 44, 68, 91, 92, 95, 181, 187, 243, 190, 243, DG_Wide}, {169, 172, 173, 191, 208, 209, 212, 184, 189, 243, 190, 243, DG_Painted}, {138, 188, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, 1}, {1, 2, 1, .85}},
	},
	{
		"riveted panels", 137, 189, 158, false, false, 175,
		{
			{{43, 46, 47, 68, 88, 89, 92, 183, 188, 243, 190, 243, DG_Wide}, {166, 169, 170, 188, 207, 208, 211, 183, 189, 243, 190, 243, DG_Wide}, {137, 190, 157, 243, DG_Wide, false}},
			{{39, 42, 43, 68, 92, 93, 96, 182, 187, 243, 190, 243, DG_Wide}, {168, 172, 173, 191, 210, 211, 214, 183, 189, 243, 190, 243, DG_Painted}, {138, 190, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, 1}, {1, 2, 1, .85}},
	},
	{
		"panel block", 136, 186, 160, false, false, 175,
		{
			{{48, 51, 52, 68, 84, 85, 88, 183, 188, 243, 190, 243, DG_Wide}, {169, 172, 173, 188, 202, 203, 207, 183, 190, 243, 190, 243, DG_Wide}, {138, 190, 157, 243, DG_Wide, false}},
			{{37, 40, 41, 68, 95, 96, 99, 180, 184, 246, 200, 232, DG_Wide}, {168, 172, 173, 188, 202, 203, 207, 184, 190, 243, 190, 243, DG_Painted}, {138, 190, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 1, .9}, {1, 2, 1, .85}},
	},
	{
		"glazed tile", 135, 186, 160, false, false, 175,
		{
			{{38, 43, 44, 68, 93, 94, 99, 183, 188, 243, 190, 243, DG_Wide}, {168, 172, 174, 189, 206, 207, 211, 183, 189, 243, 190, 243, DG_Wide}, {138, 190, 157, 243, DG_Wide, false}},
			{{40, 43, 44, 68, 91, 92, 96, 172, 179, 243, 190, 243, DG_Wide}, {168, 172, 173, 191, 210, 211, 214, 172, 179, 243, 190, 243, DG_Painted}, {138, 185, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, 1}, {1, 2, 1, .85}},
	},
	{
		"sheet steel", 136, 187, 159, false, false, 175,
		{
			{{46, 49, 50, 68, 85, 86, 89, 183, 188, 243, 190, 243, DG_Wide}, {168, 172, 173, 188, 202, 203, 207, 183, 188, 243, 190, 243, DG_Wide}, {138, 190, 157, 243, DG_Wide, false}},
			{{39, 42, 43, 67, 91, 92, 96, 180, 187, 246, 200, 232, DG_Wide}, {168, 172, 173, 191, 209, 210, 214, 183, 189, 246, 190, 243, DG_Painted}, {138, 188, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, 1}, {1, 2, 1, .85}},
	},
	{
		"armoured hall", 136, 187, 159, false, false, 175,
		{
			{{43, 46, 50, 68, 85, 89, 92, 182, 188, 243, 201, 228, DG_Wide}, {166, 169, 170, 188, 208, 209, 212, 182, 189, 242, 201, 228, DG_Wide}, {136, 188, 157, 243, DG_Wide, false}},
			{{39, 43, 44, 68, 91, 92, 96, 179, 184, 243, 190, 243, DG_Wide}, {168, 172, 173, 191, 208, 209, 213, 182, 189, 242, 190, 243, DG_Painted}, {138, 188, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 2, 1}, {1, 2, 1, .85}},
	},
	{
		"capsule shell", 136, 188, 159, false, false, 175,
		{
			{{47, 52, 53, 68, 83, 84, 87, 182, 189, 243, 190, 243, DG_Wide}, {167, 172, 173, 188, 203, 204, 208, 182, 189, 242, 190, 243, DG_Wide}, {138, 189, 157, 243, DG_Wide, true}},
			{{47, 52, 53, 68, 83, 84, 87, 182, 189, 243, 190, 243, DG_Wide}, {168, 172, 173, 193, 212, 213, 217, 182, 189, 243, 190, 243, DG_Wide}, {119, 189, 143, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {1, 2, 1, .9}, {1, 2, 1, .85}},
	},
	{
		"ribbed concrete", 135, 187, 160, false, false, 175,
		{
			{{39, 42, 43, 68, 92, 93, 97, 182, 187, 243, 201, 229, DG_Wide}, {166, 169, 170, 189, 209, 210, 213, 183, 188, 243, 201, 229, DG_Wide}, {137, 188, 157, 243, DG_Wide, false}},
			{{39, 42, 43, 68, 92, 93, 97, 182, 187, 243, 201, 229, DG_Wide}, {160, 165, 166, 191, 217, 218, 222, 177, 184, 249, 207, 248, DG_Wide}, {126, 190, 147, 248, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {1, 2, 2, 1}, {1, 1, 1, .85}},
	},
	{
		"patched sheet", 136, 187, 159, false, false, 55,
		{
			{{36, 40, 41, 67, 92, 94, 98, 181, 185, 246, 201, 232, DG_Wide}, {168, 172, 173, 192, 211, 212, 216, 182, 188, 243, 190, 243, DG_Wide}, {137, 188, 159, 243, DG_Wide, true}},
			{{30, 34, 35, 63, 91, 92, 96, 179, 185, 246, 190, 243, DG_Wide}, {168, 172, 173, 197, 220, 221, 224, 183, 188, 244, 190, 243, DG_Wide}, {138, 190, 157, 244, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {2, 2, 1, .9}, {1, 2, 1, .85}},
	},
	{
		"works panels", 136, 190, 159, true, false, 175,
		{
			{{43, 48, 51, 68, 84, 87, 92, 181, 188, 243, 202, 229, DG_Wide}, {167, 172, 173, 188, 204, 205, 210, 181, 189, 243, 190, 243, DG_Wide}, {137, 189, 158, 243, DG_Wide, false}},
			{{43, 48, 54, 68, 83, 87, 92, 181, 187, 243, 202, 229, DG_Wide}, {168, 172, 173, 188, 202, 203, 207, 182, 189, 243, 190, 243, DG_Painted}, {138, 190, 157, 243, DG_Wide, false}},
		},
		{{1, 1, 1, 1}, {1, 2, 2, 1}, {1, 2, 1, .85}},
	},
};


//The slum's doors came out of other buildings.
struct SSalvagedDoors
{
	const char*		szName;
	const char*		szFrom;
};


static const SSalvagedDoors	gasSalvagedDoors[] =
{
	{"container wall", "rusted sheet"}, {"welded plate", "patched sheet"}, {"old capsule", "capsule shell"},
};


const SPaint	gsDoorBlack = {6, 9, 13, false};
const SPaint	gsDoorLine = {5, 8, 12, false};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static const SDoorStyle* FindDoorStyle(const char* szName)
{
	size	ui;

	for (ui = 0; ui < sizeof(gasSalvagedDoors) / sizeof(SSalvagedDoors); ui++)
	{
		if (strcmp(gasSalvagedDoors[ui].szName, szName) == 0)
		{
			szName = gasSalvagedDoors[ui].szFrom;
			break;
		}
	}
	for (ui = 0; ui < sizeof(gasDoorStyles) / sizeof(SDoorStyle); ui++)
	{
		if (strcmp(gasDoorStyles[ui].szName, szName) == 0)
		{
			return &gasDoorStyles[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint Lighter(float64 r, float64 g, float64 b, float64 f)
{
	return Truncate(PyGreater(0, PyLesser(255, r * f)), PyGreater(0, PyLesser(255, g * f)), PyGreater(0, PyLesser(255, b * f)));
}


static SPaint Lighter(const SPaint& sPaint, float64 f) { return Lighter(sPaint.r, sPaint.g, sPaint.b, f); }
static SPaint Lighter(const SFloat64Vec3& sPaint, float64 f) { return Lighter(sPaint.x, sPaint.y, sPaint.z, f); }


//////////////////////////////////////////////////////////////////////////
//
// From one corner to the other, both in it.
//
//////////////////////////////////////////////////////////////////////////
static void FillBox(CSheet* pcSheet, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, const SPaint& sPaint)
{
	pcSheet->FillSquare(iLeft, iTop, iRight - iLeft + 1, iBottom - iTop + 1, sPaint);
}


//////////////////////////////////////////////////////////////////////////
//
// The colour a style's plain wall is on the whole, without what's along its top and bottom.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 FindWallColour(CSheet* pcSheet)
{
	SPaint	sPaint;
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iPixels;
	int32	xCell;
	int32	yCell;
	int32	x;
	int32	y;

	FindWallCell(&xCell, &yCell, WALL_PLAIN_CELL);
	iRed = 0;
	iGreen = 0;
	iBlue = 0;
	for (y = yCell + 10; y < yCell + 80; y++)
	{
		for (x = xCell; x < xCell + WALL_CELL_WIDE; x++)
		{
			sPaint = pcSheet->GetPaint(x, y);
			iRed += sPaint.r;
			iGreen += sPaint.g;
			iBlue += sPaint.b;
		}
	}
	iPixels = 70 * WALL_CELL_WIDE;
	return SFloat64Vec3((float64)iRed / iPixels, (float64)iGreen / iPixels, (float64)iBlue / iPixels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CopyCell(CSheet* pcDest, int32 iTo, CSheet* pcFrom, int32 iFrom)
{
	int32	xTo;
	int32	yTo;
	int32	xFrom;
	int32	yFrom;
	int32	x;
	int32	y;

	FindWallCell(&xTo, &yTo, iTo);
	FindWallCell(&xFrom, &yFrom, iFrom);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			pcDest->Set(xTo + x, yTo + y, pcFrom->Get(xFrom + x, yFrom + y));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's left of the leaf a style's single door had, round the narrower one that slides, is more of its frame.
//
//////////////////////////////////////////////////////////////////////////
static void NarrowDoor(CSheet* pcSheet, const SDoorStyle* psStyle, const SPaint& sFrame)
{
	int32	x;
	int32	y;

	if (psStyle->iWasLeft == 0)
	{
		return;
	}
	for (y = DOOR_TOP; psStyle->bHood && (y < DOOR_TOP + 10); y++)
	{
		for (x = SINGLE_LEFT - 10; x < SINGLE_RIGHT + 11; x++)
		{
			if ((x < SINGLE_LEFT) || (x > SINGLE_RIGHT))
			{
				pcSheet->Set(x, y, pcSheet->Get(x, y + 12));
			}
		}
	}
	for (y = psStyle->iWasTop; y <= DOOR_BOTTOM; y++)
	{
		for (x = psStyle->iWasLeft; x <= psStyle->iWasRight; x++)
		{
			if ((x < SINGLE_LEFT - 1) || (x > SINGLE_RIGHT + 1) || (y < DOOR_TOP - 1))
			{
				pcSheet->SetPaint(x, y, sFrame);
			}
			else if ((x == SINGLE_LEFT - 1) || (x == SINGLE_RIGHT + 1) || (y == DOOR_TOP - 1))
			{
				pcSheet->SetPaint(x, y, gsDoorLine);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of a guide's leaves, with its grip to the right or the left.
//
//////////////////////////////////////////////////////////////////////////
static void DrawLeaf(CSheet* pcSheet, int32 iLeft, int32 iRight, const SFloat64Vec3& sSteel, bool bGlass, bool bGripRight)
{
	const int32	aiPanels[][2] = {{194, 208}, {222, 238}};
	SPaint		sLeaf;
	SPaint		sGlass;
	float64		fDown;
	int32		iGrip;
	int32		x;
	int32		y;
	int32		i;

	sLeaf = Lighter(sSteel, .95);
	FillBox(pcSheet, iLeft, DOOR_TOP, iRight, DOOR_BOTTOM, sLeaf);
	FillBox(pcSheet, iLeft, DOOR_TOP, iLeft, DOOR_BOTTOM, Lighter(sLeaf, 1.35));
	FillBox(pcSheet, iRight, DOOR_TOP, iRight, DOOR_BOTTOM, Lighter(sLeaf, .6));
	FillBox(pcSheet, iLeft, DOOR_TOP, iRight, DOOR_TOP, Lighter(sLeaf, 1.45));
	FillBox(pcSheet, iLeft, DOOR_BOTTOM, iRight, DOOR_BOTTOM, Lighter(sLeaf, .5));
	if (bGlass)
	{
		for (y = 193; y < 234; y++)
		{
			fDown = (y - 193) / 41.0;
			sGlass = Truncate(96 - 50 * fDown, 176 - 82 * fDown, 182 - 78 * fDown);
			for (x = iLeft + 2; x < iRight - 1; x++)
			{
				i = (x + y) % 23;
				pcSheet->SetPaint(x, y, ((i >= 3) && (i <= 5)) ? Lighter(sGlass, 1.25) : sGlass);
			}
		}
		FillBox(pcSheet, iLeft + 2, 212, iRight - 2, 212, Lighter(sSteel, .7));
	}
	else
	{
		for (i = 0; i < 2; i++)
		{
			FillBox(pcSheet, iLeft + 3, aiPanels[i][0], iRight - 3, aiPanels[i][1], Lighter(sLeaf, .8));
			FillBox(pcSheet, iLeft + 3, aiPanels[i][0], iRight - 3, aiPanels[i][0], Lighter(sLeaf, .5));
			FillBox(pcSheet, iLeft + 3, aiPanels[i][1], iRight - 3, aiPanels[i][1], Lighter(sLeaf, 1.3));
		}
	}
	iGrip = bGripRight ? iRight - 3 : iLeft + 2;
	FillBox(pcSheet, iGrip, 212, iGrip + 1, 219, gsDoorBlack);
	FillBox(pcSheet, iGrip, 220, iGrip + 1, 220, Lighter(sSteel, 1.6));
}


//////////////////////////////////////////////////////////////////////////
//
// One of a guide's two double doors, with its lamp and its push buttons.
//
//////////////////////////////////////////////////////////////////////////
static void DrawDouble(CSheet* pcSheet, int32 iLeft, const SFloat64Vec3& sSteel, const SPaint& sFrame, bool bGlass)
{
	int32	iRight;
	int32	x;
	int32	y;

	iRight = iLeft + WALL_CELL_WIDE - 1;
	FillBox(pcSheet, iLeft, DOOR_FRAME_TOP, iRight, DOOR_BOTTOM, sFrame);
	FillBox(pcSheet, iLeft, DOOR_FRAME_TOP, iRight, DOOR_FRAME_TOP, Lighter(sSteel, 1.35));
	FillBox(pcSheet, iLeft, DOOR_FRAME_TOP, iLeft, DOOR_BOTTOM, Lighter(sSteel, .95));
	FillBox(pcSheet, iRight, DOOR_FRAME_TOP, iRight, DOOR_BOTTOM, Lighter(sSteel, .6));
	FillBox(pcSheet, iLeft + DOUBLE_LEAF - 1, 188, iLeft + DOUBLE_JAMB, DOOR_BOTTOM, gsDoorBlack);
	FillBox(pcSheet, iLeft + DOUBLE_LEAF - 1, 187, iLeft + DOUBLE_JAMB, 187, Lighter(sSteel, .9));
	DrawLeaf(pcSheet, iLeft + DOUBLE_LEAF, iLeft + DOUBLE_SEAM - 1, sSteel, bGlass, true);
	DrawLeaf(pcSheet, iLeft + DOUBLE_SEAM, iLeft + DOUBLE_JAMB - 1, sSteel, bGlass, false);
	FillBox(pcSheet, iLeft + DOUBLE_SEAM, DOOR_TOP, iLeft + DOUBLE_SEAM, DOOR_BOTTOM, gsDoorBlack);

	FillBox(pcSheet, iLeft + 7, 171, iLeft + 32, 179, gsDoorBlack);
	FillBox(pcSheet, iLeft + 8, 172, iLeft + 31, 178, Rgb(60, 150, 150));
	FillBox(pcSheet, iLeft + 9, 173, iLeft + 30, 177, Rgb(128, 240, 232));
	FillBox(pcSheet, iLeft + 11, 174, iLeft + 28, 175, Rgb(210, 255, 250));

	FillBox(pcSheet, iLeft + 36, 208, iLeft + 39, 217, gsDoorBlack);
	for (y = 209; y <= 215; y += 2)
	{
		for (x = iLeft + 36; x < iLeft + 40; x += 2)
		{
			pcSheet->SetPaint(x, y, ((y == 209) && (x == iLeft + 36)) ? Rgb(230, 180, 90) : Rgb(120, 220, 210));
			pcSheet->SetPaint(x + 1, y, Rgb(40, 60, 64));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawDoorGuide(CSheet* pcDest, const SWallStyle* psStyle, int32 iTake)
{
	const SDoorStyle*	psDoors;
	CSheet				cWall;
	CChars				szFile;
	SFloat64Vec3		sWall;
	SFloat64Vec3		sSteel;
	SPaint				sFrame;
	bool				bResult;
	int32				i;

	szFile.Init(PICTURES_FOLDER "Facades/");
	szFile.Append(psStyle->szName);
	if (iTake > 1)
	{
		szFile.Append(" ")->Append(iTake);
	}
	szFile.Append(".png");
	psDoors = FindDoorStyle(psStyle->szName);
	bResult = (psDoors != NULL) && cWall.LoadWhole(szFile.Text());
	szFile.Kill();
	if (!bResult)
	{
		return false;
	}
	pcDest->Init(cWall.GetWidth(), cWall.GetHeight());
	pcDest->Copy(&cWall);
	for (i = WALL_CELLS_ACROSS; i < WALL_CELLS; i++)
	{
		CopyCell(pcDest, i, &cWall, (i == SINGLE_CELL) ? SINGLE_CELL : WALL_PLAIN_CELL);
	}
	sWall = FindWallColour(&cWall);
	sSteel.Init(sWall.x * .75 + 92 * .25, sWall.y * .75 + 108 * .25, sWall.z * .75 + 116 * .25);
	sFrame = Lighter(sWall, .32);
	DrawDouble(pcDest, STEEL_LEFT, sSteel, sFrame, false);
	DrawDouble(pcDest, GLASS_LEFT, sSteel, sFrame, true);
	NarrowDoor(pcDest, psDoors, sFrame);
	DrawLeaf(pcDest, SINGLE_LEFT, SINGLE_RIGHT, sSteel, psDoors->bGlass, true);
	FillBox(pcDest, SINGLE_LEFT - 1, DOOR_TOP - 2, SINGLE_RIGHT + 1, DOOR_TOP - 1, gsDoorBlack);
	cWall.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which pixel of so many is seen at one of more or fewer: those at the ends as they are, and the rest squeezed or stretched.
//
//////////////////////////////////////////////////////////////////////////
static int32 Squeeze(int32 iTo, int32 iWide, int32 iFrom, int32 iFromWide, int32 iEnd)
{
	if (iWide == iFromWide)
	{
		return iFrom + iTo;
	}
	iEnd = Lesser(iEnd, iWide / 2);
	if (iTo < iEnd)
	{
		return iFrom + iTo;
	}
	if (iTo >= iWide - iEnd)
	{
		return iFrom + iFromWide - (iWide - iTo);
	}
	return iFrom + iEnd + (int32)((iTo - iEnd + .5) * (iFromWide - 2 * iEnd) / (iWide - 2 * iEnd));
}


//////////////////////////////////////////////////////////////////////////
//
// Part of a painting, from one corner to the other, made to fit a part of a sheet.
//
//////////////////////////////////////////////////////////////////////////
static void Fit(CSheet* pcDest, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, CSheet* pcPainted, int32 iFromLeft, int32 iFromTop, int32 iFromRight, int32 iFromBottom, int32 iEndAcross, int32 iEndDown,
	float64 fLight)
{
	int32	xFrom;
	int32	yFrom;
	int32	x;
	int32	y;

	for (y = iTop; y <= iBottom; y++)
	{
		yFrom = Squeeze(y - iTop, iBottom - iTop + 1, iFromTop, iFromBottom - iFromTop + 1, iEndDown);
		for (x = iLeft; x <= iRight; x++)
		{
			xFrom = Squeeze(x - iLeft, iRight - iLeft + 1, iFromLeft, iFromRight - iFromLeft + 1, iEndAcross);
			pcDest->SetPaint(x, y, Lighter(pcPainted->GetPaint(xFrom, yFrom), fLight));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Glass has as much more blue in it than red.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGlass(const SPaint& sPaint) { return sPaint.b - sPaint.r > 45; }


//////////////////////////////////////////////////////////////////////////
//
// One let into a leaf, over whatever was painted there: round it is the leaf's own steel from above it, or the glass beside it.
//
//////////////////////////////////////////////////////////////////////////
static void PutGrip(CSheet* pcSheet, int32 iGrip, int32 iFrom, int32 iTo, int32 iGlass)
{
	SPaint	sSteel;
	int32	x;
	int32	y;

	for (x = iFrom; x <= iTo; x++)
	{
		sSteel = pcSheet->GetPaint(x, GRIP_TOP - GRIP_PLAIN);
		for (y = GRIP_TOP - GRIP_ROUND; y <= GRIP_TOP + GRIP_HIGH + GRIP_ROUND; y++)
		{
			pcSheet->SetPaint(x, y, IsGlass(sSteel) ? pcSheet->GetPaint(iGlass, y) : sSteel);
		}
	}
	for (x = iGrip; x < iGrip + 2; x++)
	{
		FillBox(pcSheet, x, GRIP_TOP, x, GRIP_TOP + GRIP_HIGH - 1, Rgb(7, 10, 14));
		sSteel = pcSheet->GetPaint(x, GRIP_TOP - GRIP_PLAIN);
		pcSheet->SetPaint(x, GRIP_TOP + GRIP_HIGH, Rgb(Lesser(255, (int32)(sSteel.r * 1.7) + 14), Lesser(255, (int32)(sSteel.g * 1.7) + 14), Lesser(255, (int32)(sSteel.b * 1.7) + 14)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its frame, its leaves with nothing across where they meet, its lamp and its push buttons.
//
//////////////////////////////////////////////////////////////////////////
static void PutDouble(CSheet* pcDest, int32 iLeft, CSheet* pcPainted, const SPaintedDouble* psFrom, CSheet* pcLamp, int32 iLamp)
{
	int32	iRight;
	int32	iSeam;
	int32	iJamb;
	int32	iWide;
	int32	x;
	int32	y;

	iRight = iLeft + WALL_CELL_WIDE - 1;
	iSeam = iLeft + DOUBLE_SEAM;
	iJamb = iLeft + DOUBLE_JAMB;
	Fit(pcDest, iLeft, DOOR_FRAME_TOP, iRight, DOOR_TOP - 1, pcPainted, psFrom->iFrameLeft, psFrom->iFrameTop, psFrom->iFrameRight, psFrom->iTop - 1, 6, 2, 1);
	Fit(pcDest, iLeft, DOOR_TOP, iLeft + DOUBLE_LEAF - 1, DOOR_BOTTOM, pcPainted, psFrom->iFrameLeft, psFrom->iSideTop, psFrom->iInnerLeft, psFrom->iSideBottom, 2, 6, 1);
	Fit(pcDest, iJamb, DOOR_TOP, iRight, DOOR_BOTTOM, pcPainted, psFrom->iInnerRight, psFrom->iSideTop, psFrom->iFrameRight, psFrom->iSideBottom, 2, 6, 1);
	Fit(pcDest, iLeft + DOUBLE_LEAF, DOOR_TOP, iSeam - 1, DOOR_BOTTOM, pcPainted, psFrom->iLeafLeft, psFrom->iTop, psFrom->iSeam - 1, psFrom->iBottom, 5, 6, 1);
	Fit(pcDest, iSeam + 1, DOOR_TOP, iJamb - 1, DOOR_BOTTOM, pcPainted, psFrom->iSeam + 1, psFrom->iTop, psFrom->iLeafRight, psFrom->iBottom, 5, 6, 1);
	FillBox(pcDest, iSeam, DOOR_TOP, iSeam, DOOR_BOTTOM, gsDoorLine);
	Fit(pcDest, iLeft + 7, TUBE_TOP, iLeft + 6 + TUBE_WIDE, TUBE_BOTTOM, pcLamp, iLamp, TUBE_TOP, iLamp + TUBE_WIDE - 1, TUBE_BOTTOM, 3, 6, 1);
	if (psFrom->eGrips != DG_Painted)
	{
		iWide = (psFrom->eGrips == DG_Wide) ? 1 : 0;
		PutGrip(pcDest, iSeam - 4, iSeam - 5 - iWide, iSeam - 2 + iWide, iSeam - 6 - iWide);
		PutGrip(pcDest, iSeam + 2, iSeam + 1, iSeam + 5 + iWide, iSeam + 6 + iWide);
	}

	FillBox(pcDest, iJamb, 208, iJamb + 3, 217, Rgb(8, 11, 15));
	for (y = 209; y <= 215; y += 2)
	{
		for (x = 0; x < 4; x += 2)
		{
			pcDest->SetPaint(iJamb + x, y, ((y == 209) && (x == 2)) ? Rgb(236, 176, 84) : Rgb(128, 226, 216));
			pcDest->SetPaint(iJamb + x + 1, y, Rgb(38, 56, 60));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same wall, with the windows and the plain wall where the game's guide has them.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDoubles(CSheet* pcDest, CSheet* pcFirst, const SDoorStyle* psDoors, const SDoorLook* psLook, CSheet* acPaintings)
{
	int32	i;

	pcDest->Init(pcFirst->GetWidth(), pcFirst->GetHeight());
	pcDest->Copy(pcFirst);
	for (i = 2; i < WALL_CELLS; i++)
	{
		CopyCell(pcDest, i, pcFirst, (i == 3) ? 0 : ((i == 4) ? 1 : WALL_PLAIN_CELL));
	}
	PutDouble(pcDest, STEEL_LEFT, &acPaintings[psLook->iSteel - 1], &psDoors->asPaintings[psLook->iSteel - 1].sSteel, &acPaintings[0], TUBE_LEFT);
	PutDouble(pcDest, GLASS_LEFT, &acPaintings[psLook->iGlass - 1], &psDoors->asPaintings[psLook->iGlass - 1].sGlass, &acPaintings[0], psDoors->iGlassTube);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PutSingle(CSheet* pcDest, const SDoorStyle* psDoors, const SDoorLook* psLook, CSheet* pcPainted)
{
	const SPaintedLeaf*	psLeaf;
	int32				iWide;
	int32				x;
	int32				y;

	psLeaf = &psDoors->asPaintings[psLook->iSingle - 1].sSingle;
	NarrowDoor(pcDest, psDoors, Lighter(FindWallColour(pcDest), .32));
	Fit(pcDest, SINGLE_LEFT, DOOR_TOP, SINGLE_RIGHT, DOOR_BOTTOM, pcPainted, psLeaf->iLeft, psLeaf->iTop, psLeaf->iRight, psLeaf->iBottom, 5, 6, psLook->fLight);
	for (y = LATCH_TOP; psLeaf->bLatch && (y < LATCH_TOP + LATCH_HIGH); y++)
	{
		for (x = SINGLE_LEFT + 1; x < SINGLE_LEFT + LATCH_WIDE; x++)
		{
			pcDest->Set(x, y, pcDest->Get(SINGLE_LEFT + LATCH_WIDE, y));
		}
	}
	if (psLeaf->eGrips != DG_Painted)
	{
		iWide = (psLeaf->eGrips == DG_Wide) ? 1 : 0;
		PutGrip(pcDest, SINGLE_RIGHT - 3, SINGLE_RIGHT - 5 - iWide, SINGLE_RIGHT - 1 + iWide, SINGLE_RIGHT - 6 - iWide);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The style's single door as it's finished, with the left leaf of its glass double one in it.
//
//////////////////////////////////////////////////////////////////////////
static void PutGlassSingle(CSheet* pcDest, CSheet* pcFirst, const SDoorStyle* psDoors, const SDoorLook* psLook, CSheet* acPaintings)
{
	const SPaintedDouble*	psFrom;
	int32					iLeft;
	int32					xTo;
	int32					yTo;
	int32					xFrom;
	int32					yFrom;
	int32					iWide;

	psFrom = &psDoors->asPaintings[psLook->iGlass - 1].sGlass;
	CopyCell(pcDest, SINGLE_GLASS_CELL, pcFirst, SINGLE_CELL);
	FindWallCell(&xTo, &yTo, SINGLE_GLASS_CELL);
	FindWallCell(&xFrom, &yFrom, SINGLE_CELL);
	iLeft = SINGLE_LEFT + xTo - xFrom;
	Fit(pcDest, iLeft, DOOR_TOP, iLeft + SINGLE_RIGHT - SINGLE_LEFT, DOOR_BOTTOM, &acPaintings[psLook->iGlass - 1], psFrom->iLeafLeft, psFrom->iTop, psFrom->iSeam - 1, psFrom->iBottom, 5, 6, 1);
	if (psFrom->eGrips != DG_Painted)
	{
		iWide = (psFrom->eGrips == DG_Wide) ? 1 : 0;
		PutGrip(pcDest, iLeft + SINGLE_RIGHT - SINGLE_LEFT - 3, iLeft + SINGLE_RIGHT - SINGLE_LEFT - 5 - iWide, iLeft + SINGLE_RIGHT - SINGLE_LEFT - 1 + iWide, iLeft + SINGLE_RIGHT - SINGLE_LEFT - 6 - iWide);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool FinishDoors(CSheet* pcFirst, const SWallStyle* psStyle, int32 iTake, const char* szFolder)
{
	const SDoorStyle*	psDoors;
	const SDoorLook*	psLook;
	CSheet				acPaintings[DOOR_PAINTINGS];
	CSheet				cDoubles;
	CChars				szFile;
	bool				bResult;
	int32				i;

	psDoors = FindDoorStyle(psStyle->szName);
	if (psDoors == NULL)
	{
		return false;
	}
	psLook = &psDoors->asLooks[iTake - 1];
	bResult = true;
	for (i = 0; i < DOOR_PAINTINGS; i++)
	{
		szFile.Init(psDoors->szName);
		szFile.Append(" doors ")->Append(i + 1);
		bResult = LoadWallSheet(&acPaintings[i], "painted/", szFile.Text(), ".png") && bResult;
		szFile.Kill();
	}
	if (bResult)
	{
		PutSingle(pcFirst, psDoors, psLook, &acPaintings[psLook->iSingle - 1]);
		MakeDoubles(&cDoubles, pcFirst, psDoors, psLook, acPaintings);
		PutGlassSingle(&cDoubles, pcFirst, psDoors, psLook, acPaintings);
		szFile.Init(szFolder);
		szFile.Append(psStyle->szName)->Append(" doors");
		if (iTake > 1)
		{
			szFile.Append(" ")->Append(iTake);
		}
		szFile.Append(".png");
		bResult = cDoubles.SaveChanged(szFile.Text());
		szFile.Kill();
		cDoubles.Kill();
	}
	for (i = 0; i < DOOR_PAINTINGS; i++)
	{
		acPaintings[i].Kill();
	}
	return bResult;
}

