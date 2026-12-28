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
#include "PeoplePaint.h"
#include "PythonMath.h"


#define PAINT_UNLIKE	.24		//How different a colour may be from its model's.
#define PAINT_FAR		.16		//And how far from a pixel the spot it's lit as may be.
#define DARKEST			6.0


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsSheetOf(const char* szFileName, int32 iSheet)
{
	CChars	szStart;
	bool	bResult;

	szStart.Init("outfits ");
	szStart.Append(iSheet + 1)->Append(" painted");
	bResult = strncmp(szFileName, szStart.Text(), szStart.Length()) == 0;
	szStart.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPeoplePaint::Init(void)
{
	CArrayChars	aszFiles;
	CSheet		cSheet;
	CChars		szFile;
	bool		bResult;
	int32		iSheet;
	int32		i;
	size		ui;

	for (i = 0; i < WS_Max * MOST_GARMENTS * 2; i++)
	{
		maaasParts[0][0][i].fKept = 0;
		maaasParts[0][0][i].asSpots.Init();
	}
	bResult = true;
	FindFileNames(&aszFiles, PEOPLE_FOLDER, "png");
	for (iSheet = 0; iSheet < OUTFIT_SHEETS; iSheet++)
	{
		for (ui = 0; bResult && (ui < aszFiles.NumElements()); ui++)
		{
			if (IsSheetOf(aszFiles.GetText(ui), iSheet))
			{
				szFile.Init(PEOPLE_FOLDER);
				szFile.Append(aszFiles.GetText(ui));
				bResult = cSheet.LoadWhole(szFile.Text());
				szFile.Kill();
				if (bResult)
				{
					ReadSheet(&cSheet, iSheet);
					cSheet.Kill();
				}
			}
		}
	}
	aszFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePaint::Kill(void)
{
	int32	i;

	for (i = 0; i < WS_Max * MOST_GARMENTS * 2; i++)
	{
		maaasParts[0][0][i].asSpots.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaintedPart* CPeoplePaint::GetPart(EWardrobeSlot eSlot, int32 iGarment, bool bBack)
{
	return &maaasParts[eSlot][iGarment][bBack ? 1 : 0];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePaint::ReadSheet(CSheet* pcSheet, int32 iSheet)
{
	int32	i;

	for (i = 0; i < gaiOutfits[iSheet]; i++)
	{
		ReadOutfit(pcSheet, iSheet, i, false);
		ReadOutfit(pcSheet, iSheet, i, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How different two colours are but for how bright, 0 to about 1.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetUnlike(const SPaint& a, const SPaint& b)
{
	float64	fA;
	float64	fB;

	fA = PyGreater(DARKEST, GetLuminance(a));
	fB = PyGreater(DARKEST, GetLuminance(b));
	return (fabs(a.r / fA - b.r / fB) + fabs(a.g / fA - b.g / fB) + fabs(a.b / fA - b.b / fB)) / 3;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsEdge(CFigurePicture* pcPicture, int32 x, int32 y)
{
	return (pcPicture->Get(x + 1, y) == NULL) || (pcPicture->Get(x - 1, y) == NULL) || (pcPicture->Get(x, y + 1) == NULL) || (pcPicture->Get(x, y - 1) == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePaint::ReadOutfit(CSheet* pcSheet, int32 iSheet, int32 iOutfit, bool bBack)
{
	const SOutfit*	psOutfit;
	CFigurePicture	cPicture;
	SFigurePixel*	psPixel;
	SPaintedSpot	sSpot;
	SPaintedPart	asRead[WS_Max];
	int32			aiPixels[WS_Max];
	int32			aiKept[WS_Max];
	SPaint			sPaint;
	SPaint			sModel;
	int32			xPlace;
	int32			yPlace;
	int32			x;
	int32			y;
	size			ui;

	for (x = 0; x < WS_Max; x++)
	{
		asRead[x].asSpots.Init();
		aiPixels[x] = 0;
		aiKept[x] = 0;
	}
	psOutfit = &gaasOutfits[iSheet][iOutfit];
	DrawOutfit(&cPicture, psOutfit, bBack);
	FindOutfitPlace(&xPlace, &yPlace, iOutfit, bBack);
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		if ((xPlace + x < 0) || (yPlace + y < 0) || (xPlace + x >= pcSheet->GetWidth()) || (yPlace + y >= pcSheet->GetHeight()))
		{
			continue;
		}
		aiPixels[psPixel->uiSlot]++;
		sPaint = pcSheet->GetPaint(xPlace + x, yPlace + y);
		sModel = GetOutfitColour(psOutfit, iOutfit + iSheet * OUTFITS_ON_SHEET, psPixel->uiSlot, psPixel->uiTag);
		if (pcSheet->IsClear(xPlace + x, yPlace + y) || (GetUnlike(sPaint, sModel) > PAINT_UNLIKE))
		{
			continue;
		}
		aiKept[psPixel->uiSlot]++;
		if (!IsEdge(&cPicture, x, y) && (psPixel->uiTag != BT_Light))
		{
			sSpot = {psPixel->sNormal, psPixel->fAlong, GetLuminance(sPaint) / PyGreater(8, GetLuminance(sModel)), psPixel->uiBone, psPixel->uiTag};
			asRead[psPixel->uiSlot].asSpots.Add(&sSpot);
		}
	}
	KeepBest(asRead, aiPixels, aiKept, psOutfit, bBack);
	cPicture.Kill();
	for (x = 0; x < WS_Max; x++)
	{
		asRead[x].asSpots.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something else was painted there, in the same colours.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMisread(int32 iSlot, const char* szName, bool bBack)
{
	return (iSlot == WS_Head) && bBack && (strcmp(szName, "long hair") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// From whichever sheet a part was kept best in.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePaint::KeepBest(SPaintedPart* asRead, const int32* aiPixels, const int32* aiKept, const SOutfit* psOutfit, bool bBack)
{
	const char*		aszNames[WS_Max];
	const SGarment*	psGarment;
	SPaintedPart*	psPart;
	float64			fKept;
	int32			i;

	aszNames[WS_Legs] = psOutfit->szLegs;
	aszNames[WS_Middle] = psOutfit->szMiddle;
	aszNames[WS_Top] = psOutfit->szTop;
	aszNames[WS_Pack] = psOutfit->szPack;
	aszNames[WS_Head] = psOutfit->szHead;
	for (i = 0; i < WS_Max; i++)
	{
		if ((aiPixels[i] == 0) || IsMisread(i, aszNames[i], bBack))
		{
			continue;
		}
		psGarment = FindGarment((EWardrobeSlot)i, aszNames[i]);
		psPart = GetPart((EWardrobeSlot)i, (int32)(psGarment - GetWardrobe((EWardrobeSlot)i)->asGarments), bBack);
		fKept = (float64)aiKept[i] / aiPixels[i];
		if (fKept > psPart->fKept)
		{
			psPart->fKept = fKept;
			psPart->asSpots.Kill();
			psPart->asSpots.Init();
			psPart->asSpots.InsertArrayAfterEnd(&asRead[i].asSpots);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever of its part and bone faces most as it does, and is most as far along; or NULL if none's near enough.
//
//////////////////////////////////////////////////////////////////////////
static SPaintedSpot* FindSpot(SPaintedPart* psPart, SFigurePixel* psPixel)
{
	SPaintedSpot*	psNearest;
	SPaintedSpot*	psSpot;
	SFloat64Vec3	n;
	float64			fNearest;
	float64			fFar;
	size			ui;

	psNearest = NULL;
	fNearest = 0;
	for (ui = 0; ui < psPart->asSpots.NumElements(); ui++)
	{
		psSpot = psPart->asSpots.Get(ui);
		if ((psSpot->uiBone == psPixel->uiBone) && (psSpot->uiTag == psPixel->uiTag))
		{
			n = Less(psPixel->sNormal, psSpot->sNormal);
			fFar = PySquare(psPixel->fAlong - psSpot->fAlong) * 2.2 + (PySquare(n.x) + PySquare(n.y) + PySquare(n.z)) * .5;
			if ((psNearest == NULL) || (fFar < fNearest))
			{
				psNearest = psSpot;
				fNearest = fFar;
			}
		}
	}
	return ((psNearest != NULL) && (fNearest < PAINT_FAR)) ? psNearest : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePaint::Carry(CFigurePicture* pcPicture, EWardrobeSlot eSlot, int32 iGarment, bool bBack)
{
	SPaintedPart*	psPart;
	SPaintedSpot*	psSpot;
	SFigurePixel*	psPixel;
	int32			x;
	int32			y;
	size			ui;

	psPart = GetPart(eSlot, iGarment, bBack);
	for (ui = 0; ui < pcPicture->NumSeen(); ui++)
	{
		psPixel = pcPicture->GetSeen(ui, &x, &y);
		psSpot = (psPixel->uiTag != BT_Light) ? FindSpot(psPart, psPixel) : NULL;
		if (psSpot != NULL)
		{
			psPixel->fShade = psPixel->fShade * .3 + PyLesser(1.5, psSpot->fBright) * .7 * ((psPixel->fShade > .45) ? 1 : .7);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ListPaintedParts(int iArguments, char** aszArguments)
{
	CPeoplePaint*		pcPaint;
	const SWardrobe*	psWardrobe;
	SPaintedPart*		psPart;
	bool				bResult;
	int32				iSlot;
	int32				i;
	int32				iBack;

	pcPaint = new CPeoplePaint;
	bResult = pcPaint->Init();
	for (iSlot = 0; bResult && (iSlot < WS_Max); iSlot++)
	{
		psWardrobe = GetWardrobe((EWardrobeSlot)iSlot);
		for (i = 0; i < psWardrobe->iGarments; i++)
		{
			for (iBack = 0; iBack < 2; iBack++)
			{
				psPart = pcPaint->GetPart((EWardrobeSlot)iSlot, i, iBack == 1);
				if (psPart->fKept > 0)
				{
					printf("%-8s %-16s %s %3d%% %d\n", psWardrobe->szName, psWardrobe->asGarments[i].szName, (iBack == 1) ? "back " : "front", (int)(psPart->fKept * 100), (int)psPart->asSpots.NumElements());
				}
			}
		}
	}
	pcPaint->Kill();
	delete pcPaint;
	return bResult;
}

