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
#include "CityGangs.h"
#include "CityNumbers.h"
#include "TableRows.h"
#include "PersonWear.h"


#define WEAR_BIT(x)			((uint32)1 << (x))
#define WEAR_HATS_ON_HEAD	(WEAR_BIT(WH_Hood) | WEAR_BIT(WH_Cap) | WEAR_BIT(WH_Beanie) | WEAR_BIT(WH_Wrap))
#define WEAR_HAIRS			(WEAR_BIT(WH_ShortHair) | WEAR_BIT(WH_LongHair) | WEAR_BIT(WH_Bob) | WEAR_BIT(WH_TiedHair) | WEAR_BIT(WH_Shaved) | WEAR_BIT(WH_Mohawk))
#define WEAR_GEAR			(WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset) | WEAR_BIT(WH_GasMask))
#define WEAR_TROUSERS		(WEAR_BIT(WM_CargoTrousers) | WEAR_BIT(WM_SlimTrousers) | WEAR_BIT(WM_WorkTrousers))
#define WEAR_BOOTS			(WEAR_BIT(WL_HeavyBoots) | WEAR_BIT(WL_StrappedBoots))
#define WEAR_WALKING		(WEAR_BIT(WL_HeavyBoots) | WEAR_BIT(WL_StrappedBoots) | WEAR_BIT(WL_Trainers))
#define WEAR_MEN			WEAR_BIT(PB_Man)
#define WEAR_WOMEN			WEAR_BIT(PB_Woman)
#define WEAR_CHILDREN		WEAR_BIT(PB_Child)
#define WEAR_GROWN			(WEAR_MEN | WEAR_WOMEN)
#define WEAR_ANYONE			(WEAR_GROWN | WEAR_CHILDREN)


//A top and what goes with it, each one of the bits.
struct SOutfit
{
	uint16	uiDresses;		//EPersonDress bits,
	uint8	uiAges;			//EPersonAge bits
	uint8	uiBuilds;		//and EPersonBuild bits of who wears it.
	uint8	uiOften;
	uint8	uiTop;
	uint32	uiMiddles;
	uint32	uiLegs;
	uint32	uiHeads;		//Beside their own hair,
	uint8	uiHeadPercent;	//and how often.
	uint32	uiPacks;
	uint8	uiPackPercent;
};


#define AGES_GROWN	(WEAR_BIT(AG_Grown) | WEAR_BIT(AG_Old))
#define AGES_YOUNG	(WEAR_BIT(AG_Child) | WEAR_BIT(AG_Teen))
#define AGES_ANY	(AGES_GROWN | AGES_YOUNG)
#define ANY_PACK	(WEAR_BIT(WP_Rucksack) | WEAR_BIT(WP_RadioPack) | WEAR_BIT(WP_ToolRoll))


static const SOutfit	gasOutfits[] =
{
	//Dressed for.														Ages.									Builds.								Often.	Top.				Middles.																	Legs.																		Heads.															Packs.
	{WEAR_BIT(PDR_Street) | WEAR_BIT(PDR_Work),							AGES_ANY,								WEAR_ANYONE,						16,		WT_PaddedJacket,	WEAR_TROUSERS,																WEAR_WALKING,																WEAR_HATS_ON_HEAD | WEAR_GEAR,							55,		ANY_PACK,												35},
	{WEAR_BIT(PDR_Street),												WEAR_BIT(AG_Teen) | WEAR_BIT(AG_Grown),	WEAR_GROWN,							14,		WT_CroppedJacket,	WEAR_BIT(WM_SlimTrousers) | WEAR_BIT(WM_CargoTrousers) | WEAR_BIT(WM_Skirt),	WEAR_WALKING,																WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset),	30,		WEAR_BIT(WP_Rucksack),									15},
	{WEAR_BIT(PDR_Street) | WEAR_BIT(PDR_Work),							WEAR_BIT(AG_Grown),						WEAR_GROWN,							18,		WT_TightSuit,		WEAR_BIT(WM_TightTrousers),													WEAR_BOOTS,																	WEAR_GEAR,														40,		WEAR_BIT(WP_RadioPack),									20},
	{WEAR_BIT(PDR_Gang),												WEAR_BIT(AG_Grown),						WEAR_GROWN,							8,		WT_GangJacket,		WEAR_BIT(WM_StrappedTrousers),												WEAR_BOOTS,																	0,																0,		0,														0},
	{WEAR_BIT(PDR_Street),												WEAR_BIT(AG_Grown),						WEAR_MEN,							16,		WT_MeshTop,			WEAR_BIT(WM_CargoTrousers) | WEAR_BIT(WM_TightTrousers),					WEAR_BOOTS,																	WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset),	30,		0,														0},
	{WEAR_BIT(PDR_Street),												WEAR_BIT(AG_Grown),						WEAR_WOMEN,							16,		WT_MeshTop,			WEAR_BIT(WM_TightTrousers) | WEAR_BIT(WM_CargoTrousers) | WEAR_BIT(WM_MeshLeggings),	WEAR_BOOTS,																	WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset),	30,		0,														0},
	{WEAR_BIT(PDR_Street),												WEAR_BIT(AG_Grown),						WEAR_MEN,							6,		WT_CroppedJacket,	WEAR_BIT(WM_TightTrousers),													WEAR_BOOTS,																	WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset),	30,		0,														0},
	{WEAR_BIT(PDR_Street),												WEAR_BIT(AG_Grown),						WEAR_WOMEN,							12,		WT_CroppedJacket,	WEAR_BIT(WM_TightTrousers) | WEAR_BIT(WM_MeshLeggings),						WEAR_BOOTS,																	WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset),	30,		0,														0},
	{WEAR_BIT(PDR_Work),													AGES_GROWN,								WEAR_GROWN,							14,		WT_Vest,			WEAR_BIT(WM_CargoTrousers) | WEAR_BIT(WM_WorkTrousers),						WEAR_BOOTS,																	WEAR_BIT(WH_Helmet) | WEAR_BIT(WH_LampHelmet) | WEAR_BIT(WH_Cap),	75,		WEAR_BIT(WP_ToolRoll) | WEAR_BIT(WP_RadioPack),			45},
	{WEAR_BIT(PDR_Street) | WEAR_BIT(PDR_Home),							AGES_ANY,								WEAR_ANYONE,						16,		WT_HoodedTop,		WEAR_TROUSERS | WEAR_BIT(WM_Shorts),										WEAR_BIT(WL_Trainers) | WEAR_BIT(WL_StrappedBoots),							WEAR_BIT(WH_Hood) | WEAR_BIT(WH_Cap) | WEAR_BIT(WH_Beanie),	50,		WEAR_BIT(WP_Rucksack) | WEAR_BIT(WP_CouriersBox),		30},
	{WEAR_BIT(PDR_Work) | WEAR_BIT(PDR_Home) | WEAR_BIT(PDR_Street),		AGES_GROWN,								WEAR_GROWN,							14,		WT_WorkShirt,		WEAR_BIT(WM_WorkTrousers) | WEAR_BIT(WM_CargoTrousers),						WEAR_BIT(WL_HeavyBoots),													WEAR_BIT(WH_Cap) | WEAR_BIT(WH_Beanie) | WEAR_BIT(WH_Helmet),	45,		WEAR_BIT(WP_ToolRoll),									30},
	{WEAR_BIT(PDR_Office),												AGES_GROWN,								WEAR_GROWN,							20,		WT_SuitJacket,		WEAR_BIT(WM_SuitTrousers),													WEAR_BIT(WL_Shoes),															WEAR_BIT(WH_Headset) | WEAR_BIT(WH_Visor),				15,		0,														0},
	{WEAR_BIT(PDR_Office),												AGES_GROWN,								WEAR_WOMEN,							18,		WT_SuitJacket,		WEAR_BIT(WM_Skirt),															WEAR_BIT(WL_Shoes),															WEAR_BIT(WH_Headset),									15,		0,														0},
	{WEAR_BIT(PDR_Office) | WEAR_BIT(PDR_Home) | WEAR_BIT(PDR_Street),		AGES_GROWN,								WEAR_WOMEN,							18,		WT_Blouse,			WEAR_BIT(WM_Skirt) | WEAR_BIT(WM_SlimTrousers) | WEAR_BIT(WM_SuitTrousers),	WEAR_BIT(WL_Shoes),															WEAR_BIT(WH_Headset),									15,		0,														0},
	{WEAR_BIT(PDR_Home),								AGES_ANY,								WEAR_ANYONE,						24,		WT_TShirt,			WEAR_BIT(WM_Shorts) | WEAR_BIT(WM_SlimTrousers),							WEAR_BIT(WL_Sandals) | WEAR_BIT(WL_Bare),									0,														0,		0,														0},
	{WEAR_BIT(PDR_Bed),								AGES_ANY,								WEAR_ANYONE,						24,		WT_TShirt,			WEAR_BIT(WM_Shorts) | WEAR_BIT(WM_SlimTrousers),							WEAR_BIT(WL_Sandals) | WEAR_BIT(WL_Bare),									0,														0,		WEAR_BIT(WP_Blanket),									100},
	{WEAR_BIT(PDR_Street),												AGES_ANY,								WEAR_ANYONE,						8,		WT_TShirt,			WEAR_BIT(WM_Shorts) | WEAR_TROUSERS,										WEAR_BIT(WL_Trainers),														WEAR_BIT(WH_Cap) | WEAR_BIT(WH_Headset),				35,		WEAR_BIT(WP_Rucksack),									20},
	{WEAR_BIT(PDR_Street) | WEAR_BIT(PDR_Work) | WEAR_BIT(PDR_Office),		AGES_YOUNG,								WEAR_ANYONE,						26,		WT_SchoolBlazer,	WEAR_BIT(WM_SuitTrousers),													WEAR_BIT(WL_Shoes) | WEAR_BIT(WL_Trainers),									WEAR_BIT(WH_SchoolCap),									40,		WEAR_BIT(WP_Rucksack),									70},
	{WEAR_BIT(PDR_Street) | WEAR_BIT(PDR_Work) | WEAR_BIT(PDR_Office),		AGES_YOUNG,								WEAR_WOMEN | WEAR_CHILDREN,			20,		WT_SchoolBlazer,	WEAR_BIT(WM_Skirt),															WEAR_BIT(WL_Shoes) | WEAR_BIT(WL_Trainers),									WEAR_BIT(WH_SchoolCap),									40,		WEAR_BIT(WP_Rucksack),									70},
	{WEAR_BIT(PDR_Home) | WEAR_BIT(PDR_Street),							WEAR_BIT(AG_Old),						WEAR_GROWN,							50,		WT_Cardigan,		WEAR_BIT(WM_SuitTrousers) | WEAR_BIT(WM_SlimTrousers),						WEAR_BIT(WL_Shoes),															WEAR_BIT(WH_Cap) | WEAR_BIT(WH_Wrap),					35,		0,														0},
	{WEAR_BIT(PDR_Home) | WEAR_BIT(PDR_Street),							AGES_GROWN,								WEAR_WOMEN,							10,		WT_Cardigan,		WEAR_BIT(WM_Skirt),															WEAR_BIT(WL_Shoes),															WEAR_BIT(WH_Wrap),										20,		0,														0},
	{WEAR_BIT(PDR_Street),												AGES_GROWN,								WEAR_GROWN,							16,		WT_Coat,			WEAR_BIT(WM_Coat),															WEAR_BIT(WL_HeavyBoots) | WEAR_BIT(WL_Shoes),								WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Hood) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_GasMask) | WEAR_BIT(WH_Wrap),	45,	WEAR_BIT(WP_RadioPack) | WEAR_BIT(WP_Rucksack),	25},
	{WEAR_BIT(PDR_Street) | WEAR_BIT(PDR_Home) | WEAR_BIT(PDR_Office),		AGES_ANY,								WEAR_WOMEN | WEAR_CHILDREN,			12,		WT_Dress,			WEAR_BIT(WM_Dress),															WEAR_BIT(WL_Shoes) | WEAR_BIT(WL_StrappedBoots),							WEAR_BIT(WH_Wrap),										10,		0,														0},
	{WEAR_BIT(PDR_Home),													AGES_GROWN,								WEAR_GROWN,							12,		WT_Robe,			WEAR_BIT(WM_Robe),															WEAR_BIT(WL_Sandals) | WEAR_BIT(WL_Bare),									0,														0,		0,														0},
	{WEAR_BIT(PDR_Street),												AGES_GROWN,								WEAR_WOMEN,							5,		WT_Robe,			WEAR_BIT(WM_Robe),															WEAR_BIT(WL_StrappedBoots),													WEAR_BIT(WH_Wrap) | WEAR_BIT(WH_Hood),					80,		0,														0},
	{WEAR_BIT(PDR_Work),													AGES_GROWN,								WEAR_GROWN,							26,		WT_BoilerSuit,		WEAR_BIT(WM_BoilerSuit),													WEAR_BIT(WL_HeavyBoots),													WEAR_BIT(WH_LampHelmet) | WEAR_BIT(WH_Helmet) | WEAR_BIT(WH_GasMask),	85,	WEAR_BIT(WP_RadioPack) | WEAR_BIT(WP_ToolRoll),	45},
	{WEAR_BIT(PDR_Work),													WEAR_BIT(AG_Grown),						WEAR_GROWN,							4,		WT_Armour,			WEAR_BIT(WM_Armour),														WEAR_BIT(WL_Armour),														WEAR_BIT(WH_Helmet) | WEAR_BIT(WH_Visor),				100,	WEAR_BIT(WP_RadioPack),									25},
	{WEAR_BIT(PDR_Police),												AGES_GROWN,								WEAR_GROWN,							1,		WT_Armour,			WEAR_BIT(WM_Armour),														WEAR_BIT(WL_Armour),														WEAR_BIT(WH_Helmet) | WEAR_BIT(WH_Visor),				100,	WEAR_BIT(WP_RadioPack),									60},
	{WEAR_BIT(PDR_Enforcer),												AGES_GROWN,								WEAR_GROWN,							1,		WT_EnforcerArmour,	WEAR_BIT(WM_EnforcerArmour),													WEAR_BIT(WL_Armour),														WEAR_BIT(WH_EnforcerHelmet),							100,	0,														0},
	{WEAR_BIT(PDR_Medical),												AGES_GROWN,								WEAR_GROWN,							3,		WT_Coat,			WEAR_BIT(WM_Coat),															WEAR_BIT(WL_Shoes) | WEAR_BIT(WL_HeavyBoots),								WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Headset),				60,		0,														0},
	{WEAR_BIT(PDR_Medical),												AGES_GROWN,								WEAR_MEN,								2,		WT_BoilerSuit,		WEAR_BIT(WM_BoilerSuit),													WEAR_BIT(WL_HeavyBoots),													WEAR_BIT(WH_Visor) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Headset),	60,	0,														0},
	{WEAR_BIT(PDR_Wash),													AGES_ANY,								WEAR_CHILDREN,						1,		WT_TShirt,			WEAR_BIT(WM_Shorts),														WEAR_BIT(WL_Bare),															0,														0,		0,														0},
	{WEAR_BIT(PDR_Wash),													WEAR_BIT(AG_Teen),						WEAR_GROWN,							1,		WT_Robe,			WEAR_BIT(WM_Robe),															WEAR_BIT(WL_Bare),															0,														0,		0,														0},
	{WEAR_BIT(PDR_Wash),													AGES_GROWN,								WEAR_GROWN,							1,		WT_Bare,			WEAR_BIT(WM_Towel),															WEAR_BIT(WL_Bare),															0,														0,		0,														0},
	{WEAR_BIT(PDR_Bare),													AGES_GROWN,								WEAR_GROWN,							1,		WT_Bare,			WEAR_BIT(WM_Bare),															WEAR_BIT(WL_Bare),															0,														0,		0,														0},
	{WEAR_BIT(PDR_Prisoner),												AGES_GROWN,								WEAR_GROWN,							1,		WT_PrisonOveralls,	WEAR_BIT(WM_PrisonOveralls),												WEAR_BIT(WL_HeavyBoots),													0,														0,		0,														0},
	{WEAR_BIT(PDR_Warder),												AGES_GROWN,								WEAR_GROWN,							1,		WT_WarderUniform,	WEAR_BIT(WM_WarderUniform),													WEAR_BIT(WL_HeavyBoots),													WEAR_BIT(WH_PeakedCap),									100,	0,														0},
	{WEAR_BIT(PDR_StreetMedic),	AGES_GROWN,	WEAR_MEN,	1,	WT_MedicJacket,	WEAR_BIT(WM_WorkTrousers),	WEAR_BIT(WL_HeavyBoots),	WEAR_BIT(WH_Headset) | WEAR_BIT(WH_Goggles) | WEAR_BIT(WH_Beanie),	30,	0,	0},
	{WEAR_BIT(PDR_StreetMedic),	AGES_GROWN,	WEAR_WOMEN,	1,	WT_MedicJacket,	WEAR_BIT(WM_SlimTrousers),	WEAR_BIT(WL_HeavyBoots),	WEAR_BIT(WH_Headset),	20,	0,	0},
	//What's painted dark, as what's painted keeps its colours.
	{WEAR_BIT(PDR_Mourning),	AGES_GROWN,	WEAR_GROWN,	6,	WT_SuitJacket,	WEAR_BIT(WM_SuitTrousers),	WEAR_BIT(WL_Shoes),	0,	0,	0,	0},
	{WEAR_BIT(PDR_Mourning),	AGES_GROWN,	WEAR_WOMEN,	6,	WT_SuitJacket,	WEAR_BIT(WM_Skirt),	WEAR_BIT(WL_Shoes),	0,	0,	0,	0},
	{WEAR_BIT(PDR_Mourning),	AGES_GROWN,	WEAR_GROWN,	4,	WT_Coat,	WEAR_BIT(WM_Coat),	WEAR_BIT(WL_HeavyBoots) | WEAR_BIT(WL_Shoes),	0,	0,	0,	0},
	{WEAR_BIT(PDR_Mourning),	AGES_YOUNG,	WEAR_ANYONE,	3,	WT_SchoolBlazer,	WEAR_BIT(WM_SuitTrousers),	WEAR_BIT(WL_Shoes),	0,	0,	0,	0},
	{WEAR_BIT(PDR_Mourning),	AGES_YOUNG,	WEAR_WOMEN | WEAR_CHILDREN,	2,	WT_SchoolBlazer,	WEAR_BIT(WM_Skirt),	WEAR_BIT(WL_Shoes),	0,	0,	0,	0},
};


//As 0xRRGGBB.  Clothes are dull, about as strong as the concept art's colours.
static const uint32	gauiCloths[PERSON_CLOTHS] =
{
	0x2f6868, 0x68304c, 0xaa5228, 0xbe8638, 0x4a5868, 0x4a5058, 0x52543c, 0x5c4c41, 0x3e5468, 0x3d4f66,
	0x3c4248, 0x6a6252, 0x6c4434, 0x54475c, 0x6e685a, 0x8a4e48, 0x646850, 0x4c7680, 0x9a9584, 0x42564e,
	0x72607c, 0x80683e, 0x3a3a42, 0x46463e, 0x34405c, 0x7c3e52, 0x5c666c, 0x7a5638,
};
#define CLOTH_POLICE	24
#define CLOTH_BLAZER	24
static const uint8	gauiTrouserCloths[] = {5, 6, 7, 10, 11, 22, 22, 23, 23, 24, 26, 9};
static const uint32	gauiSkins[PERSON_SKINS] = {0xe0a884, 0xf0bc98, 0xc89a78, 0xb07c58, 0x8a5a40, 0x6e4634, 0xd8a07c, 0x9c6a4c};
static const uint32	gauiHairs[PERSON_HAIRS] = {0x2a2624, 0x4a3022, 0x1c1a1e, 0x6a4c34, 0x80542c, 0x6e2824, 0x9a3a5a, 0x3a6a70, 0x8a8680};
#define HAIR_DYED	6
static const uint32	gauiLights[PERSON_LIGHTS] = {0x6ff0f0, 0x6fd0d4, 0xe0aa62, 0xf0b050, 0xe08cc8};
static const uint32	gauiTrims[PERSON_TRIMS] = {0xbeaa78, 0x9a9584, 0x506068, 0xa06a3c, 0x7c8a78, 0xb0a498};
#define WEAR_DARK	0x2e2e34
#define WEAR_METAL	0x929498
#define WEAR_UNDER	0x78746c


//////////////////////////////////////////////////////////////////////////
//
// Numbers from who someone is, so that they're the same whenever they're asked
// for.
//
//////////////////////////////////////////////////////////////////////////
static uint32 NextWear(uint32* puiState)
{
	*puiState = *puiState * 1664525 + 1013904223;
	return *puiState >> 12;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the bits.
//
//////////////////////////////////////////////////////////////////////////
static uint8 PickWear(uint32 uiBits, uint32* puiState)
{
	uint32	uiSkip;
	uint8	uiBit;
	int32	iBits;

	iBits = 0;
	for (uiBit = 0; uiBit < 32; uiBit++)
	{
		iBits += ((uiBits & WEAR_BIT(uiBit)) != 0) ? 1 : 0;
	}
	uiSkip = NextWear(puiState) % (uint32)Greater(1, iBits);
	for (uiBit = 0; uiBit < 32; uiBit++)
	{
		if ((uiBits & WEAR_BIT(uiBit)) != 0)
		{
			if (uiSkip == 0)
			{
				return uiBit;
			}
			uiSkip--;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Who someone is, dressed for the street.  Every old woman's grey, as that's what her head's chosen by.
//
//////////////////////////////////////////////////////////////////////////
void MakePersonWear(SPersonWear* psDest, uint32 uiPerson, EPersonAge eAge, bool bWoman)
{
	uint32	uiState;

	uiState = (uiPerson + 1) * 2654435761u;
	psDest->uiBuild = (uint8)((eAge == AG_Child) ? PB_Child : (bWoman ? PB_Woman : PB_Man));
	psDest->uiSkin = (uint8)(NextWear(&uiState) % PERSON_SKINS);
	psDest->uiHair = (uint8)(NextWear(&uiState) % HAIR_DYED);
	if ((eAge == AG_Old) && ((NextWear(&uiState) % 100 < 85) || bWoman))
	{
		psDest->uiHair = PERSON_HAIR_GREY;
	}
	else if ((eAge != AG_Child) && (NextWear(&uiState) % 100 < 12))
	{
		psDest->uiHair = (uint8)(HAIR_DYED + NextWear(&uiState) % (PERSON_HAIR_GREY - HAIR_DYED));
	}
	psDest->uiLight = (uint8)(NextWear(&uiState) % PERSON_LIGHTS);
	psDest->uiTrim = (uint8)(NextWear(&uiState) % PERSON_TRIMS);
	psDest->uiOwnHair = PickWear(bWoman ? (WEAR_BIT(WH_LongHair) | WEAR_BIT(WH_Bob) | WEAR_BIT(WH_TiedHair) | WEAR_BIT(WH_ShortHair)) : (WEAR_BIT(WH_ShortHair) | WEAR_BIT(WH_TiedHair) | WEAR_BIT(WH_Shaved) | WEAR_BIT(WH_LongHair)), &uiState);
	if ((eAge != AG_Child) && (eAge != AG_Old) && (NextWear(&uiState) % 100 < 7))
	{
		psDest->uiOwnHair = WH_Mohawk;
	}
	if ((eAge == AG_Child) && (psDest->uiOwnHair == WH_Shaved))
	{
		psDest->uiOwnHair = WH_ShortHair;
	}
	DressPerson(psDest, uiPerson, eAge, PDR_Street);
}


//////////////////////////////////////////////////////////////////////////
//
// A uniform's is always the same.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetTopCloth(EPersonDress eDress, uint8 uiTop, uint32* puiState)
{
	if ((eDress == PDR_Police) || (eDress == PDR_Enforcer))
	{
		return CLOTH_POLICE;
	}
	if (eDress == PDR_Medical)
	{
		return PERSON_CLOTH_MEDICAL;
	}
	if ((uiTop == WT_PrisonOveralls) || (uiTop == WT_WarderUniform))
	{
		return (uint8)((uiTop == WT_PrisonOveralls) ? PERSON_CLOTH_PRISONER : PERSON_CLOTH_WARDER);
	}
	if ((uiTop == WT_MedicJacket) || (eDress == PDR_Mourning))
	{
		return (uint8)((uiTop == WT_MedicJacket) ? PERSON_CLOTH_STREET_MEDIC : PERSON_CLOTH_MOURNING);
	}
	if (uiTop == WT_GangJacket)
	{
		return (uint8)(PERSON_CLOTH_GANGS + NextWear(puiState) % GANG_NAMES);		//Some gang's, until it's known whose they are.
	}
	return (uint8)((uiTop == WT_SchoolBlazer) ? CLOTH_BLAZER : NextWear(puiState) % PERSON_CLOTHS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOutfitFor(const SOutfit* psOutfit, EPersonDress eDress, EPersonAge eAge, uint8 uiBuild)
{
	return ((psOutfit->uiDresses & WEAR_BIT(eDress)) != 0) && ((psOutfit->uiAges & WEAR_BIT(eAge)) != 0) && ((psOutfit->uiBuilds & WEAR_BIT(uiBuild)) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What goes down over the hips, or is a suit: it's all one with what's under it.
//
//////////////////////////////////////////////////////////////////////////
bool IsOneCloth(uint8 uiTop)
{
	return (uiTop >= WT_Coat) || (uiTop == WT_SuitJacket) || (uiTop == WT_TightSuit) || (uiTop == WT_GangJacket);
}


//////////////////////////////////////////////////////////////////////////
//
// What's of the same cloth as something else that's worn has that.
//
//////////////////////////////////////////////////////////////////////////
void MatchCloths(SPersonWear* psWear)
{
	uint8	uiTop;
	uint8	uiHead;

	uiTop = psWear->auiStyles[PS_Top];
	uiHead = psWear->auiStyles[PS_Head];
	psWear->auiCloths[PS_Middle] = psWear->auiCloths[IsOneCloth(uiTop) ? PS_Top : PS_Middle];
	psWear->auiCloths[PS_Legs] = psWear->auiCloths[PS_Middle];
	if ((uiHead == WH_Hood) || (uiHead == WH_SchoolCap) || (uiHead == WH_PeakedCap) || (uiTop == WT_Armour) || (uiTop == WT_EnforcerArmour))
	{
		psWear->auiCloths[PS_Head] = psWear->auiCloths[PS_Top];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What someone would put on for something, always the same.
//
//////////////////////////////////////////////////////////////////////////
void DressPerson(SPersonWear* psWear, uint32 uiPerson, EPersonAge eAge, EPersonDress eDress)
{
	const SOutfit*	psOutfit;
	const SOutfit*	psPicked;
	uint32			uiState;
	int32			iPicked;
	int32			iOften;
	size			ui;

	uiState = (uiPerson + 1) * 2246822519u + (uint32)eDress * 3266489917u;
	NextWear(&uiState);
	psPicked = NULL;
	iOften = 0;
	for (ui = 0; ui < NUM_ROWS(gasOutfits); ui++)
	{
		psOutfit = &gasOutfits[ui];
		if (IsOutfitFor(psOutfit, eDress, eAge, psWear->uiBuild))
		{
			iOften += psOutfit->uiOften;
			iPicked = (int32)(NextWear(&uiState) % (uint32)iOften);
			psPicked = (iPicked < psOutfit->uiOften) ? psOutfit : psPicked;
		}
	}
	if (psPicked == NULL)
	{
		//Nobody who isn't grown has nothing on.
		DressPerson(psWear, uiPerson, eAge, (eDress == PDR_Street) ? PDR_Home : PDR_Street);
		return;
	}

	psWear->auiStyles[PS_Top] = psPicked->uiTop;
	psWear->auiStyles[PS_Middle] = PickWear(psPicked->uiMiddles, &uiState);
	psWear->auiStyles[PS_Legs] = PickWear(psPicked->uiLegs, &uiState);
	psWear->auiStyles[PS_Head] = (NextWear(&uiState) % 100 < psPicked->uiHeadPercent) ? PickWear(psPicked->uiHeads, &uiState) : psWear->uiOwnHair;
	psWear->auiStyles[PS_Pack] = (NextWear(&uiState) % 100 < psPicked->uiPackPercent) ? PickWear(psPicked->uiPacks, &uiState) : (uint8)PERSON_NO_PACK;
	psWear->auiCloths[PS_Top] = GetTopCloth(eDress, psPicked->uiTop, &uiState);
	psWear->auiCloths[PS_Middle] = gauiTrouserCloths[NextWear(&uiState) % sizeof(gauiTrouserCloths)];
	if (eDress == PDR_StreetMedic)
	{
		//Trousers that were painted for their jacket, which are grey.
		psWear->auiCloths[PS_Middle] = PERSON_CLOTH_STREET_MEDIC;
	}
	psWear->auiCloths[PS_Head] = (uint8)(NextWear(&uiState) % PERSON_CLOTHS);
	psWear->auiCloths[PS_Pack] = (uint8)(NextWear(&uiState) % PERSON_CLOTHS);
	if (eDress == PDR_Mourning)
	{
		psWear->auiCloths[PS_Middle] = PERSON_CLOTH_MOURNING;
		psWear->auiCloths[PS_Head] = PERSON_CLOTH_MOURNING;
	}
	MatchCloths(psWear);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone would wear a style with a top for something.  For PS_Top it's the top itself that's asked about.
//
//////////////////////////////////////////////////////////////////////////
bool IsWornFor(EPersonDress eDress, EPersonAge eAge, uint8 uiBuild, uint8 uiTop, EPersonSlot eSlot, uint8 uiStyle)
{
	const SOutfit*	psOutfit;
	uint32			uiStyles;
	size			ui;

	for (ui = 0; ui < NUM_ROWS(gasOutfits); ui++)
	{
		psOutfit = &gasOutfits[ui];
		if ((psOutfit->uiTop != uiTop) || !IsOutfitFor(psOutfit, eDress, eAge, uiBuild))
		{
			continue;
		}
		switch (eSlot)
		{
		case PS_Legs:	uiStyles = psOutfit->uiLegs;	break;
		case PS_Middle:	uiStyles = psOutfit->uiMiddles;	break;
		case PS_Pack:	uiStyles = psOutfit->uiPacks;	break;
		case PS_Head:	uiStyles = psOutfit->uiHeads;	break;
		default:		uiStyles = WEAR_BIT(uiTop);		break;
		}
		if ((uiStyles & WEAR_BIT(uiStyle)) != 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's only worn together is, and everything there is one there is.
//
//////////////////////////////////////////////////////////////////////////
bool IsWearRight(const SPersonWear* psWear)
{
	int32	iSlot;
	bool	bTop;

	for (iSlot = 0; iSlot < PS_Max; iSlot++)
	{
		if ((psWear->auiStyles[iSlot] >= gasPersonSlots[iSlot].uiStyles) && ((iSlot != PS_Pack) || (psWear->auiStyles[iSlot] != PERSON_NO_PACK)))
		{
			return false;
		}
	}
	bTop = psWear->auiStyles[PS_Top] >= WT_Coat;
	return bTop ? (psWear->auiStyles[PS_Middle] - WM_Coat == psWear->auiStyles[PS_Top] - WT_Coat) : (psWear->auiStyles[PS_Middle] < WM_Coat);
}


//////////////////////////////////////////////////////////////////////////
//
// Its own, or a gang's.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetClothColour(uint8 uiCloth)
{
	const SGangName*	psGang;

	if (uiCloth < PERSON_CLOTHS)
	{
		return gauiCloths[uiCloth];
	}
	psGang = &gasGangNames[(uiCloth - PERSON_CLOTH_GANGS) % GANG_NAMES];
	return ((uint32)psGang->uiRed << 16) | ((uint32)psGang->uiGreen << 8) | psGang->uiBlue;
}


//////////////////////////////////////////////////////////////////////////
//
// What a part's pixel is coloured with, as 0xRRGGBB.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetWearColour(const SPersonWear* psWear, EPersonSlot eSlot, EPersonTag eTag)
{
	if (eTag == PT_Shin)
	{
		eTag = (EPersonTag)gauiPersonShins[psWear->auiStyles[PS_Middle]];
		eSlot = PS_Middle;
	}
	switch (eTag)
	{
	case PT_Skin:	return gauiSkins[psWear->uiSkin];
	case PT_Hair:	return gauiHairs[psWear->uiHair];
	case PT_Cloth:	return GetClothColour(psWear->auiCloths[eSlot]);
	case PT_Trim:	return gauiTrims[psWear->uiTrim];
	case PT_Metal:	return WEAR_METAL;
	case PT_Light:	return gauiLights[psWear->uiLight];
	case PT_Under:	return WEAR_UNDER;
	default:		return WEAR_DARK;
	}
}

