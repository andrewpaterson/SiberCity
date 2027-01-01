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
#ifndef __PERSON_WEAR_H__
#define __PERSON_WEAR_H__
#include "ProceduralLib/PersonTasks.h"
#include "PeopleTables.h"


#define PERSON_NO_PACK				0xff
#define PERSON_CLOTHS				28
#define PERSON_CLOTH_MEDICAL		18		//Nearly white.
#define PERSON_CLOTH_PRISONER		3		//Mustard.
#define PERSON_CLOTH_WARDER			6		//Olive.
#define PERSON_CLOTH_STREET_MEDIC	15		//Dull red.
#define PERSON_CLOTH_MOURNING		22		//Nearly black.
#define PERSON_CLOTH_GANGS			PERSON_CLOTHS	//What a gang jacket's of: the gangs' own colours come after the cloths, in the order of gasGangNames.
#define PERSON_SKINS				8
#define PERSON_HAIRS				9
#define PERSON_HAIR_GREY			8
#define PERSON_LIGHTS				5
#define PERSON_TRIMS				6


//How someone looks: what they have on, and in which colours.
struct SPersonWear
{
	uint8	uiBuild;				//EPersonBuild.
	uint8	auiStyles[PS_Max];		//Each slot's own numbers.  A pack may be PERSON_NO_PACK.
	uint8	auiCloths[PS_Max];		//Each slot's cloth, of PERSON_CLOTHS, or a gang's after those.  Lower legs have their middle's.
	uint8	uiSkin;
	uint8	uiHair;
	uint8	uiLight;
	uint8	uiTrim;
	uint8	uiOwnHair;				//The head they have with nothing on it, for washing and for bed: WH_ShortHair to WH_Mohawk.
};


enum EPersonAge
{
	AG_Child,
	AG_Teen,
	AG_Grown,
	AG_Old,

	AG_Max,
};


void	MakePersonWear(SPersonWear* psDest, uint32 uiPerson, EPersonAge eAge, bool bWoman);
bool	IsOneCloth(uint8 uiTop);
void	MatchCloths(SPersonWear* psWear);
void	DressPerson(SPersonWear* psWear, uint32 uiPerson, EPersonAge eAge, EPersonDress eDress);
bool	IsWornFor(EPersonDress eDress, EPersonAge eAge, uint8 uiBuild, uint8 uiTop, EPersonSlot eSlot, uint8 uiStyle);
bool	IsWearRight(const SPersonWear* psWear);
uint32	GetWearColour(const SPersonWear* psWear, EPersonSlot eSlot, EPersonTag eTag);


#endif // __PERSON_WEAR_H__
