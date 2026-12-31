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
#include "SiberCityLib/CityNumbers.h"
#include "PeopleOutfits.h"
#include "PythonMath.h"


#define OUTFITS_ACROSS		7
#define OUTFIT_LEFT			2
#define OUTFIT_TOP			54
#define OUTFIT_WIDE			36
#define OUTFIT_HIGH			50
#define OUTFIT_FROM_X		14		//Where on their own picture that starts.
#define OUTFIT_FROM_Y		9

#define STRIP_PEOPLE		4
#define STRIP_WIDE			32
#define STRIP_HIGH			52
#define STRIP_FROM_Y		6

#define NUM_SKINS			4
#define NUM_HAIRS			5


const SPaintedOutfit	gaasOutfits[OUTFIT_SHEETS][OUTFITS_ON_SHEET] =
{
	{
		{FB_Man, "lamp helmet", "boiler suit", "boiler suit", "heavy boots", "radio pack", {170, 82, 40}, {}, {214, 150, 40}, {}},
		{FB_Man, "goggles", "coat", "coat", "heavy boots", NULL, {47, 104, 104}, {}, {}, {}},
		{FB_Woman, "bob", "cropped jacket", "slim trousers", "strapped boots", NULL, {190, 134, 56}, {58, 58, 64}, {}, {}},
		{FB_Man, "short hair", "suit jacket", "suit trousers", "shoes", NULL, {76, 86, 104}, {70, 80, 98}, {}, {}},
		{FB_Woman, "long hair", "dress", "dress", "shoes", NULL, {124, 62, 84}, {}, {}, {}},
		{FB_Man, "mohawk", "cyber arm", "cargo trousers", "strapped boots", NULL, {66, 66, 74}, {88, 84, 64}, {}, {}},
		{FB_Man, "hood", "hooded top", "work trousers", "trainers", "courier's box", {92, 100, 84}, {70, 76, 92}, {92, 100, 84}, {150, 70, 50}},
		{FB_Woman, "headset", "blouse", "skirt", "shoes", NULL, {150, 150, 146}, {70, 60, 84}, {}, {}},
		{FB_Man, "gas mask", "padded jacket", "cargo trousers", "heavy boots", "rucksack", {104, 48, 76}, {58, 58, 64}, {}, {96, 100, 84}},
		{FB_Man, "cap", "work shirt", "work trousers", "heavy boots", "tool roll", {140, 120, 88}, {62, 74, 96}, {120, 60, 50}, {110, 80, 54}},
		{FB_Woman, "wrap", "robe", "robe", "sandals", NULL, {130, 124, 106}, {}, {150, 100, 60}, {}},
		{FB_Man, "shaved", "t-shirt", "shorts", "sandals", NULL, {150, 150, 136}, {86, 78, 60}, {}, {}},
		{FB_Man, "helmet", "armour", "armour", "armour", NULL, {74, 88, 120}, {}, {74, 88, 120}, {}},
		{FB_Woman, "visor", "vest", "cargo trousers", "heavy boots", NULL, {110, 96, 70}, {64, 70, 62}, {}, {}},
	},
	{
		{FB_Woman, "tied hair", "cardigan", "skirt", "shoes", NULL, {140, 92, 74}, {62, 70, 84}, {}, {}},
		{FB_Man, "beanie", "school blazer", "suit trousers", "trainers", NULL, {52, 62, 92}, {84, 84, 90}, {110, 70, 60}, {}},
		{FB_Woman, "school cap", "school blazer", "skirt", "shoes", "rucksack", {52, 62, 92}, {84, 84, 90}, {52, 62, 92}, {90, 60, 50}},
		{FB_Woman, "short hair", "work shirt", "towel", "bare", "baby sling", {110, 120, 104}, {170, 176, 172}, {}, {150, 120, 80}},
		{FB_Man, "wrap", "vest", "shorts", "trainers", "rucksack", {96, 110, 120}, {110, 92, 66}, {90, 104, 96}, {60, 80, 84}},
		{FB_Woman, "hood", "padded jacket", "slim trousers", "heavy boots", NULL, {66, 96, 104}, {70, 62, 72}, {66, 96, 104}, {}},
		{FB_Man, "cap", "t-shirt", "work trousers", "strapped boots", "tool roll", {124, 66, 50}, {74, 78, 74}, {62, 74, 96}, {70, 74, 70}},
	},
};
const int32		gaiOutfits[OUTFIT_SHEETS] = {14, 7};


//By EBodyTag.
static const SPaint			gasNatural[BT_Max] =
{
	{}, {222, 164, 128}, {74, 48, 34}, {84, 96, 104}, {190, 170, 120}, {46, 46, 52}, {146, 148, 152}, {110, 240, 240}, {72, 80, 92}, {120, 116, 108},
};
static const SPaint			gasSkins[NUM_SKINS] = {{222, 164, 128}, {176, 116, 84}, {232, 182, 148}, {134, 86, 62}};
static const SPaint			gasHairs[NUM_HAIRS] = {{74, 48, 34}, {44, 38, 42}, {128, 84, 44}, {110, 40, 36}, {120, 116, 112}};
static const char* const	gaszStripPeople[STRIP_PEOPLE] = {"worker", "armoured coat", "cropped jacket", "bomber jacket"};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsNone(const SPaint& sPaint)
{
	return (sPaint.r == 0) && (sPaint.g == 0) && (sPaint.b == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutOn(CFigurePicture* pcDest, const SFigureView* psView, EWardrobeSlot eSlot, const char* szName, const SWearer* psWearer)
{
	CFigurePicture	cPart;

	if (szName != NULL)
	{
		DrawGarment(&cPart, psView, FindGarment(eSlot, szName), psWearer);
		pcDest->PutOver(&cPart, (uint8)eSlot);
		cPart.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void DrawOutfit(CFigurePicture* pcDest, const SPaintedOutfit* psOutfit, bool bBack)
{
	SFigureView	sView;
	SFigureLegs	sLegs;
	SFigureArms	sArms;
	SWearer		sWearer;

	sWearer = {&gasFigureBuilds[psOutfit->eBuild], &sLegs, &sArms, false};
	PoseLegs(&sLegs, sWearer.psBuild, LP_Standing, 0);
	PoseArms(&sArms, sWearer.psBuild, AP_Down, 0, sLegs.fLean, sLegs.sHips);
	sView = {bBack, FIGURE_WIDE, FIGURE_HIGH, FIGURE_FEET_X, FIGURE_FEET_Y, Vec(0, 0, 0)};
	pcDest->Init(FIGURE_WIDE, FIGURE_HIGH);
	PutOn(pcDest, &sView, WS_Legs, psOutfit->szLegs, &sWearer);
	PutOn(pcDest, &sView, WS_Middle, psOutfit->szMiddle, &sWearer);
	PutOn(pcDest, &sView, WS_Top, psOutfit->szTop, &sWearer);
	PutOn(pcDest, &sView, WS_Pack, psOutfit->szPack, &sWearer);
	sView.sAt = sArms.sHead;
	PutOn(pcDest, &sView, WS_Head, psOutfit->szHead, &sWearer);
	pcDest->Shade();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint GetOutfitColour(const SPaintedOutfit* psOutfit, int32 iPerson, uint8 uiSlot, uint8 uiTag)
{
	SPaint	sCloth;

	if (uiTag == BT_Shin)
	{
		uiTag = FindGarment(WS_Middle, psOutfit->szMiddle)->uiShin;
		uiSlot = WS_Middle;
	}
	if (uiTag == BT_Skin)
	{
		return gasSkins[iPerson % NUM_SKINS];
	}
	if (uiTag == BT_Hair)
	{
		return gasHairs[iPerson % NUM_HAIRS];
	}
	if (uiTag != BT_Cloth)
	{
		return gasNatural[uiTag];
	}
	switch (uiSlot)
	{
	case WS_Top:	sCloth = psOutfit->sTop;														break;
	case WS_Pack:	sCloth = psOutfit->sPack;														break;
	case WS_Head:	sCloth = psOutfit->sHead;														break;
	default:		sCloth = IsNone(psOutfit->sMiddle) ? psOutfit->sTop : psOutfit->sMiddle;		break;
	}
	return IsNone(sCloth) ? gasNatural[BT_Cloth] : sCloth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FindOutfitPlace(int32* px, int32* py, int32 iOutfit, bool bBack)
{
	int32	iPlace;

	iPlace = iOutfit * 2 + (bBack ? 1 : 0);
	*px = iPlace % OUTFITS_ACROSS * OUTFIT_WIDE + OUTFIT_LEFT - OUTFIT_FROM_X;
	*py = OUTFIT_TOP + iPlace / OUTFITS_ACROSS * OUTFIT_HIGH - OUTFIT_FROM_Y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeSheetName(CChars* pszDest, int32 iSheet, const char* szEnding)
{
	pszDest->Init(PEOPLE_FOLDER "outfits ");
	pszDest->Append(iSheet + 1)->Append(szEnding);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawStrip(CSheet* pcSheet)
{
	CSheet	cPerson;
	CChars	szFile;
	SPaint	sPaint;
	bool	bLoaded;
	int32	iPerson;
	int32	iHalf;
	int32	iView;
	int32	x;
	int32	y;

	for (iPerson = 0; iPerson < STRIP_PEOPLE; iPerson++)
	{
		szFile.Init(PICTURES_FOLDER "People/");
		szFile.Append(gaszStripPeople[iPerson])->Append(".png");
		bLoaded = cPerson.LoadWhole(szFile.Text());
		szFile.Kill();
		if (!bLoaded)
		{
			return false;
		}
		iHalf = cPerson.GetWidth() / 2;
		for (iView = 0; iView < 2; iView++)
		{
			for (y = 0; y < Lesser(STRIP_HIGH, cPerson.GetHeight() - STRIP_FROM_Y); y++)
			{
				for (x = 0; x < STRIP_WIDE; x++)
				{
					if (!cPerson.IsClear(iView * iHalf + (iHalf - STRIP_WIDE) / 2 + x, y + STRIP_FROM_Y))
					{
						sPaint = cPerson.GetPaint(iView * iHalf + (iHalf - STRIP_WIDE) / 2 + x, y + STRIP_FROM_Y);
						pcSheet->SetPaint((iPerson * 2 + iView) * STRIP_WIDE + x, y, sPaint);
					}
				}
			}
		}
		cPerson.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawOutfitGuide(CSheet* pcSheet, int32 iSheet, int32 iOutfit, bool bBack)
{
	const SPaintedOutfit*	psOutfit;
	CFigurePicture	cPicture;
	SFigurePixel*	psPixel;
	SPaint			sPaint;
	int32			xPlace;
	int32			yPlace;
	int32			x;
	int32			y;
	size			ui;

	psOutfit = &gaasOutfits[iSheet][iOutfit];
	DrawOutfit(&cPicture, psOutfit, bBack);
	FindOutfitPlace(&xPlace, &yPlace, iOutfit, bBack);
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		if ((x >= OUTFIT_FROM_X) && (x < OUTFIT_FROM_X + OUTFIT_WIDE) && (y >= OUTFIT_FROM_Y) && (y < OUTFIT_FROM_Y + OUTFIT_HIGH))
		{
			sPaint = GetOutfitColour(psOutfit, iOutfit + iSheet * OUTFITS_ON_SHEET, psPixel->uiSlot, psPixel->uiTag);
			pcSheet->SetPaint(xPlace + x, yPlace + y, Truncate(PyLesser(255, sPaint.r * psPixel->fShade), PyLesser(255, sPaint.g * psPixel->fShade), PyLesser(255, sPaint.b * psPixel->fShade)));
		}
	}
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeOutfitGuides(int iArguments, char** aszArguments)
{
	CSheet	cSheet;
	CChars	szFile;
	bool	bResult;
	int32	iSheet;
	int32	i;

	bResult = true;
	for (iSheet = 0; bResult && (iSheet < OUTFIT_SHEETS); iSheet++)
	{
		cSheet.Init(GUIDE_SIZE, GUIDE_SIZE);
		cSheet.Fill(Set32BitColour((uint8)24, (uint8)30, (uint8)34));
		bResult = DrawStrip(&cSheet);
		for (i = 0; i < gaiOutfits[iSheet]; i++)
		{
			DrawOutfitGuide(&cSheet, iSheet, i, false);
			DrawOutfitGuide(&cSheet, iSheet, i, true);
		}
		MakeSheetName(&szFile, iSheet, " guide.png");
		bResult = bResult && cSheet.SaveChanged(szFile.Text());
		szFile.Kill();
		cSheet.Kill();
	}
	return bResult;
}

