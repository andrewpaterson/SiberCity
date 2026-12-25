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
#ifndef __PERSON_CLOTHES_H__
#define __PERSON_CLOTHES_H__
#include "ProceduralLib/BehaviourItems.h"
#include "PersonWear.h"


//Everything anyone wears is an item (CItemStore): its kind says which slot it's for and in which style, and its state is
//its cloth's colour and whether it's to be washed.
#define CLOTHES_ROOM		60		//How many go in a wardrobe.
#define CLOTHES_CLOTH_MASK	0x1f


uint8		MakeClothesKind(EPersonSlot eSlot, uint8 uiStyle);
EPersonSlot	GetClothesSlot(uint8 uiKind);
uint8		GetClothesStyle(uint8 uiKind);

EPersonAge	GetAgeOfWear(uint8 uiCreatureAge);
void		FillWardrobe(CItemStore* pcItems, uint32 uiWardrobe, const SPersonWear* psWear, uint32 uiPerson, EPersonAge eAge, uint8 uiPostDress);
void		DressFromWardrobe(CItemStore* pcItems, uint32 uiWardrobe, uint32 uiWorn, SPersonWear* psWear, uint32 uiPerson, EPersonAge eAge, uint8 uiDress, uint32 uiChance);


#endif // __PERSON_CLOTHES_H__

