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
	mauiWanted.Init();
	mauiWantedSplits.Init();
	mauiColours.Init();
	mauiDepths.Init();
	masItems.Init();
	masLooks.Init();
	mpuiColours = NULL;
	mpcOver = NULL;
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
	masLooks.Kill();
	masItems.Kill();
	mauiDepths.Kill();
	mauiColours.Kill();
	mauiWantedSplits.Kill();
	mauiWanted.Kill();
	KillPictures(&mapcPieces);
	KillPictures(&mapcPictures);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's on the area.  The pictures are kept.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Clear(void)
{
	masItems.ReInit();
	masLooks.ReInit();
}
size CAreaDrawer::NumItems(void) const { return masItems.NumElements(); }
bool CAreaDrawer::IsBlueFirst(void) const { return mbBlueFirst; }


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
// It's empty until MakeWanted if this is the first that's been wanted of it.
//
//////////////////////////////////////////////////////////////////////////
CRunPicture* CAreaDrawer::WantPicture(size uiPicture)
{
	CRunPicture*	pcPicture;

	ReachPicture(&mapcPictures, uiPicture + 1);
	pcPicture = mapcPictures.GetPtr(uiPicture);
	if (pcPicture == NULL)
	{
		pcPicture = NewMalloc<CRunPicture>();
		pcPicture->Init();
		mapcPictures.SetPtr(uiPicture, pcPicture);
		mauiWanted.Add(uiPicture);
	}
	return pcPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// One piece of a prop's picture, the same.  All of a split's are made at once, some of them with nothing in them.
//
//////////////////////////////////////////////////////////////////////////
CRunPicture* CAreaDrawer::WantPiece(size uiSplit, int32 iPiece)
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
			pcPicture->Init();
			mapcPieces.SetPtr(uiFirst + i, pcPicture);
		}
		mauiWantedSplits.Add(uiSplit);
	}
	return mapcPieces.GetPtr(uiFirst + iPiece);
}


//////////////////////////////////////////////////////////////////////////
//
// What's flat has no depths, and so is as deep as the floor under it: whoever walks over it isn't in it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaDrawer::IsFlatProp(size uiPicture) { return mpcStore->IsProp(uiPicture) && IsFlat(mpcStore->GetProp(uiPicture)->uiProp); }


//////////////////////////////////////////////////////////////////////////
//
// What the wanted pictures are made from, each once.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::FindSources(void)
{
	size	uiPicture;
	size	ui;

	mauiColours.ReInit();
	mauiDepths.ReInit();
	for (ui = 0; ui < mauiWanted.NumElements(); ui++)
	{
		uiPicture = mauiWanted.GetValue(ui);
		mauiColours.Add(mpcStore->GetSource(uiPicture));
		if (!IsFlatProp(uiPicture))
		{
			mauiDepths.Add(mpcStore->GetShape(uiPicture));
		}
	}
	for (ui = 0; ui < mauiWantedSplits.NumElements(); ui++)
	{
		mauiDepths.Add(mpcStore->GetPropPictures()->GetSplitPicture(mauiWantedSplits.GetValue(ui)) + mpcStore->NumPatternPictures());
	}
	mauiColours.MakeUnique();
	mauiDepths.MakeUnique();
	mpcDepths->Reach(mpcStore->NumPictures());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeAreaSources(void* pvDrawer, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaDrawer*)pvDrawer)->MakeSource(ui);
	}
}
static void MakeAreaPictures(void* pvDrawer, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaDrawer*)pvDrawer)->MakePicture(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every picture that's been added since the last time and hadn't been before.  It's shared among the threads, as no two of
// them make the same one: first what the pictures are made from, which some of them have in common, and then the pictures.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::MakeWanted(void)
{
	if (!mauiWanted.IsEmpty() || !mauiWantedSplits.IsEmpty())
	{
		FindSources();
		ShareAmong(mpcThreads, MakeAreaSources, this, mauiColours.NumElements() + mauiDepths.NumElements(), 1);
		ShareAmong(mpcThreads, MakeAreaPictures, this, mauiWanted.NumElements() + mauiWantedSplits.NumElements(), 1);
		mauiWanted.ReInit();
		mauiWantedSplits.ReInit();
	}
	DropEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's: the colours of one of the store's pictures, or the depths of one.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::MakeSource(size uiSource)
{
	if (uiSource < mauiColours.NumElements())
	{
		mpcStore->GetColours(mauiColours.GetValue(uiSource));
	}
	else
	{
		mpcDepths->MakePicture(mauiDepths.GetValue(uiSource - mauiColours.NumElements()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's: a picture that's wanted, or all the pieces of a split.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::MakePicture(size uiWanted)
{
	CDepthPicture*	pcPieces;
	size			uiPicture;
	size			uiSplit;
	int32			i;

	if (uiWanted < mauiWanted.NumElements())
	{
		uiPicture = mauiWanted.GetValue(uiWanted);
		mapcPictures.GetPtr(uiPicture)->Make(mpcStore->GetColours(uiPicture), IsFlatProp(uiPicture) ? NULL : mpcDepths->MakePicture(uiPicture), NULL, 0, mbBlueFirst);
		return;
	}
	uiSplit = mauiWantedSplits.GetValue(uiWanted - mauiWanted.NumElements());
	uiPicture = mpcStore->GetPropPictures()->GetSplitPicture(uiSplit) + mpcStore->NumPatternPictures();
	pcPieces = mpcStore->GetPropPictures()->GetPieces(uiSplit);
	for (i = 0; i < PROP_PIECES; i++)
	{
		mapcPieces.GetPtr(uiSplit * PROP_PIECES + i)->Make(mpcStore->GetColours(uiPicture), mpcDepths->MakePicture(uiPicture), pcPieces, i, mbBlueFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's nothing to draw of a picture with nothing in it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::DropEmpty(void)
{
	size	uiKept;
	size	ui;

	uiKept = 0;
	for (ui = 0; ui < masItems.NumElements(); ui++)
	{
		if (!masItems.Get(ui)->pcPicture->IsEmpty())
		{
			*masItems.Get(uiKept) = *masItems.Get(ui);
			uiKept++;
		}
	}
	masItems.Resize(uiKept);
}


//////////////////////////////////////////////////////////////////////////
//
// What's shown looks as it is until somebody says otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::AddItem(CRunPicture* pcPicture, SInt32Vec2 sPlace, int32 iDepth, size uiWhole, size uiShown)
{
	SAreaItem	sItem;
	SAreaLook	sLook;

	sLook.uiLook = 0;
	sLook.pcInstead = NULL;
	sLook.sInstead.Init(0, 0);
	sLook.iInstead = 0;
	sLook.bNearer = false;
	sLook.pcGrowing = NULL;
	sLook.uiGrowing = 0;
	while (masLooks.NumElements() <= uiShown)
	{
		masLooks.Add(&sLook);
	}
	sItem.pcPicture = pcPicture;
	sItem.sPlace = sPlace;
	sItem.iDepth = iDepth;
	sItem.uiWhole = uiWhole;
	sItem.uiShown = uiShown;
	masItems.Add(&sItem);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the store's pictures over those already there, or a piece of one that's split.  uiWhole is the one that uiPicture is
// a part of, or itself.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Add(size uiPicture, size uiWhole, SInt32Vec2 sPlace, int32 iDepth, size uiShown) { AddItem(WantPicture(uiPicture), sPlace, iDepth, uiWhole, uiShown); }
void CAreaDrawer::AddPiece(size uiPicture, size uiSplit, int32 iPiece, SInt32Vec2 sPlace, int32 iDepth, size uiShown) { AddItem(WantPiece(uiSplit, iPiece), sPlace, iDepth, uiPicture, uiShown); }


//////////////////////////////////////////////////////////////////////////
//
// The looks of whatever's on the area and changes, where they haven't been made yet.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::MakeFrames(CChangingPictures* pcChanging)
{
	SChangingPicture*	psChanging;
	SAreaItem*			psItem;
	CArraySize			auiPictures;
	size				ui;

	auiPictures.Init();
	for (ui = 0; ui < masItems.NumElements(); ui++)
	{
		auiPictures.Add(masItems.Get(ui)->uiWhole);
	}
	auiPictures.MakeUnique();
	pcChanging->Make(&auiPictures, mpcThreads);
	auiPictures.Kill();
	for (ui = 0; ui < masItems.NumElements(); ui++)
	{
		psItem = masItems.Get(ui);
		psChanging = pcChanging->Get(psItem->uiWhole);
		if ((psChanging != NULL) && (psItem->pcPicture->NumLooks() == 1))
		{
			psItem->pcPicture->AddFrames(psChanging, mbBlueFirst);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How one of the things that are shown looks: until the area's pictures are chosen again.
//
//////////////////////////////////////////////////////////////////////////
SAreaLook* CAreaDrawer::GetLook(size uiShown) { return masLooks.Get(uiShown); }


//////////////////////////////////////////////////////////////////////////
//
// One of the store's pictures that's been made, with one of its looks.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::GetColours(CColourPicture* pcDest, size uiPicture, size uiLook)
{
	pcDest->Copy(mpcStore->GetColours(uiPicture));
	mapcPictures.GetPtr(uiPicture)->GetColours(pcDest, uiLook, mbBlueFirst);
}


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
// All that was added, onto the four bytes of each pixel of an image that's as big as the area.  pcOver may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDrawer::Draw(uint32* puiColours, CAreaOver* pcOver)
{
	mpuiColours = puiColours;
	mpcOver = pcOver;
	mpcGlow->FindReaches();
	ShareAmong(mpcThreads, DrawAreaBands, this, (size)((mpcDepths->GetHeight() + BAND_ROWS - 1) / BAND_ROWS), 1);
	mpuiColours = NULL;
	mpcOver = NULL;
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
	SAreaLook*	psLook;
	SInt32Vec2	sPlace;
	size		ui;

	sRows.puiColours = mpuiColours;
	sRows.piDepths = mpcDepths->GetRow(0);
	sRows.piMoved = mpcDepths->GetOtherRow(0);
	sRows.iWidth = mpcDepths->GetWidth();
	sRows.iTop = iBand * BAND_ROWS;
	sRows.iEnd = Lesser(sRows.iTop + BAND_ROWS, mpcDepths->GetHeight());
	sRows.bBlueFirst = mbBlueFirst;
	for (ui = (size)sRows.iTop * sRows.iWidth; ui < (size)sRows.iEnd * sRows.iWidth; ui++)
	{
		sRows.puiColours[ui] = COLOUR_BLACK;
	}
	mpcDepths->ClearRows(sRows.iTop, sRows.iEnd);
	for (ui = 0; ui < masItems.NumElements(); ui++)
	{
		psItem = masItems.Get(ui);
		psLook = masLooks.Get(psItem->uiShown);
		if (psLook->pcInstead != NULL)
		{
			sPlace.Init(psItem->sPlace.x + psLook->sInstead.x, psItem->sPlace.y + psLook->sInstead.y);
			if (psLook->bNearer)
			{
				psLook->pcInstead->DrawNearer(&sRows, sPlace, psItem->iDepth + psLook->iInstead);
			}
			else
			{
				psLook->pcInstead->DrawRows(&sRows, sPlace, psItem->iDepth + psLook->iInstead);
			}
		}
		else
		{
			psItem->pcPicture->DrawRows(&sRows, psItem->sPlace, psItem->iDepth, psLook->uiLook);
		}
		if (psLook->pcGrowing != NULL)
		{
			psLook->pcGrowing->DrawRows(&sRows, psItem->sPlace, psItem->iDepth, psLook->uiGrowing);
		}
	}
	mpcGlow->MakeRows(mpcDepths, sRows.iTop, sRows.iEnd);
	mpcGlow->LightRows(&sRows);
	if (mpcOver != NULL)
	{
		mpcOver->DrawRows(&sRows, mpcGlow);
	}
}
