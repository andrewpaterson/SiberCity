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
#ifndef __PERSON_THINGS_H__
#define __PERSON_THINGS_H__
#include "BaseLib/Chars.h"
#include "ColourPicture.h"


//What's small enough to be carried in front of someone.  A baby is one: it's no person made of parts.
enum EPersonThing
{
	TH_BabyHeld,
	TH_BabyLying,		//Its feet the way it faces.
	TH_Food,			//As it's bought,
	TH_Meal,			//and cooked, on a plate.
	TH_Bag,
	TH_Rubbish,
	TH_Sack,
	TH_Washing,
	TH_Drink,
	TH_Crate,
	TH_HammerUp,		//What people work with, in the hand of whoever's holding it.
	TH_HammerHalf,
	TH_HammerDown,
	TH_Pan,
	TH_PanTossed,
	TH_Board,
	TH_Cloth,
	TH_Parcel,
	TH_Torch,			//A welder's, with their mask up.
	TH_TorchLit,		//With the mask down.  The picture's only of the arc and its sparks, and so are the next two.
	TH_Bottle,
	TH_MedicBag,
	TH_CashBag,
	TH_TorchBright,
	TH_TorchDim,
	TH_TorchReady,		//With the mask down, and not lit yet.
	TH_MaskDown,		//Worn, from the middle of the head.
	TH_MaskUp,
	TH_Ball,			//A playground's.
	TH_FoodBox,			//What meals are brought in.
	TH_ToyBall,			//Toys, in the order of EValuable's.
	TH_Doll,
	TH_ClockworkRobot,
	TH_ToyCar,
	TH_HandheldGame,
	TH_Cue,				//A pool player's, level,
	TH_CueUp,			//and stood on its end.

	TH_Pistol,			//What people are armed with, on a sheet of its own as it's seen from more sides.
	TH_Shotgun,
	TH_Automatic,
	TH_AutomaticLow,	//Pointing at the ground.
	TH_Taser,
	TH_RubberGun,
	TH_Knife,
	TH_Pipe,

	TH_Max,
	TH_None = TH_Max,
	TH_Weapons = TH_Pistol,		//How many are on the things' sheet.
};


//Where somebody's cigarette is, which is drawn over their pose.
enum EPersonSmoke
{
	SK_None,
	SK_AtMouth,
	SK_InHand,
};


#define THING_WIDTH		28		//Of each on the sheet, and where the place it's at is on it.
#define THING_HEIGHT	28
#define THING_X			14
#define THING_Y			18

#define WEAPON_WIDTH	48		//The same of the weapons, from in front and from behind and then TURNED_FACES.
#define WEAPON_HEIGHT	48
#define WEAPON_X		24
#define WEAPON_Y		24
#define WEAPON_FACES	6
#define WEAPON_LINE		255		//How blue what's only its line is, which is drawn where there's somebody behind it.


#define FLASH_WIDTH		96		//The same of what's seen at their muzzles as they fire, in the same order.
#define FLASH_HEIGHT	96
#define FLASH_X			48
#define FLASH_Y			48
#define FLASH_OVER		255		//How blue it is if it's in front of whoever fires.


//Pictures of small things, from Things.png, Weapons.png and Flashes.png in the folder People, which PaintCity makes.  They're seen
//from in front and from behind, as people's parts are.  Without the sheets there are none.
class CPersonThings
{
protected:
	CColourPicture	mcSheet;
	CColourPicture	mcWeapons;
	CColourPicture	mcFlashes;
	bool			mbLoaded;
	bool			mbArmed;
	bool			mbFlashes;

public:
	void	Init(const char* szDirectory, CChars* pszProblems);
	void	Kill(void);

	bool	Get(EPersonThing eThing, uint8 uiFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear);
	bool	GetWeapon(EPersonThing eWeapon, int32 iFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear, bool* pbLine);
	bool	GetFlash(EPersonThing eWeapon, int32 iFace, int32 x, int32 y, ARGB32* psColour, uint8* puiNear, bool* pbOver);
};


bool	IsWeapon(EPersonThing eThing);


#endif // __PERSON_THINGS_H__

