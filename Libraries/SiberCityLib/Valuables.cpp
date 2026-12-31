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
#include "CityFormat.h"
#include "Props.h"
#include "TableRows.h"
#include "Valuables.h"


//In EValuable's order.
static const SValuable	gasValuables[] =
{
	{"a watch",	120,	TZ_Pocket,	0,	65,	SOLD_PAWN,	WE_None,	true,	{0}},
	{"jewellery",	360,	TZ_Pocket,	2,	45,	SOLD_PAWN,	WE_None,	true,	{0}},
	{"a camera",	190,	TZ_Pocket,	1,	35,	SOLD_PAWN | SOLD_MARKET,	WE_None,	true,	{0}},
	{"a cassette player",	90,	TZ_Pocket,	0,	50,	SOLD_PAWN | SOLD_REPAIR | SOLD_MARKET,	WE_None,	true,	{0}},
	{"a tool box",	110,	TZ_Armful,	0,	30,	SOLD_PAWN | SOLD_MARKET,	WE_None,	false,	{0}},
	{"a radio",	90,	TZ_Armful,	0,	60,	SOLD_PAWN | SOLD_REPAIR | SOLD_MARKET,	WE_None,	false,	{PR_Radio}},
	{"a television",	260,	TZ_Armful,	0,	90,	SOLD_PAWN | SOLD_REPAIR | SOLD_MARKET,	WE_None,	false,	{PR_Television, PR_TelevisionCrate}},
	{"a big television",	900,	TZ_ForTwo,	2,	70,	SOLD_PAWN | SOLD_REPAIR,	WE_None,	false,	{PR_BigTelevision, PR_WallOfScreens}},
	{"a record player",	320,	TZ_Armful,	2,	55,	SOLD_PAWN | SOLD_REPAIR,	WE_None,	false,	{PR_HiFi}},
	{"a tape recorder",	240,	TZ_Armful,	2,	35,	SOLD_PAWN | SOLD_REPAIR | SOLD_MARKET,	WE_None,	false,	{PR_ReelRecorder}},
	{"a home computer",	600,	TZ_Armful,	2,	45,	SOLD_PAWN | SOLD_REPAIR | SOLD_MARKET,	WE_None,	false,	{PR_HomeComputer, PR_HomeTerminal}},
	{"a synthesiser",	420,	TZ_Armful,	1,	20,	SOLD_PAWN | SOLD_REPAIR,	WE_None,	false,	{PR_Synthesiser}},
	{"a ham radio",	280,	TZ_Armful,	0,	20,	SOLD_REPAIR | SOLD_MARKET,	WE_None,	false,	{PR_HamRadio}},
	{"a sewing machine",	160,	TZ_Armful,	1,	25,	SOLD_PAWN | SOLD_MARKET,	WE_None,	false,	{PR_SewingMachine}},
	{"a fish tank",	200,	TZ_ForTwo,	2,	30,	SOLD_MARKET,	WE_None,	false,	{PR_FishTank}},
	{"a safe",	500,	TZ_ForTwo,	3,	30,	SOLD_PAWN | SOLD_MARKET,	WE_None,	false,	{PR_Safe}},
	{"a rubber ball",	6,	TZ_Pocket,	0,	80,	SOLD_TOYS | SOLD_MARKET,	WE_None,	false,	{0}},
	{"a doll",	16,	TZ_Pocket,	0,	60,	SOLD_TOYS,	WE_None,	false,	{0}},
	{"a clockwork robot",	24,	TZ_Pocket,	0,	65,	SOLD_TOYS,	WE_None,	false,	{0}},
	{"a tin car",	12,	TZ_Pocket,	0,	65,	SOLD_TOYS | SOLD_MARKET,	WE_None,	false,	{0}},
	{"a hand-held game",	55,	TZ_Pocket,	1,	40,	SOLD_TOYS,	WE_None,	false,	{0}},
	{"a glowing bonsai",	2600,	TZ_Vanload,	3,	25,	0,	WE_None,	false,	{PR_GlowingBonsai}},
	{"a column of jellyfish",	5200,	TZ_Vanload,	3,	30,	0,	WE_None,	false,	{PR_JellyfishColumn}},
	{"a case of orchids",	3000,	TZ_Vanload,	3,	25,	0,	WE_None,	false,	{PR_OrchidCase}},
	{"a picture of living moss",	2200,	TZ_ForTwo,	3,	25,	0,	WE_None,	false,	{PR_MossPicture}},
	{"a chrome figure",	3400,	TZ_Vanload,	3,	25,	0,	WE_None,	false,	{PR_ChromeFigure}},
	{"a neon sculpture",	2400,	TZ_Vanload,	3,	30,	0,	WE_None,	false,	{PR_NeonSculpture}},
	{"a set of turning brass rings",	3000,	TZ_Vanload,	3,	25,	0,	WE_None,	false,	{PR_BrassRings}},
	{"a big painting",	6000,	TZ_ForTwo,	3,	35,	0,	WE_None,	false,	{PR_BigPainting}},
	{"an ancient stone head",	7500,	TZ_Vanload,	3,	20,	0,	WE_None,	false,	{PR_StoneHead}},
	{"golden samurai armour",	9000,	TZ_Vanload,	3,	20,	0,	WE_None,	false,	{PR_SamuraiArmour}},
	{"a pair of old swords",	6500,	TZ_ForTwo,	3,	20,	0,	WE_None,	false,	{PR_OldSwords}},
	{"a grand piano",	5500,	TZ_Vanload,	3,	25,	0,	WE_None,	false,	{PR_GrandPiano}},
	{"a crystal chandelier",	4200,	TZ_Vanload,	3,	30,	0,	WE_None,	false,	{PR_CrystalChandelier}},
	{"a brass planetarium",	4800,	TZ_Vanload,	3,	20,	0,	WE_None,	false,	{PR_BrassPlanetarium}},
	{"a jewelled egg",	8000,	TZ_Pocket,	3,	25,	SOLD_PAWN,	WE_None,	false,	{PR_JewelledEgg}},
	{"a gold clock",	2800,	TZ_Pocket,	3,	35,	SOLD_PAWN,	WE_None,	false,	{PR_GoldClock}},
	{"a jade dragon",	3600,	TZ_Pocket,	3,	30,	SOLD_PAWN,	WE_None,	false,	{PR_JadeDragon}},
	{"a porcelain vase",	2000,	TZ_Pocket,	3,	40,	SOLD_PAWN,	WE_None,	false,	{PR_PorcelainVase}},
	{"a silver tea set",	1500,	TZ_Pocket,	3,	40,	SOLD_PAWN,	WE_None,	false,	{PR_SilverTeaSet}},
	{"a meteorite",	4000,	TZ_Pocket,	3,	20,	SOLD_PAWN,	WE_None,	false,	{PR_MeteoriteCase}},
	{"a paper fan",	12,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a lucky cat",	18,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a paper lantern",	22,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a printed shirt",	28,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a book of pictures of the city",	34,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a toy robot",	40,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a pair of tea cups",	52,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a silk scarf",	75,	TZ_Pocket,	0,	0,	0,	WE_None,	true,	{0}},
	{"a length of pipe",	4,	TZ_Pocket,	0,	0,	SOLD_MARKET,	WE_Pipe,	true,	{0}},
	{"a knife",	25,	TZ_Pocket,	0,	0,	SOLD_PAWN | SOLD_MARKET,	WE_Knife,	true,	{0}},
	{"a pistol",	420,	TZ_Pocket,	0,	0,	SOLD_PAWN,	WE_Pistol,	true,	{0}},
	{"a shotgun",	900,	TZ_Armful,	0,	0,	SOLD_PAWN,	WE_Shotgun,	true,	{0}},
	{"an automatic",	2400,	TZ_Armful,	0,	0,	SOLD_PAWN,	WE_Automatic,	true,	{0}},
	{"a smuggled pistol",	350,	TZ_Pocket,	0,	0,	SOLD_CROOKED,	WE_Pistol,	true,	{0}},
	{"a smuggled shotgun",	800,	TZ_Armful,	0,	0,	SOLD_CROOKED,	WE_Shotgun,	true,	{0}},
	{"a smuggled automatic",	2000,	TZ_Armful,	0,	0,	SOLD_CROOKED,	WE_Automatic,	true,	{0}},
};


static_assert(NUM_ROWS(gasValuables) == VA_Num, "There's one row for each EValuable");
static_assert(VA_Num <= VALUABLES_MOST, "An item's state has room for them, and so has a bit for each");


//////////////////////////////////////////////////////////////////////////
//
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
const SValuable* GetValuable(uint8 uiThing) { return (uiThing < VA_Num) ? &gasValuables[uiThing] : NULL; }
bool IsToy(uint8 uiThing) { return (uiThing >= VA_Ball) && (uiThing < VA_Bonsai); }
bool IsOrnament(uint8 uiThing) { return (uiThing >= VA_Bonsai) && (uiThing < VA_PaperFan); }
bool IsKeepsake(uint8 uiThing) { return (uiThing >= VA_PaperFan) && (uiThing < VA_Pipe); }
bool IsSmuggled(uint8 uiThing) { return (uiThing >= VA_SmuggledPistol) && (uiThing < VA_Num); }


//////////////////////////////////////////////////////////////////////////
//
// What something that stands in a home is to whoever lives there, or VALUABLE_NONE for what's only furniture.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindValuableOf(uint16 uiProp)
{
	uint8	uiThing;
	uint8	ui;

	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		for (ui = 0; ui < VALUABLE_PROPS; ui++)
		{
			if ((uiProp != 0) && (gasValuables[uiThing].auiProps[ui] == uiProp))
			{
				return uiThing;
			}
		}
	}
	return VALUABLE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Always the same for one household, or for one person if the thing would be theirs alone.
//
//////////////////////////////////////////////////////////////////////////
bool IsLikedBy(uint8 uiThing, uint16 uiWhose) { return HashMix32((uint32)uiWhose * VALUABLES_MOST + uiThing) % 100 < gasValuables[uiThing].uiLiked; }


//////////////////////////////////////////////////////////////////////////
//
// Which SOLD_... a kind of room is, or 0 if nothing's sold in it that somebody would keep.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetSoldIn(uint8 uiRoom)
{
	switch (uiRoom)
	{
	case RK_PawnShop:	return SOLD_PAWN;
	case RK_RepairShop:	return SOLD_REPAIR;
	case RK_Market:		return SOLD_MARKET;
	case RK_ToyShop:	return SOLD_TOYS;
	default:			return 0;
	}
}

