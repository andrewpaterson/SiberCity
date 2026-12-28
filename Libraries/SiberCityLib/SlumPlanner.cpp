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
#include "SlumPlanner.h"


#define SLUM_GROUND			200			//Of 10,000: how much of the city's the slums' is.
#define SLUM_TWO_LEAST		(400 * 400)	//Game cells of a city that has two.
#define SLUM_SHORTEST		14			//Game cells: two rows of lots.
#define SLUM_REST_LEAST		28			//What's left of the block has at least this much,
#define SLUM_WHOLE_MOST		160			//or it's all taken, if it's no more than this of 100 of what was wanted.
#define SLUM_CUT			2			//The alley between them.


//How good a place for it an end of a block is.
struct SSlumPlace
{
	size	uiBlock;
	int32	iLength;		//That's taken, or all of the block's.
	bool	bFar;			//From the block's high end.
	int32	iWorth;			//0 if it can't be there.
};


//////////////////////////////////////////////////////////////////////////
//
// How cheap the land is.  0 where nobody would let one be.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetCheapness(ECityDistrict eDistrict)
{
	switch (eDistrict)
	{
	case CD_LightHousing:	return 90;
	case CD_DenseHousing:	return 70;
	case CD_LightIndustry:	return 120;
	case CD_Industry:		return 110;
	default:				return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Twice how far the middle of some ground is from a block's.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFar(const CInt32Rect* pcRect, const SLayoutBlock* psBlock)
{
	return Absolute(pcRect->GetLeft() + pcRect->GetRight() - psBlock->cRect.GetLeft() - psBlock->cRect.GetRight()) +
		Absolute(pcRect->GetTop() + pcRect->GetBottom() - psBlock->cRect.GetTop() - psBlock->cRect.GetBottom());
}


//////////////////////////////////////////////////////////////////////////
//
// The nearer it is to a line or the works the better, and the further from
// the last slum and from the city's edge.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWorth(CCityLayout* pcLayout, const SSlumPlace* psPlace)
{
	SLayoutBlock*	psBlock;
	SLayoutBlock*	psOther;
	CInt32Rect		cRect;
	size			ui;
	bool			bAlongX;
	int32			iFrom;
	int32			iWorth;
	int32			iFar;
	int32			iNearest;
	int32			iApart;

	psBlock = pcLayout->GetBlocks()->Get(psPlace->uiBlock);
	bAlongX = psBlock->cRect.GetWidth() >= psBlock->cRect.GetHeight();
	iFrom = psPlace->bFar ? GetEnd(&psBlock->cRect, bAlongX) - psPlace->iLength : GetStart(&psBlock->cRect, bAlongX);
	InitAlong(&cRect, bAlongX, iFrom, iFrom + psPlace->iLength, GetStart(&psBlock->cRect, !bAlongX), GetEnd(&psBlock->cRect, !bAlongX));

	iNearest = pcLayout->GetWidth() + pcLayout->GetDepth();
	iApart = iNearest;
	for (ui = 0; ui < pcLayout->GetBlocks()->NumElements(); ui++)
	{
		psOther = pcLayout->GetBlocks()->Get(ui);
		iFar = GetFar(&cRect, psOther);
		if (psOther->eDistrict == CD_Slum)
		{
			iApart = Lesser(iApart, iFar);
		}
		else if ((ui != psPlace->uiBlock) && ((psOther->eLine != LK_None) || (psOther->eDistrict == CD_Industry)))
		{
			iNearest = Lesser(iNearest, iFar);
		}
	}
	iWorth = GetCheapness(psBlock->eDistrict) * 10 + Greater(600 - iNearest * 3, 0);
	iWorth = psBlock->bEdge ? iWorth / 2 : iWorth;
	return Greater(iWorth * Lesser(iApart, pcLayout->GetWidth()) / pcLayout->GetWidth(), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The best end of any block for so much ground.  False if no block has it
// to spare.
//
//////////////////////////////////////////////////////////////////////////
static bool FindSlumPlace(CCityLayout* pcLayout, CRandom* pcRandom, int32 iCells, SSlumPlace* psBest)
{
	SLayoutBlock*	psBlock;
	SSlumPlace		sPlace;
	size			ui;
	int32			iLength;
	int32			iEnd;

	psBest->iWorth = 0;
	for (ui = 0; ui < pcLayout->GetBlocks()->NumElements(); ui++)
	{
		psBlock = pcLayout->GetBlocks()->Get(ui);
		if ((psBlock->eLine != LK_None) || psBlock->bDocks || (GetCheapness(psBlock->eDistrict) == 0))
		{
			continue;
		}
		iLength = Greater(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight());
		sPlace.uiBlock = ui;
		sPlace.iLength = Greater(iCells / Lesser(psBlock->cRect.GetWidth(), psBlock->cRect.GetHeight()), SLUM_SHORTEST);
		if (sPlace.iLength + SLUM_CUT + SLUM_REST_LEAST > iLength)
		{
			if (iLength * 100 > sPlace.iLength * SLUM_WHOLE_MOST)
			{
				continue;
			}
			sPlace.iLength = iLength;
		}
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			sPlace.bFar = iEnd == 1;
			sPlace.iWorth = GetWorth(pcLayout, &sPlace) * pcRandom->Next(85, 115);
			if (sPlace.iWorth > psBest->iWorth)
			{
				*psBest = sPlace;
			}
		}
	}
	return psBest->iWorth > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// There are none where every block's too dear, as in a city of only a few.
//
//////////////////////////////////////////////////////////////////////////
void PlanSlums(CCityLayout* pcLayout, CRandom* pcRandom)
{
	SSlumPlace	sPlace;
	size		uiBlock;
	int32		iCells;
	int32		iSlums;
	int32		i;

	iCells = pcLayout->GetWidth() * pcLayout->GetDepth();
	iSlums = (iCells >= SLUM_TWO_LEAST) ? 2 : 1;
	for (i = 0; (i < iSlums) && FindSlumPlace(pcLayout, pcRandom, iCells / 100 * SLUM_GROUND / 100 / iSlums, &sPlace); i++)
	{
		uiBlock = pcLayout->CutBlock(sPlace.uiBlock, sPlace.iLength, sPlace.bFar, SLUM_CUT);
		pcLayout->GetBlocks()->Get(uiBlock)->eDistrict = CD_Slum;
	}
}

