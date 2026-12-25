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
#include "PictureScreen.h"


//////////////////////////////////////////////////////////////////////////
//
// Drawn at once, with a game cell's ground in the middle of it, as
// CCityArea has it.  The grid and the store outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::Init(CCityGrid* pcGrid, CPictureStore* pcStore, SInt32Vec2 sMiddle, int32 iWidth, int32 iHeight)
{
	SInt32Vec2	sCorner;
	int32		iAcross;
	int32		iUp;
	int32		iDown;
	int32		iMiddleX;
	int32		x;
	int32		y;

	mpcGrid = pcGrid;
	mpcStore = pcStore;
	mcPicture.Init(iWidth, iHeight);
	mcPicture.Fill(COLOUR_BLACK);
	masCells.Init();
	mauiOwners.Init();
	mauiOwners.AddNum((size)(iWidth + 2 * SCREEN_MARGIN) * (iHeight + 2 * SCREEN_MARGIN));
	mauiOwners.Zero();

	sCorner = GetScreenPlace(sMiddle.x, sMiddle.y, mpcGrid->GetGroundHeight(sMiddle.x, sMiddle.y));
	sCorner.Init(iWidth / 2 - sCorner.x, iHeight / 2 - CELL_HALF_HEIGHT - sCorner.y);

	//How far x - y, and x + y to the back and to the front, can be from the middle's, in game cells.
	iAcross = (iWidth / 2 + SCREEN_MARGIN) / CELL_HALF_WIDTH + 2;
	iUp = (iHeight / 2 + SCREEN_MARGIN + CITY_HEIGHTS_MOST * FINE_HEIGHT) / CELL_HALF_HEIGHT + 3;
	iDown = (iHeight / 2 + SCREEN_MARGIN + CITY_HEIGHTS_MOST * FINE_HEIGHT + CITY_LEVELS_MAX * LEVEL_HEIGHT) / CELL_HALF_HEIGHT + 3;
	for (y = Greater(0, sMiddle.y - (iUp + iAcross) / 2); y <= Lesser(mpcGrid->GetDepth() - 1, sMiddle.y + (iDown + iAcross) / 2); y++)
	{
		iMiddleX = sMiddle.x + y - sMiddle.y;
		for (x = Greater(0, iMiddleX - iAcross); x <= Lesser(mpcGrid->GetWidth() - 1, iMiddleX + iAcross); x++)
		{
			AddColumn(x, y, sCorner);
		}
	}
	CountSeen();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::Kill(void)
{
	mauiOwners.Kill();
	masCells.Kill();
	mcPicture.Kill();
	mpcStore = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPictureScreen::GetPicture(void) { return &mcPicture; }
size CPictureScreen::NumCells(void) const { return masCells.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// NULL past the margin.
//
//////////////////////////////////////////////////////////////////////////
uint32* CPictureScreen::GetOwner(int32 x, int32 y)
{
	int32	iWidth;

	iWidth = mcPicture.GetWidth() + 2 * SCREEN_MARGIN;
	x += SCREEN_MARGIN;
	y += SCREEN_MARGIN;
	if ((x < 0) || (y < 0) || (x >= iWidth) || (y >= mcPicture.GetHeight() + 2 * SCREEN_MARGIN))
	{
		return NULL;
	}
	return mauiOwners.Get((size)y * iWidth + x);
}


//////////////////////////////////////////////////////////////////////////
//
// If any of it is on the screen or its margin.
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::AddCell(size uiPicture, SInt32Vec2 sPlace)
{
	SScreenCell		sCell;
	CColourPicture*	pcColours;

	pcColours = mpcStore->GetColours(uiPicture);
	if ((sPlace.x < mcPicture.GetWidth() + SCREEN_MARGIN) && (sPlace.y < mcPicture.GetHeight() + SCREEN_MARGIN) &&
		(sPlace.x + pcColours->GetWidth() > -SCREEN_MARGIN) && (sPlace.y + pcColours->GetHeight() > -SCREEN_MARGIN))
	{
		sCell.uiPicture = uiPicture;
		sCell.sPlace = sPlace;
		sCell.iSeen = 0;
		sCell.iPast = 0;
		*masCells.Add() = sCell;
		DrawCell(&sCell);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A column's cells from the lowest, and what stands on each or hangs over
// them.  sCorner is
// where the city's northern corner is.
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::AddColumn(int32 x, int32 y, SInt32Vec2 sCorner)
{
	SCityProp*	psProp;
	SInt32Vec2	sPlace;
	size		uiPicture;
	size		uiProps;
	int32		iLevel;

	uiProps = mpcGrid->GetProps(x, y, &psProp);
	for (iLevel = 0; (uiProps > 0) || (iLevel < mpcGrid->GetLevels(x, y)); iLevel++)
	{
		if ((iLevel < mpcGrid->GetLevels(x, y)) && mpcStore->FindCell(x, y, iLevel, &uiPicture, &sPlace))
		{
			sPlace.Init(sPlace.x + sCorner.x, sPlace.y + sCorner.y);
			AddCell(uiPicture, sPlace);
		}
		while ((uiProps > 0) && (psProp->uiLevel == iLevel))
		{
			mpcStore->FindProp(x, y, psProp, &uiPicture, &sPlace);
			sPlace.Init(sPlace.x + sCorner.x, sPlace.y + sCorner.y);
			AddCell(uiPicture, sPlace);
			psProp++;
			uiProps--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last cell added, over what's there: its pixels are now its.
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::DrawCell(SScreenCell* psCell)
{
	CColourPicture*		pcColours;
	uint32*				puiOwner;
	int32				x;
	int32				y;

	pcColours = mpcStore->GetColours(psCell->uiPicture);
	mcPicture.Draw(pcColours, psCell->sPlace.x, psCell->sPlace.y);
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			puiOwner = GetOwner(psCell->sPlace.x + x, psCell->sPlace.y + y);
			if ((puiOwner != NULL) && (pcColours->Get(x, y) != COLOUR_CLEAR))
			{
				*puiOwner = (uint32)masCells.NumElements();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::CountSeen(void)
{
	uint32	uiOwner;
	int32	x;
	int32	y;

	for (y = -SCREEN_MARGIN; y < mcPicture.GetHeight() + SCREEN_MARGIN; y++)
	{
		for (x = -SCREEN_MARGIN; x < mcPicture.GetWidth() + SCREEN_MARGIN; x++)
		{
			uiOwner = *GetOwner(x, y);
			if (uiOwner == 0)
			{
				continue;
			}
			if ((x >= 0) && (y >= 0) && (x < mcPicture.GetWidth()) && (y < mcPicture.GetHeight()))
			{
				masCells.Get(uiOwner - 1)->iSeen++;
			}
			else
			{
				masCells.Get(uiOwner - 1)->iPast++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the cells with a picture, all that's in sight of it on the screen,
// the one with the most.  NULL if there's none, or it has too little.
//
//////////////////////////////////////////////////////////////////////////
SScreenCell* CPictureScreen::FindBest(size uiPicture)
{
	SScreenCell*	psCell;
	SScreenCell*	psBest;
	size			ui;

	psBest = NULL;
	for (ui = 0; ui < masCells.NumElements(); ui++)
	{
		psCell = masCells.Get(ui);
		if ((psCell->uiPicture == uiPicture) && (psCell->iPast == 0) && (psCell->iSeen >= SCREEN_LEAST_SEEN) &&
			((psBest == NULL) || (psCell->iSeen > psBest->iSeen)))
		{
			psBest = psCell;
		}
	}
	return psBest;
}


//////////////////////////////////////////////////////////////////////////
//
// One picture out of the painted screen.  What's hidden there of it stays
// as the store has it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureScreen::CutOut(CColourPicture* pcDest, CColourPicture* pcPainted, size uiPicture)
{
	SScreenCell*	psCell;
	CColourPicture*	pcColours;
	uint32*			puiOwner;
	uint32			uiCell;
	int32			iScreenX;
	int32			iScreenY;
	int32			x;
	int32			y;

	psCell = FindBest(uiPicture);
	if ((psCell == NULL) || (pcPainted->GetWidth() != mcPicture.GetWidth()) || (pcPainted->GetHeight() != mcPicture.GetHeight()))
	{
		return false;
	}

	uiCell = (uint32)(psCell - masCells.Get(0)) + 1;
	pcColours = mpcStore->GetColours(uiPicture);
	pcDest->Kill();
	pcDest->Init(pcColours->GetWidth(), pcColours->GetHeight());
	pcDest->Draw(pcColours, 0, 0);
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		iScreenY = psCell->sPlace.y + y;
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			iScreenX = psCell->sPlace.x + x;
			puiOwner = GetOwner(iScreenX, iScreenY);
			if ((puiOwner != NULL) && (*puiOwner == uiCell))
			{
				pcDest->Set(x, y, pcPainted->Get(iScreenX, iScreenY) | COLOUR_BLACK);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every picture on the screen that isn't finished and can be cut out of
// it, saved among the finished ones.  How many there were.
//
//////////////////////////////////////////////////////////////////////////
size CPictureScreen::CutAll(CColourPicture* pcPainted)
{
	CColourPicture	cTile;
	size			ui;
	size			uiCut;

	uiCut = 0;
	cTile.Init();
	for (ui = 0; ui < mpcStore->NumPatternPictures(); ui++)
	{
		if (!mpcStore->IsFinished(ui) && CutOut(&cTile, pcPainted, ui))
		{
			uiCut += mpcStore->SaveFinished(ui, &cTile) ? 1 : 0;
		}
	}
	cTile.Kill();
	return uiCut;
}


//////////////////////////////////////////////////////////////////////////
//
// A line for each picture on the screen: its name, whether it's finished,
// and how much of it can be cut out.
//
//////////////////////////////////////////////////////////////////////////
void CPictureScreen::Report(CChars* pszDest)
{
	SScreenCell*	psBest;
	size			uiPicture;
	size			ui;
	int32			iSeen;

	for (uiPicture = 0; uiPicture < mpcStore->NumPatternPictures(); uiPicture++)
	{
		iSeen = 0;
		for (ui = 0; ui < masCells.NumElements(); ui++)
		{
			iSeen += (masCells.Get(ui)->uiPicture == uiPicture) ? masCells.Get(ui)->iSeen : 0;
		}
		if (iSeen != 0)
		{
			psBest = FindBest(uiPicture);
			mpcStore->AppendName(pszDest, uiPicture);
			pszDest->Append(mpcStore->IsFinished(uiPicture) ? " finished, " : " to make, ")->Append(iSeen)->Append(" pixels in all, ");
			pszDest->Append((psBest != NULL) ? psBest->iSeen : 0)->Append(" to cut out\n");
		}
	}
}

