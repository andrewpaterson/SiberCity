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
#include "SiberCityLib/AreaMarks.h"
#include "ShotMarks.h"
#include "WallSheets.h"


#define MARK_PAINTINGS		2
#define CRACK_LEFT			144		//The cracked window that was painted, and where the shot hit it.
#define CRACK_TOP			158
#define CRACK_RIGHT			213
#define CRACK_BOTTOM		193
#define CRACK_HIT_X			164
#define CRACK_HIT_Y			176
#define SMASHED_LEFT		10			//The smashed window that was painted.
#define SMASHED_TOP			24
#define SMASHED_GAP			60			//As dark as where there's no glass.
#define CRACK_HOLE			4		//How far round that the hole is.


//A hole on one of the paintings, twice as big as in the game.
struct SPaintedHole
{
	int32	iPainting;
	int32	x;
	int32	y;
	int32	iSize;		//In the game.
};


static const SPaintedHole	gaasHoles[MW_Max][MARK_KINDS] =
{
	{{0, 197, 14, 8}, {0, 237, 29, 7}, {0, 198, 78, 8}, {0, 240, 95, 6}},
	{{0, 197, 14, 9}, {0, 237, 29, 9}, {0, 198, 78, 9}, {0, 240, 95, 9}},
	{{1, 68, 141, 9}, {1, 80, 190, 8}, {1, 100, 173, 8}, {1, 61, 228, 8}},
};


//////////////////////////////////////////////////////////////////////////
//
// Half as big and round, with none of the wall that it was painted on.  Concrete's is warmer, as its walls are.
//
//////////////////////////////////////////////////////////////////////////
static void DrawHole(CSheet* pcDest, CSheet* pcPainting, const SPaintedHole* psHole, int32 xTo, int32 yTo, bool bWarm)
{
	SPaint	sPaint;
	SPaint	sSum;
	int32	iLight;
	int32	i;
	int32	x;
	int32	y;

	for (y = 0; y < psHole->iSize; y++)
	{
		for (x = 0; x < psHole->iSize; x++)
		{
			if (hypot(x + .5 - psHole->iSize / 2.0, y + .5 - psHole->iSize / 2.0) > psHole->iSize / 2.0 - .3)
			{
				continue;
			}
			sSum = Rgb(0, 0, 0);
			for (i = 0; i < 4; i++)
			{
				sPaint = pcPainting->GetPaint(psHole->x - psHole->iSize + x * 2 + i % 2, psHole->y - psHole->iSize + y * 2 + i / 2);
				sSum = Rgb(sSum.r + sPaint.r, sSum.g + sPaint.g, sSum.b + sPaint.b);
			}
			sSum = Rgb((sSum.r + 2) / 4, (sSum.g + 2) / 4, (sSum.b + 2) / 4);
			iLight = (sSum.r + sSum.g + sSum.b) / 3;
			pcDest->SetPaint(xTo + x + (MARK_SIZE - psHole->iSize) / 2, yTo + y + (MARK_SIZE - psHole->iSize) / 2, bWarm ? Rgb(iLight * 104 / 100, iLight, iLight * 84 / 100) : sSum);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only the cracks, and not the lit glass they were painted on, with the lightest or the darkest of each four pixels so that none is
// lost.
//
//////////////////////////////////////////////////////////////////////////
static void DrawCrack(CSheet* pcDest, CSheet* pcPainting)
{
	SPaint	sPaint;
	SPaint	sWhite;
	SPaint	sBlack;
	int32	i;
	int32	x;
	int32	y;

	for (y = 0; y < CRACK_HEIGHT; y++)
	{
		for (x = 0; x < CRACK_WIDTH; x++)
		{
			sWhite = Rgb(0, 0, 0);
			sBlack = Rgb(255, 255, 255);
			for (i = 0; i < 4; i++)
			{
				sPaint = pcPainting->GetPaint(Greater(CRACK_LEFT, Lesser(CRACK_RIGHT, CRACK_HIT_X + (x - CRACK_WIDTH / 2) * 2 + i % 2)), Greater(CRACK_TOP, Lesser(CRACK_BOTTOM, CRACK_HIT_Y + (y - CRACK_HEIGHT / 2) * 2 + i / 2)));
				sWhite = (Lesser(sPaint.r, Lesser(sPaint.g, sPaint.b)) > Lesser(sWhite.r, Lesser(sWhite.g, sWhite.b))) ? sPaint : sWhite;
				sBlack = (Greater(sPaint.r, Greater(sPaint.g, sPaint.b)) < Greater(sBlack.r, Greater(sBlack.g, sBlack.b))) ? sPaint : sBlack;
			}
			if ((Greater(sBlack.r, Greater(sBlack.g, sBlack.b)) < 60) && (hypot(x - CRACK_WIDTH / 2, y - CRACK_HEIGHT / 2) < CRACK_HOLE))
			{
				pcDest->SetPaint(x, MARK_SIZE * MW_Max + y, Rgb(12, 14, 20));
			}
			else if (Lesser(sWhite.r, Lesser(sWhite.g, sWhite.b)) > 150)
			{
				pcDest->SetPaint(x, MARK_SIZE * MW_Max + y, Rgb(236, 226, 206));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shop's window that's been smashed, half as big, with nothing where it's broken out.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawSmashedWindow(void)
{
	CSheet	cPainting;
	CSheet	cSheet;
	SPaint	sPaint;
	SPaint	sBest;
	bool	bResult;
	int32	iDark;
	int32	i;
	int32	x;
	int32	y;

	if (!LoadWallSheet(&cPainting, "painted/", SMASHED_SHEET, ".png"))
	{
		return false;
	}
	cSheet.Init(SMASHED_WIDTH, SMASHED_HEIGHT);
	cSheet.Fill(COLOUR_CLEAR);
	for (y = 0; y < SMASHED_HEIGHT; y++)
	{
		for (x = 0; x < SMASHED_WIDTH; x++)
		{
			iDark = 0;
			sBest = Rgb(0, 0, 0);
			for (i = 0; i < 4; i++)
			{
				sPaint = cPainting.GetPaint(SMASHED_LEFT + x * 2 + i % 2, SMASHED_TOP + y * 2 + i / 2);
				iDark += (Greater(sPaint.r, Greater(sPaint.g, sPaint.b)) < SMASHED_GAP) ? 1 : 0;
				sBest = (Greater(sPaint.r, Greater(sPaint.g, sPaint.b)) > Greater(sBest.r, Greater(sBest.g, sBest.b))) ? sPaint : sBest;
			}
			if (iDark < 2)
			{
				cSheet.SetPaint(x, y, sBest);
			}
		}
	}
	bResult = cSheet.SaveChanged(PICTURES_FOLDER "Facades/" SMASHED_SHEET ".png");
	cSheet.Kill();
	cPainting.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawShotMarks(int iArguments, char** aszArguments)
{
	CSheet	acPaintings[MARK_PAINTINGS];
	CSheet	cSheet;
	bool	bResult;
	int32	i;

	if (!LoadWallSheet(&acPaintings[0], "painted/", MARKS_SHEET, " 1.png"))
	{
		return false;
	}
	if (!LoadWallSheet(&acPaintings[1], "painted/", MARKS_SHEET, " 2.png"))
	{
		acPaintings[0].Kill();
		return false;
	}
	cSheet.Init(MARKS_WIDTH, MARKS_HEIGHT);
	cSheet.Fill(COLOUR_CLEAR);
	for (i = 0; i < MW_Max * MARK_KINDS; i++)
	{
		DrawHole(&cSheet, &acPaintings[gaasHoles[i / MARK_KINDS][i % MARK_KINDS].iPainting], &gaasHoles[i / MARK_KINDS][i % MARK_KINDS], i % MARK_KINDS * MARK_SIZE, i / MARK_KINDS * MARK_SIZE, i / MARK_KINDS == MW_Concrete);
	}
	DrawCrack(&cSheet, &acPaintings[0]);
	bResult = cSheet.SaveChanged(PICTURES_FOLDER "Facades/" MARKS_SHEET ".png") && DrawSmashedWindow();
	cSheet.Kill();
	acPaintings[1].Kill();
	acPaintings[0].Kill();
	return bResult;
}

