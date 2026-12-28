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
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "PersonClothes.h"


#define STREET_OUTFITS	3
#define OTHER_OUTFITS	2		//For home, and for work.
#define HAT_PERCENT		45
#define PACK_PERCENT	40


//How many styles there are in the slots before each.
static const uint8	gauiSlotFirst[PS_Max + 1] =
{
	0,
	WL_Max,
	WL_Max + WM_Max,
	WL_Max + WM_Max + WT_Max,
	WL_Max + WM_Max + WT_Max + WP_Max,
	WL_Max + WM_Max + WT_Max + WP_Max + WH_Max,
};
static_assert((PS_Legs == 0) && (PS_Middle == 1) && (PS_Top == 2) && (PS_Pack == 3) && (PS_Head == 4) && (PS_Max == 5), "The slots' styles are added up in the slots' order.");
static_assert(PIT_Own + WL_Max + WM_Max + WT_Max + WP_Max + WH_Max <= UINT8_MAX + 1, "An item's kind is 8 bits, whatever clothes it is.");


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 MakeClothesKind(EPersonSlot eSlot, uint8 uiStyle)
{
	return (uint8)(PIT_Own + gauiSlotFirst[eSlot] + uiStyle);
}


//////////////////////////////////////////////////////////////////////////
//
// PS_Max for an item that isn't clothes.
//
//////////////////////////////////////////////////////////////////////////
EPersonSlot GetClothesSlot(uint8 uiKind)
{
	int32	iSlot;

	for (iSlot = 0; (uiKind >= PIT_Own) && (iSlot < PS_Max); iSlot++)
	{
		if (uiKind - PIT_Own < gauiSlotFirst[iSlot + 1])
		{
			return (EPersonSlot)iSlot;
		}
	}
	return PS_Max;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetClothesStyle(uint8 uiKind)
{
	return (uint8)(uiKind - PIT_Own - gauiSlotFirst[GetClothesSlot(uiKind)]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
EPersonAge GetAgeOfWear(uint8 uiCreatureAge)
{
	return (uiCreatureAge <= CAG_Child) ? AG_Child : (EPersonAge)(uiCreatureAge - CAG_Teen + AG_Teen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AddClothes(CItemStore* pcItems, uint32 uiWardrobe, const SPersonWear* psWear, EPersonSlot eSlot)
{
	pcItems->AddHeld(MakeClothesKind(eSlot, psWear->auiStyles[eSlot]), psWear->auiCloths[eSlot], uiWardrobe);
}


//////////////////////////////////////////////////////////////////////////
//
// What someone owns to begin with: a few whole outfits for the street and for home, and for their work or school if
// there's something to be worn there.
//
//////////////////////////////////////////////////////////////////////////
void FillWardrobe(CItemStore* pcItems, uint32 uiWardrobe, const SPersonWear* psWear, uint32 uiPerson, EPersonAge eAge, uint8 uiPostDress)
{
	SPersonWear	sWear;
	int32		iDress;
	int32		iOutfits;
	int32		i;

	for (iDress = PDR_Street; iDress <= PDR_Home; iDress++)
	{
		iOutfits = (iDress == PDR_Street) ? STREET_OUTFITS : (((iDress == PDR_Home) || (iDress == uiPostDress)) ? OTHER_OUTFITS : 0);
		for (i = 0; i < iOutfits; i++)
		{
			sWear = *psWear;
			DressPerson(&sWear, uiPerson * 8 + (uint32)i, eAge, (EPersonDress)iDress);
			AddClothes(pcItems, uiWardrobe, &sWear, PS_Top);
			AddClothes(pcItems, uiWardrobe, &sWear, PS_Middle);
			AddClothes(pcItems, uiWardrobe, &sWear, PS_Legs);
			if (sWear.auiStyles[PS_Head] != sWear.uiOwnHair)
			{
				AddClothes(pcItems, uiWardrobe, &sWear, PS_Head);
			}
			if (sWear.auiStyles[PS_Pack] != PERSON_NO_PACK)
			{
				AddClothes(pcItems, uiWardrobe, &sWear, PS_Pack);
			}
		}
	}
}


//Who's dressing, from what and for what.
struct SDressing
{
	CItemStore*			pcItems;
	uint32				uiWardrobe;
	uint32				uiWorn;
	SPersonWear*		psWear;
	EPersonAge			eAge;
	EPersonDress		eDress;
};


//////////////////////////////////////////////////////////////////////////
//
// One of what they own for a slot that goes with a top, or of the tops if uiTop is WT_Max: something clean if there is
// any, and if it's in one with the top of the same cloth.  ITEM_NONE if they've nothing.
//
//////////////////////////////////////////////////////////////////////////
static uint32 PickClothes(const SDressing* psDressing, EPersonSlot eSlot, uint8 uiTop, uint8 uiCloth, uint32 uiChance)
{
	CItemStore*	pcItems;
	uint32		uiItem;
	uint32		uiSkip;
	uint32		uiBest;
	uint8		uiStyle;
	int32		iWorth;
	int32		iBest;
	int32		iAsGood;

	pcItems = psDressing->pcItems;
	uiBest = ITEM_NONE;
	iBest = -1;
	iAsGood = 0;
	for (uiItem = pcItems->GetFirstHeld(psDressing->uiWardrobe); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
	{
		if (GetClothesSlot(pcItems->GetKind(uiItem)) != eSlot)
		{
			continue;
		}
		uiStyle = GetClothesStyle(pcItems->GetKind(uiItem));
		if (!IsWornFor(psDressing->eDress, psDressing->eAge, psDressing->psWear->uiBuild, (uiTop == WT_Max) ? uiStyle : uiTop, eSlot, uiStyle))
		{
			continue;
		}
		iWorth = ((pcItems->GetState(uiItem) & CLOTHES_DIRTY) == 0) ? 2 : 0;
		iWorth += ((uiCloth != PERSON_CLOTHS) && ((pcItems->GetState(uiItem) & CLOTHES_CLOTH_MASK) == uiCloth)) ? 1 : 0;
		if (iWorth > iBest)
		{
			iBest = iWorth;
			iAsGood = 0;
		}
		if (iWorth == iBest)
		{
			//Each of those that are as good is as likely.
			iAsGood++;
			uiSkip = (uiChance + uiItem * 40503u) % (uint32)iAsGood;
			uiBest = (uiSkip == 0) ? uiItem : uiBest;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PutOn(const SDressing* psDressing, uint32 uiItem)
{
	CItemStore*		pcItems;
	SPersonWear*	psWear;
	EPersonSlot		eSlot;

	pcItems = psDressing->pcItems;
	psWear = psDressing->psWear;
	eSlot = GetClothesSlot(pcItems->GetKind(uiItem));
	psWear->auiStyles[eSlot] = GetClothesStyle(pcItems->GetKind(uiItem));
	psWear->auiCloths[eSlot] = (uint8)(pcItems->GetState(uiItem) & CLOTHES_CLOTH_MASK);
	pcItems->PutIn(uiItem, psDressing->uiWorn);
}


//////////////////////////////////////////////////////////////////////////
//
// What they had on goes back, some of it to be washed, and they put on what they have for uiDress, an EPersonDress.
// Nobody puts anything of theirs on for bed or to wash.
//
//////////////////////////////////////////////////////////////////////////
void DressFromWardrobe(CItemStore* pcItems, uint32 uiWardrobe, uint32 uiWorn, SPersonWear* psWear, uint32 uiPerson, EPersonAge eAge, uint8 uiDress, uint32 uiChance)
{
	SDressing	sDressing;
	EPersonSlot	eSlot;
	uint32		uiItem;
	uint32		uiMiddle;
	uint8		uiTop;
	uint8		uiCloth;

	for (uiItem = pcItems->GetFirstHeld(uiWorn); uiItem != ITEM_NONE; uiItem = pcItems->GetFirstHeld(uiWorn))
	{
		eSlot = GetClothesSlot(pcItems->GetKind(uiItem));
		if ((eSlot == PS_Top) || (eSlot == PS_Middle))
		{
			pcItems->SetState(uiItem, (uint8)(pcItems->GetState(uiItem) | CLOTHES_DIRTY));
		}
		if (!pcItems->PutIn(uiItem, uiWardrobe))
		{
			pcItems->Remove(uiItem);
		}
	}
	if (uiDress > PDR_Home)
	{
		uiDress = (uint8)(((uiDress == PDR_Bare) && ((eAge == AG_Child) || (eAge == AG_Teen))) ? (uint8)PDR_Wash : uiDress);
		DressPerson(psWear, uiPerson, eAge, (EPersonDress)uiDress);
		return;
	}

	sDressing.pcItems = pcItems;
	sDressing.uiWardrobe = uiWardrobe;
	sDressing.uiWorn = uiWorn;
	sDressing.psWear = psWear;
	sDressing.eAge = eAge;
	sDressing.eDress = (EPersonDress)uiDress;
	DressPerson(psWear, uiPerson, eAge, (EPersonDress)uiDress);

	//Each choice goes by other bits of the chance.
	uiItem = PickClothes(&sDressing, PS_Top, WT_Max, PERSON_CLOTHS, uiChance);
	if (uiItem == ITEM_NONE)
	{
		return;		//They've nothing for it, and wear what anyone would.
	}
	uiTop = GetClothesStyle(pcItems->GetKind(uiItem));
	uiCloth = IsOneCloth(uiTop) ? (uint8)(pcItems->GetState(uiItem) & CLOTHES_CLOTH_MASK) : (uint8)PERSON_CLOTHS;
	uiMiddle = PickClothes(&sDressing, PS_Middle, uiTop, uiCloth, uiChance >> 3);
	if (uiMiddle == ITEM_NONE)
	{
		return;		//The same, and the top stays where it is.
	}
	PutOn(&sDressing, uiItem);
	PutOn(&sDressing, uiMiddle);
	uiItem = PickClothes(&sDressing, PS_Legs, uiTop, PERSON_CLOTHS, uiChance >> 5);
	if (uiItem != ITEM_NONE)
	{
		PutOn(&sDressing, uiItem);
	}

	psWear->auiStyles[PS_Head] = psWear->uiOwnHair;
	uiItem = ((uiChance >> 7) % 100 < HAT_PERCENT) ? PickClothes(&sDressing, PS_Head, uiTop, PERSON_CLOTHS, uiChance >> 9) : ITEM_NONE;
	if (uiItem != ITEM_NONE)
	{
		PutOn(&sDressing, uiItem);
	}
	MatchCloths(psWear);
	psWear->auiStyles[PS_Pack] = PERSON_NO_PACK;
	uiItem = ((uiChance >> 11) % 100 < PACK_PERCENT) ? PickClothes(&sDressing, PS_Pack, uiTop, PERSON_CLOTHS, uiChance >> 13) : ITEM_NONE;
	if (uiItem != ITEM_NONE)
	{
		PutOn(&sDressing, uiItem);
	}
}
