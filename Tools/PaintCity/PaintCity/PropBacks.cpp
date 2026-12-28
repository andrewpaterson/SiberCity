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
#include "PixelWork.h"
#include "PropSheets.h"
#include "PropBacks.h"


#define FLAT_OFF		12		//Neighbours no further apart than this look the same.
#define PLAIN_LEAST		300		//Pixels: a back that's smaller has no room for anything.
#define PLAIN_SHARE		.8		//How much of a back is flat when it's plain.
#define PLAIN_MORE		.1		//And how much more than of its front.

#define UNLIKE_LEAST	600		//Pixels: a back that's smaller doesn't show how unlike its front it is.
#define UNLIKE_SHOWS	1100	//How unlike it is, by the root of its pixels, when it does.

#define BACKS_LARGER	2
#define BACKS_WIDE		1800
#define BACKS_GAP		6


//How a prop looks from behind.
struct SSeenBack
{
	SDrawnModel*	psDrawn;
	float64			fBack;		//How much of its plainer back is flat.
	float64			fFront;		//And of its plainer front.
	float64			fUnlike;	//How far the look of its backs is from that of its fronts.
	int32			iSize;		//In pixels, of the larger back.
	bool			bPainted;
};


//What there is of colour on one of its turns, but for what's lit.
struct SViewLook
{
	float64			afMiddle[3];	//Red, green and blue.
	float64			fGrain;			//How far pixels are from those beside them.
	int32			iSize;
};


typedef CArrayTemplate<SSeenBack>	CArraySeenBacks;


//////////////////////////////////////////////////////////////////////////
//
// Whether what's right of it and what's below it look the same as it does.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFlat(CModelView* pcView, int32 x, int32 y)
{
	const SPaint&	sPaint = pcView->Get(x, y)->sColour;

	return (Off(sPaint, pcView->Get(x + 1, y)->sColour) <= FLAT_OFF) && (Off(sPaint, pcView->Get(x, y + 1)->sColour) <= FLAT_OFF);
}


//////////////////////////////////////////////////////////////////////////
//
// How much of what's inside its edges is flat, or 0 if there's too little of it.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetFlatShare(CModelView* pcView)
{
	int32	iFlat;
	int32	iAll;
	int32	x;
	int32	y;

	iFlat = 0;
	iAll = 0;
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			if (pcView->IsSeen(x, y) && !pcView->IsEdge(x, y))
			{
				iAll++;
				iFlat += IsFlat(pcView, x, y) ? 1 : 0;
			}
		}
	}
	return (iAll >= PLAIN_LEAST) ? (float64)iFlat / iAll : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FindLook(SViewLook* psDest, CModelView* pcView)
{
	SViewPixel*	psPixel;
	int32		iGrains;
	int32		x;
	int32		y;
	int32		i;

	memset(psDest, 0, sizeof(SViewLook));
	iGrains = 0;
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			psPixel = pcView->Get(x, y);
			if (!psPixel->bSeen || psPixel->bKeep)
			{
				continue;
			}
			psDest->iSize++;
			psDest->afMiddle[0] += psPixel->sColour.r;
			psDest->afMiddle[1] += psPixel->sColour.g;
			psDest->afMiddle[2] += psPixel->sColour.b;
			if (!pcView->IsEdge(x, y))
			{
				iGrains++;
				psDest->fGrain += Off(psPixel->sColour, pcView->Get(x + 1, y)->sColour) + Off(psPixel->sColour, pcView->Get(x, y + 1)->sColour);
			}
		}
	}
	for (i = 0; i < 3; i++)
	{
		psDest->afMiddle[i] /= Greater(psDest->iSize, 1);
	}
	psDest->fGrain /= Greater(iGrains, 1) * 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetUnlike(SViewLook* psBack, SViewLook* psFront)
{
	float64	fUnlike;
	int32	i;

	fUnlike = fabs(psBack->fGrain - psFront->fGrain);
	for (i = 0; i < 3; i++)
	{
		fUnlike += fabs(psBack->afMiddle[i] - psFront->afMiddle[i]);
	}
	return fUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's nearly all flat, and its front isn't.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPlain(SSeenBack* psBack)
{
	return (psBack->fBack >= PLAIN_SHARE) && (psBack->fBack - psBack->fFront >= PLAIN_MORE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a back that was never painted, and it shows beside its front. Ribs and boards keep some of those from being plain.
//
//////////////////////////////////////////////////////////////////////////
static bool IsUnlikeFront(SSeenBack* psBack)
{
	return !psBack->bPainted && (psBack->fBack > 0) && (psBack->iSize >= UNLIKE_LEAST) && (psBack->fUnlike * sqrt((float64)psBack->iSize) >= UNLIKE_SHOWS);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of its turns has a picture. What hangs on a wall has none of its back.
//
//////////////////////////////////////////////////////////////////////////
static bool IsTurnSeen(SDrawnModel* psDrawn, int32 iTurn)
{
	SSheetPlan	sPlan;
	int32		iPart;
	int32		i;

	for (iPart = 0; iPart < psDrawn->pcModel->NumParts(); iPart++)
	{
		PlanPropSheet(&sPlan, psDrawn, iPart);
		for (i = 0; i < sPlan.iTurns; i++)
		{
			if (sPlan.asTurns[i].iTurn == iTurn)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The plainest first.
//
//////////////////////////////////////////////////////////////////////////
static void AddBack(CArraySeenBacks* pasBacks, SSeenBack* psBack)
{
	size	ui;

	ui = pasBacks->NumElements();
	while ((ui > 0) && (pasBacks->Get(ui - 1)->fBack < psBack->fBack))
	{
		ui--;
	}
	pasBacks->InsertAt(psBack, ui);
}


//////////////////////////////////////////////////////////////////////////
//
// Every view of them is painted, as it's finished.
//
//////////////////////////////////////////////////////////////////////////
static void FindBacks(CArraySeenBacks* pasDest, CDrawnModels* pcDrawn, CPropPaintings* pcPaintings, bool bAll)
{
	SSeenBack	sBack;
	SViewLook	asLooks[MODEL_TURNS];
	float64		afFlat[MODEL_TURNS];
	float64		fLeft;
	float64		fRight;
	size		ui;
	int32		iTurn;

	for (ui = 0; ui < pcDrawn->NumDrawn(); ui++)
	{
		sBack.psDrawn = pcDrawn->Get(ui);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			PaintView(&sBack.psDrawn->acViews[iTurn], sBack.psDrawn->pcModel->mszName.Text(), iTurn, pcPaintings);
			afFlat[iTurn] = GetFlatShare(&sBack.psDrawn->acViews[iTurn]);
			FindLook(&asLooks[iTurn], &sBack.psDrawn->acViews[iTurn]);
		}
		fLeft = IsTurnSeen(sBack.psDrawn, 1) ? afFlat[1] : 0;
		fRight = IsTurnSeen(sBack.psDrawn, 2) ? afFlat[2] : 0;
		sBack.fBack = (fLeft > fRight) ? fLeft : fRight;
		sBack.fFront = (afFlat[0] > afFlat[3]) ? afFlat[0] : afFlat[3];
		sBack.fUnlike = (GetUnlike(&asLooks[1], &asLooks[0]) + GetUnlike(&asLooks[2], &asLooks[3])) / 2;
		sBack.iSize = Greater(asLooks[1].iSize, asLooks[2].iSize);
		sBack.bPainted = (pcPaintings->Get(sBack.psDrawn->pcModel->mszName.Text(), 1) != NULL) || (pcPaintings->Get(sBack.psDrawn->pcModel->mszName.Text(), 2) != NULL);
		if (bAll || IsPlain(&sBack) || IsUnlikeFront(&sBack))
		{
			AddBack(pasDest, &sBack);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawView(CSheet* pcPage, CModelView* pcView, int32 iAcross, int32 iDown)
{
	int32	x;
	int32	y;

	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			if (pcView->IsSeen(x, y))
			{
				pcPage->FillSquare(iAcross + (x - pcView->GetLeft()) * BACKS_LARGER, iDown + (y - pcView->GetTop()) * BACKS_LARGER, BACKS_LARGER, BACKS_LARGER, pcView->Get(x, y)->sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The four turns of each, in rows. It's only measured if pcPage is NULL, and it's drawn on that and listed if it isn't. Gives how high
// it is.
//
//////////////////////////////////////////////////////////////////////////
static int32 LayOutBacks(CSheet* pcPage, CArraySeenBacks* pasBacks)
{
	SSeenBack*	psBack;
	CModelView*	pcView;
	int32		iAcross;
	int32		iDown;
	int32		iWide;
	int32		iHighest;
	int32		iRow;
	int32		iInRow;
	int32		iTurn;
	size		ui;

	iAcross = 0;
	iDown = 0;
	iHighest = 0;
	iRow = 1;
	iInRow = 0;
	for (ui = 0; ui < pasBacks->NumElements(); ui++)
	{
		psBack = pasBacks->Get(ui);
		iWide = 0;
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			pcView = &psBack->psDrawn->acViews[iTurn];
			iWide += (pcView->GetRight() - pcView->GetLeft()) * BACKS_LARGER + BACKS_GAP;
		}
		if ((iInRow > 0) && (iAcross + iWide > BACKS_WIDE))
		{
			iAcross = 0;
			iDown += iHighest + BACKS_GAP;
			iHighest = 0;
			iRow++;
			iInRow = 0;
		}
		iInRow++;
		if (pcPage != NULL)
		{
			printf("row %d, %d: %s, %d%% flat, and its front %d%%, %d unlike it, %d pixels%s\n", (int)iRow, (int)iInRow, psBack->psDrawn->pcModel->mszName.Text(), (int)(psBack->fBack * 100), (int)(psBack->fFront * 100), (int)psBack->fUnlike, (int)psBack->iSize, psBack->bPainted ? "" : ", not painted");
		}
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			pcView = &psBack->psDrawn->acViews[iTurn];
			if (pcPage != NULL)
			{
				DrawView(pcPage, pcView, iAcross, iDown);
			}
			iAcross += (pcView->GetRight() - pcView->GetLeft()) * BACKS_LARGER + BACKS_GAP;
			iHighest = Greater(iHighest, (pcView->GetBottom() - pcView->GetTop()) * BACKS_LARGER);
		}
		iAcross += BACKS_GAP * 4;
	}
	return iDown + iHighest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ShowBacks(CArraySeenBacks* pasBacks, const char* szFile)
{
	CSheet	cPage;
	bool	bResult;

	printf("%d backs\n", (int)pasBacks->NumElements());
	if (pasBacks->NumElements() == 0)
	{
		return true;
	}
	cPage.Init(BACKS_WIDE, LayOutBacks(NULL, pasBacks));
	cPage.Fill(Set32BitColour((uint8)58, (uint8)66, (uint8)72));
	LayOutBacks(&cPage, pasBacks);
	bResult = cPage.SaveChanged(szFile);
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FindPlainBacks(int iArguments, char** aszArguments)
{
	CModels			cModels;
	CDrawnModels	cDrawn;
	CPropPaintings	cPaintings;
	CArraySeenBacks	asBacks;
	bool			bResult;

	cModels.Init();
	AddEveryModel(&cModels);
	if (!cModels.HasAll(iArguments - 1, &aszArguments[1]))
	{
		cModels.Kill();
		return false;
	}
	bResult = cPaintings.Init();
	if (bResult)
	{
		cDrawn.Init(&cModels, iArguments - 1, &aszArguments[1]);
		asBacks.Init();
		FindBacks(&asBacks, &cDrawn, &cPaintings, iArguments > 1);
		bResult = ShowBacks(&asBacks, aszArguments[0]);
		asBacks.Kill();
		cDrawn.Kill();
	}
	cPaintings.Kill();
	cModels.Kill();
	return bResult;
}

