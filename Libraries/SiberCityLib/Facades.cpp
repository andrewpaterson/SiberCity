/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BuildingBuilder.h"
#include "Guide.h"
#include "Facades.h"


#define CLIFFS_ALIKE	(FACADE_SHEET_ACROSS / CLIFF_HEIGHTS)	//Of each height on a sheet.  The first is the one that's used.


#define MORE_SHEET	" more"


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


//And what there is on a style's second sheet, <style> more.png.
static const SFacadeStorey	gasMoreStoreys[FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN] =
{
	{WO_Window,		WF_Vents},
	{WO_Window,		WF_Small},
	{WO_Window,		WF_SmallLit},
	{WO_Window,		WF_Cables},
	{WO_Window,		WF_Hatch},
	{WO_Window,		WF_Boarded},

	{WO_Window,		WF_Pair},
	{WO_Window,		WF_PairLit},
	{WO_Window,		WF_Tall},
	{WO_Window,		WF_TallLit},
	{WO_Shutter,	WF_Garage},
	{WO_Shop,		WF_Blind},
};


//Windows that are the same but for the light behind them.
struct SFrontPair
{
	EWallFront		eLit;
	EWallFront		eDark;
};


static const SFrontPair		gasFrontPairs[] =
{
	{WF_SmallLit,	WF_Small},
	{WF_PairLit,	WF_Pair},
	{WF_TallLit,	WF_Tall},
};


//Where each style's fan was painted: its middle from the upper left of the storey, and how far its blades reach.
struct SFanPlace
{
	const char*		szStyle;
	float			fX;
	float			fY;
	float			fRadius;
};


static const SFanPlace		gasFanPlaces[] =
{
	{"concrete slab",	22.5f,	48.0f,	14.0f},
	{"rusted sheet",	20.5f,	47.5f,	12.5f},
	{"riveted panels",	18.0f,	48.5f,	15.0f},
	{"panel block",		21.5f,	47.5f,	16.0f},
	{"glazed tile",		20.0f,	48.0f,	11.5f},
	{"sheet steel",		18.5f,	49.0f,	14.0f},
	{"armoured hall",	19.5f,	48.0f,	11.5f},
	{"capsule shell",	19.7f,	47.7f,	12.5f},
	{"ribbed concrete",	20.0f,	47.3f,	12.5f},
	{"patched sheet",	20.7f,	48.0f,	14.0f},
};


//////////////////////////////////////////////////////////////////////////
//
// A style's name is its sheet's, and a kind's its ground's.
//
//////////////////////////////////////////////////////////////////////////
void GetPaintedFileName(CChars* pszDest, const char* szDirectory, const char* szFolder, const char* szName)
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
// A pattern's south side at a place on a sheet, in the colours a guide has
// it, as it is where it faces the light.
//
//////////////////////////////////////////////////////////////////////////
static void DrawSheetPattern(CColourPicture* pcDest, const SFinePattern* psPattern, SInt32Vec2 sPlace)
{
	uint16	auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32	x;
	int32	y;

	GetFacadeKinds(psPattern, CS_South, auiKinds);
	for (y = 0; y < FACADE_HEIGHT; y++)
	{
		for (x = 0; x < FACADE_WIDTH; x++)
		{
			pcDest->Set(sPlace.x + x, sPlace.y + y, GetSideColour(auiKinds[(FACADE_HEIGHT - 1 - y) / FINE_HEIGHT * PATTERN_SIZE + x * PATTERN_SIZE / FACADE_WIDTH], CS_South));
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
// A style's sheet, or its second, to be painted: its storeys side by side.
//
//////////////////////////////////////////////////////////////////////////
void DrawFacadeSheet(CColourPicture* pcDest, uint8 uiStyle, bool bMore)
{
	SFinePattern	sPattern;
	size			ui;
	int32			iLevel;

	pcDest->Kill();
	pcDest->Init(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE);
	pcDest->Fill(COLOUR_BLACK);
	for (ui = 0; ui < FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN; ui++)
	{
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			MakeFacadePattern(&sPattern, uiStyle, bMore ? &gasMoreStoreys[ui] : &gasFacadeStoreys[ui], iLevel == 1);
			DrawSheetPattern(pcDest, &sPattern, GetSheetPlace(ui, iLevel == 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a sheet has a level of a cliff: the highest first, each height as
// many times as there's room for, all standing on one line.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetCliffPlace(int32 iLevels, int32 iFromTop, int32 iAgain)
{
	SInt32Vec2	sPlace;

	sPlace.x = FACADE_SHEET_LEFT + ((CLIFF_HEIGHTS - iLevels) * CLIFFS_ALIKE + iAgain) * FACADE_WIDTH;
	sPlace.y = FACADE_SHEET_TOP + (CLIFF_HEIGHTS - iLevels + iFromTop) * FACADE_HEIGHT;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// A kind of cliff's sheet, to be painted.
//
//////////////////////////////////////////////////////////////////////////
void DrawCliffSheet(CColourPicture* pcDest, ECliffKind eKind)
{
	SFinePattern	sPattern;
	int32			iLevels;
	int32			iFromTop;
	int32			i;

	pcDest->Kill();
	pcDest->Init(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE);
	pcDest->Fill(COLOUR_BLACK);
	for (iLevels = 1; iLevels <= CLIFF_HEIGHTS; iLevels++)
	{
		for (iFromTop = 0; iFromTop < iLevels; iFromTop++)
		{
			MakeCliffPattern(&sPattern, eKind, iLevels, iFromTop);
			for (i = 0; i < CLIFFS_ALIKE; i++)
			{
				DrawSheetPattern(pcDest, &sPattern, GetCliffPlace(iLevels, iFromTop, i));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The styles' come first and then the cliffs'.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetSheetName(size uiSheet)
{
	return (uiSheet < NumBuildingStyles()) ? gasBuildingStyles[uiSheet].szName : gaszCliffNames[uiSheet - NumBuildingStyles()];
}


//////////////////////////////////////////////////////////////////////////
//
// Every style's and every kind of cliff's into the folder FacadeGuides,
// with the strip of the concept art above it if there is one.
//
//////////////////////////////////////////////////////////////////////////
bool WriteFacadeSheets(const char* szPictures)
{
	CFileUtil		cFileUtil;
	CColourPicture	cSheet;
	CColourPicture	cStrip;
	CChars			szSheet;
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
	for (ui = 0; ui < NumBuildingStyles() * 2 + CK_Max; ui++)
	{
		if (ui < NumBuildingStyles() + CK_Max)
		{
			szSheet.Init(GetSheetName(ui));
		}
		else
		{
			szSheet.Init(GetSheetName(ui - NumBuildingStyles() - CK_Max));
			szSheet.Append(MORE_SHEET);
		}
		if ((ui >= NumBuildingStyles()) && (ui < NumBuildingStyles() + CK_Max))
		{
			DrawCliffSheet(&cSheet, (ECliffKind)(ui - NumBuildingStyles()));
		}
		else
		{
			DrawFacadeSheet(&cSheet, (uint8)((ui < NumBuildingStyles()) ? ui : ui - NumBuildingStyles() - CK_Max), ui >= NumBuildingStyles());
		}
		cSheet.Draw(&cStrip, 0, 0);
		GetPaintedFileName(&szName, szPictures, "FacadeGuides", szSheet.Text());
		bResult = cSheet.Save(szName.Text()) && bResult;
		szName.Kill();
		szSheet.Kill();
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
	mpasLaid = NULL;
	muiLaidKind = 0;
	SetLook(LOOK_NONE, 0);
	masGrounds.Init();
	masInsides.Init();
	masFans.Init();
	masWindows.Init();
	if (szDirectory != NULL)
	{
		AddSheets(szDirectory);
		AddGrounds(szDirectory);
		AddInsides(szDirectory);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of a style's or a cliff's painted sheets, with nothing in it if it
// isn't there.
//
//////////////////////////////////////////////////////////////////////////
static void LoadSheet(CColourPicture* pcDest, const char* szDirectory, const char* szSheet, int32 iSheet)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szFileName;

	szName.Init(szSheet);
	if (iSheet > 0)
	{
		szName.Append(" ")->Append(iSheet + 1);
	}
	GetPaintedFileName(&szFileName, szDirectory, "Facades", szName.Text());
	pcDest->Init();
	if (cFileUtil.Exists(szFileName.Text()) && (!pcDest->Load(szFileName.Text()) || (pcDest->GetWidth() != FACADE_SHEET_SIZE) || (pcDest->GetHeight() != FACADE_SHEET_SIZE)))
	{
		pcDest->Kill();
		pcDest->Init();
	}
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddSheets(const char* szDirectory)
{
	CColourPicture	acPainted[LOOK_SHEETS];
	CChars			szName;
	size			ui;
	int32			i;

	for (ui = 0; ui < NumBuildingStyles() + CK_Max; ui++)
	{
		for (i = 0; i < LOOK_SHEETS; i++)
		{
			LoadSheet(&acPainted[i], szDirectory, GetSheetName(ui), i);
		}
		if (acPainted[0].GetWidth() != 0)
		{
			if (ui < NumBuildingStyles())
			{
				AddSheet((uint8)ui, acPainted, gasFacadeStoreys);
			}
			else
			{
				AddCliffSheet((ECliffKind)(ui - NumBuildingStyles()), acPainted);
			}
		}
		for (i = 0; i < LOOK_SHEETS; i++)
		{
			acPainted[i].Kill();
		}
	}

	//After every style's first, as a storey that two have is painted as the first of them.
	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		szName.Init(GetSheetName(ui));
		szName.Append(MORE_SHEET);
		for (i = 0; i < LOOK_SHEETS; i++)
		{
			LoadSheet(&acPainted[i], szDirectory, szName.Text(), i);
		}
		if (acPainted[0].GetWidth() != 0)
		{
			AddSheet((uint8)ui, acPainted, gasMoreStoreys);
		}
		for (i = 0; i < LOOK_SHEETS; i++)
		{
			acPainted[i].Kill();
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
	masWindows.Kill();
	masFans.Kill();
	masInsides.Kill();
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
// Only a kind that's between rooms can have one.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddInsides(const char* szDirectory)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPainted;
	SPaintedInside	sInside;
	CChars			szName;
	uint16			uiKind;
	int32			i;

	for (uiKind = 0; uiKind < FK_Max; uiKind++)
	{
		if ((GetFineKind(uiKind)->uiFlags & KIND_INSIDE) == 0)
		{
			continue;
		}
		GetPaintedFileName(&szName, szDirectory, "Insides", GetFineKind(uiKind)->szWords);
		if (cFileUtil.Exists(szName.Text()))
		{
			cPainted.Init();
			if (cPainted.Load(szName.Text()) && (cPainted.GetWidth() == FACADE_WIDTH) && (cPainted.GetHeight() == FACADE_HEIGHT * 2))
			{
				sInside.uiKind = uiKind;
				for (i = 0; i < FACADE_WIDTH * FACADE_HEIGHT * 2; i++)
				{
					sInside.asPixels[i] = cPainted.Get(i % FACADE_WIDTH, i / FACADE_WIDTH) | COLOUR_BLACK;
				}
				masInsides.Add(&sInside);
			}
			cPainted.Kill();
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddSheet(uint8 uiStyle, CColourPicture* pacPainted, const SFacadeStorey* pasStoreys)
{
	SFinePattern	sPattern;
	size			ui;
	size			auiLevels[2];
	size			aauiWindows[WF_Max][2];
	size			aauiShops[WF_Max][2];
	SFinePattern	sDark;
	int32			iLevel;
	int32			i;

	memset(aauiWindows, 0xff, sizeof(aauiWindows));
	memset(aauiShops, 0xff, sizeof(aauiShops));
	for (ui = 0; ui < FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN; ui++)
	{
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			MakeFacadePattern(&sPattern, uiStyle, &pasStoreys[ui], iLevel == 1);
			auiLevels[iLevel] = AddFacade(&sPattern, pacPainted, GetSheetPlace(ui, iLevel == 1));
			if (pasStoreys[ui].eOpening == WO_Window)
			{
				aauiWindows[pasStoreys[ui].eFront][iLevel] = auiLevels[iLevel];
			}
			else if ((pasStoreys[ui].eOpening == WO_Shop) && (auiLevels[iLevel] != SIZE_MAX))
			{
				aauiShops[pasStoreys[ui].eFront][iLevel] = auiLevels[iLevel];
			}
		}
		if ((pasStoreys[ui].eFront == WF_Fan) && (auiLevels[0] != SIZE_MAX) && (auiLevels[1] != SIZE_MAX))
		{
			AddFan(uiStyle, auiLevels[0], auiLevels[1]);
		}
	}
	for (iLevel = 0; iLevel < 2; iLevel++)
	{
		AddWindow(aauiWindows[WF_Lit][iLevel], aauiWindows[WF_Blind][iLevel], aauiWindows[WF_Dark][iLevel], false);
		AddWindow(aauiShops[WF_Lit][iLevel], SIZE_MAX, aauiShops[WF_Dark][iLevel], true);
		for (i = 0; i < (int32)(sizeof(gasFrontPairs) / sizeof(SFrontPair)); i++)
		{
			AddWindow(aauiWindows[gasFrontPairs[i].eLit][iLevel], SIZE_MAX, aauiWindows[gasFrontPairs[i].eDark][iLevel], false);
		}
		if (aauiShops[WF_Blind][iLevel] != SIZE_MAX)
		{
			//A warmly lit shop is as dark as any other is, which is on the first sheet, and that one when it's lit isn't it.
			MakeFacadePattern(&sDark, uiStyle, &gasFacadeStoreys[FACADE_SHEET_ACROSS + 2], iLevel == 1);
			AddWarmShop(aauiShops[WF_Blind][iLevel], &sDark);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddCliffSheet(ECliffKind eKind, CColourPicture* pacPainted)
{
	SFinePattern	sPattern;
	int32			iLevels;
	int32			iFromTop;

	for (iLevels = 1; iLevels <= CLIFF_HEIGHTS; iLevels++)
	{
		for (iFromTop = 0; iFromTop < iLevels; iFromTop++)
		{
			MakeCliffPattern(&sPattern, eKind, iLevels, iFromTop);
			AddFacade(&sPattern, pacPainted, GetCliffPlace(iLevels, iFromTop, 0));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pattern's south side as it's painted at a place on each of LOOK_SHEETS
// sheets, any that's empty as the first.  Two
// storeys may be the same, or a style's and another's: the first is the
// one that's kept, and for another it's SIZE_MAX that's returned.
//
//////////////////////////////////////////////////////////////////////////
size CFacades::AddFacade(const SFinePattern* psPattern, CColourPicture* pacPainted, SInt32Vec2 sPlace)
{
	SFacade			sFacade;
	CColourPicture*	pcPainted;
	int32			i;
	int32			x;
	int32			y;

	GetFacadeKinds(psPattern, CS_South, sFacade.auiKinds);
	if (Find(sFacade.auiKinds) != NULL)
	{
		return SIZE_MAX;
	}
	for (i = 0; i < LOOK_SHEETS; i++)
	{
		pcPainted = &pacPainted[(pacPainted[i].GetWidth() != 0) ? i : 0];
		for (y = 0; y < FACADE_HEIGHT; y++)
		{
			for (x = 0; x < FACADE_WIDTH; x++)
			{
				sFacade.aasPixels[i][y * FACADE_WIDTH + x] = pcPainted->Get(sPlace.x + x, sPlace.y + y) | COLOUR_BLACK;
			}
		}
	}
	masFacades.Add(&sFacade);
	return masFacades.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// None is if it isn't known where the style's was painted.  Every one of its
// sheets has it at the same place.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddFan(uint8 uiStyle, size uiLower, size uiUpper)
{
	SPaintedFan	sFan;
	size		ui;
	int32		i;

	for (ui = 0; ui < sizeof(gasFanPlaces) / sizeof(SFanPlace); ui++)
	{
		if (StringCompare(gasFanPlaces[ui].szStyle, gasBuildingStyles[uiStyle].szName) == 0)
		{
			sFan.auiFacades[0] = uiLower;
			sFan.auiFacades[1] = uiUpper;
			sFan.fX = gasFanPlaces[ui].fX;
			sFan.fY = gasFanPlaces[ui].fY;
			sFan.fRadius = gasFanPlaces[ui].fRadius;
			for (i = 0; i < LOOK_SHEETS; i++)
			{
				memcpy(sFan.aaasPixels[i][0], masFacades.Get(uiLower)->aasPixels[i], sizeof(sFan.aaasPixels[i][0]));
				memcpy(sFan.aaasPixels[i][1], masFacades.Get(uiUpper)->aasPixels[i], sizeof(sFan.aaasPixels[i][1]));
			}
			masFans.Add(&sFan);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a side is one that a painted fan is on.
//
//////////////////////////////////////////////////////////////////////////
bool CFacades::HasFan(const uint16* puiKinds)
{
	const SFacade*	psFacade;
	size			ui;

	psFacade = Find(puiKinds);
	for (ui = 0; (psFacade != NULL) && (ui < masFans.NumElements()); ui++)
	{
		if ((psFacade == masFacades.Get(masFans.Get(ui)->auiFacades[0])) || (psFacade == masFacades.Get(masFans.Get(ui)->auiFacades[1])))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One level of a style's.  It's no use without a lit one and a dark one.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddWindow(size uiLit, size uiBlind, size uiDark, bool bShop)
{
	SPaintedWindow*	psWindow;

	if ((uiLit == SIZE_MAX) || (uiDark == SIZE_MAX))
	{
		return;
	}
	psWindow = masWindows.Add();
	psWindow->uiLit = uiLit;
	psWindow->uiBlind = uiBlind;
	psWindow->uiDark = uiDark;
	psWindow->bShop = bShop;
	memcpy(psWindow->aasLit, masFacades.Get(uiLit)->aasPixels, sizeof(psWindow->aasLit));
	memcpy(psWindow->aasBlind, masFacades.Get((uiBlind == SIZE_MAX) ? uiLit : uiBlind)->aasPixels, sizeof(psWindow->aasBlind));
	memcpy(psWindow->aasDark, masFacades.Get(uiDark)->aasPixels, sizeof(psWindow->aasDark));
}


//////////////////////////////////////////////////////////////////////////
//
// The dark one stays the other shop's.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddWarmShop(size uiLit, const SFinePattern* psDark)
{
	SPaintedWindow*	psWindow;
	const SFacade*	psFacade;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];

	GetFacadeKinds(psDark, CS_South, auiKinds);
	psFacade = Find(auiKinds);
	if (psFacade == NULL)
	{
		return;
	}
	psWindow = masWindows.Add();
	psWindow->uiLit = uiLit;
	psWindow->uiBlind = SIZE_MAX;
	psWindow->uiDark = SIZE_MAX;
	psWindow->bShop = true;
	memcpy(psWindow->aasLit, masFacades.Get(uiLit)->aasPixels, sizeof(psWindow->aasLit));
	memcpy(psWindow->aasBlind, psWindow->aasLit, sizeof(psWindow->aasBlind));
	memcpy(psWindow->aasDark, psFacade->aasPixels, sizeof(psWindow->aasDark));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a side has a window that's painted both ways, and which of them it is.
//
//////////////////////////////////////////////////////////////////////////
EWindowLight CFacades::GetWindowLight(const uint16* puiKinds)
{
	const SFacade*	psFacade;
	SPaintedWindow*	psWindow;
	size			uiFacade;
	size			ui;

	psFacade = Find(puiKinds);
	if (psFacade == NULL)
	{
		return WL_None;
	}
	uiFacade = (size)(psFacade - masFacades.GetData());
	for (ui = 0; ui < masWindows.NumElements(); ui++)
	{
		psWindow = masWindows.Get(ui);
		if (uiFacade == psWindow->uiDark)
		{
			return psWindow->bShop ? WL_ShopDark : WL_Dark;
		}
		if ((uiFacade == psWindow->uiLit) || (uiFacade == psWindow->uiBlind))
		{
			return psWindow->bShop ? WL_ShopLit : WL_Lit;
		}
	}
	return WL_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Has every window on the walls that's lit dark and every dark one lit, or as they were painted, for walls drawn after it.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::SwitchWindows(bool bSwitched)
{
	SPaintedWindow*	psWindow;
	size			ui;

	for (ui = 0; ui < masWindows.NumElements(); ui++)
	{
		psWindow = masWindows.Get(ui);
		PaintWall(psWindow->uiLit, bSwitched ? psWindow->aasDark[0] : psWindow->aasLit[0]);
		PaintWall(psWindow->uiBlind, bSwitched ? psWindow->aasDark[0] : psWindow->aasBlind[0]);
		PaintWall(psWindow->uiDark, bSwitched ? psWindow->aasLit[0] : psWindow->aasDark[0]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On all its sheets.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::PaintWall(size uiFacade, const ARGB32* pasPixels)
{
	if (uiFacade != SIZE_MAX)
	{
		memcpy(masFacades.Get(uiFacade)->aasPixels, pasPixels, sizeof(masFacades.Get(uiFacade)->aasPixels));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Turns every fan's blades on the walls, clockwise and iTurn of FAN_TURNS
// from how they were painted, for walls drawn after it.  Only those of the
// look's sheet: they're turned back before it's another.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::TurnFans(int32 iTurn)
{
	SPaintedFan*	psFan;
	SFacade*		psFacade;
	float			fCos;
	float			fSin;
	float			fX;
	float			fY;
	size			ui;
	int32			iSheet;
	int32			iLevel;
	int32			iFromX;
	int32			iFromY;
	int32			x;
	int32			y;

	iSheet = GetLookSheet(muiLook);
	fCos = cosf((float)iTurn * 6.2831853f / (float)FAN_TURNS);
	fSin = sinf((float)iTurn * 6.2831853f / (float)FAN_TURNS);
	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		psFan = masFans.Get(ui);
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			psFacade = masFacades.Get(psFan->auiFacades[iLevel]);
			memcpy(psFacade->aasPixels[iSheet], psFan->aaasPixels[iSheet][iLevel], sizeof(psFacade->aasPixels[iSheet]));
			for (y = 0; (iTurn != 0) && (y < FACADE_HEIGHT); y++)
			{
				for (x = 0; x < FACADE_WIDTH; x++)
				{
					fX = (float)x + 0.5f - psFan->fX;
					fY = (float)(y + ((iLevel == 0) ? FACADE_HEIGHT : 0)) + 0.5f - psFan->fY;
					if (fX * fX + fY * fY < psFan->fRadius * psFan->fRadius)
					{
						iFromX = (int32)floorf(psFan->fX + fX * fCos + fY * fSin);
						iFromY = (int32)floorf(psFan->fY + fY * fCos - fX * fSin);
						psFacade->aasPixels[iSheet][y * FACADE_WIDTH + x] = psFan->aaasPixels[iSheet][(iFromY < FACADE_HEIGHT) ? 1 : 0][(iFromY % FACADE_HEIGHT) * FACADE_WIDTH + iFromX];
					}
				}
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
size CFacades::NumInsides(void) const { return masInsides.NumElements(); }
size NumBuildingStyles(void) { return BS_Max; }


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

	if ((mpasLaid != NULL) && (uiKind == muiLaidKind))
	{
		*psDest = mpasLaid[y * GROUND_WIDTH + x];
		return true;
	}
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


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a wall between rooms, x across and y down one level
// of it.  False if it isn't painted.
//
//////////////////////////////////////////////////////////////////////////
bool CFacades::GetInside(uint16 uiKind, bool bUpper, int32 x, int32 y, ARGB32* psDest)
{
	size	ui;

	for (ui = 0; ui < masInsides.NumElements(); ui++)
	{
		if (masInsides.Get(ui)->uiKind == uiKind)
		{
			*psDest = masInsides.Get(ui)->asPixels[(y + (bUpper ? 0 : FACADE_HEIGHT)) * FACADE_WIDTH + x];
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Has a kind be other ground than its own, GROUND_WIDTH by GROUND_HEIGHT
// pixels that outlive its use, until it's called with NULL.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::LayGround(uint16 uiKind, const ARGB32* pasPixels)
{
	muiLaidKind = uiKind;
	mpasLaid = pasPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose walls are drawn after it: a building's look and which of the ways
// its lit windows are painted, or none and 0.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::SetLook(uint8 uiLook, uint8 uiWindows)
{
	muiLook = uiLook;
	muiWindows = uiWindows;
}


//////////////////////////////////////////////////////////////////////////
//
// A wall's pixel as the look has it.  What's seen through lit glass isn't
// the wall's, and is any sheet's.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CFacades::GetWallColour(const SFacade* psFacade, int32 iAcross, int32 iDown)
{
	const uint16*	puiRow;
	uint16			uiKind;

	puiRow = &psFacade->auiKinds[(FACADE_HEIGHT - 1 - iDown) / FINE_HEIGHT * PATTERN_SIZE];
	uiKind = puiRow[iAcross * PATTERN_SIZE / FACADE_WIDTH];
	if ((muiLook == LOOK_NONE) || !IsLitGlass(uiKind))
	{
		return TintWall(psFacade->aasPixels[GetLookSheet(muiLook)][iDown * FACADE_WIDTH + iAcross], muiLook);
	}
	if (((muiWindows & 1) != 0) && (puiRow[(FACADE_WIDTH - 1 - iAcross) * PATTERN_SIZE / FACADE_WIDTH] == uiKind))
	{
		iAcross = FACADE_WIDTH - 1 - iAcross;
	}
	return psFacade->aasPixels[muiWindows / 2][iDown * FACADE_WIDTH + iAcross];
}


//////////////////////////////////////////////////////////////////////////
//
// A window with a light behind it, and not a lamp or a sign.
//
//////////////////////////////////////////////////////////////////////////
bool IsLitGlass(uint16 uiKind)
{
	return (GetFineKind(uiKind)->eClass == FC_Glass) && ((GetFineKind(uiKind)->uiFlags & KIND_LIT) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the ways the lit windows of a game cell's storey are painted, of
// FACADE_WINDOWS.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetWindowsAt(int32 x, int32 y, int32 iStorey) { return (uint8)(GetChance(x, y, 1300 + iStorey) % FACADE_WINDOWS); }

