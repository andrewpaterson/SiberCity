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
#include "BaseLib/IntegerHelper.h"
#include "FineKind.h"
#include "PropBoxes.h"
#include "RoomFurnisher.h"


#define HOME(e)				(1 << (e))
#define FURNISH_TRIES		40		//Of the best places for a thing.
#define TALL_THING			6		//Fine cells: as high as hides what's behind it.
#define WALK_BY				3		//Fine cells: a gap wide enough to walk through.
#define WORTH_BY_CHANCE		60


//In the order that they're put.
static const SFurnishing	gasFurnishings[] =
{
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Kitchenette,	FU_Wall,	100,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_SmallFridge,	FU_Beside,	85,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Wardrobe,	FU_Corner,	75,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_KitchenTable,	FU_Middle,	70,	8,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_KitchenChair,	FU_Seat,	100,	8,	2,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_TelevisionCrate,	FU_Wall,	75,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Armchair,	FU_Opposite,	45,	10,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Radio,	FU_Wall,	30,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Bookshelf,	FU_Wall,	30,	9,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_StandingFan,	FU_Corner,	30,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_PotPlant,	FU_Corner,	30,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_MovingBoxes,	FU_Corner,	30,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Bottles,	FU_Corner,	35,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_FloorLamp,	FU_Corner,	40,	0,	1,	0},
	{RK_Studio,	(HOME(HK_HotelRoom)),	PR_Sideboard,	FU_Opposite,	90,	0,	1,	0},
	{RK_Studio,	(HOME(HK_HotelRoom)),	PR_BigTelevision,	FU_Wall,	25,	10,	1,	0},
	{RK_Studio,	(HOME(HK_HotelRoom)),	PR_Wardrobe,	FU_Corner,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_HotelRoom)),	PR_Armchair,	FU_Corner,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_HotelRoom)),	PR_TelephoneTable,	FU_Beside,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_HotelRoom)),	PR_FloorLamp,	FU_Corner,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_Workbench,	FU_Wall,	100,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_CaretakerMonitors,	FU_Wall,	90,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_SteelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_KeyBoard,	FU_Wall,	90,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_Kitchenette,	FU_Wall,	90,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_SmallFridge,	FU_Beside,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_TelevisionCrate,	FU_Wall,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_Cupboard,	FU_Corner,	50,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Kitchenette,	FU_Wall,	90,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_SmallFridge,	FU_Beside,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_KitchenTable,	FU_Middle,	60,	8,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_KitchenChair,	FU_Seat,	100,	8,	2,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Television,	FU_Wall,	80,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Sofa,	FU_Opposite,	50,	9,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Wardrobe,	FU_Corner,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_PotPlant,	FU_Corner,	40,	0,	1,	0},
	{RK_Shack,	0,	PR_HotPlate,	FU_Wall,	95,	0,	1,	0},
	{RK_Shack,	0,	PR_WaterDrum,	FU_Corner,	90,	0,	1,	0},
	{RK_Shack,	0,	PR_BareBulb,	FU_Corner,	85,	0,	1,	0},
	{RK_Shack,	0,	PR_CrateTable,	FU_Middle,	60,	4,	1,	0},
	{RK_Shack,	0,	PR_KitchenStool,	FU_Seat,	100,	4,	2,	0},
	{RK_Shack,	0,	PR_Radio,	FU_Wall,	60,	0,	1,	0},
	{RK_Shack,	0,	PR_TelevisionCrate,	FU_Wall,	30,	5,	1,	0},
	{RK_Shack,	0,	PR_GasBottle,	FU_Corner,	50,	0,	1,	0},
	{RK_Shack,	0,	PR_Bottles,	FU_Corner,	45,	0,	1,	0},
	{RK_Shack,	0,	PR_MovingBoxes,	FU_Corner,	45,	0,	1,	0},
	{RK_Shack,	0,	PR_ClothesRack,	FU_Wall,	25,	6,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_KitchenSink,	FU_Wall,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Cooker,	FU_Beside,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Fridge,	FU_Beside,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_KitchenIsland,	FU_Middle,	70,	16,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_KitchenStool,	FU_Seat,	100,	16,	2,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Sofa,	FU_Wall,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_LowTable,	FU_Before,	90,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_BigTelevision,	FU_Opposite,	85,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_HiFi,	FU_Wall,	80,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_DiningTable,	FU_Middle,	85,	14,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_KitchenChair,	FU_Seat,	100,	14,	4,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Bookshelf,	FU_Wall,	70,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Wardrobe,	FU_Corner,	70,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_HomeTerminal,	FU_Wall,	35,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_BigPlant,	FU_Corner,	80,	0,	2,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_FloorLamp,	FU_Corner,	80,	0,	2,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_DrinksBar,	FU_Wall,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_SunkenSofa,	FU_Middle,	100,	14,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_WallOfScreens,	FU_Wall,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_HomeTerminal,	FU_Wall,	90,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_KitchenSink,	FU_Wall,	90,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_Cooker,	FU_Beside,	90,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_Fridge,	FU_Beside,	90,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_KitchenIsland,	FU_Middle,	80,	20,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_DiningTable,	FU_Middle,	80,	18,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_SteelChair,	FU_Seat,	100,	18,	4,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_HiFi,	FU_Wall,	90,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_Wardrobe,	FU_Corner,	70,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_BigPlant,	FU_Corner,	100,	0,	4,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_FloorLamp,	FU_Corner,	90,	0,	2,	0},
	{RK_Hall,	0,	PR_CoatHooks,	FU_Wall,	90,	0,	1,	0},
	{RK_Hall,	0,	PR_ShoeRack,	FU_Wall,	55,	3,	1,	0},
	{RK_Hall,	0,	PR_TelephoneTable,	FU_Corner,	60,	2,	1,	0},
	{RK_Hall,	0,	PR_PotPlant,	FU_Corner,	20,	3,	1,	0},
	{RK_Living,	0,	PR_Sofa,	FU_Wall,	100,	0,	1,	0},
	{RK_Living,	0,	PR_LowTable,	FU_Before,	80,	7,	1,	0},
	{RK_Living,	0,	PR_Television,	FU_Opposite,	95,	0,	1,	0},
	{RK_Living,	0,	PR_Armchair,	FU_Corner,	75,	7,	1,	0},
	{RK_Living,	0,	PR_Sideboard,	FU_Wall,	60,	8,	1,	0},
	{RK_Living,	0,	PR_Bookshelf,	FU_Wall,	50,	8,	1,	0},
	{RK_Living,	0,	PR_HiFi,	FU_Wall,	35,	9,	1,	0},
	{RK_Living,	0,	PR_DiningTable,	FU_Middle,	45,	14,	1,	0},
	{RK_Living,	0,	PR_KitchenChair,	FU_Seat,	100,	14,	4,	0},
	{RK_Living,	0,	PR_FloorLamp,	FU_Corner,	65,	0,	1,	0},
	{RK_Living,	0,	PR_PotPlant,	FU_Corner,	50,	0,	1,	0},
	{RK_Living,	0,	PR_BigPlant,	FU_Corner,	25,	0,	1,	0},
	{RK_Kitchen,	0,	PR_KitchenSink,	FU_Wall,	100,	0,	1,	0},
	{RK_Kitchen,	0,	PR_Cooker,	FU_Beside,	100,	0,	1,	0},
	{RK_Kitchen,	0,	PR_Fridge,	FU_Beside,	100,	0,	1,	0},
	{RK_Kitchen,	0,	PR_KitchenTable,	FU_Middle,	80,	6,	1,	0},
	{RK_Kitchen,	0,	PR_KitchenChair,	FU_Seat,	100,	6,	4,	0},
	{RK_Kitchen,	0,	PR_KitchenCounter,	FU_Beside,	70,	5,	1,	0},
	{RK_Kitchen,	0,	PR_WashingMachine,	FU_Corner,	45,	5,	1,	0},
	{RK_Kitchen,	0,	PR_Bottles,	FU_Corner,	15,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_KitchenSink,	FU_Wall,	100,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_Cooker,	FU_Beside,	100,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_Fridge,	FU_Beside,	100,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_KitchenTable,	FU_Middle,	100,	5,	1,	0},
	{RK_SharedKitchen,	0,	PR_SteelChair,	FU_Seat,	100,	5,	3,	0},
	{RK_SharedKitchen,	0,	PR_Television,	FU_Wall,	40,	8,	1,	0},
	{RK_SharedKitchen,	0,	PR_Sofa,	FU_Opposite,	40,	10,	1,	0},
	{RK_SharedKitchen,	0,	PR_WashingMachine,	FU_Corner,	50,	6,	1,	0},
	{RK_SharedKitchen,	0,	PR_Bottles,	FU_Corner,	50,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_MovingBoxes,	FU_Corner,	30,	7,	1,	0},
	{RK_SharedKitchen,	0,	PR_ClothesRack,	FU_Wall,	30,	9,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_StudyDesk,	FU_Wall,	90,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_SteelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Wardrobe,	FU_Corner,	75,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Bookshelf,	FU_Wall,	35,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Radio,	FU_Wall,	30,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_ClothesRack,	FU_Wall,	20,	7,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Bottles,	FU_Corner,	25,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Cot,	FU_Wall,	25,	5,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_Wardrobe,	FU_Corner,	90,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_DressingTable,	FU_Wall,	55,	4,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_KitchenStool,	FU_Seat,	100,	4,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_StudyDesk,	FU_Wall,	30,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_KitchenChair,	FU_Seat,	100,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_FloorLamp,	FU_Corner,	40,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_PotPlant,	FU_Corner,	25,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OpenPlan) | HOME(HK_Penthouse)),	PR_Toilet,	FU_Corner,	100,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OpenPlan) | HOME(HK_Penthouse)),	PR_WashBasin,	FU_Wall,	100,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OpenPlan) | HOME(HK_Penthouse)),	PR_Bath,	FU_Corner,	70,	4,	1,	0},
	{RK_Bathroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OpenPlan) | HOME(HK_Penthouse)),	PR_Shower,	FU_Corner,	100,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OpenPlan) | HOME(HK_Penthouse)),	PR_WaterHeater,	FU_Corner,	50,	3,	1,	0},
	{RK_Bathroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OpenPlan) | HOME(HK_Penthouse)),	PR_WashingMachine,	FU_Corner,	35,	4,	1,	0},
	{RK_Bathroom,	(HOME(HK_Studio) | HOME(HK_HotelRoom) | HOME(HK_Caretaker) | HOME(HK_SharedFlat) | HOME(HK_OverShop) | HOME(HK_Shack) | HOME(HK_Pods) | HOME(HK_Dormitory)),	PR_Toilet,	FU_Corner,	100,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_Studio) | HOME(HK_HotelRoom) | HOME(HK_Caretaker) | HOME(HK_SharedFlat) | HOME(HK_OverShop) | HOME(HK_Shack) | HOME(HK_Pods) | HOME(HK_Dormitory)),	PR_Shower,	FU_Corner,	100,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_Studio) | HOME(HK_HotelRoom) | HOME(HK_Caretaker) | HOME(HK_SharedFlat) | HOME(HK_OverShop) | HOME(HK_Shack) | HOME(HK_Pods) | HOME(HK_Dormitory)),	PR_WashBasin,	FU_Wall,	100,	0,	1,	0},
	{RK_Bathroom,	(HOME(HK_Studio) | HOME(HK_HotelRoom) | HOME(HK_Caretaker) | HOME(HK_SharedFlat) | HOME(HK_OverShop) | HOME(HK_Shack) | HOME(HK_Pods) | HOME(HK_Dormitory)),	PR_WaterHeater,	FU_Corner,	40,	3,	1,	0},
	{RK_Bunks,	0,	PR_Lockers,	FU_Wall,	100,	0,	6,	5},
	{RK_Bunks,	0,	PR_SteelChair,	FU_Corner,	40,	8,	1,	0},
	{RK_Bunks,	0,	PR_StandingFan,	FU_Corner,	40,	0,	1,	0},
	{RK_Bunks,	0,	PR_NoticeBoard,	FU_Wall,	40,	0,	1,	0},
	{RK_Pods,	0,	PR_Lockers,	FU_Wall,	70,	6,	1,	0},
	{RK_Pods,	0,	PR_ShoeRack,	FU_Wall,	50,	5,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_FrontDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_SwivelChair,	FU_Corner,	40,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_VendingMachine,	FU_Wall,	100,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_Sofa,	FU_Wall,	80,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_Television,	FU_Opposite,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_LowTable,	FU_Middle,	40,	10,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_ShoeRack,	FU_Wall,	70,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_BigPlant,	FU_Corner,	60,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_LongTable,	FU_Middle,	100,	8,	3,	10},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_KitchenStool,	FU_Seat,	100,	8,	4,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_Television,	FU_Wall,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_NoticeBoard,	FU_Wall,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_KitchenSink,	FU_Wall,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_Cooker,	FU_Beside,	80,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_Fridge,	FU_Beside,	80,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_VendingMachine,	FU_Wall,	60,	0,	1,	0},
	{RK_Common,	(HOME(HK_None)),	PR_Sofa,	FU_Wall,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_None)),	PR_Television,	FU_Opposite,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_None)),	PR_LongTable,	FU_Middle,	80,	9,	1,	0},
	{RK_Common,	(HOME(HK_None)),	PR_KitchenStool,	FU_Seat,	100,	9,	4,	0},
	{RK_Common,	(HOME(HK_None)),	PR_NoticeBoard,	FU_Wall,	70,	0,	1,	0},
	{RK_Common,	(HOME(HK_None)),	PR_VendingMachine,	FU_Wall,	80,	0,	1,	0},
	{RK_Washroom,	0,	PR_RowOfBasins,	FU_Wall,	100,	0,	3,	8},
	{RK_Washroom,	0,	PR_Toilet,	FU_Wall,	100,	0,	6,	3},
	{RK_Washroom,	0,	PR_Shower,	FU_Corner,	100,	0,	6,	4},
	{RK_Washroom,	0,	PR_WashingMachine,	FU_Wall,	60,	7,	2,	0},
	{RK_Washroom,	0,	PR_Lockers,	FU_Wall,	40,	9,	1,	0},
	{RK_Store,	0,	PR_Cupboard,	FU_Wall,	80,	0,	4,	4},
	{RK_Store,	0,	PR_MovingBoxes,	FU_Wall,	90,	0,	4,	3},
	{RK_Store,	0,	PR_WaterHeater,	FU_Corner,	30,	0,	1,	0},
	{RK_Store,	0,	PR_ClothesRack,	FU_Wall,	20,	0,	1,	0},
	{RK_Bins,	0,	PR_StreetBins,	FU_Wall,	100,	0,	3,	3},
	{RK_Bins,	0,	PR_BagPile,	FU_Corner,	60,	4,	1,	0},
	{RK_Boiler,	0,	PR_Boiler,	FU_Corner,	100,	0,	1,	0},
	{RK_Boiler,	0,	PR_WaterHeater,	FU_Wall,	80,	4,	2,	0},
	{RK_Boiler,	0,	PR_GasBottle,	FU_Corner,	40,	0,	1,	0},
	{RK_Boiler,	0,	PR_Workbench,	FU_Wall,	30,	6,	1,	0},
	{RK_Lobby,	0,	PR_Letterboxes,	FU_Wall,	100,	0,	1,	0},
	{RK_Lobby,	0,	PR_NoticeBoard,	FU_Wall,	80,	0,	1,	0},
	{RK_Lobby,	0,	PR_VendingMachine,	FU_Wall,	50,	0,	1,	0},
	{RK_Lobby,	0,	PR_WallTelephone,	FU_Wall,	60,	0,	1,	0},
	{RK_Lobby,	0,	PR_Sofa,	FU_Wall,	35,	8,	1,	0},
	{RK_Lobby,	0,	PR_BigPlant,	FU_Corner,	50,	0,	2,	0},
	{RK_Corridor,	0,	PR_Letterboxes,	FU_Wall,	0,	0,	1,	0},
	{RK_Corridor,	0,	PR_FireHose,	FU_Wall,	90,	4,	6,	24},
	{RK_Corridor,	0,	PR_BigPlant,	FU_Corner,	15,	8,	3,	30},
	{RK_Corridor,	0,	PR_MovingBoxes,	FU_Corner,	25,	8,	4,	30},
	{RK_Corridor,	0,	PR_Bicycles,	FU_Wall,	25,	10,	3,	40},
};


//The beds there are and how many each is for.
struct SBedKind
{
	uint16	uiProp;
	int32	iPlaces;
};


static const SBedKind		gasBeds[] =
{
	{PR_Mattress,		1},
	{PR_SingleBed,		1},
	{PR_DoubleBed,		2},
	{PR_BigBed,			2},
	{PR_BunkBed,		2},
	{PR_SleepingPods,	2},
};


//////////////////////////////////////////////////////////////////////////
//
// How many can sleep in it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetBedPlaces(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < sizeof(gasBeds) / sizeof(SBedKind); ui++)
	{
		if (gasBeds[ui].uiProp == uiProp)
		{
			return gasBeds[ui].iPlaces;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that nobody goes up to.
//
//////////////////////////////////////////////////////////////////////////
static bool IsUsed(uint16 uiProp)
{
	switch (uiProp)
	{
	case PR_FloorLamp:
	case PR_BareBulb:
	case PR_StandingFan:
	case PR_PotPlant:
	case PR_BigPlant:
	case PR_MovingBoxes:
	case PR_Bottles:
	case PR_GasBottle:
	case PR_LowTable:
	case PR_KitchenTable:
	case PR_DiningTable:
	case PR_LongTable:
	case PR_LongTable + 1:
	case PR_CrateTable:
	case PR_StudyDesk:			//Its chair is.
	case PR_HomeTerminal:
	case PR_CaretakerMonitors:
	case PR_WaterHeater:
	case PR_BagPile:
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Used from its front only.  Anything else can be got to from its sides as
// well.
//
//////////////////////////////////////////////////////////////////////////
static bool IsUsedInFront(uint16 uiProp)
{
	if (GetBedPlaces(uiProp) > 0)
	{
		return uiProp == PR_SleepingPods;
	}
	return IsBoxed(uiProp) && (uiProp != PR_KitchenStool) && (uiProp != PR_KitchenChair) && (uiProp != PR_SteelChair);
}


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Init(CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mcFloor.Init(pcGrid, pcRooms);
	mcRandom.Init(1);
	masThings.Init();
	masPlaces.Init();
	muiThings = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Kill(void)
{
	masPlaces.Kill();
	masThings.Kill();
	mcRandom.Kill();
	mcFloor.Kill();
	mpcRooms = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRoomFurnisher::NumThings(void) const { return muiThings; }


//////////////////////////////////////////////////////////////////////////
//
// A home's beds are shared out among the rooms of it that are slept in.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FurnishAll(void)
{
	SCityHome*	psHome;
	uint8		uiKind;
	size		uiHome;
	size		uiRoom;
	int32		iRooms;
	int32		iBeds;
	int32		iPut;
	int32		iAll;
	int32		iPass;

	for (uiHome = 0; uiHome < mpcRooms->NumHomes(); uiHome++)
	{
		//Its rooms are counted, and then they're furnished.
		psHome = mpcRooms->GetHome(uiHome);
		iRooms = 0;
		iAll = 0;
		for (iPass = 0; iPass < 2; iPass++)
		{
			for (uiRoom = psHome->uiFirstRoom; uiRoom < (size)psHome->uiFirstRoom + psHome->uiRooms; uiRoom++)
			{
				uiKind = mpcRooms->GetRoom(uiRoom)->uiKind;
				iBeds = 0;
				if ((uiKind == RK_Bedroom) || (uiKind == RK_Studio) || (uiKind == RK_OpenPlan) || (uiKind == RK_Shack) || (uiKind == RK_Pods) || (uiKind == RK_Bunks))
				{
					iRooms += (iPass == 0) ? 1 : -1;
					iBeds = Greater((psHome->uiBeds - iAll + iRooms) / (iRooms + 1), 1);
				}
				if (iPass == 1)
				{
					Furnish(uiRoom, iBeds, &iPut);
					iAll += iPut;
				}
			}
		}
		psHome->uiBeds = (uint8)iAll;
	}
	for (uiRoom = 0; uiRoom < mpcRooms->NumRooms(); uiRoom++)
	{
		if (mpcRooms->GetRoom(uiRoom)->uiHome == CITY_NONE)
		{
			Furnish(uiRoom, 0, &iPut);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iBeds is how many are to sleep there, and piPut how many can.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Furnish(size uiRoom, int32 iBeds, int32* piPut)
{
	const SFurnishing*	psKind;
	SCityRoom*			psRoom;
	uint8				uiHome;
	bool				bLast;		//What the next goes with was put.
	size				ui;
	size				uiBefore;

	psRoom = mpcRooms->GetRoom(uiRoom);
	*piPut = 0;
	if ((psRoom->uiKind == RK_Core) || (psRoom->uiKind == RK_None) || (psRoom->uiCells == 0))
	{
		return;
	}
	mcRandom.Kill();
	mcRandom.Init(psRoom->uiX * 7919 + psRoom->uiY * 104729 + psRoom->uiStorey * 31 + 5);
	mcFloor.Load(uiRoom);
	masThings.Kill();
	masThings.Init();

	if (iBeds > 0)
	{
		*piPut = PutBeds(iBeds);
	}
	uiHome = GetHomeKind(psRoom);
	bLast = true;
	for (ui = 0; ui < sizeof(gasFurnishings) / sizeof(SFurnishing); ui++)
	{
		psKind = &gasFurnishings[ui];
		if ((psKind->uiRoom != psRoom->uiKind) || ((psKind->uiHomes != 0) && ((psKind->uiHomes & HOME(uiHome)) == 0)) || (((psKind->eHow == FU_Seat) || (psKind->eHow == FU_Before)) && !bLast))
		{
			continue;
		}
		uiBefore = masThings.NumElements();
		PutKind(psKind);
		bLast = masThings.NumElements() > uiBefore;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose it is.  Everybody's is as the homes beside it on its storey are.
//
//////////////////////////////////////////////////////////////////////////
uint8 CRoomFurnisher::GetHomeKind(SCityRoom* psRoom)
{
	SLotRooms*	psLot;
	SCityHome*	psHome;
	size		ui;

	if (psRoom->uiHome != CITY_NONE)
	{
		return mpcRooms->GetHome(psRoom->uiHome)->uiKind;
	}
	psLot = mpcRooms->GetLot(psRoom->uiLot);
	for (ui = 0; ui < psLot->uiHomes; ui++)
	{
		psHome = mpcRooms->GetHome((size)psLot->uiFirstHome + ui);
		if (psHome->uiStorey == psRoom->uiStorey)
		{
			return psHome->uiKind;
		}
	}
	return HK_None;
}


//////////////////////////////////////////////////////////////////////////
//
// As many of it as the room is to have and has room for.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutKind(const SFurnishing* psKind)
{
	int32	iCells;
	int32	iMost;
	int32	i;

	iCells = mcFloor.GetRoom()->uiCells;
	if ((iCells < psKind->uiLeast) || (mcRandom.Next(0, 99) >= psKind->uiChance))
	{
		return;
	}
	iMost = (psKind->uiEach != 0) ? Lesser(Greater(iCells / psKind->uiEach, 1), psKind->uiMost) : psKind->uiMost;
	if (psKind->eHow == FU_Seat)
	{
		PutSeats(psKind->uiProp, iMost);
		return;
	}
	for (i = 0; (i < iMost) && PutOne(psKind->uiProp, psKind->eHow, IsUsed(psKind->uiProp)); i++)
	{
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Returns how many can sleep in them.  Where one won't go a smaller one is
// tried, and there's a mattress on the floor if nothing else.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutBeds(int32 iBeds)
{
	SCityRoom*	psRoom;
	uint16		uiProp;
	uint8		uiHome;
	int32		iPut;
	bool		bMore;

	psRoom = mcFloor.GetRoom();
	uiHome = mpcRooms->GetHome(psRoom->uiHome)->uiKind;
	iPut = 0;
	bMore = true;
	while (bMore && (iPut < iBeds))
	{
		uiProp = PR_SingleBed;
		if (psRoom->uiKind == RK_Pods)
		{
			uiProp = PR_SleepingPods;
		}
		else if (psRoom->uiKind == RK_Bunks)
		{
			uiProp = PR_BunkBed;
		}
		else if (psRoom->uiKind == RK_Shack)
		{
			uiProp = PR_Mattress;
		}
		else if (uiHome == HK_Penthouse)
		{
			uiProp = PR_BigBed;
		}
		else if (iBeds - iPut >= 2)
		{
			uiProp = (iPut == 0) ? PR_DoubleBed : PR_BunkBed;
		}
		else if ((uiHome == HK_HotelRoom) || ((uiHome == HK_Studio) && (mcRandom.Next(0, 99) < 25)))
		{
			uiProp = PR_DoubleBed;
		}
		bMore = PutBed(uiProp) || ((iBeds - iPut >= 2) && PutBed(PR_BunkBed)) || PutBed(PR_SingleBed) || PutBed(PR_Mattress);
		if (bMore)
		{
			//A bed that one has to themselves is only for one.
			iPut += Lesser(GetBedPlaces(masThings.Tail()->uiProp), iBeds - iPut);
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutBed(uint16 uiProp) { return PutOne(uiProp, (uiProp == PR_SleepingPods) ? FU_Beside : FU_Corner, true); }


//////////////////////////////////////////////////////////////////////////
//
// In the best place for it that there's room.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutOne(uint16 uiProp, EFurnishing eHow, bool bUsed)
{
	size	ui;

	FindPlaces(uiProp, eHow);
	for (ui = 0; (ui < masPlaces.NumElements()) && (ui < FURNISH_TRIES); ui++)
	{
		if (TryPlace(uiProp, bUsed, masPlaces.Get(ui)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Up against each side of the last thing in turn, or only the front of one
// that has its back to a wall.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutSeats(uint16 uiProp, int32 iMost)
{
	static const int32	aiAlong[] = {0, -2, 2, -1, 1};
	SFurnished			sAt;
	SFurnishPlace		sPlace;
	SInt32Vec2			sSize;
	bool				bDesk;
	int32				iPut;
	int32				iSide;
	int32				iTurn;
	int32				i;

	sAt = *masThings.Tail();
	bDesk = (sAt.uiProp != PR_KitchenTable) && (sAt.uiProp != PR_DiningTable) && (sAt.uiProp != PR_LongTable) && (sAt.uiProp != PR_CrateTable) && (sAt.uiProp != PR_LongTable + 1);
	iTurn = sAt.uiTurn;
	iPut = 0;
	for (iSide = bDesk ? 2 : 0; (iSide < (bDesk ? 3 : 8)) && (iPut < iMost); iSide++)
	{
		//A seat's back is to the side it's on, and all the sides are gone round twice.
		sAt.uiTurn = (uint8)((iTurn + iSide * 2 + ((((iSide & 2) != 0) && !bDesk) ? 1 : 0)) & 3);
		sPlace.uiTurn = (uint8)((sAt.uiTurn + 2) & 3);
		sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[sPlace.uiTurn];
		for (i = 0; i < 5; i++)
		{
			sPlace.sCorner = GetInFront(&sAt, sSize, 0);
			sPlace.sCorner.Init(sPlace.sCorner.x + (((sAt.uiTurn & 1) == 0) ? aiAlong[i] : 0), sPlace.sCorner.y + (((sAt.uiTurn & 1) != 0) ? aiAlong[i] : 0));
			if (TryPlace(uiProp, true, &sPlace))
			{
				iPut++;
				break;
			}
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
// Where something would be that's in front of a thing, in the middle of its
// front with a gap between.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRoomFurnisher::GetInFront(SFurnished* psThing, SInt32Vec2 sSize, int32 iGap)
{
	SInt32Vec2	sDest;

	sDest.Init(psThing->sCorner.x + (psThing->sSize.x - sSize.x) / 2, psThing->sCorner.y + (psThing->sSize.y - sSize.y) / 2);
	switch (psThing->uiTurn)
	{
	case CS_North:	sDest.y = psThing->sCorner.y + psThing->sSize.y + iGap;		break;
	case CS_East:	sDest.x = psThing->sCorner.x - iGap - sSize.x;				break;
	case CS_South:	sDest.y = psThing->sCorner.y - iGap - sSize.y;				break;
	default:		sDest.x = psThing->sCorner.x + psThing->sSize.x + iGap;		break;
	}
	return sDest;
}


//////////////////////////////////////////////////////////////////////////
//
// Everywhere in the room that it would be as it should, the best first.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindPlaces(uint16 uiProp, EFurnishing eHow)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sCorner;
	int32		iTurn;
	int32		x;
	int32		y;

	masPlaces.Kill();
	masPlaces.Init();
	if (eHow == FU_Before)
	{
		for (iTurn = 0; iTurn < CS_Max; iTurn++)
		{
			sCorner = GetInFront(masThings.Tail(), mpcGrid->GetPropTable()->Get(uiProp)->asSizes[iTurn], WALK_BY);
			AddPlace(sCorner, (uint8)iTurn, (((iTurn ^ masThings.Tail()->uiTurn) & 1) == 0) ? 1 : 0);
		}
		return;
	}
	psRoom = mcFloor.GetRoom();
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			if (!mcFloor.IsInRoom(x, y))
			{
				continue;
			}
			if (eHow == FU_Middle)
			{
				FindMiddlePlaces(uiProp, x, y);
				continue;
			}
			for (iTurn = 0; iTurn < CS_Max; iTurn++)
			{
				FindWallPlaces(uiProp, eHow, x, y, (ECitySide)iTurn);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along a wall of a game cell: at each end of it and in the middle.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindWallPlaces(uint16 uiProp, EFurnishing eHow, int32 x, int32 y, ECitySide eSide)
{
	const SPropShape*	psShape;
	SInt32Vec2			sCorner;
	SInt32Vec2			sSize;
	bool				bUpright;	//The wall goes north and south.
	int32				iIn;
	int32				iFrom;
	int32				iTo;
	int32				i;
	int32				iAlong;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	if (!IsWallAt(x, y, eSide) || (GetThingSize(uiProp, (uint8)eSide).x * GetThingSize(uiProp, (uint8)eSide).y > 1))
	{
		return;
	}
	sSize = psShape->asSizes[eSide];
	bUpright = (eSide == CS_East) || (eSide == CS_West);
	iIn = IsStripFilled(x, y, eSide) ? 1 : 0;
	iFrom = IsStripFilled(x, y, bUpright ? CS_North : CS_West) ? 1 : 0;
	iTo = PATTERN_SIZE - (IsStripFilled(x, y, bUpright ? CS_South : CS_East) ? 1 : 0) - (bUpright ? sSize.y : sSize.x);
	for (i = 0; (i < 3) && (iTo >= iFrom); i++)
	{
		iAlong = (i == 0) ? iFrom : ((i == 1) ? iTo : (iFrom + iTo) / 2);
		if ((i > 0) && (iAlong == iFrom))
		{
			continue;
		}
		switch (eSide)
		{
		case CS_North:	sCorner.Init(iAlong, iIn);								break;
		case CS_East:	sCorner.Init(PATTERN_SIZE - iIn - sSize.x, iAlong);		break;
		case CS_South:	sCorner.Init(iAlong, PATTERN_SIZE - iIn - sSize.y);		break;
		default:		sCorner.Init(iIn, iAlong);								break;
		}
		sCorner.Init(x * PATTERN_SIZE + sCorner.x, y * PATTERN_SIZE + sCorner.y);
		AddPlace(sCorner, (uint8)eSide, GetWorth(uiProp, eHow, sCorner, (uint8)eSide));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearer the middle of the room the better.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindMiddlePlaces(uint16 uiProp, int32 x, int32 y)
{
	const SPropShape*	psShape;
	SCityRoom*			psRoom;
	SInt32Vec2			sCorner;
	int32				iTurn;
	int32				iFar;
	bool				bOne;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	psRoom = mcFloor.GetRoom();
	bOne = GetThingSize(uiProp, 0).x * GetThingSize(uiProp, 0).y == 1;
	iFar = abs((x * 2 + 1) - (psRoom->uiX * 2 + psRoom->uiWidth)) + abs((y * 2 + 1) - (psRoom->uiY * 2 + psRoom->uiDepth));
	for (iTurn = 0; iTurn < CS_Max; iTurn++)
	{
		//More than one game cell of it is where it's made to be.
		sCorner = bOne ? SInt32Vec2((PATTERN_SIZE - psShape->asSizes[iTurn].x) / 2, (PATTERN_SIZE - psShape->asSizes[iTurn].y) / 2) : mpcGrid->GetPropTable()->Get(GetThingPart(uiProp, (uint8)iTurn, 0, 0))->asHomes[iTurn];
		sCorner.Init(x * PATTERN_SIZE + sCorner.x, y * PATTERN_SIZE + sCorner.y);
		AddPlace(sCorner, (uint8)iTurn, mcRandom.Next(0, WORTH_BY_CHANCE - 1) - iFar * 20);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's tall is best on the sides away from whoever's looking.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetWorth(uint16 uiProp, EFurnishing eHow, SInt32Vec2 sCorner, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SFurnished*			psLast;
	SInt32Vec2			sSize;
	SInt32Vec2			sEnd;
	bool				bNear;
	bool				bTall;
	int32				iWorth;
	int32				iGap;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	sSize = psShape->asSizes[uiTurn];
	bNear = (uiTurn == CS_East) || (uiTurn == CS_South);
	bTall = psShape->iHeight + psShape->iHomeHeight - PROP_FOOT > TALL_THING;
	iWorth = mcRandom.Next(0, WORTH_BY_CHANCE - 1) - (bNear ? (bTall ? 70 : 25) : 0);

	//In a corner there's something at one end of it.
	sEnd.Init(sCorner.x + (((uiTurn & 1) == 0) ? -1 : 0), sCorner.y + (((uiTurn & 1) != 0) ? -1 : 0));
	bNear = !mcFloor.IsFree(sEnd);
	sEnd.Init(sCorner.x + (((uiTurn & 1) == 0) ? sSize.x : 0), sCorner.y + (((uiTurn & 1) != 0) ? sSize.y : 0));
	iWorth += (bNear || !mcFloor.IsFree(sEnd)) ? ((eHow == FU_Corner) ? 80 : 20) : 0;
	if (masThings.IsEmpty() || ((eHow != FU_Beside) && (eHow != FU_Opposite)))
	{
		return iWorth;
	}
	psLast = masThings.Tail();
	if ((eHow == FU_Beside) && (psLast->uiTurn == uiTurn))
	{
		iGap = ((uiTurn & 1) == 0) ? Greater(sCorner.x - psLast->sCorner.x - psLast->sSize.x, psLast->sCorner.x - sCorner.x - sSize.x) : Greater(sCorner.y - psLast->sCorner.y - psLast->sSize.y, psLast->sCorner.y - sCorner.y - sSize.y);
		iWorth += (iGap < PATTERN_SIZE) ? 120 - iGap * 10 : 0;
	}
	else if ((eHow == FU_Opposite) && (((psLast->uiTurn + 2) & 3) == uiTurn))
	{
		iGap = ((uiTurn & 1) == 0) ? abs(sCorner.x * 2 + sSize.x - psLast->sCorner.x * 2 - psLast->sSize.x) : abs(sCorner.y * 2 + sSize.y - psLast->sCorner.y * 2 - psLast->sSize.y);
		iWorth += 140 - iGap * 4;
	}
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::AddPlace(SInt32Vec2 sCorner, uint8 uiTurn, int32 iWorth)
{
	SFurnishPlace	sPlace;
	size			ui;

	sPlace.sCorner = sCorner;
	sPlace.uiTurn = uiTurn;
	sPlace.iWorth = iWorth;
	for (ui = 0; (ui < masPlaces.NumElements()) && (masPlaces.Get(ui)->iWorth >= iWorth); ui++)
	{
	}
	if (ui == masPlaces.NumElements())
	{
		masPlaces.Add(&sPlace);
	}
	else if (ui < FURNISH_TRIES)
	{
		masPlaces.InsertAt(&sPlace, ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts it there if there's room and everything can still be got to.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::TryPlace(uint16 uiProp, bool bUsed, SFurnishPlace* psPlace)
{
	SFurnished	asParts[4];
	SFurnished*	psPart;
	SInt32Vec2	sSize;
	SInt32Vec2	sHome;
	SInt32Vec3	sFine;
	SInt32Vec2	sCell;
	bool		bFits;
	int32		iParts;
	int32		i;

	sSize = GetThingSize(uiProp, psPlace->uiTurn);
	iParts = Lesser(sSize.x * sSize.y, 4);
	bFits = true;
	for (i = 0; i < iParts; i++)
	{
		psPart = &asParts[i];
		psPart->uiProp = (iParts > 1) ? GetThingPart(uiProp, psPlace->uiTurn, i % sSize.x, i / sSize.x) : uiProp;
		psPart->uiTurn = psPlace->uiTurn;
		psPart->bUsed = bUsed;
		psPart->sSize = mpcGrid->GetPropTable()->Get(psPart->uiProp)->asSizes[psPlace->uiTurn];
		psPart->sCorner = psPlace->sCorner;
		if (iParts > 1)
		{
			sHome = mpcGrid->GetPropTable()->Get(psPart->uiProp)->asHomes[psPlace->uiTurn];
			psPart->sCorner.Init(((psPlace->sCorner.x >> PATTERN_SHIFT) + i % sSize.x) * PATTERN_SIZE + sHome.x, ((psPlace->sCorner.y >> PATTERN_SHIFT) + i / sSize.x) * PATTERN_SIZE + sHome.y);
		}
		bFits = bFits && CanFit(psPart);
	}
	if (!bFits)
	{
		return false;
	}

	for (i = 0; i < iParts; i++)
	{
		Mark(&asParts[i], true);
		masThings.Add(&asParts[i]);
	}
	if (!IsAllReached())
	{
		for (i = iParts - 1; i >= 0; i--)
		{
			Mark(&asParts[i], false);
			masThings.RemoveTail();
		}
		return false;
	}
	for (i = 0; i < iParts; i++)
	{
		psPart = &asParts[i];
		sCell.Init(psPart->sCorner.x >> PATTERN_SHIFT, psPart->sCorner.y >> PATTERN_SHIFT);
		sFine.Init(psPart->sCorner.x & (PATTERN_SIZE - 1), psPart->sCorner.y & (PATTERN_SIZE - 1), mpcGrid->GetPropTable()->Get(psPart->uiProp)->iHomeHeight);
		mpcGrid->AddProp(sCell.x, sCell.y, mpcGrid->GetGroundLevel(sCell.x, sCell.y) + mcFloor.GetRoom()->uiStorey * LEVELS_IN_STOREY, sFine, psPart->uiProp, psPart->uiTurn);
		muiThings++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::Mark(SFurnished* psThing, bool bThere) { mcFloor.Put(psThing->uiProp, psThing->uiTurn, psThing->sCorner, bThere); }


//////////////////////////////////////////////////////////////////////////
//
// All in one game cell of the room and with nothing in the way.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::CanFit(SFurnished* psThing)
{
	int32	x;
	int32	y;

	x = psThing->sCorner.x >> PATTERN_SHIFT;
	y = psThing->sCorner.y >> PATTERN_SHIFT;
	return ((psThing->sCorner.x + psThing->sSize.x - 1) >> PATTERN_SHIFT == x) && ((psThing->sCorner.y + psThing->sSize.y - 1) >> PATTERN_SHIFT == y) && mcFloor.IsInRoom(x, y) &&
		mcFloor.CanPut(psThing->uiProp, psThing->uiTurn, psThing->sCorner);
}


//////////////////////////////////////////////////////////////////////////
//
// Every door from the first of them, and every thing that's used.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsAllReached(void)
{
	SInt32Vec2	sFrom;
	SCityRoom*	psRoom;
	size		ui;

	psRoom = mcFloor.GetRoom();
	if (mcFloor.NumDoors() > 0)
	{
		sFrom = mcFloor.GetDoor(0);
	}
	else
	{
		sFrom.Init(psRoom->uiX * PATTERN_SIZE + psRoom->uiWidth * PATTERN_SIZE / 2, psRoom->uiY * PATTERN_SIZE + psRoom->uiDepth * PATTERN_SIZE / 2);
		if (!mcFloor.FindStand(sFrom, &sFrom))
		{
			return false;
		}
	}
	mcFloor.Reach(sFrom);
	for (ui = 0; ui < mcFloor.NumDoors(); ui++)
	{
		if (!mcFloor.IsReached(mcFloor.GetDoor(ui)))
		{
			return false;
		}
	}
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		if (masThings.Get(ui)->bUsed && !IsThingReached(masThings.Get(ui)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can stand right up against it, on a side it's used from.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsThingReached(SFurnished* psThing)
{
	SFurnished	sThing;
	SInt32Vec2	sPlace;
	int32		iSide;
	int32		iAlong;
	int32		iHalf;

	sThing = *psThing;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((iSide == 2) || ((iSide != 0) && IsUsedInFront(psThing->uiProp)))
		{
			continue;	//Its back.
		}
		sThing.uiTurn = (uint8)((psThing->uiTurn + iSide) & 3);
		iHalf = (((sThing.uiTurn & 1) == 0) ? sThing.sSize.x : sThing.sSize.y) / 2;
		for (iAlong = -iHalf; iAlong <= iHalf; iAlong++)
		{
			sPlace = GetInFront(&sThing, SInt32Vec2(1, 1), 1);
			sPlace.Init(sPlace.x + (((sThing.uiTurn & 1) == 0) ? iAlong : 0), sPlace.y + (((sThing.uiTurn & 1) != 0) ? iAlong : 0));
			if (mcFloor.IsReached(sPlace))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a whole wall is on a side of a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsWallAt(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(eSide);
	return IsStripFilled(x, y, eSide) || (!mcFloor.IsInRoom(x + sStep.x, y + sStep.y) && (mpcRooms->GetWall(x, y, mcFloor.GetRoom()->uiStorey, eSide) == ROOM_WALL_WHOLE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a wall without a door is in the game cell itself, along a side.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsStripFilled(int32 x, int32 y, ECitySide eSide)
{
	STurnedPattern	sPattern;
	uint16			uiKind;
	int32			iX;
	int32			iY;

	sPattern = mpcGrid->GetPattern(x, y, mpcGrid->GetGroundLevel(x, y) + mcFloor.GetRoom()->uiStorey * LEVELS_IN_STOREY);
	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
	uiKind = GetTurnedKind(mpcGrid->GetPatterns()->Get(sPattern.uiPattern), sPattern.uiTurn, iX, iY, PATTERN_SIZE - 2);
	return (uiKind != FK_Air) && (uiKind != FK_InsideDoor) && (uiKind != FK_Door) && (uiKind != FK_SteelDoor) && (uiKind != FK_RevolvingDoor);
}

