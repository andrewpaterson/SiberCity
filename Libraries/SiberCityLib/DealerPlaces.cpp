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


#define DEALER_CELLS		150000	//Game cells of a city that there's one more dealer for,
#define DEALERS_MOST		3		//up to this many.
#define DEALER_NARROWEST	10		//Game cells that where they sell is each way, at least.
#define DEALER_STOREYS		4		//Nothing higher than this makes way for one.
#define DEALER_PARK_LEAST	120		//Game cells of the car park that they have.
#define DEALER_PARK_MOST	400		//More than this is no better.
#define DEALERS_APART		120		//Game cells from any other.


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
		(Lesser(psLot->cRect.GetWidth(), psLot->cRect.GetHeight()) >= DEALER_NARROWEST);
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
	iWorth += (psLot->eUse == LU_Shops) ? 80 : ((psLot->eUse == LU_Vacant) ? 40 : 0);
	iWorth += IsSeenSide(psLot->eFront) ? 80 : 0;
	iWorth += (psLot->eFront == psPark->eFront) ? 60 : 0;
	iWorth += (((eDistrict == CD_DenseCommerce) || (eDistrict == CD_LightCommerce)) == (eDealer == DL_Smart)) ? 60 : 0;
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's another near it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDealerNear(CCityLayout* pcLayout, SLayoutLot* psLot)
{
	SLayoutLot*	psOther;
	size		ui;

	for (ui = 0; ui < pcLayout->GetLots()->NumElements(); ui++)
	{
		psOther = pcLayout->GetLots()->Get(ui);
		if ((psOther->eDealer != DL_None) && (abs(psOther->cRect.GetLeft() - psLot->cRect.GetLeft()) + abs(psOther->cRect.GetTop() - psLot->cRect.GetTop()) < DEALERS_APART))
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
			if ((psLot->uiBlock != psPark->uiBlock) || !IsLotForDealer(pcLayout, psLot) || !AreLotsBeside(psLot, psPark) || IsDealerNear(pcLayout, psLot))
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
		psBest->eUse = LU_Shops;
		psBest->eKind = BK_Showroom;
		psBest->iStoreys = 2;
		psBest->eDealer = eDealer;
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

