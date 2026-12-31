/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "DealerPlaces.h"
#include "GroundMaker.h"
#include "StreetBuilder.h"


#define DEALER_CELLS		150000	//Game cells of a city that there's one more dealer for,
#define DEALERS_MOST		3		//up to this many.
#define DEALER_NARROWEST	10		//Game cells that where they sell is each way, at least.
#define DEALER_STOREYS		4		//Nothing higher than this makes way for one.
#define DEALER_PARK_LEAST	120		//Game cells of the car park that they have.
#define DEALER_PARK_MOST	400		//More than this is no better.
#define DEALERS_APART		120		//Game cells from any other.
#define SCOOTER_SHOP_CELLS	200000	//Game cells of a city that there's one more scooter shop for,
#define SCOOTER_SHOPS_MOST	2		//up to this many.
#define SCOOTER_SHOP_PLACES	8		//What there's to be room for on the pavement before one.  More is no better.


//////////////////////////////////////////////////////////////////////////
//
// Whether what's on a lot could make way for a dealer.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLotForDealer(CCityLayout* pcLayout, SLayoutLot* psLot)
{
	if ((psLot->eUse != LU_Shops) && (psLot->eUse != LU_Vacant) && (psLot->eUse != LU_Apartments) && (psLot->eUse != LU_Offices))
	{
		return false;
	}
	return (psLot->eFrontRoad <= CG_Street) && (psLot->eDealer == DL_None) && (psLot->iStoreys <= DEALER_STOREYS) && (pcLayout->GetDistrictOf(psLot) != CD_Industry) && (pcLayout->GetDistrictOf(psLot) != CD_Slum) &&
		(GetShortSide(&psLot->cRect) >= DEALER_NARROWEST);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they've an edge in common.
//
//////////////////////////////////////////////////////////////////////////
static bool AreLotsBeside(SLayoutLot* psLot, SLayoutLot* psOther)
{
	CInt32Rect*	pcRect;
	CInt32Rect*	pcOther;
	int32		iAcross;
	int32		iDown;

	pcRect = &psLot->cRect;
	pcOther = &psOther->cRect;
	iAcross = Lesser(pcRect->GetRight(), pcOther->GetRight()) - Greater(pcRect->GetLeft(), pcOther->GetLeft());
	iDown = Lesser(pcRect->GetBottom(), pcOther->GetBottom()) - Greater(pcRect->GetTop(), pcOther->GetTop());
	return ((iAcross == 0) && (iDown > 0)) || ((iDown == 0) && (iAcross > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// What any showroom's lot is worth more for: that shops are to be there already, or nothing is, and that its front's seen.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetShopWorth(const SLayoutLot* psLot) { return ((psLot->eUse == LU_Shops) ? 80 : ((psLot->eUse == LU_Vacant) ? 40 : 0)) + (IsSeenSide(psLot->eFront) ? 80 : 0); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShowroom(SLayoutLot* psLot, EDealer eDealer)
{
	psLot->eUse = LU_Shops;
	psLot->eKind = BK_Showroom;
	psLot->iStoreys = 2;
	psLot->eDealer = eDealer;
}


//////////////////////////////////////////////////////////////////////////
//
// How good a lot is for one, with the car park beside it: a shop's that's seen from the front and has its cars on the same street.  A cheap
// one isn't among the best shops.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetDealerWorth(CCityLayout* pcLayout, SLayoutLot* psLot, SLayoutLot* psPark, EDealer eDealer)
{
	ECityDistrict	eDistrict;
	int32			iWorth;

	eDistrict = pcLayout->GetDistrictOf(psLot);
	iWorth = Lesser(psPark->cRect.GetWidth() * psPark->cRect.GetHeight(), DEALER_PARK_MOST) / 4;
	iWorth += GetShopWorth(psLot);
	iWorth += (psLot->eFront == psPark->eFront) ? 60 : 0;
	iWorth += (IsCommerce(eDistrict) == (eDealer == DL_Smart)) ? 60 : 0;
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's another near it that sells the same.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDealerNear(CCityLayout* pcLayout, SLayoutLot* psLot, bool bScooters)
{
	SLayoutLot*	psOther;
	size		ui;

	for (ui = 0; ui < pcLayout->GetLots()->NumElements(); ui++)
	{
		psOther = pcLayout->GetLots()->Get(ui);
		if ((psOther->eDealer != DL_None) && ((psOther->eDealer == DL_Scooters) == bScooters) && (GetLotsApart(psOther, psLot) < DEALERS_APART))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// On the best lot there is for one, with its car park.  There's none if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
static void PlaceCarDealer(CCityLayout* pcLayout, EDealer eDealer)
{
	SLayoutLot*	psPark;
	SLayoutLot*	psLot;
	SLayoutLot*	psBest;
	SLayoutLot*	psBestPark;
	size		uiPark;
	size		ui;
	int32		iWorth;
	int32		iBest;

	psBest = NULL;
	psBestPark = NULL;
	iBest = 0;
	for (uiPark = 0; uiPark < pcLayout->GetLots()->NumElements(); uiPark++)
	{
		psPark = pcLayout->GetLots()->Get(uiPark);
		if ((psPark->eUse != LU_CarPark) || (psPark->eDealer != DL_None) || (psPark->cRect.GetWidth() * psPark->cRect.GetHeight() < DEALER_PARK_LEAST))
		{
			continue;
		}
		for (ui = 0; ui < pcLayout->GetLots()->NumElements(); ui++)
		{
			psLot = pcLayout->GetLots()->Get(ui);
			if ((psLot->uiBlock != psPark->uiBlock) || !IsLotForDealer(pcLayout, psLot) || !AreLotsBeside(psLot, psPark) || IsDealerNear(pcLayout, psLot, false))
			{
				continue;
			}
			iWorth = GetDealerWorth(pcLayout, psLot, psPark, eDealer);
			if (iWorth > iBest)
			{
				iBest = iWorth;
				psBest = psLot;
				psBestPark = psPark;
			}
		}
	}
	if (psBest != NULL)
	{
		MakeShowroom(psBest, eDealer);
		psBestPark->eDealer = eDealer;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One in a small city and up to three in a big one, of which one's cheap.
//
//////////////////////////////////////////////////////////////////////////
void PlaceCarDealers(CCityLayout* pcLayout)
{
	int32	iDealers;
	int32	i;

	iDealers = Lesser(1 + pcLayout->GetWidth() * pcLayout->GetDepth() / DEALER_CELLS, DEALERS_MOST);
	for (i = 0; i < iDealers; i++)
	{
		PlaceCarDealer(pcLayout, (i == 1) ? DL_Cheap : DL_Smart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many scooters have room on the pavement before a lot, along its kerb: where that's level and isn't dropped, with a game cell free at each end
// of them.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRoomForScooters(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CGroundMaker* pcGround, SLayoutLot* psLot)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sStep;
	SInt32Vec2		sCell;
	int32			iAlong;
	int32			iRun;
	int32			iRoom;
	int32			iHeight;
	bool			bRoom;

	sStep = GetSideStep(psLot->eFront);
	iRoom = 0;
	iRun = 0;
	iHeight = 0;
	for (iAlong = 0; iAlong < GetLotLength(psLot); iAlong++)
	{
		sCell = GetLotPlace(psLot, iAlong, 0);
		while (pcLayout->GetGround(sCell.x + sStep.x, sCell.y + sStep.y) == CG_Pavement)
		{
			sCell.Init(sCell.x + sStep.x, sCell.y + sStep.y);
		}
		pcStreets->GetFeatures(sCell.x, sCell.y, &sFeatures);
		bRoom = (sFeatures.uiGround == CG_Pavement) && (sFeatures.uiKerbs == (1 << psLot->eFront)) && (sFeatures.uiDropped == 0) && (sFeatures.uiCorners == 0) && (sFeatures.uiThing != ST_Lamp) && pcGround->IsLevel(sCell.x, sCell.y);
		if (!bRoom || ((iRun > 0) && (pcGround->GetHeight(sCell.x, sCell.y) != iHeight)))
		{
			iRoom += Greater(iRun - 2, 0);
			iRun = 0;
		}
		iRun += bRoom ? 1 : 0;
		iHeight = pcGround->GetHeight(sCell.x, sCell.y);
	}
	return iRoom + Greater(iRun - 2, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How good a lot is for a scooter shop: first one with room before it for what it sells, and then one on a main street, that's a shop's already
// and is seen from the front.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetScooterShopWorth(CCityLayout* pcLayout, SLayoutLot* psLot, int32 iRoom)
{
	ECityDistrict	eDistrict;
	int32			iWorth;

	eDistrict = pcLayout->GetDistrictOf(psLot);
	iWorth = 1 + Lesser(iRoom, SCOOTER_SHOP_PLACES) * 60;
	iWorth += (psLot->eFrontRoad == CG_Arterial) ? 200 : 0;
	iWorth += GetShopWorth(psLot);
	iWorth += IsCommerce(eDistrict) ? 0 : 40;		//Where those live who'd go by scooter.
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// One in a small city and two in a big one, each on the best lot that there is for it.
//
//////////////////////////////////////////////////////////////////////////
void PlaceScooterShops(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CGroundMaker* pcGround)
{
	SLayoutLot*	psLot;
	SLayoutLot*	psBest;
	size		ui;
	int32		iShops;
	int32		iWorth;
	int32		iBest;

	for (iShops = Lesser(1 + pcLayout->GetWidth() * pcLayout->GetDepth() / SCOOTER_SHOP_CELLS, SCOOTER_SHOPS_MOST); iShops > 0; iShops--)
	{
		psBest = NULL;
		iBest = 0;
		for (ui = 0; ui < pcLayout->GetLots()->NumElements(); ui++)
		{
			psLot = pcLayout->GetLots()->Get(ui);
			if (!IsLotForDealer(pcLayout, psLot) || IsDealerNear(pcLayout, psLot, true))
			{
				continue;
			}
			iWorth = GetScooterShopWorth(pcLayout, psLot, GetRoomForScooters(pcLayout, pcStreets, pcGround, psLot));
			if (iWorth > iBest)
			{
				iBest = iWorth;
				psBest = psLot;
			}
		}
		if (psBest != NULL)
		{
			MakeShowroom(psBest, DL_Scooters);
		}
	}
	pcLayout->SetDistricts();		//How many storeys each has.
}

