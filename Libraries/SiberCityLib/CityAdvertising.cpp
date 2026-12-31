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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "City.h"
#include "Props.h"


#define SHOWN_DAYS			28		//That a corporation has a billboard for.
#define BILLBOARD_PRICE		40		//A week.
#define BIG_BOARD_PRICE		90
#define SCREEN_PRICE		160


//////////////////////////////////////////////////////////////////////////
//
// Every billboard and big screen in the city, and whose building it is.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindBoards(void)
{
	SCityProp*	psProp;
	SBoard		sBoard;
	size		uiProps;
	uint16		uiPrice;
	int32		x;
	int32		y;

	masBoards.ReInit();
	for (y = 0; y < msParts.pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < msParts.pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = msParts.pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				uiPrice = GetBoardPrice(psProp->uiProp);
				if (uiPrice != 0)
				{
					sBoard.sCell.Init(x, y);
					sBoard.uiPrice = uiPrice;
					sBoard.uiLot = FindLotOfProp(sBoard.sCell, psProp->uiProp);
					masBoards.Add(&sBoard);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it costs a week to be shown on one, or 0 for what isn't one.  What's of two halves is counted by its first.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetBoardPrice(uint16 uiProp)
{
	if (IsBigScreen(uiProp))
	{
		return (uint16)((((uiProp - PR_BigScreen) & 1) == 0) ? SCREEN_PRICE : 0);
	}
	return (uint16)((uiProp == PR_Billboard) ? BILLBOARD_PRICE : ((uiProp == PR_BigBillboard) ? BIG_BOARD_PRICE : 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Which corporation is shown on one there, another every four weeks.  CORPORATION_NONE if whoever would be has no money for it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetAdvertiser(SInt32Vec2 sCell)
{
	uint32	uiChance;
	uint16	uiCorporation;

	if (mcOwners.NumCorporations() == 0)
	{
		return CORPORATION_NONE;
	}
	uiChance = HashMix32(((uint32)sCell.y << 16) + (uint32)sCell.x);
	uiCorporation = mcOwners.PickCorporation(HashMix32(uiChance + (uint32)((muiDay + uiChance % SHOWN_DAYS) / SHOWN_DAYS)));
	return ((mcMoney.NumCorporations() == 0) || (mcMoney.GetCorporation(uiCorporation)->iMoney > 0)) ? uiCorporation : (uint16)CORPORATION_NONE;
}


size CCityBehaviour::NumBoards(void) const { return masBoards.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// They pay whoever has the building for the week.  On their own it costs them nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassAdvertising(void)
{
	SBoard*	psBoard;
	SOwner	sFrom;
	SOwner	sTo;
	uint16	uiCorporation;
	size	ui;

	for (ui = 0; ui < masBoards.NumElements(); ui++)
	{
		psBoard = masBoards.Get(ui);
		uiCorporation = GetAdvertiser(psBoard->sCell);
		if (uiCorporation == CORPORATION_NONE)
		{
			continue;
		}
		sFrom = MakeOwner(OW_Corporation, uiCorporation);
		sTo = (psBoard->uiLot != CITY_NONE) ? GetOwnerOfLot(psBoard->uiLot) : MakeOwner(OW_City);
		if (!IsSameOwner(sFrom, sTo))
		{
			mcMoney.PayOwner(this, sFrom, -(int32)psBoard->uiPrice);
			mcMoney.PayOwner(this, sTo, psBoard->uiPrice);
		}
	}
}

