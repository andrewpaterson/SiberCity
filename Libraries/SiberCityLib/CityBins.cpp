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
#include "CityBehaviour.h"
#include "CityBins.h"
#include "CityPeopleFormat.h"
#include "Props.h"
#include "SavedItems.h"


#define LITTER_ROOM			12		//Pieces of rubbish that a bin in the street or a park holds,
#define BINS_ROOM			(12 * BIN_SACK)		//and those that a building shares.
#define BIN_LOOKS_FULL		75		//Percent.
#define BIN_WANTS			30		//The same, for a collector to be sent to it.
#define BIN_WANTS_BY		15		//And for the second one on a truck that stops by it anyway.
#define LITTER_FAR			10		//Game cells to one that somebody takes what they ate out of to,
#define LITTER_WALK			14		//and on foot.
#define SACK_FAR			24		//The same with a sack from a home that has none in its building.
#define SACK_WALK			34
#define BIN_BESIDE			1		//Game cells from it that somebody's at it.
#define BIN_ASKED			180		//Minutes until anybody else is sent to one.
#define BIN_PERCENT_FAR		2		//Percent fuller that's worth a game cell further to it.
#define BASE_LESS			3		//A game cell further to one counts as much as so many further from where they work.
#define BIN_SACKS_AT_ONCE	4
#define BIN_LEVELS			3		//Fine cells between where somebody stands at one and its foot, at most.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masBins.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// They're all as they were made again.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		if (masBins.Get(ui)->psProp != NULL)
		{
			masBins.Get(ui)->psProp->uiState &= (uint8)~PROP_BROKEN;
		}
	}
	masBins.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's in each is the city's items', and found by FindHolders.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBins::Write(CFileWriter* pcFile)
{
	size	ui;

	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		ReturnOnFalse(pcFile->WriteInt32(masBins.Get(ui)->uiAsked));
	}
	return true;
}
bool CCityBins::Read(CFileReader* pcFile)
{
	size	ui;

	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		ReturnOnFalse(pcFile->ReadInt32(&masBins.Get(ui)->uiAsked));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// All that somebody can stand at, in the order of the city's spots.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::FindBins(void)
{
	SCityBin	sBin;
	uint16		uiOutdoors;
	uint16		ui;
	uint32		uiSpot;

	Kill();
	masBins.Init();
	uiOutdoors = mpcPeople->GetParts()->pcHomes->GetOutdoors();
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		if (mpcPeople->GetArea(ui)->uiSpots == 0)
		{
			continue;
		}
		for (uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(ui, PAT_Bins); uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot(ui, PAT_Bins, uiSpot))
		{
			sBin.uiSpot = uiSpot;
			sBin.uiHolder = ITEM_NONE;
			sBin.uiAsked = 0;
			sBin.bOutside = ui == uiOutdoors;
			FindProp(&sBin);
			masBins.Add(&sBin);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of its kind to where whoever's at it stands.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::FindProp(SCityBin* psBin)
{
	SRoomSpot*	psSpot;
	SCityProp*	psProp;
	CCityGrid*	pcGrid;
	SInt32Vec2	sCell;
	size		uiProps;
	int32		iFar;
	int32		iBest;
	int32		iFoot;
	int32		x;
	int32		y;

	pcGrid = mpcPeople->GetParts()->pcCity->GetGrid();
	psSpot = mpcPeople->GetSpot(psBin->uiSpot);
	psBin->sCell = GetPlaceCell(psSpot->sPlace);
	psBin->psProp = NULL;
	iBest = INT32_MAX;
	sCell = psBin->sCell;
	for (y = Greater(sCell.y - 1, 0); y <= Lesser(sCell.y + 1, pcGrid->GetDepth() - 1); y++)
	{
		for (x = Greater(sCell.x - 1, 0); x <= Lesser(sCell.x + 1, pcGrid->GetWidth() - 1); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				iFar = GetCellsApart(SInt32Vec2(x, y), sCell);
				iFoot = pcGrid->GetPropPlace(x, y, psProp).z - psSpot->sBody.z / WALK_UNITS;
				if ((GetPlainProp(psProp->uiProp) == psSpot->uiProp) && (iFar < iBest) && (abs(iFoot) <= BIN_LEVELS))
				{
					iBest = iFar;
					psBin->psProp = psProp;
					psBin->sCell.Init(x, y);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each has something in it already.  It isn't drawn from the city's chances, which would change all that comes after.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::AddHolders(void)
{
	SCityBin*	psBin;
	uint32		uiHash;
	int32		iIn;
	size		ui;

	FindBins();
	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		psBin = masBins.Get(ui);
		psBin->uiHolder = mpcPeople->GetItems()->AddHolder(mpcPeople->GetSpot(psBin->uiSpot)->sPlace, HOLDER_STREET_BIN, BINS_ROOM);
		uiHash = HashMix32(mpcPeople->GetSeed() * 191 + (uint32)ui);
		for (iIn = (int32)(uiHash % (uint32)(psBin->bOutside ? LITTER_ROOM : BINS_ROOM / BIN_SACK)); iIn > 0; iIn--)
		{
			mpcPeople->GetItems()->AddHeld((uint8)(psBin->bOutside ? PIT_Rubbish : PIT_Sack), 0, psBin->uiHolder);
		}
		Show(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After the city's been read.  False if they aren't the ones that it had.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBins::FindHolders(void)
{
	uint32	ui;
	size	uiBin;

	FindBins();
	uiBin = 0;
	for (ui = 0; ui < mpcPeople->GetItems()->NumHolders(); ui++)
	{
		if (mpcPeople->GetItems()->GetHolder(ui)->uiKind != HOLDER_STREET_BIN)
		{
			continue;
		}
		if ((uiBin >= masBins.NumElements()) || !mpcPeople->GetItems()->GetHolder(ui)->sPlace.Is(mpcPeople->GetSpot(masBins.Get(uiBin)->uiSpot)->sPlace))
		{
			masBins.ReInit();
			return false;
		}
		masBins.Get(uiBin)->uiHolder = ui;
		uiBin++;
	}
	if (uiBin != masBins.NumElements())
	{
		masBins.ReInit();
		return false;
	}
	for (uiBin = 0; uiBin < masBins.NumElements(); uiBin++)
	{
		Show(uiBin);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBins::NumBins(void) { return masBins.NumElements(); }
SCityBin* CCityBins::Get(size uiBin) { return masBins.Get(uiBin); }
int32 CCityBins::GetRoom(size uiBin) { return (mpcPeople->GetSpot(masBins.Get(uiBin)->uiSpot)->uiProp == PR_StreetBins) ? BINS_ROOM : LITTER_ROOM; }
int32 CCityBins::GetPercent(size uiBin) { return CountIn(uiBin) * 100 / GetRoom(uiBin); }


//////////////////////////////////////////////////////////////////////////
//
// In pieces of rubbish.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBins::CountIn(size uiBin)
{
	uint32	uiItem;
	int32	iIn;

	iIn = 0;
	for (uiItem = mpcPeople->GetItems()->GetFirstHeld(masBins.Get(uiBin)->uiHolder); uiItem != ITEM_NONE; uiItem = mpcPeople->GetItems()->GetNext(uiItem))
	{
		iIn += (mpcPeople->GetItems()->GetKind(uiItem) == PIT_Sack) ? BIN_SACK : 1;
	}
	return iIn;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that somebody there is at, or BIN_NONE.
//
//////////////////////////////////////////////////////////////////////////
size CCityBins::FindAt(SPlace sPlace)
{
	SPlace	sBin;
	size	uiBest;
	size	ui;
	int32	iBest;
	int32	iFar;

	uiBest = BIN_NONE;
	iBest = BIN_BESIDE + 1;
	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		sBin = mpcPeople->GetSpot(masBins.Get(ui)->uiSpot)->sPlace;
		if (sBin.Is(sPlace))
		{
			return ui;
		}
		iFar = (GetPlaceStorey(sBin) == GetPlaceStorey(sPlace)) ? GetCellsApart(GetPlaceCell(sBin), GetPlaceCell(sPlace)) : INT32_MAX;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest with room, for what somebody ate out of or for a sack: out of doors, or in the shop that they're in.  BIN_NONE if there's none near.
//
//////////////////////////////////////////////////////////////////////////
size CCityBins::FindNear(uint16 uiWho, bool bSack)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sFrom;
	uint16		uiArea;
	size		uiBest;
	size		ui;
	int32		iFar;
	int32		iBest;

	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetPlace(uiWho));
	uiBest = BIN_NONE;
	iBest = (bSack ? SACK_FAR : LITTER_FAR) + 1;
	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		psSpot = mpcPeople->GetSpot(masBins.Get(ui)->uiSpot);
		iFar = GetCellsApart(GetPlaceCell(psSpot->sPlace), sFrom);
		if ((iFar < iBest) && (masBins.Get(ui)->bOutside || ((uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetParts()->pcHomes->GetAreaAt(psSpot->sPlace) == uiArea))) && (!bSack || (psSpot->uiProp == PR_StreetBins)) &&
			(CountIn(ui) + (bSack ? BIN_SACK : 1) <= GetRoom(ui)) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sFrom, GetPlaceCell(psSpot->sPlace), bSack ? SACK_WALK : LITTER_WALK))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they take what they've for the bin.  Without one near it stays as it was.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::FindBinPlace(uint16 uiWho, SStepAt* psAt)
{
	size	uiBin;

	uiBin = FindNear(uiWho, mpcPeople->GetItems()->FindCarried(uiWho, PIT_Sack) != ITEM_NONE);
	if (uiBin != BIN_NONE)
	{
		psAt->sPlace = mpcPeople->GetSpot(masBins.Get(uiBin)->uiSpot)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody has for the bin goes into the one that they're at, as far as there's room.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::Throw(uint16 uiWho)
{
	uint32	uiItem;
	uint8	uiKind;
	size	uiBin;

	uiBin = FindAt(mpcPeople->GetPlace(uiWho));
	if (uiBin == BIN_NONE)
	{
		return;
	}
	for (uiItem = mpcPeople->GetItems()->GetFirstCarried(uiWho); uiItem != ITEM_NONE; uiItem = mpcPeople->GetItems()->GetNext(uiItem))
	{
		uiKind = mpcPeople->GetItems()->GetKind(uiItem);
		if (((uiKind == PIT_Rubbish) || (uiKind == PIT_Sack)) && (CountIn(uiBin) + ((uiKind == PIT_Sack) ? BIN_SACK : 1) <= GetRoom(uiBin)))
		{
			mpcPeople->GetItems()->AddHeld(uiKind, 0, masBins.Get(uiBin)->uiHolder);
		}
	}
	Show(uiBin);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody takes as much out of the one that they're at as they can drag away, and it's how many sacks.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBins::Empty(uint16 uiWho)
{
	uint32	uiItem;
	size	uiBin;
	int32	iOut;

	uiBin = FindAt(mpcPeople->GetPlace(uiWho));
	if (uiBin == BIN_NONE)
	{
		return 0;
	}
	iOut = 0;
	for (uiItem = mpcPeople->GetItems()->GetFirstHeld(masBins.Get(uiBin)->uiHolder); (uiItem != ITEM_NONE) && (iOut <= (BIN_SACKS_AT_ONCE - 1) * BIN_SACK); uiItem = mpcPeople->GetItems()->GetFirstHeld(masBins.Get(uiBin)->uiHolder))
	{
		iOut += (mpcPeople->GetItems()->GetKind(uiItem) == PIT_Sack) ? BIN_SACK : 1;
		mpcPeople->GetItems()->Remove(uiItem);
	}
	masBins.Get(uiBin)->uiAsked = 0;
	Show(uiBin);
	return (iOut + BIN_SACK - 1) / BIN_SACK;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest that wants emptying, and sooner one that's fuller or not as far from their work, that nobody else has been sent to.  Nobody else is for a while.  BIN_NONE if there's none
// within so many game cells.
//
//////////////////////////////////////////////////////////////////////////
size CCityBins::FindToEmpty(uint16 uiWho, int32 iMost)
{
	SCityBin*	psBin;
	SInt32Vec2	sFrom;
	SInt32Vec2	sBase;
	size		uiBest;
	size		ui;
	int32		iFar;
	int32		iPercent;
	int32		iGood;
	int32		iBest;

	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	sBase = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetPlaceCell(mpcPeople->GetWork()->GetOf(uiWho)->sPlace) : sFrom;
	uiBest = BIN_NONE;
	iBest = INT32_MIN;
	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		psBin = masBins.Get(ui);
		iFar = GetCellsApart(sFrom, psBin->sCell);
		if ((iFar > iMost) || ((psBin->uiAsked != 0) && (mpcPeople->GetMinuteOfAll() - psBin->uiAsked < BIN_ASKED)))
		{
			continue;
		}
		iPercent = GetPercent(ui);
		iGood = iPercent / BIN_PERCENT_FAR - iFar - GetCellsApart(sBase, psBin->sCell) / BASE_LESS;
		if ((iPercent >= BIN_WANTS) && (iGood > iBest))
		{
			iBest = iGood;
			uiBest = ui;
		}
	}
	if (uiBest != BIN_NONE)
	{
		masBins.Get(uiBest)->uiAsked = Greater(mpcPeople->GetMinuteOfAll(), (uint32)1);
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to a game cell that has anything much in it and that nobody's been sent to, for whoever helps.  Nobody else is for a while.
//
//////////////////////////////////////////////////////////////////////////
size CCityBins::FindToEmptyBy(SInt32Vec2 sCell, int32 iMost)
{
	SCityBin*	psBin;
	size		uiBest;
	size		ui;
	int32		iFar;
	int32		iBest;

	uiBest = BIN_NONE;
	iBest = iMost + 1;
	for (ui = 0; ui < masBins.NumElements(); ui++)
	{
		psBin = masBins.Get(ui);
		iFar = GetCellsApart(sCell, psBin->sCell);
		if ((iFar < iBest) && (GetPercent(ui) >= BIN_WANTS_BY) && ((psBin->uiAsked == 0) || (mpcPeople->GetMinuteOfAll() - psBin->uiAsked >= BIN_ASKED)))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	if (uiBest != BIN_NONE)
	{
		masBins.Get(uiBest)->uiAsked = Greater(mpcPeople->GetMinuteOfAll(), (uint32)1);
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// It's to be drawn again if it doesn't look as it did.
//
//////////////////////////////////////////////////////////////////////////
void CCityBins::Show(size uiBin)
{
	SCityBin*	psBin;
	uint8		uiState;

	psBin = masBins.Get(uiBin);
	if (psBin->psProp == NULL)
	{
		return;
	}
	uiState = (uint8)((psBin->psProp->uiState & ~PROP_BROKEN) | ((GetPercent(uiBin) >= BIN_LOOKS_FULL) ? PROP_BROKEN : 0));
	if (uiState != psBin->psProp->uiState)
	{
		psBin->psProp->uiState = uiState;
		mpcPeople->GetHomeThings()->SetChanged(psBin->sCell);
	}
}

