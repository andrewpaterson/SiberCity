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
#ifndef __VALUABLES_H__
#define __VALUABLES_H__
#include "ProceduralLib/PersonWorld.h"


//What people in a city own beside their clothes, their food and what's built in: the state of an item that's a PIT_Valuable.
enum EValuable
{
	VA_Watch,
	VA_Jewellery,
	VA_Camera,
	VA_CassettePlayer,
	VA_ToolBox,
	VA_Radio,
	VA_Television,
	VA_BigTelevision,
	VA_RecordPlayer,
	VA_TapeRecorder,
	VA_Computer,
	VA_Synthesiser,
	VA_HamRadio,
	VA_SewingMachine,
	VA_FishTank,
	VA_Safe,
	VA_Ball,			//The first toy.  They're for homes with a child.
	VA_Doll,
	VA_ClockworkRobot,
	VA_ToyCar,
	VA_HandheldGame,	//A row of lights to chase, and a beep.
	VA_Bonsai,			//The first ornament.  They're for the rich.
	VA_Jellyfish,
	VA_Orchids,
	VA_MossPicture,
	VA_ChromeFigure,
	VA_NeonSculpture,
	VA_BrassRings,
	VA_Painting,
	VA_StoneHead,
	VA_SamuraiArmour,
	VA_Swords,
	VA_Piano,
	VA_Chandelier,
	VA_Planetarium,
	VA_JewelledEgg,
	VA_GoldClock,
	VA_JadeDragon,
	VA_Vase,
	VA_TeaSet,
	VA_Meteorite,
	VA_PaperFan,		//The first keepsake.  Any shop that sells what people keep has them, for those who visit the city.
	VA_LuckyCat,
	VA_PaperLantern,
	VA_PrintedShirt,
	VA_PictureBook,
	VA_ToyRobot,
	VA_TeaCups,
	VA_SilkScarf,
	VA_Pipe,			//The first weapon.
	VA_Knife,
	VA_Pistol,
	VA_Shotgun,
	VA_Automatic,
	VA_SmuggledPistol,	//Nobody's written down as whoever has one of these.
	VA_SmuggledShotgun,
	VA_SmuggledAutomatic,

	VA_Num,
};


#define VALUABLE_NONE		0xff
#define VALUABLE_PROPS		2

#define SOLD_PAWN			0x01	//Where a thing's sold: at a pawn shop, what others had before,
#define SOLD_REPAIR			0x02	//at a repairer's,
#define SOLD_MARKET			0x04	//in a market hall,
#define SOLD_CROOKED		0x08	//at a pawn shop that buys what was stolen,
#define SOLD_TOYS			0x10	//and in a toy shop.


struct SValuable
{
	const char*	szName;
	uint16		uiWorth;
	uint8		uiSize;						//EThingSize.
	uint8		uiRung;						//Of the ladder of homes, the lowest that it's for.
	uint8		uiLiked;					//How many of 100 households would have one.  None who live here would have a keepsake of it.
	uint8		uiSold;						//SOLD_..., 0 for what's never on a shelf.
	uint8		uiWeapon;					//EWeapon.
	bool		bOwn;						//One person's, who takes it along.  Any other is the whole home's.
	uint16		auiProps[VALUABLE_PROPS];	//What it looks like in a room, 0 if it isn't seen there.
};


const SValuable*	GetValuable(uint8 uiThing);
uint8				FindValuableOf(uint16 uiProp);
bool				IsToy(uint8 uiThing);
bool				IsOrnament(uint8 uiThing);
bool				IsKeepsake(uint8 uiThing);
bool				IsSmuggled(uint8 uiThing);
bool				IsLikedBy(uint8 uiThing, uint16 uiWhose);
uint8				GetSoldIn(uint8 uiRoom);


#endif // __VALUABLES_H__

