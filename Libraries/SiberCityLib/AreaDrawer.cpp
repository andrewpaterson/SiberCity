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
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "AreaDrawer.h"


#define BAND_ROWS	32		//Few enough for a band to stay in a processor's nearest memory while it's drawn over and over.


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The depths and the glow are as big as the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Init(CPictureStore* pcStore, CAreaDepths* pcDepths, CAreaGlow* pcGlow, CCityThreads* pcThreads, bool bBlueFirst)
{
	mpcStore = pcStore;
	mpcDepths = pcDepths;
	mpcGlow = pcGlow;
	mpcThreads = pcThreads;
	mbBlueFirst = bBlueFirst;
	mapcPictures.Init();
	mapcPieces.Init();
	masItems.Init();
	mpuiColours = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillPictures(CArrayTemplatePtr<CRunPicture>* papcPictures)
{
	CRunPicture*	pcPicture;
	size			ui;

	for (ui = 0; ui < papcPictures->NumElements(); ui++)
	{
		pcPicture = papcPictures->GetPtr(ui);
		SafeKill(pcPicture);
	}
	papcPictures->Kill();
}
void CAreaDrawer::Kill(void)
{
	masItems.Kill();
	KillPictures(&mapcPieces);
	KillPictures(&mapcPictures);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's on the area.  The pictures are kept.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Clear(void) { masItems.ReInit(); }
size CAreaDrawer::NumItems(void) const { return masItems.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Until there are that many, with none made yet.
//
//////////////////////////////////////////////////////////////////////////
static void ReachPicture(CArrayTemplatePtr<CRunPicture>* papcPictures, size uiPictures)
{
	while (papcPictures->NumElements() < uiPictures)
	{
		papcPictures->Add(NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's flat has no depths, and so is as deep as the floor under it: whoever walks over it isn't in it.
//
//////////////////////////////////////////////////////////////////////////
CRunPicture* CAreaDrawer::GetPicture(size uiPicture)
{
	CRunPicture*	pcPicture;
	bool			bFlat;

	ReachPicture(&mapcPictures, uiPicture + 1);
	pcPicture = mapcPictures.GetPtr(uiPicture);
	if (pcPicture == NULL)
	{
		bFlat = mpcStore->IsProp(uiPicture) && IsFlat(mpcStore->GetProp(uiPicture)->uiProp);
		pcPicture = NewMalloc<CRunPicture>();
		pcPicture->Init(mpcStore->GetColours(uiPicture), bFlat ? NULL : mpcDepths->MakePicture(uiPicture), NULL, 0, mbBlueFirst);
		mapcPictures.SetPtr(uiPicture, pcPicture);
	}
	return pcPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// One piece of a prop's picture.  All of a split's are made at once, some of them with nothing in them.
//
//////////////////////////////////////////////////////////////////////////
CRunPicture* CAreaDrawer::GetPiece(size uiPicture, size uiSplit, int32 iPiece)
{
	CRunPicture*	pcPicture;
	size			uiFirst;
	int32			i;

	uiFirst = uiSplit * PROP_PIECES;
	ReachPicture(&mapcPieces, uiFirst + PROP_PIECES);
	if (mapcPieces.GetPtr(uiFirst) == NULL)
	{
		for (i = 0; i < PROP_PIECES; i++)
		{
			pcPicture = NewMalloc<CRunPicture>();
			pcPicture->Init(mpcStore->GetColours(uiPicture), mpcDepths->MakePicture(uiPicture), mpcStore->GetPropPictures()->GetPieces(uiSplit), i, mbBlueFirst);
			mapcPieces.SetPtr(uiFirst + i, pcPicture);
		}
	}
	return mapcPieces.GetPtr(uiFirst + iPiece);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::AddItem(CRunPicture* pcPicture, SInt32Vec2 sPlace, int32 iDepth)
{
	SAreaItem	sItem;

	if (!pcPicture->IsEmpty())
	{
		sItem.pcPicture = pcPicture;
		sItem.sPlace = sPlace;
		sItem.iDepth = iDepth;
		masItems.Add(&sItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of the store's pictures over those already there, or a piece of one that's split.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Add(size uiPicture, SInt32Vec2 sPlace, int32 iDepth) { AddItem(GetPicture(uiPicture), sPlace, iDepth); }
void CAreaDrawer::AddPiece(size uiPicture, size uiSplit, int32 iPiece, SInt32Vec2 sPlace, int32 iDepth) { AddItem(GetPiece(uiPicture, uiSplit, iPiece), sPlace, iDepth); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawAreaBands(void* pvDrawer, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaDrawer*)pvDrawer)->DrawBand((int32)ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All that was added, onto the four bytes of each pixel of an image that's as big as the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Draw(uint32* puiColours)
{
	mpuiColours = puiColours;
	ShareAmong(mpcThreads, DrawAreaBands, this, (size)((mpcDepths->GetHeight() + BAND_ROWS - 1) / BAND_ROWS), 1);
	mpuiColours = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's.  Black where there's nothing.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::DrawBand(int32 iBand)
{
	SAreaRows	sRows;
	SAreaItem*	psItem;
	size		ui;

	sRows.puiColours = mpuiColours;
	sRows.piDepths = mpcDepths->GetRow(0);
	sRows.iWidth = mpcDepths->GetWidth();
	sRows.iTop = iBand * BAND_ROWS;
	sRows.iEnd = Lesser(sRows.iTop + BAND_ROWS, mpcDepths->GetHeight());
	for (ui = (size)sRows.iTop * sRows.iWidth; ui < (size)sRows.iEnd * sRows.iWidth; ui++)
	{
		sRows.puiColours[ui] = COLOUR_BLACK;
	}
	mpcDepths->ClearRows(sRows.iTop, sRows.iEnd);
	psItem = masItems.GetData();
	for (ui = 0; ui < masItems.NumElements(); ui++)
	{
		psItem[ui].pcPicture->DrawRows(&sRows, psItem[ui].sPlace, psItem[ui].iDepth);
	}
	mpcGlow->MakeRows(mpcDepths, sRows.iTop, sRows.iEnd);
	mpcGlow->LightRows(&sRows, mbBlueFirst);
}
