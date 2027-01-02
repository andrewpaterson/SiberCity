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
#include "CityChance.h"
#include "Guide.h"
#include "TableRows.h"
#include "Facades.h"


#define CLIFFS_ALIKE	(FACADE_SHEET_ACROSS / CLIFF_HEIGHTS)	//Of each height on a sheet.  The first is the one that's used.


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


//And on its third, <style> doors.png.
static const SFacadeStorey	gasDoorStoreys[FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN] =
{
	{WO_Window,		WF_Dark},
	{WO_Window,		WF_Lit},
	{WO_Blank,		WF_Dark},
	{WO_Window,		WF_Dark},
	{WO_Window,		WF_Lit},
	{WO_Blank,		WF_Dark},

	{WO_Blank,		WF_Dark},
	{WO_DoubleDoor,	WF_Dark},
	{WO_GlassDoor,	WF_Dark},
	{WO_Blank,		WF_Dark},
	{WO_DoubleDoor,	WF_Lit},
	{WO_Blank,		WF_Dark},
};


//What each of a style's sheets has on it, and what follows the style in its name.
struct SFacadeSheet
{
	const SFacadeStorey*	pasStoreys;
	const char*				szEnd;
};


static const SFacadeSheet	gasFacadeSheets[FS_Max] =
{
	{gasFacadeStoreys,	""},
	{gasMoreStoreys,	" more"},
	{gasDoorStoreys,	" doors"},
};


//A shop's front, round its glass, of the storey's rows.
#define SHOP_FRONT_TOP			30
#define SHOP_FRONT_END			84
#define SHOP_FRONT_COLOUR		0x111d23
#define SHOP_FRAME_COLOUR		0x2a3a3e
#define SHOP_REBATE_COLOUR		0x070c10		//Between the frame and the glass.


//Windows that are the same but for the light behind them.
struct SFrontPair
{
	EWallFront		eLit;
	EWallFront		eDark;
};


static const SFrontPair		gasFrontPairs[] =
{
	{WF_Lit,		WF_Dark},
	{WF_Blind,		WF_Dark},
	{WF_SmallLit,	WF_Small},
	{WF_PairLit,	WF_Pair},
	{WF_TallLit,	WF_Tall},
};


//What a band of windows has in it.
static const EWallFront		gaeBandFronts[] = {WF_Dark, WF_Lit, WF_Blind};


//Where each style's fan was painted: its middle from the upper left of the storey, and how far its blades reach.
struct SFanPlace
{
	EBuildingStyle	eStyle;
	float			fX;
	float			fY;
	float			fRadius;
};


static const SFanPlace		gasFanPlaces[] =
{
	{BS_ConcreteSlab,		22.5f,	48.0f,	14.0f},
	{BS_RustedSheet,		20.5f,	47.5f,	12.5f},
	{BS_RivetedPanels,		18.0f,	48.5f,	15.0f},
	{BS_PanelBlock,			21.5f,	47.5f,	16.0f},
	{BS_GlazedTile,			20.0f,	48.0f,	11.5f},
	{BS_SheetSteel,			20.0f,	49.0f,	14.0f},
	{BS_ArmouredHall,		19.5f,	48.0f,	11.5f},
	{BS_CapsuleShell,		19.7f,	47.7f,	12.5f},
	{BS_RibbedConcrete,		20.0f,	47.3f,	12.5f},
	{BS_PatchedSheet,		20.7f,	48.0f,	14.0f},
	{BS_Container,			20.7f,	48.0f,	14.0f},
	{BS_WeldedPlate,		20.7f,	48.0f,	14.0f},
	{BS_OldCapsule,			20.7f,	48.0f,	14.0f},
	{BS_WorksPanels,		20.0f,	49.0f,	14.0f},
};


//////////////////////////////////////////////////////////////////////////
//
// One of a sheet's storeys facing south, its lower or upper level.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFacadePattern(SFinePattern* psDest, uint8 uiStyle, const SFacadeStorey* psStorey, bool bUpper, bool bBandEnd = false)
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
	sFeatures.uiBandEnds = bBandEnd ? sFeatures.uiWalls : 0;
	MakeBuildingPattern(&sFeatures, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The outermost fine cells of one of the pattern's sides, seen from
// outside.
//
//////////////////////////////////////////////////////////////////////////
void GetFacadeKinds(const SFinePattern* psPattern, ECitySide eSide, uint16* puiDest)
{
	int32	i;
	int32	x;
	int32	y;
	int32	z;

	for (i = 0; i < PATTERN_SIZE; i++)
	{
		GetSidePlace(eSide, PATTERN_SIZE - 1 - i, 0, &x, &y);
		for (z = 0; z < PATTERN_SIZE; z++)
		{
			puiDest[z * PATTERN_SIZE + i] = psPattern->auiKinds[GetFineIndex(x, y, z)];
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
// One of a style's sheets, to be painted: its storeys side by side.
//
//////////////////////////////////////////////////////////////////////////
void DrawFacadeSheet(CColourPicture* pcDest, uint8 uiStyle, EFacadeSheet eSheet)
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
			MakeFacadePattern(&sPattern, uiStyle, &gasFacadeSheets[eSheet].pasStoreys[ui], iLevel == 1);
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
// With the strip above it.  Its name is in two parts.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteSheet(CColourPicture* pcSheet, CColourPicture* pcStrip, const char* szPictures, const char* szName, const char* szMore)
{
	CChars	szSheet;
	CChars	szFileName;
	bool	bResult;

	pcSheet->Draw(pcStrip, 0, 0);
	szSheet.Init(szName);
	szSheet.Append(szMore);
	GetPaintedFileName(&szFileName, szPictures, "FacadeGuides", szSheet.Text());
	bResult = pcSheet->Save(szFileName.Text());
	szFileName.Kill();
	szSheet.Kill();
	return bResult;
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
	CChars			szName;
	size			ui;
	int32			iSheet;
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
		for (iSheet = 0; iSheet < FS_Max; iSheet++)
		{
			DrawFacadeSheet(&cSheet, (uint8)ui, (EFacadeSheet)iSheet);
			bResult = WriteSheet(&cSheet, &cStrip, szPictures, gasBuildingStyles[ui].szName, gasFacadeSheets[iSheet].szEnd) && bResult;
		}
	}
	for (ui = 0; ui < CK_Max; ui++)
	{
		DrawCliffSheet(&cSheet, (ECliffKind)ui);
		bResult = WriteSheet(&cSheet, &cStrip, szPictures, gaszCliffNames[ui], "") && bResult;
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
	int32	i;

	masFacades.Init();
	masGrounds.Init();
	masInsides.Init();
	masPlains.Init();
	masFans.Init();
	masShutters.Init();
	for (i = 0; i < FAN_TURNS; i++)
	{
		mafCos[i] = cosf((float)i * ONCE_ROUND / (float)FAN_TURNS);
		mafSin[i] = sinf((float)i * ONCE_ROUND / (float)FAN_TURNS);
	}
	if (szDirectory != NULL)
	{
		AddSheets(szDirectory);
		AddGrounds(szDirectory);
		AddPlains(szDirectory);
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
	CChars		szName;
	CChars		szFileName;

	szName.Init(szSheet);
	if (iSheet > 0)
	{
		szName.Append(" ")->Append(iSheet + 1);
	}
	GetPaintedFileName(&szFileName, szDirectory, "Facades", szName.Text());
	pcDest->Init();
	pcDest->LoadSized(szFileName.Text(), FACADE_SHEET_SIZE, FACADE_SHEET_SIZE);
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All LOOK_SHEETS of them.  False if there isn't a first, and then none of
// them is any use.  KillSheets is for both.
//
//////////////////////////////////////////////////////////////////////////
static bool LoadSheets(CColourPicture* pacDest, const char* szDirectory, const char* szSheet)
{
	int32	i;

	for (i = 0; i < LOOK_SHEETS; i++)
	{
		LoadSheet(&pacDest[i], szDirectory, szSheet, i);
	}
	return pacDest[0].GetWidth() != 0;
}


static void KillSheets(CColourPicture* pacSheets)
{
	int32	i;

	for (i = 0; i < LOOK_SHEETS; i++)
	{
		pacSheets[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every style's second sheet is after every style's first, as a storey that two
// have is painted as the first of them.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddSheets(const char* szDirectory)
{
	CColourPicture	acPainted[LOOK_SHEETS];
	CChars			szName;
	size			ui;
	int32			iSheet;

	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		if (LoadSheets(acPainted, szDirectory, gasBuildingStyles[ui].szName))
		{
			AddSheet((uint8)ui, acPainted, FS_First);
		}
		KillSheets(acPainted);
	}
	for (ui = 0; ui < CK_Max; ui++)
	{
		if (LoadSheets(acPainted, szDirectory, gaszCliffNames[ui]))
		{
			AddCliffSheet((ECliffKind)ui, acPainted);
		}
		KillSheets(acPainted);
	}
	for (iSheet = FS_More; iSheet < FS_Max; iSheet++)
	{
		for (ui = 0; ui < NumBuildingStyles(); ui++)
		{
			szName.Init(gasBuildingStyles[ui].szName);
			szName.Append(gasFacadeSheets[iSheet].szEnd);
			if (LoadSheets(acPainted, szDirectory, szName.Text()))
			{
				AddSheet((uint8)ui, acPainted, (EFacadeSheet)iSheet);
			}
			KillSheets(acPainted);
			szName.Kill();
		}
	}
	AddWarmShops();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::Kill(void)
{
	masShutters.Kill();
	masFans.Kill();
	masInsides.Kill();
	masPlains.Kill();
	masGrounds.Kill();
	masFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A kind's picture in one of the folders, row by row.  False if it isn't there
// in that size.
//
//////////////////////////////////////////////////////////////////////////
static bool LoadPainted(const char* szDirectory, const char* szFolder, uint16 uiKind, int32 iWidth, int32 iHeight, ARGB32* pasDest)
{
	CColourPicture	cPainted;
	CChars			szName;
	int32			i;
	bool			bLoaded;

	GetPaintedFileName(&szName, szDirectory, szFolder, GetFineKind(uiKind)->szWords);
	cPainted.Init();
	bLoaded = cPainted.LoadSized(szName.Text(), iWidth, iHeight);
	for (i = 0; bLoaded && (i < iWidth * iHeight); i++)
	{
		pasDest[i] = cPainted.Get(i % iWidth, i / iWidth) | COLOUR_OPAQUE;
	}
	cPainted.Kill();
	szName.Kill();
	return bLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddGrounds(const char* szDirectory)
{
	SPaintedGround	sGround;

	for (sGround.uiKind = 0; sGround.uiKind < FK_Max; sGround.uiKind++)
	{
		if (LoadPainted(szDirectory, "Grounds", sGround.uiKind, GROUND_WIDTH, GROUND_HEIGHT, sGround.asPixels))
		{
			masGrounds.Add(&sGround);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A kind has one if there's a picture with its name, one level high.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddPlains(const char* szDirectory)
{
	SFacade		sPlain;
	uint16		uiKind;
	int32		i;

	sPlain.sGlazing.Init();
	sPlain.szEnd = "";
	sPlain.sPlace.Init(0, 0);
	for (uiKind = 0; uiKind < FK_Max; uiKind++)
	{
		if (LoadPainted(szDirectory, "Facades", uiKind, FACADE_WIDTH, FACADE_HEIGHT, sPlain.aasPixels[0]))
		{
			for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
			{
				sPlain.auiKinds[i] = uiKind;
			}
			sPlain.szSheet = GetFineKind(uiKind)->szWords;
			for (i = 1; i < LOOK_SHEETS; i++)
			{
				memcpy(sPlain.aasPixels[i], sPlain.aasPixels[0], sizeof(sPlain.aasPixels[0]));
			}
			masPlains.Add(&sPlain);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's between rooms, and a lift's doors.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddInsides(const char* szDirectory)
{
	SPaintedInside	sInside;

	for (sInside.uiKind = 0; sInside.uiKind < FK_Max; sInside.uiKind++)
	{
		if (LoadPainted(szDirectory, "Insides", sInside.uiKind, FACADE_WIDTH, FACADE_HEIGHT * 2, sInside.asPixels))
		{
			masInsides.Add(&sInside);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window's wall is painted as it is with no light behind it, and a shop's as it is with its shutter up.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddSheet(uint8 uiStyle, CColourPicture* pacPainted, EFacadeSheet eSheet)
{
	const SFacadeStorey*	pasStoreys;
	SFinePattern			sPattern;
	size					aauiWindows[WF_Max][2];
	size					aauiShops[WF_Max][2];
	size					auiLevels[2];
	size					ui;
	int32					iLevel;
	int32					i;

	pasStoreys = gasFacadeSheets[eSheet].pasStoreys;
	memset(aauiWindows, 0xff, sizeof(aauiWindows));
	memset(aauiShops, 0xff, sizeof(aauiShops));
	for (ui = 0; ui < FACADE_SHEET_ACROSS * FACADE_SHEET_DOWN; ui++)
	{
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			MakeFacadePattern(&sPattern, uiStyle, &pasStoreys[ui], iLevel == 1);
			auiLevels[iLevel] = AddFacade(&sPattern, pacPainted, GetSheetPlace(ui, iLevel == 1), gasBuildingStyles[uiStyle].szName, gasFacadeSheets[eSheet].szEnd);
			if (auiLevels[iLevel] == SIZE_MAX)
			{
				continue;
			}
			FindGlazing(&masFacades.Get(auiLevels[iLevel])->sGlazing, uiStyle, pasStoreys[ui].eOpening, pasStoreys[ui].eFront, iLevel == 1);
			if (pasStoreys[ui].eOpening == WO_Window)
			{
				aauiWindows[pasStoreys[ui].eFront][iLevel] = auiLevels[iLevel];
			}
			else if (pasStoreys[ui].eOpening == WO_Shop)
			{
				aauiShops[pasStoreys[ui].eFront][iLevel] = auiLevels[iLevel];
			}
		}
		if ((pasStoreys[ui].eFront == WF_Fan) && (auiLevels[0] != SIZE_MAX) && (auiLevels[1] != SIZE_MAX))
		{
			AddFan(uiStyle, auiLevels[0], auiLevels[1]);
		}
		if ((pasStoreys[ui].eOpening == WO_Shop) && (pasStoreys[ui].eFront == WF_Dark))
		{
			AddShutter(uiStyle, pacPainted, ui);
		}
	}
	for (iLevel = 0; iLevel < 2; iLevel++)
	{
		PaintAs(aauiShops[WF_Dark][iLevel], aauiShops[WF_Lit][iLevel]);
		PaintShopFront(aauiShops[WF_Dark][iLevel]);
		PaintShopFront(aauiShops[WF_Lit][iLevel]);
		PaintShopFront(aauiShops[WF_Blind][iLevel]);
		for (i = 0; i < (int32)NUM_ROWS(gasFrontPairs); i++)
		{
			PaintAs(aauiWindows[gasFrontPairs[i].eLit][iLevel], aauiWindows[gasFrontPairs[i].eDark][iLevel]);
		}
		for (i = 0; i < (int32)NUM_ROWS(gaeBandFronts); i++)
		{
			AddBandEnd(uiStyle, gaeBandFronts[i], iLevel == 1, aauiWindows[gaeBandFronts[i]][iLevel]);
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
			AddFacade(&sPattern, pacPainted, GetCliffPlace(iLevels, iFromTop, 0), gaszCliffNames[eKind], "");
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
size CFacades::AddFacade(const SFinePattern* psPattern, CColourPicture* pacPainted, SInt32Vec2 sPlace, const char* szSheet, const char* szEnd)
{
	SFacade			sFacade;
	CColourPicture*	pcPainted;
	int32			i;
	int32			x;
	int32			y;

	sFacade.sGlazing.Init();
	GetFacadeKinds(psPattern, CS_South, sFacade.auiKinds);
	if (Find(sFacade.auiKinds) != NULL)
	{
		return SIZE_MAX;
	}
	sFacade.szSheet = szSheet;
	sFacade.szEnd = szEnd;
	sFacade.sPlace = sPlace;
	for (i = 0; i < LOOK_SHEETS; i++)
	{
		pcPainted = &pacPainted[(pacPainted[i].GetWidth() != 0) ? i : 0];
		for (y = 0; y < FACADE_HEIGHT; y++)
		{
			for (x = 0; x < FACADE_WIDTH; x++)
			{
				sFacade.aasPixels[i][y * FACADE_WIDTH + x] = pcPainted->Get(sPlace.x + x, sPlace.y + y) | COLOUR_OPAQUE;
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

	for (ui = 0; ui < NUM_ROWS(gasFanPlaces); ui++)
	{
		if (gasFanPlaces[ui].eStyle == uiStyle)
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
bool CFacades::HasFan(const uint16* puiKinds) { return IsFan(Find(puiKinds)); }
bool CFacades::IsFan(const SFacade* psFacade)
{
	size	ui;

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
// A warmly lit shop's on a style's second sheet.  One of a style that hasn't a second is painted as its other lit shop is.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddWarmShops(void)
{
	static const SFacadeStorey	asShops[] = {{WO_Shop, WF_Lit}, {WO_Shop, WF_Blind}};

	SFinePattern	sPattern;
	SFacade			sFacade;
	const SFacade*	psLit;
	size			ui;
	int32			iLevel;

	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		for (iLevel = 0; iLevel < 2; iLevel++)
		{
			MakeFacadePattern(&sPattern, (uint8)ui, &asShops[0], iLevel == 1);
			GetFacadeKinds(&sPattern, CS_South, sFacade.auiKinds);
			psLit = Find(sFacade.auiKinds);
			if (psLit != NULL)
			{
				sFacade = *psLit;
				MakeFacadePattern(&sPattern, (uint8)ui, &asShops[1], iLevel == 1);
				GetFacadeKinds(&sPattern, CS_South, sFacade.auiKinds);
				if (Find(sFacade.auiKinds) == NULL)
				{
					masFacades.Add(&sFacade);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As it was painted on each sheet, both levels.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddShutter(uint8 uiStyle, CColourPicture* pacPainted, size uiStorey)
{
	SPaintedShutter*	psShutter;
	CColourPicture*		pcPainted;
	SInt32Vec2			sPlace;
	int32				iSheet;
	int32				i;

	psShutter = masShutters.Add();
	psShutter->uiStyle = uiStyle;
	sPlace = GetSheetPlace(uiStorey, true);
	for (iSheet = 0; iSheet < LOOK_SHEETS; iSheet++)
	{
		pcPainted = &pacPainted[(pacPainted[iSheet].GetWidth() != 0) ? iSheet : 0];
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			psShutter->aasPixels[iSheet][i] = pcPainted->Get(sPlace.x + i % GLASS_WIDTH, sPlace.y + i / GLASS_WIDTH) | COLOUR_OPAQUE;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A side's painting in place of another's, if there are both.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::PaintAs(size uiFacade, size uiOther)
{
	if ((uiFacade != SIZE_MAX) && (uiOther != SIZE_MAX))
	{
		memcpy(masFacades.Get(uiFacade)->aasPixels, masFacades.Get(uiOther)->aasPixels, sizeof(SFacade::aasPixels));
		masFacades.Get(uiFacade)->sPlace = masFacades.Get(uiOther)->sPlace;		//They're on the same sheet.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was painted in a shop is round its glass on some of the sheets, so its front is a plain one in all of them.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::PaintShopFront(size uiFacade)
{
	SFacade*			psFacade;
	const SGlassBox*	psBox;
	uint32				uiColour;
	int32				iFrom;		//The glass.
	int32				iDown;
	int32				iSheet;
	int32				i;

	if (uiFacade == SIZE_MAX)
	{
		return;
	}
	psFacade = masFacades.Get(uiFacade);
	psBox = &psFacade->sGlazing.asBoxes[0];
	for (i = 0; i < FACADE_WIDTH * FACADE_HEIGHT; i++)
	{
		iDown = i / FACADE_WIDTH + psFacade->sGlazing.uiFirst;
		if ((iDown >= SHOP_FRONT_TOP) && (iDown < SHOP_FRONT_END))
		{
			iFrom = Greater(Greater(psBox->uiLeft - i % FACADE_WIDTH, i % FACADE_WIDTH - psBox->uiRight + 1), Greater(psBox->uiTop - iDown, iDown - psBox->uiEnd + 1));
			uiColour = (iFrom == 1) ? SHOP_REBATE_COLOUR : ((iFrom == 2) ? SHOP_FRAME_COLOUR : SHOP_FRONT_COLOUR);
			for (iSheet = 0; iSheet < LOOK_SHEETS; iSheet++)
			{
				psFacade->aasPixels[iSheet][i] = GetColour(uiColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The left end of a band of windows, from one that goes on there: its frame is what's on its right, the other way round.
//
//////////////////////////////////////////////////////////////////////////
void CFacades::AddBandEnd(uint8 uiStyle, EWallFront eFront, bool bUpper, size uiFacade)
{
	SFacadeStorey	sStorey;
	SFinePattern	sPattern;
	SFacade			sFacade;
	ARGB32*			pasRow;
	int32			iSheet;
	int32			x;
	int32			y;

	if ((uiFacade == SIZE_MAX) || (gasBuildingStyles[uiStyle].eWindow != WS_Ribbon))
	{
		return;
	}
	sFacade = *masFacades.Get(uiFacade);
	for (y = sFacade.sGlazing.asBoxes[0].uiTop - sFacade.sGlazing.uiFirst; y < sFacade.sGlazing.asBoxes[0].uiEnd - sFacade.sGlazing.uiFirst; y++)
	{
		for (iSheet = 0; (iSheet < LOOK_SHEETS) && (y >= 0) && (y < FACADE_HEIGHT); iSheet++)
		{
			pasRow = &sFacade.aasPixels[iSheet][y * FACADE_WIDTH];
			for (x = 0; x < BAND_FRAME; x++)
			{
				pasRow[x] = pasRow[FACADE_WIDTH - 1 - x];
			}
		}
	}
	sStorey.eOpening = WO_Window;
	sStorey.eFront = eFront;
	MakeFacadePattern(&sPattern, uiStyle, &sStorey, bUpper, true);
	GetFacadeKinds(&sPattern, CS_South, sFacade.auiKinds);
	FindGlazing(&sFacade.sGlazing, uiStyle, WO_Window, eFront, bUpper, true);
	masFacades.Add(&sFacade);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a side's seen through, and where: a painted wall with windows, or a saw-toothed roof's glass.
//
//////////////////////////////////////////////////////////////////////////
bool CFacades::GetGlazing(SGlazing* psDest, const uint16* puiKinds)
{
	const SFacade*	psFacade;

	psFacade = Find(puiKinds);
	if (psFacade == NULL)
	{
		return FindRoofGlazing(psDest, puiKinds);
	}
	*psDest = psFacade->sGlazing;
	return psDest->uiBoxes != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// GLASS_WIDTH by GLASS_HEIGHT pixels, or NULL if the style's aren't painted.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CFacades::GetShutter(uint8 uiStyle, int32 iSheet)
{
	size	ui;

	for (ui = 0; ui < masShutters.NumElements(); ui++)
	{
		if (masShutters.Get(ui)->uiStyle == uiStyle)
		{
			return masShutters.Get(ui)->aasPixels[iSheet];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of a fan's blades when they've turned.  False if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CFacades::GetFanPixel(size uiFacade, int32 iSheet, int32 iAcross, int32 iDown, int32 iTurn, ARGB32* psDest)
{
	SPaintedFan*	psFan;
	float			fCos;
	float			fSin;
	float			fX;
	float			fY;
	size			ui;
	int32			iFromX;
	int32			iFromY;

	for (ui = 0; ui < masFans.NumElements(); ui++)
	{
		psFan = masFans.Get(ui);
		if ((psFan->auiFacades[0] != uiFacade) && (psFan->auiFacades[1] != uiFacade))
		{
			continue;
		}
		fX = (float)iAcross + 0.5f - psFan->fX;
		fY = (float)(iDown + ((psFan->auiFacades[0] == uiFacade) ? FACADE_HEIGHT : 0)) + 0.5f - psFan->fY;
		if (fX * fX + fY * fY >= psFan->fRadius * psFan->fRadius)
		{
			return false;
		}
		fCos = mafCos[iTurn];
		fSin = mafSin[iTurn];
		iFromX = (int32)floorf(psFan->fX + fX * fCos + fY * fSin);
		iFromY = (int32)floorf(psFan->fY + fY * fCos - fX * fSin);
		*psDest = psFan->aaasPixels[iSheet][(iFromY < FACADE_HEIGHT) ? 1 : 0][(iFromY % FACADE_HEIGHT) * FACADE_WIDTH + iFromX];
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One of a sheet's pixels, with any fan turned.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CFacades::GetPixel(const SFacade* psFacade, int32 iSheet, int32 iAcross, int32 iDown, const SFacadeLook* psLook)
{
	ARGB32			sColour;
	size			uiFacade;

	if ((psLook->iFanTurn != 0) && (iSheet == GetLookSheet(psLook->uiLook)) && IsFan(psFacade))
	{
		uiFacade = (size)(psFacade - masFacades.GetData());
		if (GetFanPixel(uiFacade, iSheet, iAcross, iDown, psLook->iFanTurn, &sColour))
		{
			return sColour;
		}
	}
	return psFacade->aasPixels[iSheet][iDown * FACADE_WIDTH + iAcross];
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
// Whether a side has glass right up to its left end, as a band of windows that goes on there has.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGlassAtEnd(const uint16* puiKinds)
{
	int32	z;

	for (z = 0; z < PATTERN_SIZE; z++)
	{
		if (GetFineKind(puiKinds[z * PATTERN_SIZE])->eClass == FC_Glass)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted side that's this one, or NULL.  At a building's corner the
// end of a side belongs to the wall round the corner, so one that's only
// different there will do if none is exactly the same: if there's one, one
// that has glass up to its left end if this has.
//
//////////////////////////////////////////////////////////////////////////
const SFacade* CFacades::Find(const uint16* puiKinds)
{
	const SFacade*	psOther;
	size			ui;

	for (ui = 0; ui < masFacades.NumElements(); ui++)
	{
		if (memcmp(masFacades.Get(ui)->auiKinds, puiKinds, sizeof(uint16) * PATTERN_SIZE * PATTERN_SIZE) == 0)
		{
			return masFacades.Get(ui);
		}
	}
	psOther = NULL;
	for (ui = 0; ui < masFacades.NumElements(); ui++)
	{
		if (IsSameBetweenEnds(masFacades.Get(ui)->auiKinds, puiKinds))
		{
			if (IsGlassAtEnd(masFacades.Get(ui)->auiKinds) == IsGlassAtEnd(puiKinds))
			{
				return masFacades.Get(ui);
			}
			psOther = (psOther == NULL) ? masFacades.Get(ui) : psOther;
		}
	}
	return psOther;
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
	const SFacade*	psPlain;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32			i;

	psPlain = FindPlain(uiKind);
	if (psPlain != NULL)
	{
		return psPlain;
	}

	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		auiKinds[i] = uiKind;
	}
	return Find(auiKinds);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for a kind that has none, which most haven't.
//
//////////////////////////////////////////////////////////////////////////
const SFacade* CFacades::FindPlain(uint16 uiKind)
{
	size	ui;

	for (ui = 0; ui < masPlains.NumElements(); ui++)
	{
		if (masPlains.Get(ui)->auiKinds[0] == uiKind)
		{
			return masPlains.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The painted colour of a kind's top at a pixel of a game cell's ground.
// False if it isn't painted.
//
//////////////////////////////////////////////////////////////////////////
bool CFacades::GetGround(uint16 uiKind, int32 x, int32 y, const SFacadeLook* psLook, ARGB32* psDest)
{
	size	ui;

	if ((psLook->pasLaid != NULL) && (uiKind == psLook->uiLaidKind))
	{
		*psDest = psLook->pasLaid[y * GROUND_WIDTH + x];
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
// A building's look, or none.
//
//////////////////////////////////////////////////////////////////////////
void SFacadeLook::Init(uint8 uiBuildingLook)
{
	uiLook = uiBuildingLook;
	iFanTurn = 0;
	uiLaidKind = FK_Air;
	pasLaid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A wall's pixel as the look has it.  Nobody's painted a shack, so its sheets are the colours they were.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CFacades::GetWallColour(const SFacade* psFacade, int32 iAcross, int32 iDown, const SFacadeLook* psLook)
{
	if (IsShackSheet(psFacade->auiKinds[PATTERN_SIZE - 1]))
	{
		return GetPixel(psFacade, GetLookSheet(psLook->uiLook), iAcross, iDown, psLook);
	}
	return TintWall(GetPixel(psFacade, GetLookSheet(psLook->uiLook), iAcross, iDown, psLook), psLook->uiLook);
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

