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
#include "SiberCityLib/CityFormat.h"
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/WorkMovements.h"
#include "PaintingFiles.h"
#include "Sheet.h"
#include "PeopleWork.h"


#define WORK_STEP_TICKS		2		//From one picture to the next.
#define WORK_BACKDROP		0xff202a2c
#define HOLDING_WAYS		2		//One of them facing east, or south.
#define FINE_ACROSS			5		//Pixels that a fine cell east is across, and down.
#define FINE_DOWN			2.5


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetFirstStyle(uint32 uiStyles, uint8 uiNone)
{
	uint8	ui;

	for (ui = 0; ui < 32; ui++)
	{
		if ((uiStyles & PAINTING_BIT(ui)) != 0)
		{
			return ui;
		}
	}
	return uiNone;
}


//////////////////////////////////////////////////////////////////////////
//
// What the game would have on somebody who's drawn as they were painted.  False if there's nobody with that name.
//
//////////////////////////////////////////////////////////////////////////
bool FindWear(CPersonPaintings* pcPaintings, SPersonWear* psDest, const char* szName)
{
	const SPersonPainting*	psPainting;
	SPaintedWear			sPainted;
	size					ui;
	uint8					uiCloth;
	uint8					uiFirst;

	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		psPainting = &gasPersonPaintings[ui];
		if (strcmp(psPainting->szName, szName) == 0)
		{
			memset(psDest, 0, sizeof(SPersonWear));
			psDest->uiBuild = psPainting->uiBuild;
			psDest->auiStyles[PS_Head] = GetFirstStyle(psPainting->uiHeads, 0);
			psDest->auiStyles[PS_Top] = GetFirstStyle(psPainting->uiTops, 0);
			psDest->auiStyles[PS_Middle] = GetFirstStyle(psPainting->uiMiddles, 0);
			psDest->auiStyles[PS_Legs] = GetFirstStyle(psPainting->uiLegs, 0);
			psDest->auiStyles[PS_Pack] = GetFirstStyle(psPainting->uiPacks, PERSON_NO_PACK);
			memset(psDest->auiCloths, (psPainting->uiCloth < PERSON_CLOTHS) ? psPainting->uiCloth : 0, sizeof(psDest->auiCloths));
			//Whose jacket it is goes by its cloth, for those that are painted in more than one of a kind.
			uiFirst = (uint8)((psDest->auiStyles[PS_Top] == WT_GangJacket) ? PERSON_CLOTH_GANGS : 0);
			for (uiCloth = uiFirst; (psPainting->uiCloth == PERSON_CLOTHS) && (uiCloth < uiFirst + PERSON_CLOTHS); uiCloth++)
			{
				memset(psDest->auiCloths, uiCloth, sizeof(psDest->auiCloths));
				if (pcPaintings->Find(psDest, &sPainted) && (sPainted.auiPaintings[PP_Top] == ui))
				{
					break;
				}
			}
			//Whose head it is goes by the cloth that a hat would be.
			for (uiCloth = 0; uiCloth < PERSON_CLOTHS; uiCloth++)
			{
				psDest->auiCloths[PS_Head] = uiCloth;
				if (pcPaintings->Find(psDest, &sPainted) && (sPainted.auiPaintings[PP_Head] == ui))
				{
					break;
				}
			}
			return true;
		}
	}
	printf("Nobody's painted who's called %s\n", szName);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each side of somebody, with a picture for every WORK_STEP_TICKS of a round.
//
//////////////////////////////////////////////////////////////////////////
static void AddWorkRows(CSheet* pcSheet, CPeoplePictures* pcPictures, const SPersonWear* psWear, EWorkMovement eMovement, int32 iRow)
{
	static const uint8	auiFacing[PERSON_FACES] = {CS_East, CS_West};
	SPersonPicture*		psPicture;
	SWorkMoment			sMoment;
	ARGB32				sColour;
	uint32				uiTick;
	int32				iFace;
	int32				x;
	int32				y;

	for (uiTick = 0; uiTick < GetWorkRound(eMovement); uiTick += WORK_STEP_TICKS)
	{
		sMoment = GetWorkMoment(eMovement, 0, uiTick);
		for (iFace = 0; iFace < PERSON_FACES; iFace++)
		{
			pcPictures->Restart();
			psPicture = pcPictures->Draw(psWear, sMoment.ePose, auiFacing[iFace], 0, sMoment.eThing);
			for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
			{
				for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
				{
					sColour = psPicture->cColours.Get(x, y);
					if (sColour != COLOUR_CLEAR)
					{
						pcSheet->Set((int32)(uiTick / WORK_STEP_TICKS) * PERSON_PICTURE_WIDTH + x, (iRow * PERSON_FACES + iFace) * PERSON_PICTURE_HEIGHT + y, sColour);
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By the game's own drawing, with what they work with in their hands.
//
//////////////////////////////////////////////////////////////////////////
bool ShowWork(int iArguments, char** aszArguments)
{
	CPeoplePictures	cPictures;
	SPersonWear		sWear;
	CSheet			cSheet;
	char			szName[MOST_PATH];
	int32			iMovement;
	int32			iAcross;
	int				i;
	bool			bResult;

	cPictures.Init("Pictures");
	bResult = (cPictures.GetPaintingProblems()[0] == 0) && (cPictures.GetThingProblems()[0] == 0);
	if (!bResult)
	{
		printf("%s%s", cPictures.GetPaintingProblems(), cPictures.GetThingProblems());
	}
	for (iMovement = WV_None + 1; bResult && (iMovement < WV_Max); iMovement++)
	{
		iAcross = (int32)(GetWorkRound((EWorkMovement)iMovement) + WORK_STEP_TICKS - 1) / WORK_STEP_TICKS;
		cSheet.Init(iAcross * PERSON_PICTURE_WIDTH, iArguments * PERSON_FACES * PERSON_PICTURE_HEIGHT);
		cSheet.Fill(WORK_BACKDROP);
		for (i = 0; bResult && (i < iArguments); i++)
		{
			bResult = FindWear(cPictures.GetPaintings(), &sWear, aszArguments[i]);
			if (bResult)
			{
				AddWorkRows(&cSheet, &cPictures, &sWear, (EWorkMovement)iMovement, i);
			}
		}
		snprintf(szName, sizeof(szName), PEOPLE_PAINTED_FOLDER "made/work %s.png", GetWorkMovementName((EWorkMovement)iMovement));
		bResult = bResult && cSheet.SaveChanged(szName);
		cSheet.Kill();
	}
	cPictures.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Over what's there already, where it's nearer.
//
//////////////////////////////////////////////////////////////////////////
static void AddNearer(CSheet* pcSheet, int32* piDepths, SPersonPicture* psPicture, const SPoint& sAt, int32 iNearer)
{
	ARGB32	sColour;
	int32	iDepth;
	int32	x;
	int32	y;

	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sColour = psPicture->cColours.Get(x, y);
			iDepth = (int32)psPicture->cDepths.Get(x, y) + iNearer;
			if ((sColour != COLOUR_CLEAR) && (iDepth >= piDepths[(sAt.y + y) * pcSheet->GetWidth() + sAt.x + x]))
			{
				piDepths[(sAt.y + y) * pcSheet->GetWidth() + sAt.x + x] = iDepth;
				pcSheet->Set(sAt.x + x, sAt.y + y, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each two of those named holding each other, from HOLDING_NEAREST quarters of a fine cell apart to HOLDING_FURTHEST.
//
//////////////////////////////////////////////////////////////////////////
bool ShowHolding(int iArguments, char** aszArguments)
{
	static const uint8	aauiFacing[HOLDING_WAYS][2] = {{CS_East, CS_West}, {CS_South, CS_North}};
	CArrayTemplate<int32>	aiDepths;
	CPeoplePictures			cPictures;
	SPersonWear				asWear[2];
	CSheet					cSheet;
	SPoint					sAt;
	int32					iApart;
	int32					iWay;
	int32					iWho;
	int32					i;
	bool					bResult;

	cPictures.Init("Pictures");
	cSheet.Init((HOLDING_FURTHEST - HOLDING_NEAREST + 1) * PERSON_PICTURE_WIDTH, iArguments / 2 * HOLDING_WAYS * PERSON_PICTURE_HEIGHT);
	cSheet.Fill(WORK_BACKDROP);
	aiDepths.Init();
	aiDepths.Resize((size)cSheet.GetWidth() * cSheet.GetHeight());
	bResult = true;
	for (i = 0; bResult && (i + 1 < iArguments); i += 2)
	{
		bResult = FindWear(cPictures.GetPaintings(), &asWear[0], aszArguments[i]) && FindWear(cPictures.GetPaintings(), &asWear[1], aszArguments[i + 1]);
		for (iWay = 0; bResult && (iWay < HOLDING_WAYS); iWay++)
		{
			for (iApart = HOLDING_NEAREST; iApart <= HOLDING_FURTHEST; iApart++)
			{
				cPictures.Restart();
				for (iWho = 0; iWho < 2; iWho++)
				{
					//The second's further the way that the first faces.
					sAt.x = (iApart - HOLDING_NEAREST) * PERSON_PICTURE_WIDTH + (int32)((iWho * 2 - 1) * ((iWay == 0) ? 1 : -1) * iApart * FINE_ACROSS / 8.0);
					sAt.y = (i / 2 * HOLDING_WAYS + iWay) * PERSON_PICTURE_HEIGHT + (int32)((iWho * 2 - 1) * iApart * FINE_DOWN / 8.0);
					AddNearer(&cSheet, aiDepths.GetData(), cPictures.Draw(&asWear[iWho], PO_StandingEmbracing, aauiFacing[iWay][iWho], 0, TH_None), sAt, 1000 + iWho * iApart * PERSON_NEAR_UNITS / 4);
				}
			}
		}
	}
	bResult = bResult && cSheet.SaveChanged(PEOPLE_PAINTED_FOLDER "made/holding.png");
	aiDepths.Kill();
	cSheet.Kill();
	cPictures.Kill();
	return bResult;
}

