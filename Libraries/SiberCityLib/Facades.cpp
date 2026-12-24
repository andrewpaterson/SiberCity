/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "Guide.h"
#include "Facades.h"


//What a sheet's storeys are, the upper storeys' in the upper row and the ground's in the lower.  Some are there twice so
//that PixelLab sees a row of them: the first is the one that's used.
struct SFacadeStorey
{
	EWallOpening	eOpening;
	EWallFront		eFront;
};


static const SFacadeStorey	gasFacadeStoreys[FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN] =
{
	{WO_Window,		WF_Dark},
	{WO_Window,		WF_Lit},
	{WO_Window,		WF_Blind},
	{WO_Window,		WF_Pipe},
	{WO_Window,		WF_Fan},
	{WO_Blank,		WF_Dark},

	{WO_Shop,		WF_Lit},
	{WO_Shop,		WF_Lit},
	{WO_Shop,		WF_Dark},
	{WO_Door,		WF_Dark},
	{WO_Shutter,	WF_Dark},
	{WO_Shutter,	WF_Dark},
};


//////////////////////////////////////////////////////////////////////////
//
// A style's name is its sheet's, and a kind's its ground's.
//
//////////////////////////////////////////////////////////////////////////
static void GetPaintedFileName(CChars* pszDest, const char* szDirectory, const char* szFolder, const char* szName)
{
	pszDest->Init(szDirectory);
	pszDest->Append(_FS_)->Append(szFolder)->Append(_FS_)->Append(szName)->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
// One of a sheet's storeys facing south, its lower or upper level.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFacadePattern(SFinePattern* psDest, uint8 uiStyle, const SFacadeStorey* psStorey, bool bUpper)
{
	SBuildingFeatures	sFeatures;

	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Storey;
	sFeatures.uiStyle = uiStyle;
	sFeatures.uiUpper = bUpper ? 1 : 0;
	sFeatures.uiWalls = 1 << CS_South;
	sFeatures.uiBlank = (psStorey->eOpening == WO_Blank) ? sFeatures.uiWalls : 0;
	sFeatures.uiOpening = (uint8)((psStorey->eOpening == WO_Blank) ? WO_Window : psStorey->eOpening);
	sFeatures.uiSide = CS_South;
	sFeatures.uiFront = (uint8)psStorey->eFront;
	MakeBuildingPattern(&sFeatures, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The outermost fine cells of the pattern's south or east side, the two
// that are seen.
//
//////////////////////////////////////////////////////////////////////////
void GetFacadeKinds(const SFinePattern* psPattern, ECitySide eSide, uint16* puiDest)
{
	int32	i;
	int32	z;

	for (z = 0; z < PATTERN_SIZE; z++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			puiDest[z * PATTERN_SIZE + i] = (eSide == CS_South) ? psPattern->auiKinds[GetFineIndex(i, PATTERN_SIZE - 1, z)] :
				psPattern->auiKinds[GetFineIndex(PATTERN_SIZE - 1, PATTERN_SIZE - 1 - i, z)];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a sheet has the lower or upper level of a storey.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetSheetPlace(size uiStorey, bool bUpper)
{
	SInt32Vec2	sPlace;

	sPlace.x = FACADE_SHEET_LEFT + (int32)(uiStorey % FACADE_SHEET_ACROSS) * FACADE_WIDTH;
	sPlace.y = FACADE_SHEET_TOP + ((int32)(uiStorey / FACADE_SHEET_ACROSS) * 2 + (bUpper ? 0 : 1)) * FACADE_HEIGHT;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// A style's sheet, to be painted: its storeys side by side in the colours
// a guide has them, as they are where they face the light.
//
//////////////////////////////////////////////////////////////////////////
void DrawFacadeSheet(CColourPicture* pcDest, uint8 uiStyle)
{
	SFinePattern	sPattern;
	SInt32Vec2		sPlace;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	size			ui;
	int32			iLevel;
	int32			x;
	int32			y;

	pcDest->Kill();
	pcDest->Init(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE);
	pcDest->Fill(COLOUR_BLACK);
	for (ui = 0; ui < FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN; ui++)
	{
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			MakeFacadePattern(&sPattern, uiStyle, &gasFacadeStoreys[ui], iLevel == 1);
			GetFacadeKinds(&sPattern, CS_South, auiKinds);
			sPlace = GetSheetPlace(ui, iLevel == 1);
			for (y = 0; y < FACADE_HEIGHT; y++)
			{
				for (x = 0; x < FACADE_WIDTH; x++)
				{
					pcDest->Set(sPlace.x + x, sPlace.y + y, GetSideColour(auiKinds[(FACADE_HEIGHT - 1 - y) / FINE_HEIGHT * PATTERN_SIZE + x * PATTERN_SIZE / FACADE_WIDTH], CS_South));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every style's into the folder FacadeGuides, with the strip of the
// concept art above it if there is one.
//
//////////////////////////////////////////////////////////////////////////
bool WriteFacadeSheets(const char* szPictures)
{
	CFileUtil		cFileUtil;
	CColourPicture	cSheet;
	CColourPicture	cStrip;
	CChars			szName;
	size			ui;
	bool			bResult;

	szName.Init(szPictures);
	szName.Append(_FS_ "FacadeGuides");
	cFileUtil.TouchDir(szName.Text());
	szName.Kill();

	cStrip.Init();
	szName.Init(szPictures);
	szName.Append(_FS_ "Concept" _FS_ "Strip.png");
	if (cFileUtil.Exists(szName.Text()))
	{
		cStrip.Load(szName.Text());
	}
	szName.Kill();

	bResult = true;
	cSheet.Init();
	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		DrawFacadeSheet(&cSheet, (uint8)ui);
		cSheet.Draw(&cStrip, 0, 0);
		GetPaintedFileName(&szName, szPictures, "FacadeGuides", gasBuildingStyles[ui].szName);
		bResult = cSheet.Save(szName.Text()) && bResult;
		szName.Kill();
	}
	cSheet.Kill();
	cStrip.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that's painted.  szDirectory, the folder of pictures, may be
// NULL, and then nothing is.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::Init(const char* szDirectory)
{
	masFacades.Init();
	masGrounds.Init();
	if (szDirectory != NULL)
	{
		AddSheets(szDirectory);
		AddGrounds(szDirectory);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddSheets(const char* szDirectory)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPainted;
	CChars			szName;
	size			ui;

	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		GetPaintedFileName(&szName, szDirectory, "Facades", gasBuildingStyles[ui].szName);
		if (cFileUtil.Exists(szName.Text()))
		{
			cPainted.Init();
			if (cPainted.Load(szName.Text()) && (cPainted.GetWidth() == FACADE_SHEET_SIZE) && (cPainted.GetHeight() == FACADE_SHEET_SIZE))
			{
				AddSheet((uint8)ui, &cPainted);
			}
			cPainted.Kill();
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::Kill(void)
{
	masGrounds.Kill();
	masFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddGrounds(const char* szDirectory)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPainted;
	SPaintedGround	sGround;
	CChars			szName;
	uint16			uiKind;
	int32			i;

	for (uiKind = 0; uiKind < FK_Max; uiKind++)
	{
		GetPaintedFileName(&szName, szDirectory, "Grounds", GetFineKind(uiKind)->szWords);
		if (cFileUtil.Exists(szName.Text()))
		{
			cPainted.Init();
			if (cPainted.Load(szName.Text()) && (cPainted.GetWidth() == GROUND_WIDTH) && (cPainted.GetHeight() == GROUND_HEIGHT))
			{
				sGround.uiKind = uiKind;
				for (i = 0; i < GROUND_WIDTH * GROUND_HEIGHT; i++)
				{
					sGround.asPixels[i] = cPainted.Get(i % GROUND_WIDTH, i / GROUND_WIDTH) | COLOUR_BLACK;
				}
				masGrounds.Add(&sGround);
			}
			cPainted.Kill();
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two storeys may be the same, or a style's and another's: the first is
// the one that's kept.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddSheet(uint8 uiStyle, CColourPicture* pcPainted)
{
	SFinePattern	sPattern;
	SFacade			sFacade;
	SInt32Vec2		sPlace;
	size			ui;
	int32			iLevel;
	int32			x;
	int32			y;

	for (ui = 0; ui < FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN; ui++)
	{
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			MakeFacadePattern(&sPattern, uiStyle, &gasFacadeStoreys[ui], iLevel == 1);
			GetFacadeKinds(&sPattern, CS_South, sFacade.auiKinds);
			if (Find(sFacade.auiKinds) == NULL)
			{
				sPlace = GetSheetPlace(ui, iLevel == 1);
				for (y = 0; y < FACADE_HEIGHT; y++)
				{
					for (x = 0; x < FACADE_WIDTH; x++)
					{
						sFacade.asPixels[y * FACADE_WIDTH + x] = pcPainted->Get(sPlace.x + x, sPlace.y + y) | COLOUR_BLACK;
					}
				}
				masFacades.Add(&sFacade);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFacades::NumFacades(void) const { return masFacades.NumElements(); }
size CFacades::NumGrounds(void) const { return masGrounds.NumElements(); }
size NumBuildingStyles(void) { return BUILDING_STYLES; }


//////////////////////////////////////////////////////////////////////////
//
// Whether two sides are the same but for their ends.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSameBetweenEnds(const uint16* puiLeft, const uint16* puiRight)
{
	int32	z;

	for (z = 0; z < PATTERN_SIZE; z++)
	{
		if (memcmp(&puiLeft[z * PATTERN_SIZE + 1], &puiRight[z * PATTERN_SIZE + 1], sizeof(uint16) * (PATTERN_SIZE - 2)) != 0)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted side that's this one, or NULL.  At a building's corner the
// end of a side belongs to the wall round the corner, so one that's only
// different there will do if none is exactly the same.
//
//////////////////////////////////////////////////////////////////////////
const SFacade* CFacades::Find(const uint16* puiKinds)
{
	size	ui;

	for (ui = 0; ui < masFacades.NumElements(); ui++)
	{
		if (memcmp(masFacades.Get(ui)->auiKinds, puiKinds, sizeof(uint16) * PATTERN_SIZE * PATTERN_SIZE) == 0)
		{
			return masFacades.Get(ui);
		}
	}
	for (ui = 0; ui < masFacades.NumElements(); ui++)
	{
		if (IsSameBetweenEnds(masFacades.Get(ui)->auiKinds, puiKinds))
		{
			return masFacades.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A painted side that's all of one kind, for what's of it on a side that
// isn't one of the sheets', such as the wall round a roof.  NULL if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
const SFacade* CFacades::FindWall(uint16 uiKind)
{
	uint16	auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32	i;

	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		auiKinds[i] = uiKind;
	}
	return Find(auiKinds);
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a kind's top at a pixel of a game cell's ground.
// False if it isn't painted.
//
//////////////////////////////////////////////////////////////////////////
bool CFacades::GetGround(uint16 uiKind, int32 x, int32 y, ARGB32* psDest)
{
	size	ui;

	for (ui = 0; ui < masGrounds.NumElements(); ui++)
	{
		if (masGrounds.Get(ui)->uiKind == uiKind)
		{
			*psDest = masGrounds.Get(ui)->asPixels[y * GROUND_WIDTH + x];
			return true;
		}
	}
	return false;
}

