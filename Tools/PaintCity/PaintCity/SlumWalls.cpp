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
#include <string.h>
#include "SiberCityLib/BuildingLooks.h"
#include "SiberCityLib/Facades.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/Guide.h"
#include "ModelPaints.h"
#include "PythonMath.h"
#include "SlumWalls.h"


#define SLUM_PIECES			"patched sheet"		//Whose windows, doors and shutters the slum's walls have to start with.
#define SLUM_SLAB			90					//From there down a storey's wall is the edge of the floor under it.
#define CONTAINER_BEAM		5
#define CONTAINER_RIB		5
#define CAPSULE_SEAM		45
#define CAPSULE_CORNER		4

#define TIN_ACROSS			240		//A slab of roof's picture, and how many fine cells of roof it is each way.
#define TIN_DOWN			120
#define TIN_CELLS			24
#define TIN_STRIP			4		//How wide a sheet of tin is, and how many of them there are one after another in a strip.
#define TIN_LONG			3
#define TIN_PATCHES			5
#define SHACK_STRIP			6		//The same of a shack's, and how far apart its ribs are.
#define SHACK_LONG			12
#define SHACK_RIB			1

#define SHACK_SHEETS		4		//Sheets across a game cell of a shack's wall, and how many pixels one and its ribs are.
#define SHACK_SHEET_WIDE	(WALL_CELL_WIDE / SHACK_SHEETS)
#define SHACK_WALL_RIB		5
#define SHACK_LOOKS			3		//Of each style, as every style has.


struct SWeldedPlate
{
	int32	iLeft;
	int32	iTop;
	int32	iRight;		//The last of it.
	int32	iBottom;
	SPaint	sPaint;
};


typedef SPaint (*SlumPaintFunc)(int32 x, int32 y);


struct SSlumWall
{
	const char*		szStyle;
	SlumPaintFunc	fPaint;
};


static const SWeldedPlate	gasWeldedPlates[] =
{
	{0, 0, 22, 36, {84, 98, 94, false}}, {23, 0, 39, 24, {66, 80, 82, false}}, {23, 25, 39, 59, {92, 100, 92, false}}, {0, 37, 22, 59, {60, 76, 78, false}},
	{0, 60, 14, 89, {74, 90, 84, false}}, {15, 60, 39, 89, {82, 92, 94, false}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetSlumChance(int32 x, int32 y) { return (((uint32)x * 73856093u) ^ ((uint32)y * 19349663u)) % 1000 / 1000.0; }


//////////////////////////////////////////////////////////////////////////
//
// Ribbed, between a beam at its top and one at its bottom.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintContainer(int32 x, int32 y)
{
	const SPaint	sTeal = {54, 98, 95, false};
	const float64	afBeam[CONTAINER_BEAM] = {1.45, 1.15, 1.05, 1, .5};
	const float64	afRib[CONTAINER_RIB] = {1.25, 1.08, .96, .66, .86};

	if (y < CONTAINER_BEAM)
	{
		return Times(sTeal, afBeam[y]);
	}
	if (y >= SLUM_SLAB - CONTAINER_BEAM)
	{
		return Times(sTeal, afBeam[y - (SLUM_SLAB - CONTAINER_BEAM)]);
	}
	if (SLUM_SLAB - CONTAINER_BEAM - y < GetSlumChance(x / 2, 7) * 14 - 7)
	{
		return Times(Rgb(98, 66, 48), afRib[x % CONTAINER_RIB]);
	}
	return Times(sTeal, afRib[x % CONTAINER_RIB]);
}


//////////////////////////////////////////////////////////////////////////
//
// Odd plates, each riveted round its edge.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintWelded(int32 x, int32 y)
{
	const SWeldedPlate*	psPlate;
	size				ui;
	int32				iIn;

	psPlate = gasWeldedPlates;
	for (ui = 0; ui < sizeof(gasWeldedPlates) / sizeof(SWeldedPlate); ui++)
	{
		if ((x >= gasWeldedPlates[ui].iLeft) && (x <= gasWeldedPlates[ui].iRight) && (y >= gasWeldedPlates[ui].iTop) && (y <= gasWeldedPlates[ui].iBottom))
		{
			psPlate = &gasWeldedPlates[ui];
		}
	}
	if ((x == psPlate->iRight) || (y == psPlate->iBottom))
	{
		return Times(psPlate->sPaint, .45);
	}
	if ((x == psPlate->iLeft) || (y == psPlate->iTop))
	{
		return Times(psPlate->sPaint, 1.25);
	}
	iIn = Lesser(Lesser(x - psPlate->iLeft, psPlate->iRight - x), Lesser(y - psPlate->iTop, psPlate->iBottom - y));
	if ((iIn == 2) && ((x - psPlate->iLeft - 2) % 6 == 0) && ((y - psPlate->iTop - 2) % 6 == 0))
	{
		return Times(psPlate->sPaint, 1.5);
	}
	return psPlate->sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// Pale panels with round corners, two to a storey, and a faded stripe.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintCapsule(int32 x, int32 y)
{
	const SPaint	sPale = {140, 143, 129, false};
	int32			iTop;
	int32			iBottom;
	int32			iAcross;
	int32			iDown;

	iTop = (y < CAPSULE_SEAM) ? 1 : CAPSULE_SEAM + 1;
	iBottom = (y < CAPSULE_SEAM) ? CAPSULE_SEAM - 1 : SLUM_SLAB - 2;
	iAcross = Lesser(x - 1, WALL_CELL_WIDE - 1 - x);
	iDown = Lesser(y - iTop, iBottom - y);
	if ((iAcross < 0) || (iDown < 0) || ((iAcross < CAPSULE_CORNER) && (iDown < CAPSULE_CORNER) && (iAcross + iDown < CAPSULE_CORNER - 1)))
	{
		return Rgb(58, 64, 60);
	}
	if (y == iTop)
	{
		return Times(sPale, 1.18);
	}
	if ((y == iBottom) || (x == WALL_CELL_WIDE - 1))
	{
		return Times(sPale, .8);
	}
	if ((y >= 74) && (y <= 77))
	{
		return Rgb(146, 104, 72);
	}
	if (y - iTop < GetSlumChance(x, 3) * 26 - 14)
	{
		return Times(sPale, .86);
	}
	return sPale;
}


static const SSlumWall	gasSlumWalls[] =
{
	{"container wall", PaintContainer}, {"welded plate", PaintWelded}, {"old capsule", PaintCapsule},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintSlumWall(const SSlumWall* psWall, int32 x, int32 y)
{
	if (y < SLUM_SLAB)
	{
		return psWall->fPaint(x, y);
	}
	return (y == SLUM_SLAB) ? Rgb(58, 70, 70) : Rgb(24, 32, 35);
}


//////////////////////////////////////////////////////////////////////////
//
// Another style's pieces on a slum's wall.
//
//////////////////////////////////////////////////////////////////////////
static void DrawSlumWall(CSheet* pcDest, const SSlumWall* psWall, CSheet* pcGuide, CSheet* pcPieces)
{
	int32	xPlain;
	int32	yPlain;
	int32	xCell;
	int32	yCell;
	int32	iCell;
	int32	x;
	int32	y;

	FindWallCell(&xPlain, &yPlain, WALL_PLAIN_CELL);
	pcDest->Init(GUIDE_SIZE, GUIDE_SIZE);
	pcDest->Copy(pcPieces);
	for (iCell = 0; iCell < WALL_CELLS; iCell++)
	{
		FindWallCell(&xCell, &yCell, iCell);
		for (y = 0; y < WALL_CELL_HIGH; y++)
		{
			for (x = 0; x < WALL_CELL_WIDE; x++)
			{
				if (IsSame(pcGuide->GetPaint(xCell + x, yCell + y), pcGuide->GetPaint(xPlain + x, yPlain + y)))
				{
					pcDest->SetPaint(xCell + x, yCell + y, PaintSlumWall(psWall, x, y));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawSlumWalls(void)
{
	CSheet	cGuide;
	CSheet	cPieces;
	CSheet	cWall;
	CChars	szFile;
	bool	bResult;
	size	ui;

	if (!LoadWallSheet(&cGuide, "guides/", SLUM_PIECES, ".png"))
	{
		return false;
	}
	bResult = cPieces.LoadWhole(PICTURES_FOLDER "Facades/" SLUM_PIECES ".png");
	for (ui = 0; bResult && (ui < sizeof(gasSlumWalls) / sizeof(SSlumWall)); ui++)
	{
		DrawSlumWall(&cWall, &gasSlumWalls[ui], &cGuide, &cPieces);
		szFile.Init(WALL_SHEETS_FOLDER "before/");
		szFile.Append(gasSlumWalls[ui].szStyle)->Append(".png");
		bResult = cWall.SaveChanged(szFile.Text());
		szFile.Kill();
		cWall.Kill();
	}
	cPieces.Kill();
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetTinCell(float64 f) { return f - floor(f / TIN_CELLS) * TIN_CELLS; }


//////////////////////////////////////////////////////////////////////////
//
// Rust, in blotches some fine cells wide that go on from one slab to the next.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetRust(float64 x, float64 y, int32 iSeed)
{
	const float64	fWide = 1.5;
	float64			afCorners[4];
	float64			fAcross;
	float64			fDown;
	int32			iAcross;
	int32			iDown;
	int32			iAround;
	int32			i;

	iAround = (int32)(TIN_CELLS / fWide);
	iAcross = (int32)(x / fWide);
	iDown = (int32)(y / fWide);
	fAcross = x / fWide - iAcross;
	fDown = y / fWide - iDown;
	for (i = 0; i < 4; i++)
	{
		afCorners[i] = GetSlumChance((iAcross + (i & 1)) % iAround + iSeed, (iDown + (i >> 1)) % iAround + 40);
	}
	return (afCorners[0] * (1 - fAcross) + afCorners[1] * fAcross) * (1 - fDown) + (afCorners[2] * (1 - fAcross) + afCorners[3] * fAcross) * fDown;
}


//////////////////////////////////////////////////////////////////////////
//
// Odd sheets of tin, one overlapping the next down the roof, with plates over the worst of the holes.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintTinRoof(float64 x, float64 y, int32 iSeed)
{
	const SPaint	asTins[] = {{88, 100, 98, false}, {60, 88, 86, false}, {80, 92, 90, false}, {82, 94, 72, false}, {112, 116, 106, false}, {88, 100, 98, false}, {104, 72, 60, false}, {70, 84, 92, false}};
	SPaint			sTin;
	float64			fAlong;
	float64			fAcross;
	float64			fDown;
	float64			fPatch;
	int32			iStrip;
	int32			iSheet;
	int32			i;

	for (i = 0; i < TIN_PATCHES; i++)
	{
		fPatch = 1.8 + 1.4 * GetSlumChance(i + iSeed, 21);
		fAcross = GetTinCell(x - TIN_CELLS * GetSlumChance(i + iSeed, 11));
		fDown = GetTinCell(y - TIN_CELLS * GetSlumChance(i + iSeed, 13));
		if ((fAcross < fPatch) && (fDown < fPatch))
		{
			sTin = (i & 1) ? Rgb(118, 124, 114) : Rgb(66, 80, 82);
			if ((fAcross > fPatch - .25) || (fDown > fPatch - .25))
			{
				return Times(sTin, .42);
			}
			return ((fabs(fAcross - .5) < .15) || (fabs(fAcross - fPatch + .7) < .15)) && ((fabs(fDown - .5) < .2) || (fabs(fDown - fPatch + .7) < .2)) ? Times(sTin, 1.5) : sTin;
		}
	}

	iStrip = (int32)(x / TIN_STRIP);
	fAcross = x - iStrip * TIN_STRIP;
	fAlong = GetTinCell(y - TIN_CELLS * GetSlumChance(iStrip + iSeed, 5));
	iSheet = (int32)(fAlong / (TIN_CELLS / TIN_LONG));
	fDown = fAlong - iSheet * (TIN_CELLS / TIN_LONG);
	sTin = asTins[(int32)(GetSlumChance(iStrip * TIN_LONG + iSheet + iSeed, 9) * 8)];
	if (fDown > TIN_CELLS / TIN_LONG - .3)
	{
		return Times(sTin, .45);
	}
	if (fAcross < .22)
	{
		return Times(sTin, .55);
	}
	if (GetRust(x, y, iSeed) > ((fDown > 5.5) ? .72 : .87))
	{
		sTin = Rgb(98, 68, 52);
	}
	if ((fDown > TIN_CELLS / TIN_LONG - 1) && (PyMod(fAcross, 1.2) < .25) && (PyMod(fDown, .8) < .4))
	{
		return Times(sTin, 1.45);
	}
	return Times(sTin, (PyMod(fAcross, .8) < .28) ? .78 : ((PyMod(fAcross, .8) < .5) ? 1.12 : 1));
}


//////////////////////////////////////////////////////////////////////////
//
// A shack's: long sheets side by side, each from somewhere else, with their ribs down the slope, which is along y.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintShackRoof(float64 x, float64 y, int32 iSeed)
{
	const SPaint	asSheets[] = {{84, 100, 98, false}, {70, 90, 92, false}, {108, 62, 46, false}, {96, 108, 102, false}, {78, 98, 98, false}, {98, 58, 44, false}, {66, 82, 86, false}, {104, 68, 50, false}};
	SPaint			sSheet;
	float64			fAcross;
	float64			fDown;
	float64			fRib;
	int32			iStrip;

	iStrip = (int32)(x / SHACK_STRIP);
	fAcross = x - iStrip * SHACK_STRIP;
	fDown = GetTinCell(y - SHACK_LONG * GetSlumChance(iStrip + iSeed, 5));
	sSheet = asSheets[(iStrip * 3 + (int32)(fDown / SHACK_LONG) * 5 + iSeed) % (sizeof(asSheets) / sizeof(SPaint))];
	fDown = PyMod(fDown, SHACK_LONG);
	if (GetRust(x, y, iSeed) > .86)
	{
		sSheet = Rgb(92, 62, 48);
	}
	if ((fAcross < .2) || (fDown > SHACK_LONG - .3))
	{
		return Times(sSheet, .55);
	}
	fRib = PyMod(fAcross, SHACK_RIB);
	return Times(sSheet, (fRib < .3) ? .68 : ((fRib < .6) ? 1.16 : 1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawTinRoofs(void)
{
	const char*	aszNames[] = {"tin roof slab.png", "mended tin roof slab.png", "shack roof slab.png", "rusted shack roof slab.png"};
	CSheet		cSlab;
	CChars		szFile;
	float64		fAcross;
	float64		fDown;
	bool		bResult;
	int32		x;
	int32		y;
	int32		i;

	bResult = true;
	for (i = 0; bResult && (i < 4); i++)
	{
		cSlab.Init(TIN_ACROSS, TIN_DOWN);
		for (y = 0; y < TIN_DOWN; y++)
		{
			for (x = 0; x < TIN_ACROSS; x++)
			{
				fAcross = (x + .5 - TIN_ACROSS / 2) / 5;
				fDown = (y + .5) / 2.5;
				if (i < 2)
				{
					cSlab.SetPaint(x, y, PaintTinRoof(GetTinCell((fDown + fAcross) / 2), GetTinCell((fDown - fAcross) / 2), i * 50));
				}
				else
				{
					cSlab.SetPaint(x, y, PaintShackRoof(GetTinCell((fDown + fAcross) / 2), GetTinCell((fDown - fAcross) / 2), i - 2));
				}
			}
		}
		szFile.Init(PICTURES_FOLDER "Grounds/");
		szFile.Append(aszNames[i]);
		bResult = cSlab.SaveChanged(szFile.Text());
		szFile.Kill();
		cSlab.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Sheets that stand on their ends, of grey and blue steel or rusted through, and the rust on the others is creeping up them.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintShackWall(int32 x, int32 y, bool bRusted, int32 iLook)
{
	const SPaint	asGreys[] = {{72, 92, 94, false}, {58, 76, 80, false}, {84, 100, 96, false}, {64, 86, 90, false}};
	const SPaint	asRusts[] = {{104, 62, 44, false}, {82, 50, 38, false}, {112, 72, 48, false}, {92, 58, 42, false}};
	const float64	afRib[SHACK_WALL_RIB] = {.62, 1.16, 1.04, .94, .82};
	SPaint			sSheet;
	int32			iSheet;
	int32			iOdd;
	int32			iIn;

	iSheet = x / SHACK_SHEET_WIDE;
	iIn = x % SHACK_SHEET_WIDE;
	iOdd = (iLook + 2) % SHACK_SHEETS;
	sSheet = ((iSheet == iOdd) != bRusted) ? asRusts[(iSheet + iLook) % SHACK_SHEETS] : asGreys[(iSheet + iLook) % SHACK_SHEETS];
	if (WALL_CELL_HIGH - y < GetSlumChance(x / 2 + iLook * 31, 17) * 26 - 4)
	{
		sSheet = Rgb(86, 54, 40);
	}
	if (iIn == 0)
	{
		return Times(sSheet, .45);
	}
	if ((iIn % SHACK_WALL_RIB == 1) && ((y == 8) || (y == 50) || (y == 88)))
	{
		return Times(sSheet, .4);		//Its nails.
	}
	return Times(sSheet, afRib[iIn % SHACK_WALL_RIB]);
}


//////////////////////////////////////////////////////////////////////////
//
// A door of two sheets on a frame, with a bolt.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintShackDoor(int32 x, int32 y)
{
	const SPaint	sDoor = {62, 82, 88, false};

	if ((y > 60) && (y < 64) && (x > 25) && (x < 29))
	{
		return Rgb(150, 156, 142);
	}
	if ((y == 40) || (y == 84))
	{
		return Times(sDoor, 1.3);
	}
	return Times(sDoor, (x % 5 == 0) ? .6 : ((x % 5 == 1) ? 1.15 : .95));
}


//////////////////////////////////////////////////////////////////////////
//
// Over its guide, by what each place of that is.
//
//////////////////////////////////////////////////////////////////////////
static void PaintShackSheet(CSheet* pcSheet, uint16 uiWall, int32 iLook)
{
	ARGB32	sGuide;
	int32	xCell;
	int32	yCell;
	int32	iCell;
	int32	x;
	int32	y;

	for (iCell = 0; iCell < WALL_CELLS; iCell++)
	{
		FindWallCell(&xCell, &yCell, iCell);
		for (y = 0; y < WALL_CELL_HIGH; y++)
		{
			for (x = 0; x < WALL_CELL_WIDE; x++)
			{
				sGuide = pcSheet->Get(xCell + x, yCell + y);
				if (sGuide == GetSideColour(uiWall, CS_South))
				{
					pcSheet->SetPaint(xCell + x, yCell + y, PaintShackWall(x, y, uiWall == FK_RustedShackSheet, iLook));
				}
				else if (sGuide == GetSideColour(FK_Door, CS_South))
				{
					pcSheet->SetPaint(xCell + x, yCell + y, PaintShackDoor(x, y));
				}
				else if ((sGuide == GetSideColour(FK_SteelGirder, CS_South)) || (sGuide == GetSideColour(FK_WindowFrame, CS_South)))
				{
					pcSheet->SetPaint(xCell + x, yCell + y, ((x % 5 == 0) || (y % 6 == 0)) ? Rgb(44, 54, 56) : Rgb(34, 42, 44));
				}
				else if (sGuide == GetSideColour(FK_GlassPane, CS_South))
				{
					pcSheet->SetPaint(xCell + x, yCell + y, ((x + y) % 9 < 2) ? Rgb(34, 50, 56) : Rgb(20, 30, 36));
				}
				else if ((sGuide == GetSideColour(FK_LitGlassPane, CS_South)) || (sGuide == GetSideColour(FK_BlindLitGlassPane, CS_South)))
				{
					pcSheet->SetPaint(xCell + x, yCell + y, Rgb(240, 176, 96));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawShackWalls(void)
{
	const uint8		auiStyles[] = {BS_ShackSheet, BS_RustedShack};
	const char*		aszEnds[] = {"", " more"};
	CSheet			cSheet;
	CChars			szFile;
	bool			bResult;
	size			ui;
	int32			iSheet;
	int32			iLook;

	static_assert(SHACK_LOOKS == LOOK_SHEETS, "A sheet for each.");
	bResult = true;
	for (ui = 0; ui < sizeof(auiStyles); ui++)
	{
		for (iSheet = 0; iSheet < 2; iSheet++)
		{
			for (iLook = 0; bResult && (iLook < SHACK_LOOKS); iLook++)
			{
				cSheet.Init();
				DrawFacadeSheet(&cSheet, auiStyles[ui], (iSheet == 0) ? FS_First : FS_More);
				PaintShackSheet(&cSheet, gasBuildingStyles[auiStyles[ui]].uiWall, iLook);
				szFile.Init(PICTURES_FOLDER "Facades/");
				szFile.Append(gasBuildingStyles[auiStyles[ui]].szName)->Append(aszEnds[iSheet]);
				if (iLook > 0)
				{
					szFile.Append(" ")->Append(iLook + 1);
				}
				szFile.Append(".png");
				bResult = cSheet.SaveChanged(szFile.Text());
				szFile.Kill();
				cSheet.Kill();
			}
		}
	}
	return bResult;
}

