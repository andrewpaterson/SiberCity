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
#include "BaseLib/IntegerHelper.h"
#include "PrisonPlanner.h"


#define PRISON_CITY_LEAST	(384 * 384)	//Game cells of a city that has one.
#define PRISON_GROUND		1250		//Game cells within its wall, about.
#define PRISON_SHORTEST		28			//Each way,
#define PRISON_LONGEST		60			//and no more than a storey's rooms can be planned for.
#define PRISON_REST_LEAST	28			//What's left of the block has at least this much.
#define PRISON_CUT			2			//The alley between them.


//////////////////////////////////////////////////////////////////////////
//
// How good a place for it a block is.  0 where nobody would let one be.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPrisonWorth(const SLayoutBlock* psBlock)
{
	int32	iWorth;
	int32	iAcross;

	iAcross = Lesser(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight());
	if ((psBlock->eLine != LK_None) || psBlock->bDocks || (iAcross < PRISON_SHORTEST) || (iAcross > PRISON_LONGEST))
	{
		return 0;
	}
	switch (psBlock->eDistrict)
	{
	case CD_Industry:		iWorth = 200;	break;
	case CD_LightIndustry:	iWorth = 160;	break;
	case CD_LightHousing:	iWorth = 90;	break;
	default:				return 0;
	}
	return Greater(iWorth + (psBlock->bEdge ? 60 : 0) - (iAcross - PRISON_SHORTEST) * 2, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// It's the end of a block that has it to spare, or none.
//
//////////////////////////////////////////////////////////////////////////
uint16 PlanPrison(CCityLayout* pcLayout, CRandom* pcRandom)
{
	SLayoutBlock*	psBlock;
	size			ui;
	size			uiBest;
	int32			iLength;
	int32			iWorth;
	int32			iMost;

	if (pcLayout->GetWidth() * pcLayout->GetDepth() < PRISON_CITY_LEAST)
	{
		return CITY_NONE;
	}
	uiBest = 0;
	iMost = 0;
	for (ui = 0; ui < pcLayout->GetBlocks()->NumElements(); ui++)
	{
		psBlock = pcLayout->GetBlocks()->Get(ui);
		iWorth = GetPrisonWorth(psBlock) * pcRandom->Next(85, 115);
		if ((iWorth > iMost) && (Greater(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight()) >= PRISON_SHORTEST + PRISON_CUT + PRISON_REST_LEAST))
		{
			uiBest = ui;
			iMost = iWorth;
		}
	}
	if (iMost == 0)
	{
		return CITY_NONE;
	}
	psBlock = pcLayout->GetBlocks()->Get(uiBest);
	iLength = Greater(PRISON_GROUND / Lesser(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight()), PRISON_SHORTEST);
	iLength = Lesser(iLength, Greater(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight()) - PRISON_CUT - PRISON_REST_LEAST);
	return (uint16)pcLayout->CutBlock(uiBest, iLength, pcRandom->Next(0, 1) == 1, PRISON_CUT);
}

