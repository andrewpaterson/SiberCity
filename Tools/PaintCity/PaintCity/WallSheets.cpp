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
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityNumbers.h"
#include "Commands.h"
#include "ShotMarks.h"
#include "SlumWalls.h"
#include "WallDoors.h"


#define WALL_TAKES			3
#define WALL_STRIP			62		//How much of the look is along the top of a sheet to paint.
#define WALL_BLOCK_CELL		8		//Where the first sheet has the wall that the last of the second's pieces is on.
#define SHOW_TOP			60
#define SHOW_LARGER			2


//Teal as it's painted, blue and dull green.
static const SFloat64Vec3	gasContainerTints[WALL_TAKES] = {SFloat64Vec3(0, 0, 0), SFloat64Vec3(.78, .99, 1.17), SFloat64Vec3(.94, 1.12, .74)};


static const SWallStyle	gasWallStyles[] =
{
	{"concrete slab",		true,	false,	NULL,				BF_Slab},
	{"glass tower",			false,	false,	NULL,				BF_None},
	{"rusted sheet",		true,	false,	NULL,				BF_None},
	{"riveted panels",		true,	false,	NULL,				BF_None},
	{"panel block",			true,	false,	NULL,				BF_None},
	{"glazed tile",			true,	false,	NULL,				BF_Tile},
	{"sheet steel",			true,	false,	NULL,				BF_None},
	{"armoured hall",		true,	false,	NULL,				BF_None},
	{"capsule shell",		true,	false,	NULL,				BF_None},
	{"ribbed concrete",		true,	false,	NULL,				BF_Cast},
	{"patched sheet",		true,	false,	NULL,				BF_None},
	{"works panels",		false,	false,	NULL,				BF_None},
	{"container wall",		true,	true,	gasContainerTints,	BF_None},
	{"welded plate",		true,	true,	NULL,				BF_None},
	{"old capsule",			true,	true,	NULL,				BF_None},
};


#define NUM_WALL_STYLES	((int32)(sizeof(gasWallStyles) / sizeof(SWallStyle)))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FindWallCell(int32* px, int32* py, int32 iCell)
{
	*px = WALL_CELL_LEFT + iCell % WALL_CELLS_ACROSS * WALL_CELL_WIDE;
	*py = WALL_CELL_TOP + iCell / WALL_CELLS_ACROSS * WALL_CELL_HIGH;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LoadWallSheet(CSheet* pcDest, const char* szFolder, const char* szName, const char* szEnding)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(WALL_SHEETS_FOLDER);
	szFile.Append(szFolder)->Append(szName)->Append(szEnding);
	bResult = pcDest->LoadWhole(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveWallSheet(CSheet* pcSheet, const char* szName, const char* szEnding)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(WALL_SHEETS_FOLDER "in/");
	szFile.Append(szName)->Append(szEnding);
	bResult = pcSheet->SaveChanged(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawStrip(CSheet* pcSheet)
{
	CSheet	cStrip;
	int32	x;
	int32	y;

	if (!cStrip.LoadWhole(PICTURES_FOLDER "Concept/Strip.png"))
	{
		return false;
	}
	for (y = 0; y < Lesser(WALL_STRIP, cStrip.GetHeight()); y++)
	{
		for (x = 0; x < GUIDE_SIZE; x++)
		{
			pcSheet->SetPaint(x, y, cStrip.GetPaint(x, y));
		}
	}
	cStrip.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The walls as they were.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawFirstInput(CSheet* pcDest, CSheet* pcBefore)
{
	int32	x;
	int32	y;

	pcDest->Init(GUIDE_SIZE, GUIDE_SIZE);
	for (y = 0; y < GUIDE_SIZE; y++)
	{
		for (x = 0; x < GUIDE_SIZE; x++)
		{
			pcDest->SetPaint(x, y, pcBefore->GetPaint(x, y));
		}
	}
	return DrawStrip(pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The pieces in their guide's colours on the style's own painted plain wall.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawMoreInput(CSheet* pcDest, CSheet* pcBefore, const char* szStyle)
{
	CSheet	cGuide;
	CSheet	cMoreGuide;
	SPaint	sPiece;
	bool	bResult;
	int32	iCell;
	int32	xCell;
	int32	yCell;
	int32	xWall;
	int32	yWall;
	int32	x;
	int32	y;

	if (!LoadWallSheet(&cGuide, "guides/", szStyle, ".png"))
	{
		return false;
	}
	if (!LoadWallSheet(&cMoreGuide, "guides/", szStyle, " more.png"))
	{
		cGuide.Kill();
		return false;
	}
	pcDest->Init(GUIDE_SIZE, GUIDE_SIZE);
	pcDest->Fill(COLOUR_BLACK);
	bResult = DrawStrip(pcDest);
	for (iCell = 0; iCell < WALL_CELLS; iCell++)
	{
		FindWallCell(&xCell, &yCell, iCell);
		FindWallCell(&xWall, &yWall, (iCell == WALL_CELLS - 1) ? WALL_BLOCK_CELL : WALL_PLAIN_CELL);
		for (y = 0; y < WALL_CELL_HIGH; y++)
		{
			for (x = 0; x < WALL_CELL_WIDE; x++)
			{
				sPiece = cMoreGuide.GetPaint(xCell + x, yCell + y);
				pcDest->SetPaint(xCell + x, yCell + y, IsSame(sPiece, cGuide.GetPaint(xWall + x, yWall + y)) ? pcBefore->GetPaint(xWall + x, yWall + y) : sPiece);
			}
		}
	}
	cMoreGuide.Kill();
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Fills the margins, so that the wall runs over the whole sheet.
//
//////////////////////////////////////////////////////////////////////////
static void FillMargins(CSheet* pcSheet)
{
	int32	yFrom;
	int32	x;
	int32	y;

	for (y = WALL_STRIP; y < GUIDE_SIZE; y++)
	{
		yFrom = Greater(y, WALL_CELL_TOP);
		for (x = 0; x < GUIDE_SIZE; x++)
		{
			if (x < WALL_CELL_LEFT)
			{
				pcSheet->Set(x, y, pcSheet->Get(x + WALL_CELL_WIDE, yFrom));
			}
			else if (x >= GUIDE_SIZE - WALL_CELL_LEFT)
			{
				pcSheet->Set(x, y, pcSheet->Get(x - WALL_CELL_WIDE, yFrom));
			}
			else
			{
				pcSheet->Set(x, y, pcSheet->Get(x, yFrom));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveInput(CSheet* pcSheet, const char* szStyle, const char* szEnding, const char* szFullEnding)
{
	bool	bResult;

	bResult = SaveWallSheet(pcSheet, szStyle, szEnding);
	FillMargins(pcSheet);
	return SaveWallSheet(pcSheet, szStyle, szFullEnding) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawInputs(int iArguments, char** aszArguments)
{
	CSheet	cBefore;
	CSheet	cInput;
	bool	bResult;
	int32	i;

	bResult = true;
	for (i = 0; bResult && (i < NUM_WALL_STYLES); i++)
	{
		bResult = LoadWallSheet(&cBefore, "before/", gasWallStyles[i].szName, ".png");
		if (!bResult)
		{
			break;
		}
		bResult = DrawFirstInput(&cInput, &cBefore) && SaveInput(&cInput, gasWallStyles[i].szName, ".png", " full.png");
		cInput.Kill();
		if (bResult && gasWallStyles[i].bMore)
		{
			cInput.Init();
			bResult = DrawMoreInput(&cInput, &cBefore, gasWallStyles[i].szName) && SaveInput(&cInput, gasWallStyles[i].szName, " more.png", " more full.png");
			cInput.Kill();
		}
		cBefore.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Sheets side by side, without their strips.
//
//////////////////////////////////////////////////////////////////////////
static bool Show(int iArguments, char** aszArguments)
{
	CSheet	cPage;
	CSheet	cSheet;
	bool	bResult;
	int		i;
	int32	x;
	int32	y;

	cPage.Init((iArguments - 1) * GUIDE_SIZE * SHOW_LARGER, (GUIDE_SIZE - SHOW_TOP) * SHOW_LARGER);
	bResult = true;
	for (i = 1; bResult && (i < iArguments); i++)
	{
		bResult = cSheet.LoadWhole(aszArguments[i]);
		for (y = 0; bResult && (y < cPage.GetHeight()); y++)
		{
			for (x = 0; x < GUIDE_SIZE * SHOW_LARGER; x++)
			{
				cPage.SetPaint((i - 1) * GUIDE_SIZE * SHOW_LARGER + x, y, cSheet.GetPaint(x / SHOW_LARGER, SHOW_TOP + y / SHOW_LARGER));
			}
		}
		cSheet.Kill();
	}
	bResult = bResult && cPage.SaveChanged(aszArguments[0]);
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPainted(const char* szStyle, const char* szMore, int32 iTake)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	bool		bResult;

	szFile.Init(WALL_SHEETS_FOLDER "painted/");
	szFile.Append(szStyle)->Append(szMore)->Append(" ")->Append(iTake)->Append(".png");
	bResult = cFileUtil.Exists(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool Finish(int iArguments, char** aszArguments)
{
	SWallWork	asWorks[WALL_TAKES * NUM_WALL_STYLES];
	bool		bResult;
	int32		iWorks;
	int32		iTake;
	int32		i;

	iWorks = 0;
	for (i = 0; i < NUM_WALL_STYLES; i++)
	{
		for (iTake = 1; (iTake <= WALL_TAKES) && IsAsked(gasWallStyles[i].szName, iArguments, aszArguments); iTake++)
		{
			if (IsPainted(gasWallStyles[i].szName, "", iTake) && (!gasWallStyles[i].bMore || IsPainted(gasWallStyles[i].szName, " more", iTake)))
			{
				asWorks[iWorks].psStyle = &gasWallStyles[i];
				asWorks[iWorks].iTake = iTake;
				iWorks++;
			}
		}
	}
	bResult = (iWorks > 0) && ComposeWalls(asWorks, iWorks, PICTURES_FOLDER "Facades/");
	printf("%d sheets\n", (int)iWorks);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Doors on a style's three finished walls.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawDoorInputs(int iArguments, char** aszArguments)
{
	CSheet	cSheet;
	CChars	szEnding;
	bool	bResult;
	int32	iTake;
	int32	i;

	bResult = true;
	for (i = 0; i < NUM_WALL_STYLES; i++)
	{
		for (iTake = 1; bResult && (iTake <= WALL_TAKES) && IsAsked(gasWallStyles[i].szName, iArguments, aszArguments); iTake++)
		{
			bResult = DrawDoorGuide(&cSheet, &gasWallStyles[i], iTake);
			if (bResult)
			{
				FillMargins(&cSheet);
				szEnding.Init(" doors ");
				szEnding.Append(iTake)->Append(".png");
				bResult = SaveWallSheet(&cSheet, gasWallStyles[i].szName, szEnding.Text());
				szEnding.Kill();
				cSheet.Kill();
			}
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawSlum(int iArguments, char** aszArguments)
{
	return DrawSlumWalls();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawShacks(int iArguments, char** aszArguments)
{
	return DrawShackWalls();
}


static const SCommand	gasWallCommands[] =
{
	{"shacks",	0,	DrawShacks,	"",							"Pictures/Facades, the sheets of a shack's walls, drawn"},
	{"slum",	0,	DrawSlum,	"",							"what the slum's walls are painted over, scripts/wallsheets/before"},
	{"guides",	0,	DrawInputs,	"",							"the sheets to paint, scripts/wallsheets/in, from the walls as they were and MakeCity's guides"},
	{"doors",	1,	DrawDoorInputs,	"<styles...>",				"doors to paint on their finished walls, into scripts/wallsheets/in: for a style whose doors are to be painted again"},
	{"finish",	0,	Finish,		"[styles...]",				"Pictures/Facades, from what's painted"},
	{"marks",	0,	DrawShotMarks,	"",						"what shots leave on walls and windows and a shop's window that's been smashed, Pictures/Facades/shot marks.png and smashed window.png"},
	{"show",	2,	Show,		"<out.png> <sheets...>",	"sheets side by side, twice the size"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunWallCommand(int iArguments, char** aszArguments)
{
	return RunCommand(gasWallCommands, sizeof(gasWallCommands) / sizeof(SCommand), "walls ", iArguments, aszArguments);
}

