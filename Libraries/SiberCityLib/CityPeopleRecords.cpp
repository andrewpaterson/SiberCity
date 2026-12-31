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
#include "BaseLib/IntegerHelper.h"
#include "CityPeopleRecords.h"
#include "CityPlaces.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::Init(void)
{
	mpcPeople = NULL;
	msRegions.Init(0, 0);
	masLots.Init();
	masHomes.Init();
	masTime.Init();
	masLotHomes.Init();
	masDwellings.Init();
	masHouseholds.Init();
	masPeople.Init();
	masTies.Init();
	masPosts.Init();
	masVehicles.Init();
	mauiCodes.Init();
	mauiPockets.Init();
	masTold.Init();
	masOwners.Init();
	masCorporations.Init();
	masPlaceBooks.Init();
	masBooks.Init();
	masPurse.Init();
	masHolders.Init();
	masItems.Init();
	mauiFirstItems.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::Kill(void)
{
	mauiFirstItems.Kill();
	masItems.Kill();
	masHolders.Kill();
	masPurse.Kill();
	masBooks.Kill();
	masPlaceBooks.Kill();
	masCorporations.Kill();
	masOwners.Kill();
	masTold.Kill();
	mauiPockets.Kill();
	mauiCodes.Kill();
	masVehicles.Kill();
	masPosts.Kill();
	masTies.Kill();
	masPeople.Kill();
	masHouseholds.Kill();
	masDwellings.Kill();
	masLotHomes.Kill();
	masTime.Kill();
	masHomes.Kill();
	masLots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Without any people there are the city's lots and homes, and that nobody lives in any lot and nothing lies in any region.
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::Make(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CArrayTemplate<uint16>	auiHolderRegions;
	SCityTime*				psTime;
	size					ui;

	Kill();
	Init();
	mpcPeople = pcPeople;
	msRegions = pcCity->GetGrid()->GetRegionCounts();
	for (ui = 0; ui < pcCity->GetRecords()->NumLots(); ui++)
	{
		masLots.Add(pcCity->GetRecords()->GetLot(ui));
	}
	for (ui = 0; ui < pcCity->GetRooms()->NumHomes(); ui++)
	{
		masHomes.Add(pcCity->GetRooms()->GetHome(ui));
	}
	masLotHomes.AddNum(masLots.NumElements());
	memset(masLotHomes.GetData(), 0, masLotHomes.NumElements() * sizeof(SCityLotHomes));
	mauiFirstItems.AddNum((size)(msRegions.x * msRegions.y) + 1);
	memset(mauiFirstItems.GetData(), 0, mauiFirstItems.NumElements() * sizeof(uint32));

	if (mpcPeople != NULL)
	{
		psTime = masTime.Add();
		psTime->uiDay = mpcPeople->GetDay();
		psTime->uiMinute = mpcPeople->GetMinuteOfDay();
		auiHolderRegions.Init();
		MakeDwellings();
		MakeHouseholds();
		MakePeople();
		MakePosts();
		MakeVehicles();
		MakeCodes();
		MakeOwners();
		MakeHolders(&auiHolderRegions);
		MakeItems(&auiHolderRegions);
		auiHolderRegions.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're made a lot at a time, so a lot's are together.
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeDwellings(void)
{
	SHomeArea*		psArea;
	SCityLotHomes*	psLotHomes;
	SCityDwelling*	psDwelling;
	uint16			ui;

	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumDwellings(); ui++)
	{
		psArea = mpcPeople->GetParts()->pcHomes->GetArea(ui);
		psDwelling = masDwellings.Add();
		psDwelling->sDwelling = *mpcPeople->GetHouseholds()->GetDwelling(ui);
		psDwelling->sHolders = *mpcPeople->GetHolders(ui);
		psDwelling->uiHome = psArea->uiHome;
		psDwelling->uiPad = 0;

		psLotHomes = masLotHomes.Get(psArea->uiLot);
		psLotHomes->uiFirstDwelling = (psLotHomes->uiDwellings == 0) ? ui : psLotHomes->uiFirstDwelling;
		psLotHomes->uiDwellings++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeHouseholds(void)
{
	SCityHousehold*	psHousehold;
	SCityHome*		psHome;
	SCityLot*		psLot;
	uint16			ui;

	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		psHousehold = masHouseholds.Add();
		memset(psHousehold, 0, sizeof(SCityHousehold));
		psHousehold->sHousehold = *mpcPeople->GetHouseholds()->Get(ui);
		if (psHousehold->sHousehold.uiDwelling == BEHAVIOUR_NONE)
		{
			continue;
		}

		psHome = masHomes.Get(masDwellings.Get(psHousehold->sHousehold.uiDwelling)->uiHome);
		psHome->uiPeople = (uint16)(psHome->uiPeople + psHousehold->sHousehold.uiPeople);
		psLot = masLots.Get(psHome->uiLot);
		psLot->uiPeople = (uint16)(psLot->uiPeople + psHousehold->sHousehold.uiPeople);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakePeople(void)
{
	SCityPerson*	psPerson;
	SCityTies*		psTies;
	uint16			uiWho;
	uint16			uiPocket;
	uint8			uiTie;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		psPerson = masPeople.Add();
		memset(psPerson, 0, sizeof(SCityPerson));
		psPerson->sPerson = *mpcPeople->GetPerson(uiWho);
		psPerson->sCreature = *mpcPeople->GetCreature(uiWho);
		psPerson->sPlace = mpcPeople->GetPlace(uiWho);
		psPerson->sWear = *mpcPeople->GetLook(uiWho);
		psPerson->uiNext = mpcPeople->GetHouseholds()->GetNext(uiWho);
		uiPocket = mpcPeople->GetHouseholds()->GetPocket(uiWho);
		mauiPockets.Add(&uiPocket);

		psTies = masTies.Add();
		memset(psTies, 0, sizeof(SCityTies));
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			psTies->asTies[uiTie] = *mpcPeople->GetTies()->Get(uiWho, uiTie);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has a wage works there, and the rest are at school.
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakePosts(void)
{
	SCityPost*	psPost;
	uint16		uiLot;
	uint16		ui;

	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		psPost = masPosts.Add();
		memset(psPost, 0, sizeof(SCityPost));
		psPost->sPost = *mpcPeople->GetWork()->Get(ui);

		uiLot = mpcPeople->GetLotOfPost(ui);
		if ((psPost->sPost.uiWho != BEHAVIOUR_NONE) && (psPost->sPost.uiWage > 0) && (uiLot != CITY_NONE))
		{
			masLots.Get(uiLot)->uiWorkers++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A workplace has its home's number in the file, as areas are only the simulation's.
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeVehicles(void)
{
	SOwnedVehicle*	psVehicle;
	size			ui;

	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		masVehicles.Add(mpcPeople->GetVehicles()->Get(ui));
		psVehicle = masVehicles.Tail();
		if ((psVehicle->uiOwnerKind != VO_Household) && (psVehicle->uiOwner != BEHAVIOUR_NONE))
		{
			psVehicle->uiOwner = mpcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiHome;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeCodes(void)
{
	CDoorCodes*	pcCodes;
	uint16		uiCode;
	size		ui;

	pcCodes = mpcPeople->GetCodes();
	for (ui = 0; ui < pcCodes->NumUnits(); ui++)
	{
		uiCode = pcCodes->GetCode((uint16)ui);
		mauiCodes.Add(&uiCode);
	}
	for (ui = 0; ui < pcCodes->NumTold(); ui++)
	{
		masTold.Add(pcCodes->GetTold(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeOwners(void)
{
	size	ui;

	mpcPeople->GetOwners()->AddAll(&masOwners);
	for (ui = 0; ui < mpcPeople->GetOwners()->NumCorporations(); ui++)
	{
		masCorporations.Add(mpcPeople->GetOwners()->GetCorporation(ui));
	}
	mpcPeople->GetMoney()->AddAll(&masPlaceBooks, &masBooks);
	masPurse.Add(mpcPeople->GetMoney()->GetCity());
}


//////////////////////////////////////////////////////////////////////////
//
// Which region each is in.  What somebody has on is in that of their home, wherever they are, as they are themselves.
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeHolders(CArrayTemplate<uint16>* pauiHolderRegions)
{
	SItemHolder*	psHolder;
	uint32			uiHolder;
	uint16			uiRegion;
	uint16			uiWho;

	for (uiHolder = 0; uiHolder < mpcPeople->GetItems()->NumHolders(); uiHolder++)
	{
		psHolder = mpcPeople->GetItems()->GetHolder(uiHolder);
		masHolders.Add(psHolder);
		uiRegion = GetRegion(psHolder->sPlace);
		pauiHolderRegions->Add(&uiRegion);
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		uiHolder = mpcPeople->GetPerson(uiWho)->uiWorn;
		if (uiHolder != ITEM_NONE)
		{
			*pauiHolderRegions->Get((size)uiHolder) = GetRegion(mpcPeople->GetCreature(uiWho)->sHome);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Counted first, so that each region's can be put together.
//
//////////////////////////////////////////////////////////////////////////
void CCityPeopleRecords::MakeItems(CArrayTemplate<uint16>* pauiHolderRegions)
{
	CArrayTemplate<uint32>	auiNext;	//Where the next of each region's goes.
	CItemStore*				pcItems;
	SItem*					psItem;
	SPlace					sPlace;
	uint32					uiItem;
	uint32					uiWhose;
	uint32*					puiNext;
	size					ui;

	pcItems = mpcPeople->GetItems();
	for (uiItem = 0; uiItem < pcItems->GetItemsEnd(); uiItem++)
	{
		if (pcItems->IsItem(uiItem))
		{
			(*mauiFirstItems.Get((size)GetItemRegion(uiItem, pauiHolderRegions) + 1))++;
		}
	}
	auiNext.Init();
	for (ui = 0; ui + 1 < mauiFirstItems.NumElements(); ui++)
	{
		*mauiFirstItems.Get(ui + 1) += *mauiFirstItems.Get(ui);
		auiNext.Add(mauiFirstItems.Get(ui));
	}

	masItems.AddNum((size)pcItems->NumItems());
	for (uiItem = 0; uiItem < pcItems->GetItemsEnd(); uiItem++)
	{
		if (pcItems->IsItem(uiItem))
		{
			puiNext = auiNext.Get(GetItemRegion(uiItem, pauiHolderRegions));
			psItem = masItems.Get((size)*puiNext);
			(*puiNext)++;
			psItem->uiKind = pcItems->GetKind(uiItem);
			psItem->uiOwner = pcItems->GetOwner(uiItem);
			psItem->uiWhere = (uint8)((pcItems->GetWhere(uiItem) << ITEM_WHERE_SHIFT) | pcItems->GetState(uiItem));
			if (pcItems->GetWhere(uiItem) == IW_Lying)
			{
				sPlace = pcItems->GetPlace(uiItem);
				psItem->auiWhere[0] = sPlace.uiLow;
				psItem->auiWhere[1] = sPlace.uiHigh;
			}
			else
			{
				uiWhose = pcItems->GetWhose(uiItem);
				psItem->auiWhere[0] = (uint16)uiWhose;
				psItem->auiWhere[1] = (uint16)(uiWhose >> 16);
			}
		}
	}
	auiNext.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The one a place is in.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPeopleRecords::GetRegion(SPlace sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	return (uint16)(Lesser(sCell.y >> REGION_SHIFT, msRegions.y - 1) * msRegions.x + Lesser(sCell.x >> REGION_SHIFT, msRegions.x - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// What's carried is in that of the home of whoever carries it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPeopleRecords::GetItemRegion(uint32 uiItem, CArrayTemplate<uint16>* pauiHolderRegions)
{
	CItemStore*	pcItems;

	pcItems = mpcPeople->GetItems();
	switch (pcItems->GetWhere(uiItem))
	{
	case IW_Lying:
		return GetRegion(pcItems->GetPlace(uiItem));

	case IW_Held:
		return *pauiHolderRegions->Get((size)pcItems->GetWhose(uiItem));

	default:
		return GetRegion(mpcPeople->GetCreature((uint16)pcItems->GetWhose(uiItem))->sHome);
	}
}


