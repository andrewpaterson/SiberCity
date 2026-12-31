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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityNumbers.h"
#include "PropSheets.h"


#define GUIDE_LEFT			4		//Where the first thing on a shelf goes, and what's between it and the next.
#define GUIDE_GAP			7
#define GUIDE_FIRST_TOP		33
#define GUIDE_SHELF_GAP		6
#define GUIDE_EDGE			2


//One turn of a prop that's to be painted.
struct SGuideTile
{
	SDrawnModel*	psDrawn;
	int32			iTurn;
	int32			iLeft;		//The box of its view that has anything in it.
	int32			iTop;
	int32			iRight;
	int32			iBottom;
};


//A row of them on a page.
struct SGuideShelf
{
	int32	iTop;
	int32	iHeight;
	int32	iNext;		//Where the next goes.
};


struct SGuidePage
{
	CSheet						cSheet;
	CArrayTemplate<SGuideShelf>	asShelves;
	CChars						szWhere;		//What's on it, as JSON.
	int32						iTiles;
};


//////////////////////////////////////////////////////////////////////////
//
// A page's letter: a to z and then aa, ab and so on. There are no capitals, as Windows would take them for the small ones.
//
//////////////////////////////////////////////////////////////////////////
static void AppendPageLetter(CChars* pszDest, size uiPage)
{
	if (uiPage >= 26)
	{
		pszDest->Append((char)('a' + uiPage / 26 - 1));
	}
	pszDest->Append((char)('a' + uiPage % 26));
}


//////////////////////////////////////////////////////////////////////////
//
// Every turn that's to be painted, the highest first. A name may end in its turns, as "roof hut:03" does, and those two are
// painted if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
static bool FindTiles(CArrayTemplate<SGuideTile>* pasTiles, CDrawnModels* pcDrawn, int32 iNames, char** aszNames)
{
	SGuideTile		sTile;
	CChars			szName;
	const char*		szTurns;
	int32			i;
	size			ui;
	size			uiAt;

	for (i = 0; i < iNames; i++)
	{
		szTurns = strchr(aszNames[i], ':');
		szName.Init(aszNames[i]);
		if (szTurns != NULL)
		{
			szName.RemoveFromEnd(strlen(szTurns));
		}
		sTile.psDrawn = pcDrawn->Get(szName.Text());
		if (sTile.psDrawn == NULL)
		{
			printf("nothing's called %s\n", szName.Text());
			szName.Kill();
			return false;
		}
		szName.Kill();
		szTurns = ((szTurns != NULL) && (szTurns[1] != 0)) ? szTurns + 1 : "03";
		for (ui = 0; szTurns[ui] != 0; ui++)
		{
			sTile.iTurn = szTurns[ui] - '0';
			if ((sTile.iTurn < 0) || (sTile.iTurn >= MODEL_TURNS))
			{
				printf("%s: its turns are 0 to 3\n", aszNames[i]);
				return false;
			}
			sTile.psDrawn->acViews[sTile.iTurn].FindSeen(&sTile.iLeft, &sTile.iTop, &sTile.iRight, &sTile.iBottom);
			for (uiAt = pasTiles->NumElements(); uiAt > 0; uiAt--)
			{
				if (pasTiles->Get(uiAt - 1)->iBottom - pasTiles->Get(uiAt - 1)->iTop >= sTile.iBottom - sTile.iTop)
				{
					break;
				}
			}
			pasTiles->InsertAt(&sTile, uiAt);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SGuideShelf* AddShelf(SGuidePage* psPage, int32 iTop, int32 iHeight)
{
	SGuideShelf*	psShelf;

	psShelf = psPage->asShelves.Add();
	psShelf->iTop = iTop;
	psShelf->iHeight = iHeight;
	psShelf->iNext = GUIDE_LEFT;
	return psShelf;
}


//////////////////////////////////////////////////////////////////////////
//
// The first shelf that has room for it, or a new one under a page's others. NULL if there's no room on any page.
//
//////////////////////////////////////////////////////////////////////////
static SGuideShelf* FindShelf(CArrayTemplate<SGuidePage>* pasPages, SGuidePage** ppsPage, int32 iWidth, int32 iHeight)
{
	SGuideShelf*	psShelf;
	int32			iTop;
	size			uiPage;
	size			ui;

	for (uiPage = 0; uiPage < pasPages->NumElements(); uiPage++)
	{
		*ppsPage = pasPages->Get(uiPage);
		for (ui = 0; ui < (*ppsPage)->asShelves.NumElements(); ui++)
		{
			psShelf = (*ppsPage)->asShelves.Get(ui);
			if ((iHeight <= psShelf->iHeight) && (psShelf->iNext + iWidth + GUIDE_EDGE <= GUIDE_SIZE))
			{
				return psShelf;
			}
		}
		psShelf = (*ppsPage)->asShelves.Tail();
		iTop = psShelf->iTop + psShelf->iHeight + GUIDE_SHELF_GAP;
		if (iTop + iHeight + GUIDE_EDGE <= GUIDE_SIZE)
		{
			return AddShelf(*ppsPage, iTop, iHeight);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawTile(SGuidePage* psPage, SGuideShelf* psShelf, const SGuideTile* psTile)
{
	CModelView*	pcView;
	char		szRow[256];
	int32		iLeft;
	int32		iTop;
	int32		x;
	int32		y;

	pcView = &psTile->psDrawn->acViews[psTile->iTurn];
	iLeft = psShelf->iNext;
	iTop = psShelf->iTop + psShelf->iHeight - (psTile->iBottom - psTile->iTop);
	for (y = psTile->iTop; y < psTile->iBottom; y++)
	{
		for (x = psTile->iLeft; x < psTile->iRight; x++)
		{
			if (pcView->IsSeen(x, y))
			{
				psPage->cSheet.SetPaint(iLeft + x - psTile->iLeft, iTop + y - psTile->iTop, pcView->Get(x, y)->sColour);
			}
		}
	}
	snprintf(szRow, sizeof(szRow), "%s[\"%s\", %d, %d, %d, %d, %d, %d, %d]", (psPage->iTiles > 0) ? ", " : "", psTile->psDrawn->pcModel->mszName.Text(), (int)psTile->iTurn, (int)iLeft, (int)iTop,
		(int)psTile->iLeft, (int)psTile->iTop, (int)psTile->iRight, (int)psTile->iBottom);
	psPage->szWhere.Append(szRow);
	psPage->iTiles++;
	psShelf->iNext += psTile->iRight - psTile->iLeft + GUIDE_GAP;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SavePage(SGuidePage* psPage, size uiPage, const char* szTag)
{
	CChars	szFile;
	CChars	szWhere;
	FILE*	pf;
	bool	bResult;

	szFile.Init(PAINTED_FOLDER);
	szFile.Append(szTag)->Append(" ");
	AppendPageLetter(&szFile, uiPage);
	szWhere.Init(szFile.Text());
	szFile.Append(" guide.png");
	szWhere.Append(" where.json");
	psPage->szWhere.Append("]");
	bResult = psPage->cSheet.SaveChanged(szFile.Text());
	pf = fopen(szWhere.Text(), "wb");
	if (pf != NULL)
	{
		fputs(psPage->szWhere.Text(), pf);
		fclose(pf);
	}
	else
	{
		printf("%s: can't be written\n", szWhere.Text());
		bResult = false;
	}
	printf("%s has %d turns\n", szFile.Text(), (int)psPage->iTiles);
	szWhere.Kill();
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawPages(CArrayTemplate<SGuidePage>* pasPages, CArrayTemplate<SGuideTile>* pasTiles, const char* szStrip)
{
	SGuideTile*		psTile;
	SGuidePage*		psPage;
	SGuideShelf*	psShelf;
	size			ui;
	int32			i;

	for (ui = 0; ui < pasTiles->NumElements(); ui++)
	{
		psTile = pasTiles->Get(ui);
		for (i = 0; i < (int32)ui; i++)		//A turn that's there twice is outlined once.
		{
			if ((pasTiles->Get(i)->psDrawn == psTile->psDrawn) && (pasTiles->Get(i)->iTurn == psTile->iTurn))
			{
				break;
			}
		}
		if (i == (int32)ui)
		{
			OutlineView(&psTile->psDrawn->acViews[psTile->iTurn]);
		}
		psShelf = FindShelf(pasPages, &psPage, psTile->iRight - psTile->iLeft, psTile->iBottom - psTile->iTop);
		if (psShelf == NULL)
		{
			psPage = pasPages->Add();
			psPage->asShelves.Init();
			psPage->szWhere.Init("[");
			psPage->iTiles = 0;
			if (!psPage->cSheet.StartGuide(szStrip))
			{
				return false;
			}
			psShelf = AddShelf(psPage, GUIDE_FIRST_TOP, psTile->iBottom - psTile->iTop);
		}
		DrawTile(psPage, psShelf, psTile);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// "<tag> <letter> guide.png" and what's on each, "<tag> <letter> where.json".
//
//////////////////////////////////////////////////////////////////////////
bool DrawPropGuides(CDrawnModels* pcDrawn, const char* szTag, const char* szStrip, int32 iNames, char** aszNames)
{
	CArrayTemplate<SGuideTile>	asTiles;
	CArrayTemplate<SGuidePage>	asPages;
	bool						bResult;
	size						ui;

	asTiles.Init();
	asPages.Init();
	bResult = FindTiles(&asTiles, pcDrawn, iNames, aszNames) && DrawPages(&asPages, &asTiles, szStrip);
	for (ui = 0; ui < asPages.NumElements(); ui++)
	{
		if (bResult)
		{
			bResult = SavePage(asPages.Get(ui), ui, szTag);
		}
		asPages.Get(ui)->cSheet.Kill();
		asPages.Get(ui)->asShelves.Kill();
		asPages.Get(ui)->szWhere.Kill();
	}
	asPages.Kill();
	asTiles.Kill();
	return bResult;
}

