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


#define HOME(e)				(1u << (e))
#define FURNISH_TRIES		40		//Of the best places for a thing.
#define TALL_THING			6		//Fine cells: as high as hides what's behind it.
#define BEHIND_COUNTER		3		//Fine cells between one and the wall, for whoever's at it.
#define SEAT_DRAWN_BACK		2		//The same, from a big table.
#define ROW_AISLE			5		//Every one of so many game cells of a row is left to walk through.
#define WALK_BY				3		//Fine cells: a gap wide enough to walk through.
#define KNEE_ROOM			1		//The same, between a booth's bench and its table.
#define WORTH_BY_CHANCE		60
#define WORTH_OF_LINE		300		//Going on with a line, before how far along it is: more than any other wall can be.
#define LINE_GAP_CHANCE		10		//Of 100, that one's left out of a line.
#define ROW_GAP_CHANCE		6		//The same, of a row.
#define PODS_AISLE			2		//Game cells between two rows of pods that face each other.
#define PODS_LOCKERS		16		//Lockers have a place in a room of this many game cells or more, and where a pod won't go in a smaller one.
#define ROW_STRETCH			(ROW_AISLE - 1)	//Game cells of a row between one way through it and the next.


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
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_LaundryBasket,	FU_Corner,	25,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_RubbishBin,	FU_Corner,	45,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_HomeComputer,	FU_Wall,	25,	9,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_KitchenStool,	FU_Seat,	100,	9,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_ReelRecorder,	FU_Wall,	15,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Synthesiser,	FU_Wall,	14,	9,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_HamRadio,	FU_Wall,	10,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_DeadSets,	FU_Corner,	8,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_FloorNeon,	FU_Corner,	18,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_LavaLamp,	FU_Corner,	12,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_GrowShelf,	FU_Wall,	12,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_FoldingScreen,	FU_Wall,	14,	9,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_WeightsBench,	FU_Middle,	8,	12,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_IroningBoard,	FU_Wall,	8,	9,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_Dehumidifier,	FU_Corner,	12,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_ClothesPile,	FU_Corner,	40,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_RugStripes,	FU_Middle,	30,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_RugRound,	FU_Middle,	20,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Studio) | HOME(HK_OverShop)),	PR_FloorCables,	FU_Middle,	15,	0,	1,	0},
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
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_HamRadio,	FU_Wall,	40,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_VacuumCleaner,	FU_Corner,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_FuseCabinet,	FU_Wall,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_CableReel,	FU_Corner,	40,	0,	1,	0},
	{RK_Studio,	(HOME(HK_Caretaker)),	PR_RubberMat,	FU_Middle,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Kitchenette,	FU_Wall,	90,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_SmallFridge,	FU_Beside,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_KitchenTable,	FU_Middle,	60,	8,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_KitchenChair,	FU_Seat,	100,	8,	2,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Television,	FU_Wall,	80,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Sofa,	FU_Opposite,	50,	9,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Wardrobe,	FU_Corner,	70,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_PotPlant,	FU_Corner,	40,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_LaundryBasket,	FU_Corner,	25,	0,	1,	0},
	{RK_Studio,	(HOME(HK_SharedFlat) | HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_RugDiamonds,	FU_Middle,	40,	0,	1,	0},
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
	{RK_Shack,	0,	PR_DripBucket,	FU_Corner,	45,	0,	1,	0},
	{RK_Shack,	0,	PR_HamRadio,	FU_Wall,	15,	5,	1,	0},
	{RK_Shack,	0,	PR_DeadSets,	FU_Corner,	25,	0,	1,	0},
	{RK_Shack,	0,	PR_GrowShelf,	FU_Wall,	15,	5,	1,	0},
	{RK_Shack,	0,	PR_FoldingScreen,	FU_Wall,	14,	6,	1,	0},
	{RK_Shack,	0,	PR_ClothesPile,	FU_Corner,	35,	0,	1,	0},
	{RK_Shack,	0,	PR_RugStripes,	FU_Middle,	30,	0,	1,	0},
	{RK_Shack,	0,	PR_FloorCables,	FU_Middle,	25,	0,	1,	0},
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
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_FishTank,	FU_Wall,	30,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_ReelRecorder,	FU_Wall,	30,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_Synthesiser,	FU_Wall,	25,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_FoldingScreen,	FU_Wall,	25,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_FloorNeon,	FU_Corner,	25,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_PaperLamp,	FU_Corner,	30,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_WeightsBench,	FU_Middle,	20,	18,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_VacuumCleaner,	FU_Corner,	15,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_RubbishBin,	FU_Corner,	45,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_RugDiamonds,	FU_Middle,	60,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_RugRound,	FU_Middle,	40,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_OpenPlan) | HOME(HK_House)),	PR_RobotVacuum,	FU_Middle,	25,	0,	1,	0},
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
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_FishTank,	FU_Wall,	70,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_ReelRecorder,	FU_Wall,	50,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_HomeComputer,	FU_Wall,	40,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_FloorNeon,	FU_Corner,	50,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_LavaLamp,	FU_Corner,	50,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_PaperLamp,	FU_Corner,	40,	0,	2,	20},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_RugDiamonds,	FU_Middle,	80,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_RugRound,	FU_Middle,	60,	0,	1,	0},
	{RK_OpenPlan,	(HOME(HK_Penthouse)),	PR_RobotVacuum,	FU_Middle,	60,	0,	1,	0},
	{RK_Hall,	0,	PR_CoatHooks,	FU_Wall,	90,	0,	1,	0},
	{RK_Hall,	0,	PR_ShoeRack,	FU_Wall,	55,	3,	1,	0},
	{RK_Hall,	0,	PR_TelephoneTable,	FU_Corner,	60,	2,	1,	0},
	{RK_Hall,	0,	PR_PotPlant,	FU_Corner,	20,	3,	1,	0},
	{RK_Hall,	0,	PR_Radiator,	FU_Wall,	25,	3,	1,	0},
	{RK_Hall,	0,	PR_FuseCabinet,	FU_Wall,	15,	0,	1,	0},
	{RK_Hall,	0,	PR_VacuumCleaner,	FU_Corner,	20,	3,	1,	0},
	{RK_Hall,	0,	PR_Pram,	FU_Corner,	10,	4,	1,	0},
	{RK_Hall,	0,	PR_RugDiamonds,	FU_Middle,	35,	0,	1,	0},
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
	{RK_Living,	0,	PR_Radiator,	FU_Wall,	70,	0,	1,	0},
	{RK_Living,	0,	PR_HomeComputer,	FU_Wall,	15,	9,	1,	0},
	{RK_Living,	0,	PR_KitchenStool,	FU_Seat,	100,	9,	1,	0},
	{RK_Living,	0,	PR_FishTank,	FU_Wall,	14,	8,	1,	0},
	{RK_Living,	0,	PR_ReelRecorder,	FU_Wall,	20,	0,	1,	0},
	{RK_Living,	0,	PR_SewingMachine,	FU_Wall,	10,	8,	1,	0},
	{RK_Living,	0,	PR_KitchenStool,	FU_Seat,	100,	8,	1,	0},
	{RK_Living,	0,	PR_IroningBoard,	FU_Wall,	12,	8,	1,	0},
	{RK_Living,	0,	PR_LavaLamp,	FU_Corner,	15,	0,	1,	0},
	{RK_Living,	0,	PR_PaperLamp,	FU_Corner,	20,	0,	1,	0},
	{RK_Living,	0,	PR_FloorNeon,	FU_Corner,	8,	0,	1,	0},
	{RK_Living,	0,	PR_Dehumidifier,	FU_Corner,	12,	0,	1,	0},
	{RK_Living,	0,	PR_VacuumCleaner,	FU_Corner,	6,	0,	1,	0},
	{RK_Living,	0,	PR_WeightsBench,	FU_Middle,	5,	12,	1,	0},
	{RK_Living,	0,	PR_RugStripes,	FU_Middle,	40,	0,	1,	0},
	{RK_Living,	0,	PR_RugDiamonds,	FU_Middle,	35,	0,	1,	0},
	{RK_Living,	0,	PR_RugRound,	FU_Middle,	20,	9,	1,	0},
	{RK_Living,	0,	PR_RobotVacuum,	FU_Middle,	12,	9,	1,	0},
	{RK_Kitchen,	0,	PR_KitchenSink,	FU_Wall,	100,	0,	1,	0},
	{RK_Kitchen,	0,	PR_Cooker,	FU_Beside,	100,	0,	1,	0},
	{RK_Kitchen,	0,	PR_Fridge,	FU_Beside,	100,	0,	1,	0},
	{RK_Kitchen,	0,	PR_KitchenTable,	FU_Middle,	80,	6,	1,	0},
	{RK_Kitchen,	0,	PR_KitchenChair,	FU_Seat,	100,	6,	4,	0},
	{RK_Kitchen,	0,	PR_KitchenCounter,	FU_Beside,	70,	5,	1,	0},
	{RK_Kitchen,	0,	PR_WashingMachine,	FU_Corner,	45,	5,	1,	0},
	{RK_Kitchen,	0,	PR_Bottles,	FU_Corner,	15,	0,	1,	0},
	{RK_Kitchen,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Kitchen,	0,	PR_PipeStack,	FU_Corner,	20,	5,	1,	0},
	{RK_Kitchen,	0,	PR_FuseCabinet,	FU_Wall,	15,	5,	1,	0},
	{RK_Kitchen,	0,	PR_GrowShelf,	FU_Wall,	8,	6,	1,	0},
	{RK_Kitchen,	0,	PR_RubberMat,	FU_Middle,	40,	0,	1,	0},
	{RK_Kitchen,	(HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_HighChair,	FU_Corner,	25,	5,	1,	0},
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
	{RK_SharedKitchen,	0,	PR_RubbishBin,	FU_Corner,	85,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_GrowShelf,	FU_Wall,	20,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_PipeStack,	FU_Corner,	25,	0,	1,	0},
	{RK_SharedKitchen,	0,	PR_RubberMat,	FU_Middle,	45,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_StudyDesk,	FU_Wall,	90,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_SteelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Wardrobe,	FU_Corner,	75,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Bookshelf,	FU_Wall,	35,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Radio,	FU_Wall,	30,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_ClothesRack,	FU_Wall,	20,	7,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Bottles,	FU_Corner,	25,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_Synthesiser,	FU_Wall,	14,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_HomeComputer,	FU_Wall,	12,	7,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_KitchenStool,	FU_Seat,	100,	7,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_FloorNeon,	FU_Corner,	30,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_WeightsBench,	FU_Middle,	15,	7,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_LavaLamp,	FU_Corner,	20,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_LaundryBasket,	FU_Corner,	25,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_ClothesPile,	FU_Corner,	60,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_RugStripes,	FU_Middle,	35,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_SharedFlat)),	PR_FloorCables,	FU_Middle,	12,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Cot,	FU_Wall,	25,	5,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_ToyBox,	FU_Wall,	35,	4,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House)),	PR_Pram,	FU_Corner,	10,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_Wardrobe,	FU_Corner,	90,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_DressingTable,	FU_Wall,	55,	4,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_KitchenStool,	FU_Seat,	100,	4,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_StudyDesk,	FU_Wall,	30,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_KitchenChair,	FU_Seat,	100,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_FloorLamp,	FU_Corner,	40,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_PotPlant,	FU_Corner,	25,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_LaundryBasket,	FU_Corner,	25,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_SewingMachine,	FU_Wall,	10,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_KitchenStool,	FU_Seat,	100,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_FoldingScreen,	FU_Wall,	14,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_IroningBoard,	FU_Wall,	8,	6,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_LavaLamp,	FU_Corner,	15,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_PaperLamp,	FU_Corner,	20,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_Dehumidifier,	FU_Corner,	12,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_ClothesPile,	FU_Corner,	40,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_RugRound,	FU_Middle,	35,	0,	1,	0},
	{RK_Bedroom,	(HOME(HK_FamilyFlat) | HOME(HK_House) | HOME(HK_OverShop) | HOME(HK_Penthouse) | HOME(HK_OpenPlan) | HOME(HK_Studio)),	PR_RugStripes,	FU_Middle,	30,	0,	1,	0},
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
	{RK_Bathroom,	0,	PR_BathroomCabinet,	FU_Wall,	70,	0,	1,	0},
	{RK_Bathroom,	0,	PR_LaundryBasket,	FU_Corner,	40,	0,	1,	0},
	{RK_Bathroom,	0,	PR_PipeStack,	FU_Corner,	20,	3,	1,	0},
	{RK_Bathroom,	0,	PR_DripBucket,	FU_Corner,	8,	0,	1,	0},
	{RK_Bathroom,	0,	PR_RubberMat,	FU_Middle,	35,	0,	1,	0},
	{RK_Bathroom,	0,	PR_FloorDrain,	FU_Middle,	30,	0,	1,	0},
	{RK_Bunks,	0,	PR_Lockers,	FU_Wall,	100,	0,	6,	5},
	{RK_Bunks,	0,	PR_SteelChair,	FU_Corner,	40,	8,	1,	0},
	{RK_Bunks,	0,	PR_StandingFan,	FU_Corner,	40,	0,	1,	0},
	{RK_Bunks,	0,	PR_NoticeBoard,	FU_Wall,	40,	0,	1,	0},
	{RK_Bunks,	0,	PR_Radiator,	FU_Wall,	70,	0,	1,	0},
	{RK_Bunks,	0,	PR_FuseCabinet,	FU_Wall,	30,	0,	1,	0},
	{RK_Bunks,	0,	PR_ClothesPile,	FU_Corner,	60,	0,	2,	10},
	{RK_Pods,	0,	PR_ShoeRack,	FU_ByDoor,	100,	6,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_FrontDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_SwivelChair,	FU_Corner,	40,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_VendingMachine,	FU_Wall,	100,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_Sofa,	FU_Wall,	100,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_Television,	FU_Opposite,	90,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_WaitingBench,	FU_Wall,	100,	0,	4,	6},
	{RK_Common,	(HOME(HK_Pods)),	PR_LongTable,	FU_Middle,	100,	9,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_KitchenStool,	FU_Seat,	100,	9,	4,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_LongTable,	FU_Middle,	100,	18,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_KitchenStool,	FU_Seat,	100,	18,	4,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_ShoeRack,	FU_Wall,	70,	0,	1,	0},
	{RK_Common,	(HOME(HK_Pods)),	PR_BigPlant,	FU_Corner,	60,	0,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_WaitingBench,	FU_Wall,	100,	0,	4,	7},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_LongTable,	FU_Middle,	100,	8,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_KitchenStool,	FU_Seat,	100,	8,	4,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_LongTable,	FU_Middle,	100,	18,	1,	0},
	{RK_Common,	(HOME(HK_Dormitory)),	PR_KitchenStool,	FU_Seat,	100,	18,	4,	0},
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
	{RK_Common,	0,	PR_Radiator,	FU_Wall,	70,	0,	1,	0},
	{RK_Common,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Common,	0,	PR_RugStripes,	FU_Middle,	40,	0,	1,	0},
	{RK_Washroom,	0,	PR_RowOfBasins,	FU_Wall,	100,	0,	3,	8},
	{RK_Washroom,	0,	PR_Toilet,	FU_Wall,	100,	0,	6,	3},
	{RK_Washroom,	0,	PR_Shower,	FU_Corner,	100,	0,	6,	4},
	{RK_Washroom,	0,	PR_WashingMachine,	FU_Wall,	60,	7,	2,	0},
	{RK_Washroom,	0,	PR_Lockers,	FU_Wall,	40,	9,	1,	0},
	{RK_Washroom,	0,	PR_PipeStack,	FU_Corner,	55,	0,	1,	0},
	{RK_Washroom,	0,	PR_LaundryBasket,	FU_Corner,	60,	0,	1,	0},
	{RK_Washroom,	0,	PR_FloorDrain,	FU_Middle,	90,	0,	2,	10},
	{RK_Washroom,	0,	PR_RubberMat,	FU_Middle,	40,	0,	1,	0},
	{RK_Store,	0,	PR_Cupboard,	FU_Wall,	80,	0,	4,	4},
	{RK_Store,	0,	PR_MovingBoxes,	FU_Wall,	90,	0,	4,	3},
	{RK_Store,	0,	PR_WaterHeater,	FU_Corner,	30,	0,	1,	0},
	{RK_Store,	0,	PR_ClothesRack,	FU_Wall,	20,	0,	1,	0},
	{RK_Store,	0,	PR_CableReel,	FU_Corner,	20,	0,	1,	0},
	{RK_Store,	0,	PR_VacuumCleaner,	FU_Corner,	40,	0,	1,	0},
	{RK_Store,	0,	PR_IroningBoard,	FU_Wall,	15,	0,	1,	0},
	{RK_Store,	0,	PR_Dehumidifier,	FU_Corner,	40,	0,	1,	0},
	{RK_Store,	0,	PR_DripBucket,	FU_Corner,	20,	0,	1,	0},
	{RK_Bins,	0,	PR_StreetBins,	FU_Wall,	100,	0,	3,	3},
	{RK_Bins,	0,	PR_BagPile,	FU_Corner,	60,	4,	1,	0},
	{RK_Bins,	0,	PR_PipeStack,	FU_Corner,	60,	0,	1,	0},
	{RK_Bins,	0,	PR_FloorDrain,	FU_Middle,	70,	0,	1,	0},
	{RK_Boiler,	0,	PR_Boiler,	FU_Corner,	100,	0,	1,	0},
	{RK_Boiler,	0,	PR_WaterHeater,	FU_Wall,	80,	4,	2,	0},
	{RK_Boiler,	0,	PR_GasBottle,	FU_Corner,	40,	0,	1,	0},
	{RK_Boiler,	0,	PR_Workbench,	FU_Wall,	30,	6,	1,	0},
	{RK_Boiler,	0,	PR_PipeStack,	FU_Corner,	90,	0,	2,	6},
	{RK_Boiler,	0,	PR_FuseCabinet,	FU_Wall,	70,	0,	1,	0},
	{RK_Boiler,	0,	PR_AirDuct,	FU_Corner,	50,	0,	1,	0},
	{RK_Boiler,	0,	PR_DripBucket,	FU_Corner,	40,	0,	1,	0},
	{RK_Boiler,	0,	PR_FloorGrate,	FU_Middle,	80,	0,	1,	0},
	{RK_Lobby,	0,	PR_Letterboxes,	FU_Wall,	100,	0,	1,	0},
	{RK_Lobby,	0,	PR_NoticeBoard,	FU_Wall,	80,	0,	1,	0},
	{RK_Lobby,	0,	PR_VendingMachine,	FU_Wall,	50,	0,	1,	0},
	{RK_Lobby,	0,	PR_WallTelephone,	FU_Wall,	60,	0,	1,	0},
	{RK_Lobby,	0,	PR_Sofa,	FU_Wall,	35,	8,	1,	0},
	{RK_Lobby,	0,	PR_BigPlant,	FU_Corner,	50,	0,	2,	0},
	{RK_Lobby,	0,	PR_Radiator,	FU_Wall,	40,	0,	1,	0},
	{RK_Lobby,	0,	PR_FuseCabinet,	FU_Wall,	35,	0,	1,	0},
	{RK_Lobby,	0,	PR_Pram,	FU_Corner,	10,	0,	1,	0},
	{RK_Lobby,	0,	PR_RubberMat,	FU_Middle,	60,	0,	1,	0},
	{RK_Corridor,	0,	PR_Letterboxes,	FU_Wall,	0,	0,	1,	0},
	{RK_Corridor,	0,	PR_FireHose,	FU_Wall,	90,	4,	6,	24},
	{RK_Corridor,	0,	PR_BigPlant,	FU_Corner,	15,	8,	3,	30},
	{RK_Corridor,	0,	PR_MovingBoxes,	FU_Corner,	25,	8,	4,	30},
	{RK_Corridor,	0,	PR_Bicycles,	FU_Wall,	25,	10,	3,	40},
	{RK_Corridor,	0,	PR_PipeStack,	FU_Corner,	45,	6,	3,	20},
	{RK_Corridor,	0,	PR_FuseCabinet,	FU_Wall,	45,	6,	2,	30},
	{RK_Corridor,	0,	PR_Radiator,	FU_Wall,	25,	8,	2,	30},
	{RK_Corridor,	0,	PR_FloorDrain,	FU_Middle,	15,	8,	2,	30},
	{RK_Reception,	0,	PR_GuardDesk,	FU_Manned,	100,	0,	1,	0},
	{RK_Reception,	0,	PR_Turnstiles,	FU_Middle,	60,	14,	1,	0},
	{RK_Reception,	0,	PR_FloorBoard,	FU_Wall,	100,	0,	1,	0},
	{RK_Reception,	0,	PR_Sofa,	FU_Wall,	80,	0,	1,	0},
	{RK_Reception,	0,	PR_LowTable,	FU_Before,	60,	0,	1,	0},
	{RK_Reception,	0,	PR_WallTelephone,	FU_Wall,	50,	0,	1,	0},
	{RK_Reception,	0,	PR_WallClock,	FU_Wall,	60,	0,	1,	0},
	{RK_Reception,	0,	PR_BigPlant,	FU_Corner,	90,	0,	3,	8},
	{RK_Reception,	0,	PR_FireHose,	FU_Wall,	70,	0,	2,	24},
	{RK_Reception,	0,	PR_FishTank,	FU_Wall,	40,	0,	1,	0},
	{RK_Reception,	0,	PR_RubbishBin,	FU_Corner,	50,	0,	1,	0},
	{RK_Reception,	0,	PR_Radiator,	FU_Wall,	40,	0,	1,	0},
	{RK_Reception,	0,	PR_RugDiamonds,	FU_Middle,	40,	0,	1,	0},
	{RK_Reception,	0,	PR_RobotVacuum,	FU_Middle,	40,	0,	1,	0},
	{RK_Toilets,	0,	PR_Toilet,	FU_Wall,	100,	0,	4,	3},
	{RK_Toilets,	0,	PR_RowOfBasins,	FU_Wall,	100,	0,	1,	0},
	{RK_Toilets,	0,	PR_PipeStack,	FU_Corner,	30,	0,	1,	0},
	{RK_Toilets,	0,	PR_WasteBin,	FU_Corner,	40,	0,	1,	0},
	{RK_Toilets,	0,	PR_FloorDrain,	FU_Middle,	60,	0,	1,	0},
	{RK_Canteen,	0,	PR_ServingCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Canteen,	0,	PR_TrayRack,	FU_Beside,	90,	0,	1,	0},
	{RK_Canteen,	0,	PR_LongTable,	FU_Middle,	100,	8,	1,	0},
	{RK_Canteen,	0,	PR_KitchenStool,	FU_Seat,	100,	8,	6,	0},
	{RK_Canteen,	0,	PR_LongTable,	FU_Middle,	100,	16,	1,	0},
	{RK_Canteen,	0,	PR_KitchenStool,	FU_Seat,	100,	16,	6,	0},
	{RK_Canteen,	0,	PR_LongTable,	FU_Middle,	100,	24,	1,	0},
	{RK_Canteen,	0,	PR_KitchenStool,	FU_Seat,	100,	24,	6,	0},
	{RK_Canteen,	0,	PR_VendingMachine,	FU_Wall,	100,	0,	2,	12},
	{RK_Canteen,	0,	PR_WallClock,	FU_Wall,	80,	0,	1,	0},
	{RK_Canteen,	0,	PR_BigPlant,	FU_Corner,	50,	0,	1,	0},
	{RK_Canteen,	0,	PR_RubbishBin,	FU_Corner,	90,	0,	2,	14},
	{RK_Canteen,	0,	PR_AirDuct,	FU_Corner,	60,	0,	1,	0},
	{RK_Canteen,	0,	PR_RubberMat,	FU_Middle,	50,	0,	1,	0},
	{RK_Employment,	0,	PR_EmploymentCounter,	FU_Manned,	100,	0,	2,	10},
	{RK_Employment,	0,	PR_JobBoard,	FU_Wall,	100,	0,	2,	10},
	{RK_Employment,	0,	PR_QueueRail,	FU_Middle,	100,	0,	2,	10},
	{RK_Employment,	0,	PR_SteelChair,	FU_Wall,	100,	0,	3,	4},
	{RK_Employment,	0,	PR_WallClock,	FU_Wall,	90,	0,	1,	0},
	{RK_Employment,	0,	PR_NoticeBoard,	FU_Wall,	60,	0,	1,	0},
	{RK_Employment,	0,	PR_PartitionScreen,	FU_Middle,	70,	14,	2,	16},
	{RK_Employment,	0,	PR_WasteBin,	FU_Corner,	80,	0,	1,	0},
	{RK_Employment,	0,	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_PostRoom,	0,	PR_Pigeonholes,	FU_Wall,	100,	0,	2,	8},
	{RK_PostRoom,	0,	PR_SortingTable,	FU_Middle,	100,	0,	1,	0},
	{RK_PostRoom,	0,	PR_TubeStation,	FU_Corner,	85,	0,	1,	0},
	{RK_PostRoom,	0,	PR_PostTrolley,	FU_Wall,	90,	0,	1,	0},
	{RK_PostRoom,	0,	PR_ArchiveBoxes,	FU_Wall,	40,	0,	1,	0},
	{RK_PostRoom,	0,	PR_WasteBin,	FU_Corner,	70,	0,	1,	0},
	{RK_PostRoom,	0,	PR_PartitionScreen,	FU_Wall,	30,	0,	1,	0},
	{RK_Archive,	0,	PR_RollingShelves,	FU_Wall,	100,	0,	4,	4},
	{RK_Archive,	0,	PR_MicroficheReader,	FU_Wall,	85,	0,	1,	0},
	{RK_Archive,	0,	PR_SteelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Archive,	0,	PR_ArchiveBoxes,	FU_Wall,	100,	0,	4,	4},
	{RK_Archive,	0,	PR_Dehumidifier,	FU_Corner,	80,	0,	1,	0},
	{RK_Archive,	0,	PR_DripBucket,	FU_Corner,	20,	0,	1,	0},
	{RK_Office,	0,	PR_OfficeDesk,	FU_Middle,	100,	0,	1,	0},
	{RK_Office,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Office,	0,	PR_TypingDesk,	FU_Middle,	60,	9,	1,	0},
	{RK_Office,	0,	PR_SwivelChair,	FU_Seat,	100,	9,	1,	0},
	{RK_Office,	0,	PR_FilingCabinets,	FU_Wall,	90,	0,	2,	6},
	{RK_Office,	0,	PR_CoatStand,	FU_Corner,	60,	0,	1,	0},
	{RK_Office,	0,	PR_CardIndex,	FU_Wall,	30,	0,	1,	0},
	{RK_Office,	0,	PR_PotPlant,	FU_Corner,	35,	0,	1,	0},
	{RK_Office,	0,	PR_WallClock,	FU_Wall,	25,	0,	1,	0},
	{RK_Office,	0,	PR_WasteBin,	FU_Corner,	75,	0,	1,	0},
	{RK_Office,	0,	PR_Radiator,	FU_Wall,	50,	0,	1,	0},
	{RK_Office,	0,	PR_ReelRecorder,	FU_Wall,	10,	6,	1,	0},
	{RK_Office,	0,	PR_RugDiamonds,	FU_Middle,	20,	0,	1,	0},
	{RK_OpenOffice,	0,	PR_ScreenedDesk,	FU_DeskRows,	100,	0,	30,	0},
	{RK_OpenOffice,	0,	PR_TypingDesk,	FU_DeskRows,	100,	0,	40,	0},
	{RK_OpenOffice,	0,	PR_OfficeDesk,	FU_DeskRows,	100,	0,	80,	0},
	{RK_OpenOffice,	0,	PR_Photocopier,	FU_Wall,	100,	0,	3,	60},
	{RK_OpenOffice,	0,	PR_WaterCooler,	FU_Wall,	100,	0,	2,	60},
	{RK_OpenOffice,	0,	PR_FilingCabinets,	FU_Wall,	100,	0,	8,	14},
	{RK_OpenOffice,	0,	PR_WallClock,	FU_Wall,	90,	0,	2,	70},
	{RK_OpenOffice,	0,	PR_CoatStand,	FU_Corner,	90,	0,	2,	50},
	{RK_OpenOffice,	0,	PR_BigPlant,	FU_Corner,	90,	0,	4,	40},
	{RK_OpenOffice,	0,	PR_PartitionScreen,	FU_Middle,	90,	14,	6,	18},
	{RK_OpenOffice,	0,	PR_WasteBin,	FU_Corner,	100,	0,	6,	20},
	{RK_OpenOffice,	0,	PR_AirDuct,	FU_Corner,	60,	0,	2,	50},
	{RK_OpenOffice,	0,	PR_Radiator,	FU_Wall,	60,	0,	2,	40},
	{RK_OpenOffice,	0,	PR_FloorCables,	FU_Middle,	70,	0,	3,	50},
	{RK_OpenOffice,	0,	PR_RobotVacuum,	FU_Middle,	25,	0,	1,	0},
	{RK_Meeting,	0,	PR_MeetingTable,	FU_Middle,	100,	0,	1,	0},
	{RK_Meeting,	0,	PR_SteelChair,	FU_Seat,	100,	0,	6,	0},
	{RK_Meeting,	0,	PR_ProjectionScreen,	FU_Wall,	90,	0,	1,	0},
	{RK_Meeting,	0,	PR_OverheadProjector,	FU_Corner,	75,	6,	1,	0},
	{RK_Meeting,	0,	PR_PotPlant,	FU_Corner,	40,	0,	1,	0},
	{RK_Meeting,	0,	PR_WasteBin,	FU_Corner,	55,	0,	1,	0},
	{RK_Meeting,	0,	PR_Radiator,	FU_Wall,	40,	0,	1,	0},
	{RK_Terminals,	0,	PR_PoolTerminal,	FU_DeskRows,	100,	0,	92,	0},
	{RK_Terminals,	0,	PR_TimeClock,	FU_Wall,	90,	0,	1,	0},
	{RK_Terminals,	0,	PR_WallClock,	FU_Wall,	100,	0,	2,	70},
	{RK_Terminals,	0,	PR_WaterCooler,	FU_Wall,	80,	0,	1,	0},
	{RK_Terminals,	0,	PR_FilingCabinets,	FU_Wall,	100,	0,	4,	30},
	{RK_Terminals,	0,	PR_PaperBoxes,	FU_Corner,	80,	0,	2,	50},
	{RK_Terminals,	0,	PR_WasteBin,	FU_Corner,	100,	0,	3,	25},
	{RK_Terminals,	0,	PR_CableReel,	FU_Corner,	30,	0,	1,	0},
	{RK_Terminals,	0,	PR_AirDuct,	FU_Corner,	60,	0,	1,	0},
	{RK_Terminals,	0,	PR_FloorCables,	FU_Middle,	90,	0,	3,	30},
	{RK_Supervisor,	0,	PR_SupervisorConsole,	FU_Wall,	100,	0,	1,	0},
	{RK_Supervisor,	0,	PR_HighBackedChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Supervisor,	0,	PR_FilingCabinets,	FU_Wall,	70,	5,	1,	0},
	{RK_Supervisor,	0,	PR_WasteBin,	FU_Corner,	50,	0,	1,	0},
	{RK_Secretary,	0,	PR_SecretaryDesk,	FU_Middle,	100,	0,	1,	0},
	{RK_Secretary,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Secretary,	0,	PR_FilingCabinets,	FU_Wall,	90,	0,	1,	0},
	{RK_Secretary,	0,	PR_Sofa,	FU_Wall,	60,	7,	1,	0},
	{RK_Secretary,	0,	PR_CoatStand,	FU_Corner,	60,	0,	1,	0},
	{RK_Secretary,	0,	PR_PotPlant,	FU_Corner,	60,	0,	1,	0},
	{RK_Secretary,	0,	PR_WasteBin,	FU_Corner,	60,	0,	1,	0},
	{RK_Secretary,	0,	PR_FishTank,	FU_Wall,	20,	0,	1,	0},
	{RK_Secretary,	0,	PR_RugRound,	FU_Middle,	25,	0,	1,	0},
	{RK_Manager,	0,	PR_ManagerDesk,	FU_Middle,	100,	0,	1,	0},
	{RK_Manager,	0,	PR_HighBackedChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Manager,	0,	PR_SteelChair,	FU_Across,	100,	0,	2,	0},
	{RK_Manager,	0,	PR_DrinksCabinet,	FU_Wall,	80,	0,	1,	0},
	{RK_Manager,	0,	PR_Sofa,	FU_Wall,	70,	8,	1,	0},
	{RK_Manager,	0,	PR_HomeTerminal,	FU_Wall,	60,	10,	1,	0},
	{RK_Manager,	0,	PR_SwivelChair,	FU_Seat,	100,	10,	1,	0},
	{RK_Manager,	0,	PR_Bookshelf,	FU_Wall,	50,	0,	1,	0},
	{RK_Manager,	0,	PR_Safe,	FU_Corner,	30,	0,	1,	0},
	{RK_Manager,	0,	PR_BigPlant,	FU_Corner,	80,	0,	2,	8},
	{RK_Manager,	0,	PR_FishTank,	FU_Wall,	45,	0,	1,	0},
	{RK_Manager,	0,	PR_WasteBin,	FU_Corner,	60,	0,	1,	0},
	{RK_Manager,	0,	PR_ReelRecorder,	FU_Wall,	25,	0,	1,	0},
	{RK_Manager,	0,	PR_LavaLamp,	FU_Corner,	15,	0,	1,	0},
	{RK_Manager,	0,	PR_RugDiamonds,	FU_Middle,	65,	0,	1,	0},
	{RK_Boardroom,	0,	PR_BoardTable,	FU_Middle,	100,	0,	1,	0},
	{RK_Boardroom,	0,	PR_HighBackedChair,	FU_Seat,	100,	0,	8,	0},
	{RK_Boardroom,	0,	PR_ProjectionScreen,	FU_Wall,	100,	0,	1,	0},
	{RK_Boardroom,	0,	PR_DrinksCabinet,	FU_Wall,	90,	0,	1,	0},
	{RK_Boardroom,	0,	PR_OverheadProjector,	FU_Corner,	50,	0,	1,	0},
	{RK_Boardroom,	0,	PR_BigPlant,	FU_Corner,	90,	0,	2,	10},
	{RK_Boardroom,	0,	PR_FishTank,	FU_Wall,	40,	0,	1,	0},
	{RK_Boardroom,	0,	PR_RobotVacuum,	FU_Middle,	30,	0,	1,	0},
	{RK_Machines,	0,	PR_Mainframe,	FU_Rows,	100,	0,	32,	0},
	{RK_Machines,	0,	PR_TapeDrive,	FU_Rows,	100,	0,	42,	0},
	{RK_Machines,	0,	PR_DiskDrives,	FU_Rows,	100,	0,	55,	0},
	{RK_Machines,	0,	PR_Chiller,	FU_Wall,	100,	0,	6,	35},
	{RK_Machines,	0,	PR_FireGas,	FU_Wall,	100,	0,	3,	60},
	{RK_Machines,	0,	PR_LiftedFloor,	FU_Middle,	80,	0,	2,	70},
	{RK_Machines,	0,	PR_PaperBoxes,	FU_Corner,	60,	0,	2,	60},
	{RK_Machines,	0,	PR_AirDuct,	FU_Corner,	90,	0,	2,	60},
	{RK_Machines,	0,	PR_FloorCables,	FU_Middle,	80,	0,	3,	50},
	{RK_Machines,	0,	PR_FloorGrate,	FU_Middle,	60,	0,	2,	60},
	{RK_Tapes,	0,	PR_TapeRack,	FU_Wall,	100,	0,	6,	2},
	{RK_Tapes,	0,	PR_PostTrolley,	FU_Wall,	50,	0,	1,	0},
	{RK_Tapes,	0,	PR_Dehumidifier,	FU_Corner,	80,	0,	1,	0},
	{RK_Printers,	0,	PR_LinePrinter,	FU_Wall,	100,	0,	4,	3},
	{RK_Printers,	0,	PR_CardReader,	FU_Wall,	70,	0,	1,	0},
	{RK_Printers,	0,	PR_PaperBoxes,	FU_Corner,	100,	0,	2,	4},
	{RK_Printers,	0,	PR_WasteBin,	FU_Corner,	90,	0,	1,	0},
	{RK_Operators,	0,	PR_OperatorsConsole,	FU_Wall,	100,	0,	1,	0},
	{RK_Operators,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Operators,	0,	PR_Teletype,	FU_Wall,	85,	0,	1,	0},
	{RK_Operators,	0,	PR_SteelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Operators,	0,	PR_CardReader,	FU_Wall,	60,	0,	1,	0},
	{RK_Operators,	0,	PR_WallTelephone,	FU_Wall,	80,	0,	1,	0},
	{RK_Operators,	0,	PR_WallClock,	FU_Wall,	80,	0,	1,	0},
	{RK_Operators,	0,	PR_Oscilloscope,	FU_Wall,	40,	0,	1,	0},
	{RK_Operators,	0,	PR_WasteBin,	FU_Corner,	50,	0,	1,	0},
	{RK_Operators,	0,	PR_FloorCables,	FU_Middle,	80,	0,	1,	0},
	{RK_Exchange,	0,	PR_SwitchRack,	FU_Rows,	100,	0,	55,	0},
	{RK_Exchange,	0,	PR_CableFrame,	FU_Rows,	100,	0,	60,	0},
	{RK_Exchange,	0,	PR_Switchboard,	FU_Wall,	100,	0,	1,	0},
	{RK_Exchange,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Exchange,	0,	PR_Switchboard,	FU_Beside,	100,	0,	1,	0},
	{RK_Exchange,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Exchange,	0,	PR_Switchboard,	FU_Beside,	100,	40,	1,	0},
	{RK_Exchange,	0,	PR_SwivelChair,	FU_Seat,	100,	40,	1,	0},
	{RK_Exchange,	0,	PR_TestDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_Exchange,	0,	PR_SteelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Exchange,	0,	PR_Chiller,	FU_Wall,	90,	0,	2,	50},
	{RK_Exchange,	0,	PR_WallClock,	FU_Wall,	80,	0,	1,	0},
	{RK_Exchange,	0,	PR_CableReel,	FU_Corner,	80,	0,	2,	40},
	{RK_Exchange,	0,	PR_Oscilloscope,	FU_Wall,	70,	0,	1,	0},
	{RK_Exchange,	0,	PR_AirDuct,	FU_Corner,	70,	0,	1,	0},
	{RK_Exchange,	0,	PR_FloorCables,	FU_Middle,	90,	0,	3,	30},
	{RK_Agency,	0,	PR_ManagerDesk,	FU_Middle,	100,	0,	1,	0},
	{RK_Agency,	0,	PR_HighBackedChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Agency,	0,	PR_KitchenChair,	FU_Across,	100,	0,	2,	0},
	{RK_Agency,	0,	PR_Safe,	FU_Corner,	90,	0,	1,	0},
	{RK_Agency,	0,	PR_FilingCabinets,	FU_Wall,	90,	0,	1,	0},
	{RK_Agency,	0,	PR_CardIndex,	FU_Wall,	40,	0,	1,	0},
	{RK_Agency,	0,	PR_CoatStand,	FU_Corner,	60,	0,	1,	0},
	{RK_Agency,	0,	PR_StandingFan,	FU_Corner,	50,	0,	1,	0},
	{RK_Agency,	0,	PR_Bottles,	FU_Corner,	50,	0,	1,	0},
	{RK_Agency,	0,	PR_PotPlant,	FU_Corner,	30,	0,	1,	0},
	{RK_Agency,	0,	PR_WasteBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Agency,	0,	PR_ReelRecorder,	FU_Wall,	35,	0,	1,	0},
	{RK_Agency,	0,	PR_HamRadio,	FU_Wall,	30,	7,	1,	0},
	{RK_Agency,	0,	PR_SteelChair,	FU_Seat,	100,	7,	1,	0},
	{RK_Agency,	0,	PR_FloorNeon,	FU_Corner,	20,	0,	1,	0},
	{RK_Agency,	0,	PR_RugDiamonds,	FU_Middle,	30,	0,	1,	0},
	{RK_Agency,	0,	PR_FloorCables,	FU_Middle,	30,	0,	1,	0},
	{RK_Squat,	0,	PR_HotPlate,	FU_Wall,	100,	0,	2,	60},
	{RK_Squat,	0,	PR_WaterDrum,	FU_Corner,	100,	0,	1,	0},
	{RK_Squat,	0,	PR_TappedCables,	FU_Wall,	100,	0,	1,	0},
	{RK_Squat,	0,	PR_FireDrum,	FU_Middle,	95,	0,	1,	0},
	{RK_Squat,	0,	PR_CrateTable,	FU_Middle,	100,	0,	1,	0},
	{RK_Squat,	0,	PR_KitchenStool,	FU_Seat,	100,	0,	3,	0},
	{RK_Squat,	0,	PR_LeftDesk,	FU_Middle,	100,	0,	5,	25},
	{RK_Squat,	0,	PR_OfficeDesk,	FU_Middle,	90,	0,	2,	40},
	{RK_Squat,	0,	PR_FilingCabinets,	FU_Wall,	80,	0,	3,	40},
	{RK_Squat,	0,	PR_ClothesRack,	FU_Wall,	70,	0,	1,	0},
	{RK_Squat,	0,	PR_Radio,	FU_Wall,	50,	0,	1,	0},
	{RK_Squat,	0,	PR_MovingBoxes,	FU_Corner,	90,	0,	4,	25},
	{RK_Squat,	0,	PR_Bottles,	FU_Corner,	90,	0,	3,	30},
	{RK_Squat,	0,	PR_DripBucket,	FU_Corner,	90,	0,	3,	25},
	{RK_Squat,	0,	PR_GrowShelf,	FU_Wall,	80,	0,	2,	40},
	{RK_Squat,	0,	PR_DeadSets,	FU_Corner,	60,	0,	2,	40},
	{RK_Squat,	0,	PR_HamRadio,	FU_Wall,	50,	0,	1,	0},
	{RK_Squat,	0,	PR_KitchenStool,	FU_Seat,	100,	0,	1,	0},
	{RK_Squat,	0,	PR_FoldingScreen,	FU_Middle,	80,	0,	3,	30},
	{RK_Squat,	0,	PR_PipeStack,	FU_Corner,	80,	0,	2,	40},
	{RK_Squat,	0,	PR_FuseCabinet,	FU_Wall,	40,	0,	1,	0},
	{RK_Squat,	0,	PR_ClothesPile,	FU_Corner,	90,	0,	4,	25},
	{RK_Squat,	0,	PR_RugStripes,	FU_Middle,	70,	0,	2,	40},
	{RK_Squat,	0,	PR_FloorCables,	FU_Middle,	90,	0,	3,	30},
	{RK_Passage,	0,	PR_Letterboxes,	FU_Wall,	100,	0,	1,	0},
	{RK_Passage,	0,	PR_VendingMachine,	FU_Wall,	100,	0,	4,	14},
	{RK_Passage,	0,	PR_WaitingBench,	FU_Wall,	90,	8,	3,	18},
	{RK_Passage,	0,	PR_WallTelephone,	FU_Wall,	90,	0,	2,	24},
	{RK_Passage,	0,	PR_StreetBins,	FU_Wall,	70,	10,	2,	24},
	{RK_Passage,	0,	PR_NoticeBoard,	FU_Wall,	70,	0,	1,	0},
	{RK_Passage,	0,	PR_FireHose,	FU_Wall,	80,	0,	2,	30},
	{RK_Passage,	0,	PR_PipeStack,	FU_Corner,	60,	0,	2,	30},
	{RK_Passage,	0,	PR_FuseCabinet,	FU_Wall,	50,	0,	1,	0},
	{RK_Passage,	0,	PR_FloorNeon,	FU_Corner,	40,	8,	1,	0},
	{RK_Passage,	0,	PR_FloorGrate,	FU_Middle,	80,	0,	3,	18},
	{RK_Passage,	0,	PR_FloorDrain,	FU_Middle,	40,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_NoodleCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_BarStool,	FU_Seat,	100,	0,	2,	0},
	{RK_NoodleBar,	0,	PR_NoodleCounter,	FU_Manned,	100,	24,	1,	0},
	{RK_NoodleBar,	0,	PR_BarStool,	FU_Seat,	100,	24,	2,	0},
	{RK_NoodleBar,	0,	PR_MenuBoard,	FU_Wall,	100,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_LongTable,	FU_Middle,	100,	18,	1,	0},
	{RK_NoodleBar,	0,	PR_BarStool,	FU_Seat,	100,	18,	6,	0},
	{RK_NoodleBar,	0,	PR_DrinksFridge,	FU_Wall,	90,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_Television,	FU_Wall,	70,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_StreetBins,	FU_Wall,	60,	14,	1,	0},
	{RK_NoodleBar,	0,	PR_RubbishBin,	FU_Corner,	55,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_FishTank,	FU_Wall,	40,	10,	1,	0},
	{RK_NoodleBar,	0,	PR_PaperLamp,	FU_Corner,	50,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_FloorNeon,	FU_Corner,	40,	0,	1,	0},
	{RK_NoodleBar,	0,	PR_RubberMat,	FU_Middle,	50,	0,	1,	0},
	{RK_Galley,	0,	PR_WokRange,	FU_Wall,	100,	0,	2,	8},
	{RK_Galley,	0,	PR_KitchenSink,	FU_Wall,	100,	0,	1,	0},
	{RK_Galley,	0,	PR_StockPots,	FU_Wall,	100,	0,	2,	5},
	{RK_Galley,	0,	PR_Fridge,	FU_Corner,	100,	0,	1,	0},
	{RK_Galley,	0,	PR_StockCrates,	FU_Corner,	80,	6,	1,	0},
	{RK_Galley,	0,	PR_GasBottle,	FU_Corner,	60,	0,	1,	0},
	{RK_Galley,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Galley,	0,	PR_AirDuct,	FU_Corner,	80,	0,	1,	0},
	{RK_Galley,	0,	PR_PipeStack,	FU_Corner,	40,	0,	1,	0},
	{RK_Galley,	0,	PR_RubberMat,	FU_Middle,	70,	0,	1,	0},
	{RK_Galley,	0,	PR_FloorDrain,	FU_Middle,	60,	0,	1,	0},
	{RK_Bar,	0,	PR_BarCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Bar,	0,	PR_BarStool,	FU_Seat,	100,	0,	2,	0},
	{RK_Bar,	0,	PR_BottleShelves,	FU_Wall,	100,	0,	2,	20},
	{RK_Bar,	0,	PR_BoothBench,	FU_Wall,	100,	0,	1,	0},
	{RK_Bar,	0,	PR_BoothTable,	FU_Before,	100,	0,	1,	0},
	{RK_Bar,	0,	PR_BarCounter,	FU_Manned,	100,	30,	1,	0},
	{RK_Bar,	0,	PR_BarStool,	FU_Seat,	100,	30,	2,	0},
	{RK_Bar,	0,	PR_PoolTable,	FU_Middle,	75,	26,	1,	0},
	{RK_Bar,	0,	PR_BoothBench,	FU_Wall,	100,	20,	1,	0},
	{RK_Bar,	0,	PR_BoothTable,	FU_Before,	100,	20,	1,	0},
	{RK_Bar,	0,	PR_Jukebox,	FU_Wall,	95,	0,	1,	0},
	{RK_Bar,	0,	PR_BoothBench,	FU_Wall,	100,	32,	1,	0},
	{RK_Bar,	0,	PR_BoothTable,	FU_Before,	100,	32,	1,	0},
	{RK_Bar,	0,	PR_BoothBench,	FU_Wall,	100,	44,	1,	0},
	{RK_Bar,	0,	PR_BoothTable,	FU_Before,	100,	44,	1,	0},
	{RK_Bar,	0,	PR_Television,	FU_Wall,	50,	0,	1,	0},
	{RK_Bar,	0,	PR_FloorNeon,	FU_Corner,	65,	0,	1,	0},
	{RK_Bar,	0,	PR_LavaLamp,	FU_Corner,	40,	0,	1,	0},
	{RK_Bar,	0,	PR_FuseCabinet,	FU_Wall,	30,	0,	1,	0},
	{RK_Bar,	0,	PR_Synthesiser,	FU_Wall,	25,	20,	1,	0},
	{RK_Bar,	0,	PR_FloorGrate,	FU_Middle,	30,	0,	1,	0},
	{RK_Bar,	0,	PR_RugStripes,	FU_Middle,	30,	0,	1,	0},
	{RK_CardRoom,	0,	PR_CardTable,	FU_Middle,	100,	0,	1,	0},
	{RK_CardRoom,	0,	PR_SteelChair,	FU_Seat,	100,	0,	4,	0},
	{RK_CardRoom,	0,	PR_CardTable,	FU_Middle,	100,	20,	1,	0},
	{RK_CardRoom,	0,	PR_SteelChair,	FU_Seat,	100,	20,	4,	0},
	{RK_CardRoom,	0,	PR_Safe,	FU_Corner,	100,	0,	1,	0},
	{RK_CardRoom,	0,	PR_StockCrates,	FU_Wall,	70,	6,	1,	0},
	{RK_CardRoom,	0,	PR_Bottles,	FU_Corner,	80,	0,	1,	0},
	{RK_CardRoom,	0,	PR_FloorLamp,	FU_Corner,	60,	0,	1,	0},
	{RK_CardRoom,	0,	PR_RugDiamonds,	FU_Middle,	60,	0,	1,	0},
	{RK_CardRoom,	0,	PR_DripBucket,	FU_Corner,	20,	0,	1,	0},
	{RK_CornerShop,	0,	PR_TillCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_CornerShop,	0,	PR_GoodsShelves,	FU_Rows,	100,	9,	92,	0},
	{RK_CornerShop,	0,	PR_GoodsShelves,	FU_Wall,	100,	0,	2,	12},
	{RK_CornerShop,	0,	PR_ColdCabinet,	FU_Wall,	100,	0,	3,	14},
	{RK_CornerShop,	0,	PR_MagazineRack,	FU_Wall,	100,	0,	1,	0},
	{RK_CornerShop,	0,	PR_DrinksFridge,	FU_Wall,	80,	0,	2,	16},
	{RK_CornerShop,	0,	PR_Television,	FU_Wall,	30,	0,	1,	0},
	{RK_CornerShop,	0,	PR_ShopBaskets,	FU_Corner,	90,	0,	1,	0},
	{RK_CornerShop,	0,	PR_SaleBin,	FU_Middle,	75,	10,	2,	14},
	{RK_CornerShop,	0,	PR_RubberMat,	FU_Middle,	60,	0,	1,	0},
	{RK_Stockroom,	0,	PR_StockCrates,	FU_Wall,	100,	0,	6,	3},
	{RK_Stockroom,	0,	PR_MovingBoxes,	FU_Wall,	90,	0,	3,	5},
	{RK_Stockroom,	0,	PR_Cupboard,	FU_Wall,	60,	0,	1,	0},
	{RK_Stockroom,	0,	PR_GoodsShelves,	FU_Wall,	50,	10,	1,	0},
	{RK_Stockroom,	0,	PR_Safe,	FU_Corner,	25,	0,	1,	0},
	{RK_Stockroom,	0,	PR_PipeStack,	FU_Corner,	35,	0,	1,	0},
	{RK_Stockroom,	0,	PR_FuseCabinet,	FU_Wall,	35,	0,	1,	0},
	{RK_Stockroom,	0,	PR_DeadSets,	FU_Corner,	20,	0,	1,	0},
	{RK_Stockroom,	0,	PR_CableReel,	FU_Corner,	15,	0,	1,	0},
	{RK_Stockroom,	0,	PR_DripBucket,	FU_Corner,	25,	0,	1,	0},
	{RK_Stockroom,	0,	PR_Mannequin,	FU_Corner,	15,	0,	1,	0},
	{RK_PawnShop,	0,	PR_BarredCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_PawnShop,	0,	PR_GlassCase,	FU_Middle,	100,	9,	4,	9},
	{RK_PawnShop,	0,	PR_ShelfOfSets,	FU_Wall,	100,	0,	4,	6},
	{RK_PawnShop,	0,	PR_Safe,	FU_Corner,	90,	0,	1,	0},
	{RK_PawnShop,	0,	PR_WallClock,	FU_Wall,	70,	0,	1,	0},
	{RK_PawnShop,	0,	PR_StackedSets,	FU_Wall,	60,	12,	1,	0},
	{RK_PawnShop,	0,	PR_SaleBin,	FU_Middle,	50,	10,	1,	0},
	{RK_PawnShop,	0,	PR_DeadSets,	FU_Corner,	60,	0,	1,	0},
	{RK_PawnShop,	0,	PR_Mannequin,	FU_Corner,	40,	0,	1,	0},
	{RK_PawnShop,	0,	PR_ReelRecorder,	FU_Wall,	60,	0,	1,	0},
	{RK_PawnShop,	0,	PR_Synthesiser,	FU_Wall,	40,	0,	1,	0},
	{RK_PawnShop,	0,	PR_RugStripes,	FU_Middle,	40,	0,	1,	0},
	{RK_RepairShop,	0,	PR_RepairBench,	FU_Wall,	100,	0,	1,	0},
	{RK_RepairShop,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_RepairShop,	0,	PR_TillCounter,	FU_Manned,	100,	13,	1,	0},
	{RK_RepairShop,	0,	PR_PartsDrawers,	FU_Wall,	100,	0,	3,	8},
	{RK_RepairShop,	0,	PR_RepairBench,	FU_Wall,	90,	20,	1,	0},
	{RK_RepairShop,	0,	PR_SwivelChair,	FU_Seat,	100,	20,	1,	0},
	{RK_RepairShop,	0,	PR_StackedSets,	FU_Wall,	100,	0,	4,	7},
	{RK_RepairShop,	0,	PR_ShelfOfSets,	FU_Wall,	70,	10,	2,	16},
	{RK_RepairShop,	0,	PR_StackedSets,	FU_Middle,	60,	24,	2,	20},
	{RK_RepairShop,	0,	PR_Oscilloscope,	FU_Wall,	95,	0,	2,	12},
	{RK_RepairShop,	0,	PR_HomeComputer,	FU_Wall,	60,	12,	1,	0},
	{RK_RepairShop,	0,	PR_SwivelChair,	FU_Seat,	100,	12,	1,	0},
	{RK_RepairShop,	0,	PR_DeadSets,	FU_Corner,	80,	0,	2,	10},
	{RK_RepairShop,	0,	PR_CableReel,	FU_Corner,	50,	0,	1,	0},
	{RK_RepairShop,	0,	PR_FuseCabinet,	FU_Wall,	40,	0,	1,	0},
	{RK_RepairShop,	0,	PR_FloorCables,	FU_Middle,	80,	0,	1,	0},
	{RK_RepairShop,	0,	PR_RubberMat,	FU_Middle,	50,	0,	1,	0},
	{RK_Laundrette,	0,	PR_CoinWashers,	FU_Wall,	100,	0,	5,	5},
	{RK_Laundrette,	0,	PR_CoinDryers,	FU_Wall,	100,	0,	4,	8},
	{RK_Laundrette,	0,	PR_SoapMachine,	FU_Wall,	100,	0,	1,	0},
	{RK_Laundrette,	0,	PR_FoldingTable,	FU_Middle,	100,	10,	2,	24},
	{RK_Laundrette,	0,	PR_WaitingBench,	FU_Wall,	100,	0,	3,	14},
	{RK_Laundrette,	0,	PR_ChangeMachine,	FU_Wall,	80,	0,	1,	0},
	{RK_Laundrette,	0,	PR_Television,	FU_Wall,	50,	0,	1,	0},
	{RK_Laundrette,	0,	PR_LaundryBasket,	FU_Corner,	95,	0,	3,	10},
	{RK_Laundrette,	0,	PR_IroningBoard,	FU_Wall,	65,	0,	1,	0},
	{RK_Laundrette,	0,	PR_PipeStack,	FU_Corner,	60,	0,	1,	0},
	{RK_Laundrette,	0,	PR_RubberMat,	FU_Middle,	50,	0,	1,	0},
	{RK_Laundrette,	0,	PR_FloorDrain,	FU_Middle,	70,	0,	1,	0},
	{RK_Changing,	0,	PR_TillCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Changing,	0,	PR_Lockers,	FU_Wall,	100,	0,	7,	5},
	{RK_Changing,	0,	PR_WaitingBench,	FU_Wall,	100,	0,	4,	9},
	{RK_Changing,	0,	PR_RowOfBasins,	FU_Wall,	80,	14,	2,	20},
	{RK_Changing,	0,	PR_VendingMachine,	FU_Wall,	70,	0,	1,	0},
	{RK_Changing,	0,	PR_BathroomCabinet,	FU_Wall,	60,	0,	1,	0},
	{RK_Changing,	0,	PR_LaundryBasket,	FU_Corner,	70,	0,	1,	0},
	{RK_Changing,	0,	PR_RubberMat,	FU_Middle,	60,	0,	2,	14},
	{RK_Baths,	0,	PR_BathPool,	FU_Middle,	100,	0,	3,	16},
	{RK_Baths,	0,	PR_ShowerRow,	FU_Wall,	100,	0,	4,	8},
	{RK_Baths,	0,	PR_SaunaCabin,	FU_Corner,	90,	14,	1,	0},
	{RK_Baths,	0,	PR_WaitingBench,	FU_Wall,	80,	12,	2,	16},
	{RK_Baths,	0,	PR_PipeStack,	FU_Corner,	70,	0,	2,	20},
	{RK_Baths,	0,	PR_PaperLamp,	FU_Corner,	60,	0,	2,	20},
	{RK_Baths,	0,	PR_Dehumidifier,	FU_Corner,	50,	0,	1,	0},
	{RK_Baths,	0,	PR_RubberMat,	FU_Middle,	70,	0,	3,	12},
	{RK_Baths,	0,	PR_FloorDrain,	FU_Middle,	90,	0,	2,	20},
	{RK_Barber,	0,	PR_BarberMirror,	FU_Wall,	100,	0,	1,	0},
	{RK_Barber,	0,	PR_BarberChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Barber,	0,	PR_BarberMirror,	FU_Wall,	100,	10,	1,	0},
	{RK_Barber,	0,	PR_BarberChair,	FU_Seat,	100,	10,	1,	0},
	{RK_Barber,	0,	PR_BarberMirror,	FU_Wall,	100,	16,	1,	0},
	{RK_Barber,	0,	PR_BarberChair,	FU_Seat,	100,	16,	1,	0},
	{RK_Barber,	0,	PR_BarberMirror,	FU_Wall,	100,	24,	1,	0},
	{RK_Barber,	0,	PR_BarberChair,	FU_Seat,	100,	24,	1,	0},
	{RK_Barber,	0,	PR_WaitingBench,	FU_Wall,	100,	0,	1,	0},
	{RK_Barber,	0,	PR_MagazineRack,	FU_Wall,	60,	0,	1,	0},
	{RK_Barber,	0,	PR_Television,	FU_Wall,	50,	0,	1,	0},
	{RK_Barber,	0,	PR_FloorNeon,	FU_Corner,	45,	0,	1,	0},
	{RK_Barber,	0,	PR_RubbishBin,	FU_Corner,	60,	0,	1,	0},
	{RK_Barber,	0,	PR_BathroomCabinet,	FU_Wall,	30,	0,	1,	0},
	{RK_Barber,	0,	PR_RubberMat,	FU_Middle,	50,	0,	1,	0},
	{RK_Games,	0,	PR_ChangeMachine,	FU_Wall,	100,	0,	1,	0},
	{RK_Games,	0,	PR_GameCabinet,	FU_Rows,	100,	30,	45,	0},
	{RK_Games,	0,	PR_Pinball,	FU_Wall,	100,	0,	5,	8},
	{RK_Games,	0,	PR_GameCabinet,	FU_Wall,	100,	0,	14,	3},
	{RK_Games,	0,	PR_TableGame,	FU_Middle,	100,	14,	1,	0},
	{RK_Games,	0,	PR_BarStool,	FU_Seat,	100,	14,	2,	0},
	{RK_Games,	0,	PR_TableGame,	FU_Middle,	100,	34,	1,	0},
	{RK_Games,	0,	PR_BarStool,	FU_Seat,	100,	34,	2,	0},
	{RK_Games,	0,	PR_VendingMachine,	FU_Wall,	80,	0,	1,	0},
	{RK_Games,	0,	PR_FloorNeon,	FU_Corner,	65,	0,	1,	0},
	{RK_Games,	0,	PR_AirDuct,	FU_Corner,	40,	0,	1,	0},
	{RK_Games,	0,	PR_RubbishBin,	FU_Corner,	50,	0,	1,	0},
	{RK_Games,	0,	PR_FloorCables,	FU_Middle,	60,	0,	2,	20},
	{RK_Club,	0,	PR_DeckBooth,	FU_Manned,	100,	0,	1,	0},
	{RK_Club,	0,	PR_SpeakerStack,	FU_Beside,	100,	0,	1,	0},
	{RK_Club,	0,	PR_SpeakerStack,	FU_Corner,	100,	0,	3,	24},
	{RK_Club,	0,	PR_BarCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Club,	0,	PR_BarStool,	FU_Seat,	100,	0,	2,	0},
	{RK_Club,	0,	PR_BottleShelves,	FU_Wall,	100,	0,	1,	0},
	{RK_Club,	0,	PR_LightTower,	FU_Corner,	100,	0,	4,	20},
	{RK_Club,	0,	PR_CoatCounter,	FU_Manned,	90,	44,	1,	0},
	{RK_Club,	0,	PR_BoothBench,	FU_Wall,	100,	30,	1,	0},
	{RK_Club,	0,	PR_BoothTable,	FU_Before,	100,	30,	1,	0},
	{RK_Club,	0,	PR_BoothBench,	FU_Wall,	100,	44,	1,	0},
	{RK_Club,	0,	PR_BoothTable,	FU_Before,	100,	44,	1,	0},
	{RK_Club,	0,	PR_BoothBench,	FU_Wall,	100,	60,	2,	0},
	{RK_Club,	0,	PR_Synthesiser,	FU_Wall,	85,	0,	1,	0},
	{RK_Club,	0,	PR_FloorNeon,	FU_Corner,	95,	0,	2,	30},
	{RK_Club,	0,	PR_AirDuct,	FU_Corner,	70,	0,	1,	0},
	{RK_Club,	0,	PR_FuseCabinet,	FU_Wall,	60,	0,	1,	0},
	{RK_Club,	0,	PR_FloorCables,	FU_Middle,	70,	0,	2,	30},
	{RK_Karaoke,	0,	PR_TillCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Karaoke,	0,	PR_WaitingBench,	FU_Wall,	100,	0,	1,	0},
	{RK_Karaoke,	0,	PR_DrinksFridge,	FU_Wall,	100,	0,	1,	0},
	{RK_Karaoke,	0,	PR_Jukebox,	FU_Wall,	60,	0,	1,	0},
	{RK_Karaoke,	0,	PR_MenuBoard,	FU_Wall,	80,	0,	1,	0},
	{RK_Karaoke,	0,	PR_FloorNeon,	FU_Corner,	80,	0,	1,	0},
	{RK_Karaoke,	0,	PR_RubbishBin,	FU_Corner,	60,	0,	1,	0},
	{RK_Karaoke,	0,	PR_ReelRecorder,	FU_Wall,	60,	0,	1,	0},
	{RK_Karaoke,	0,	PR_RugStripes,	FU_Middle,	40,	0,	1,	0},
	{RK_Booth,	0,	PR_BoothBench,	FU_Wall,	100,	0,	1,	0},
	{RK_Booth,	0,	PR_SongTable,	FU_Before,	100,	0,	1,	0},
	{RK_Booth,	0,	PR_KaraokeScreen,	FU_Opposite,	100,	0,	1,	0},
	{RK_Booth,	0,	PR_BoothBench,	FU_Corner,	100,	7,	1,	0},
	{RK_Booth,	0,	PR_PaperLamp,	FU_Corner,	35,	0,	1,	0},
	{RK_Booth,	0,	PR_LavaLamp,	FU_Corner,	35,	0,	1,	0},
	{RK_Clinic,	0,	PR_TillCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Clinic,	0,	PR_WaitingBench,	FU_Wall,	100,	0,	4,	5},
	{RK_Clinic,	0,	PR_WallClock,	FU_Wall,	90,	0,	1,	0},
	{RK_Clinic,	0,	PR_NoticeBoard,	FU_Wall,	80,	0,	1,	0},
	{RK_Clinic,	0,	PR_WaterCooler,	FU_Corner,	80,	0,	1,	0},
	{RK_Clinic,	0,	PR_VendingMachine,	FU_Wall,	40,	8,	1,	0},
	{RK_Clinic,	0,	PR_Wheelchair,	FU_Corner,	75,	0,	1,	0},
	{RK_Clinic,	0,	PR_WeighingScales,	FU_Corner,	40,	0,	1,	0},
	{RK_Clinic,	0,	PR_FishTank,	FU_Wall,	40,	0,	1,	0},
	{RK_Clinic,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Clinic,	0,	PR_Radiator,	FU_Wall,	70,	0,	1,	0},
	{RK_Surgery,	0,	PR_SurgicalChair,	FU_Middle,	100,	0,	1,	0},
	{RK_Surgery,	0,	PR_InstrumentCabinet,	FU_Wall,	100,	0,	3,	6},
	{RK_Surgery,	0,	PR_TreatmentCouch,	FU_Wall,	100,	6,	2,	12},
	{RK_Surgery,	0,	PR_PatientMonitor,	FU_Beside,	100,	6,	1,	0},
	{RK_Surgery,	0,	PR_WashBasin,	FU_Wall,	100,	0,	1,	0},
	{RK_Surgery,	0,	PR_ArmLamp,	FU_Corner,	100,	6,	1,	0},
	{RK_Surgery,	0,	PR_PrivacyCurtain,	FU_Wall,	75,	5,	1,	0},
	{RK_Surgery,	0,	PR_WeighingScales,	FU_Corner,	75,	0,	1,	0},
	{RK_Surgery,	0,	PR_Wheelchair,	FU_Corner,	40,	0,	1,	0},
	{RK_Surgery,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Surgery,	0,	PR_FloorDrain,	FU_Middle,	40,	0,	1,	0},
	{RK_Pharmacy,	0,	PR_PharmacyCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Pharmacy,	0,	PR_MedicineDrawers,	FU_Wall,	100,	0,	4,	6},
	{RK_Pharmacy,	0,	PR_GoodsShelves,	FU_Rows,	100,	14,	55,	0},
	{RK_Pharmacy,	0,	PR_WaitingBench,	FU_Wall,	70,	9,	1,	0},
	{RK_Pharmacy,	0,	PR_DrinksFridge,	FU_Wall,	50,	0,	1,	0},
	{RK_Pharmacy,	0,	PR_WallClock,	FU_Wall,	60,	0,	1,	0},
	{RK_Pharmacy,	0,	PR_ShopBaskets,	FU_Corner,	70,	0,	1,	0},
	{RK_Pharmacy,	0,	PR_WeighingScales,	FU_Corner,	60,	0,	1,	0},
	{RK_Pharmacy,	0,	PR_RubberMat,	FU_Middle,	40,	0,	1,	0},
	{RK_Market,	0,	PR_FishStall,	FU_Middle,	100,	0,	3,	50},
	{RK_Market,	0,	PR_HallStall,	FU_Rows,	100,	0,	42,	0},
	{RK_Market,	0,	PR_HallPartsStall,	FU_Rows,	100,	0,	38,	0},
	{RK_Market,	0,	PR_MarketElectronics,	FU_Rows,	100,	0,	40,	0},
	{RK_Market,	0,	PR_NoodleCounter,	FU_Manned,	100,	0,	1,	0},
	{RK_Market,	0,	PR_BarStool,	FU_Seat,	100,	0,	2,	0},
	{RK_Market,	0,	PR_NoodleCounter,	FU_Manned,	100,	60,	1,	0},
	{RK_Market,	0,	PR_BarStool,	FU_Seat,	100,	60,	2,	0},
	{RK_Market,	0,	PR_DrinksFridge,	FU_Wall,	100,	0,	2,	60},
	{RK_Market,	0,	PR_StockCrates,	FU_Corner,	100,	0,	5,	30},
	{RK_Market,	0,	PR_VendingMachine,	FU_Wall,	100,	0,	2,	70},
	{RK_Market,	0,	PR_StreetBins,	FU_Wall,	100,	0,	2,	60},
	{RK_Market,	0,	PR_SaleBin,	FU_Middle,	95,	0,	3,	30},
	{RK_Market,	0,	PR_ShopBaskets,	FU_Corner,	70,	0,	2,	50},
	{RK_Market,	0,	PR_Mannequin,	FU_Corner,	70,	0,	2,	40},
	{RK_Market,	0,	PR_FuseCabinet,	FU_Wall,	90,	0,	2,	60},
	{RK_Market,	0,	PR_PipeStack,	FU_Corner,	70,	0,	2,	50},
	{RK_Market,	0,	PR_FloorDrain,	FU_Middle,	90,	0,	3,	40},
	{RK_Market,	0,	PR_FloorGrate,	FU_Middle,	60,	0,	2,	60},
	{RK_FactoryFloor,	0,	PR_TimeClock,	FU_Wall,	100,	0,	1,	0},
	{RK_FactoryFloor,	0,	PR_StampingPress,	FU_Middle,	100,	0,	6,	70},
	{RK_FactoryFloor,	0,	PR_Furnace,	FU_Corner,	80,	60,	2,	150},
	{RK_FactoryFloor,	0,	PR_Conveyor,	FU_Rows,	100,	0,	62,	0},
	{RK_FactoryFloor,	0,	PR_RobotArm,	FU_Rows,	100,	0,	60,	0},
	{RK_FactoryFloor,	0,	PR_AssemblyBench,	FU_Rows,	100,	0,	60,	0},
	{RK_FactoryFloor,	0,	PR_ControlCabinet,	FU_Wall,	100,	0,	4,	50},
	{RK_FactoryFloor,	0,	PR_PartsBins,	FU_Wall,	100,	0,	4,	50},
	{RK_FactoryFloor,	0,	PR_ToolBoard,	FU_Wall,	100,	0,	3,	70},
	{RK_FactoryFloor,	0,	PR_WrappedPallet,	FU_Middle,	100,	0,	7,	45},
	{RK_FactoryFloor,	0,	PR_Forklift,	FU_Middle,	80,	90,	2,	180},
	{RK_FactoryFloor,	0,	PR_SteelDrums,	FU_Corner,	100,	0,	4,	70},
	{RK_FactoryFloor,	0,	PR_FireHose,	FU_Wall,	100,	0,	2,	120},
	{RK_FactoryFloor,	0,	PR_PipeStack,	FU_Corner,	100,	0,	4,	60},
	{RK_FactoryFloor,	0,	PR_AirDuct,	FU_Corner,	90,	0,	3,	80},
	{RK_FactoryFloor,	0,	PR_FuseCabinet,	FU_Wall,	100,	0,	3,	70},
	{RK_FactoryFloor,	0,	PR_Radiator,	FU_Wall,	60,	0,	2,	80},
	{RK_FactoryFloor,	0,	PR_FloorGrate,	FU_Middle,	100,	0,	6,	50},
	{RK_FactoryFloor,	0,	PR_FloorDrain,	FU_Middle,	80,	0,	3,	90},
	{RK_Assembly,	0,	PR_AssemblyBench,	FU_DeskRows,	100,	0,	72,	0},
	{RK_Assembly,	0,	PR_Conveyor,	FU_Rows,	100,	0,	60,	0},
	{RK_Assembly,	0,	PR_PartsBins,	FU_Wall,	100,	0,	6,	30},
	{RK_Assembly,	0,	PR_ControlCabinet,	FU_Wall,	100,	0,	2,	80},
	{RK_Assembly,	0,	PR_WallClock,	FU_Wall,	100,	0,	1,	0},
	{RK_Assembly,	0,	PR_ToolBoard,	FU_Wall,	90,	0,	2,	70},
	{RK_Assembly,	0,	PR_WrappedPallet,	FU_Corner,	100,	0,	4,	50},
	{RK_Assembly,	0,	PR_StandingFan,	FU_Corner,	80,	0,	2,	80},
	{RK_Assembly,	0,	PR_Oscilloscope,	FU_Wall,	80,	0,	2,	60},
	{RK_Assembly,	0,	PR_PipeStack,	FU_Corner,	60,	0,	2,	80},
	{RK_Assembly,	0,	PR_AirDuct,	FU_Corner,	60,	0,	1,	0},
	{RK_Assembly,	0,	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_Assembly,	0,	PR_RubberMat,	FU_Middle,	80,	0,	4,	40},
	{RK_Assembly,	0,	PR_FloorCables,	FU_Middle,	60,	0,	2,	60},
	{RK_Foreman,	0,	PR_OfficeDesk,	FU_Middle,	100,	0,	1,	0},
	{RK_Foreman,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Foreman,	0,	PR_TimeClock,	FU_Wall,	100,	0,	1,	0},
	{RK_Foreman,	0,	PR_NoticeBoard,	FU_Wall,	90,	0,	1,	0},
	{RK_Foreman,	0,	PR_FilingCabinets,	FU_Wall,	90,	0,	1,	0},
	{RK_Foreman,	0,	PR_ControlCabinet,	FU_Wall,	60,	8,	1,	0},
	{RK_Foreman,	0,	PR_CoatStand,	FU_Corner,	70,	0,	1,	0},
	{RK_Foreman,	0,	PR_WaterCooler,	FU_Corner,	50,	0,	1,	0},
	{RK_Foreman,	0,	PR_WasteBin,	FU_Corner,	65,	0,	1,	0},
	{RK_Foreman,	0,	PR_Radiator,	FU_Wall,	50,	0,	1,	0},
	{RK_Foreman,	0,	PR_RubberMat,	FU_Middle,	40,	0,	1,	0},
	{RK_Workshop,	0,	PR_Lathe,	FU_Wall,	100,	0,	4,	25},
	{RK_Workshop,	0,	PR_ToolBoard,	FU_Wall,	100,	0,	3,	30},
	{RK_Workshop,	0,	PR_DrillPress,	FU_Beside,	100,	0,	1,	0},
	{RK_Workshop,	0,	PR_Workbench,	FU_Wall,	100,	0,	4,	28},
	{RK_Workshop,	0,	PR_WeldingScreen,	FU_Wall,	80,	0,	2,	60},
	{RK_Workshop,	0,	PR_EngineHoist,	FU_Middle,	70,	0,	2,	50},
	{RK_Workshop,	0,	PR_WeldingBench,	FU_Middle,	90,	0,	5,	26},
	{RK_Workshop,	0,	PR_StampingPress,	FU_Middle,	80,	60,	2,	70},
	{RK_Workshop,	0,	PR_AssemblyBench,	FU_Middle,	100,	45,	5,	35},
	{RK_Workshop,	0,	PR_PartsBins,	FU_Wall,	100,	0,	4,	30},
	{RK_Workshop,	0,	PR_AirCompressor,	FU_Corner,	80,	0,	1,	0},
	{RK_Workshop,	0,	PR_GasBottle,	FU_Corner,	90,	0,	2,	40},
	{RK_Workshop,	0,	PR_SteelDrums,	FU_Corner,	80,	0,	3,	40},
	{RK_Workshop,	0,	PR_Radio,	FU_Wall,	60,	0,	1,	0},
	{RK_Workshop,	0,	PR_FireHose,	FU_Wall,	60,	60,	1,	0},
	{RK_Workshop,	0,	PR_PipeStack,	FU_Corner,	80,	0,	2,	40},
	{RK_Workshop,	0,	PR_FuseCabinet,	FU_Wall,	90,	0,	1,	0},
	{RK_Workshop,	0,	PR_AirDuct,	FU_Corner,	40,	0,	1,	0},
	{RK_Workshop,	0,	PR_Oscilloscope,	FU_Wall,	40,	0,	1,	0},
	{RK_Workshop,	0,	PR_CableReel,	FU_Corner,	50,	0,	1,	0},
	{RK_Workshop,	0,	PR_RubberMat,	FU_Middle,	70,	0,	3,	30},
	{RK_Workshop,	0,	PR_FloorDrain,	FU_Middle,	50,	0,	1,	0},
	{RK_Workshop,	0,	PR_FloorCables,	FU_Middle,	40,	0,	1,	0},
	{RK_LockerRoom,	HOME(HK_Police),	PR_RiotRack,	FU_Wall,	100,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_Lockers,	FU_Wall,	100,	0,	5,	3},
	{RK_LockerRoom,	0,	PR_WashBasin,	FU_Wall,	100,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_WaitingBench,	FU_Middle,	90,	6,	1,	0},
	{RK_LockerRoom,	0,	PR_CoatHooks,	FU_Wall,	80,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_StreetBins,	FU_Corner,	60,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_WeightsBench,	FU_Middle,	60,	6,	1,	0},
	{RK_LockerRoom,	0,	PR_LaundryBasket,	FU_Corner,	50,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_WeighingScales,	FU_Corner,	25,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_RubberMat,	FU_Middle,	60,	0,	1,	0},
	{RK_LockerRoom,	0,	PR_FloorDrain,	FU_Middle,	50,	0,	1,	0},
	{RK_PartsStore,	0,	PR_PartsBins,	FU_Wall,	100,	0,	5,	3},
	{RK_PartsStore,	0,	PR_RollingShelves,	FU_Wall,	90,	0,	2,	7},
	{RK_PartsStore,	0,	PR_StockCrates,	FU_Corner,	100,	0,	2,	7},
	{RK_PartsStore,	0,	PR_SteelDrums,	FU_Corner,	60,	0,	1,	0},
	{RK_PartsStore,	0,	PR_CableReel,	FU_Corner,	55,	0,	1,	0},
	{RK_PartsStore,	0,	PR_FuseCabinet,	FU_Wall,	40,	0,	1,	0},
	{RK_Warehouse,	0,	PR_FloorScales,	FU_Corner,	100,	0,	1,	0},
	{RK_Warehouse,	0,	PR_Forklift,	FU_Middle,	100,	0,	3,	110},
	{RK_Warehouse,	0,	PR_PalletRack,	FU_Rows,	100,	0,	74,	0},
	{RK_Warehouse,	0,	PR_WrappedPallet,	FU_Rows,	100,	0,	55,	0},
	{RK_Warehouse,	0,	PR_WrappedPallet,	FU_Middle,	100,	0,	6,	45},
	{RK_Warehouse,	0,	PR_StockCrates,	FU_Corner,	100,	0,	4,	50},
	{RK_Warehouse,	0,	PR_SteelDrums,	FU_Corner,	90,	0,	3,	70},
	{RK_Warehouse,	0,	PR_FireHose,	FU_Wall,	100,	0,	2,	100},
	{RK_Warehouse,	0,	PR_AirDuct,	FU_Corner,	80,	0,	2,	80},
	{RK_Warehouse,	0,	PR_PipeStack,	FU_Corner,	70,	0,	2,	70},
	{RK_Warehouse,	0,	PR_FuseCabinet,	FU_Wall,	80,	0,	1,	0},
	{RK_Warehouse,	0,	PR_CableReel,	FU_Corner,	50,	0,	1,	0},
	{RK_Warehouse,	0,	PR_DripBucket,	FU_Corner,	60,	0,	2,	70},
	{RK_Dispatch,	0,	PR_DispatchDesk,	FU_Manned,	100,	0,	1,	0},
	{RK_Dispatch,	0,	PR_Pigeonholes,	FU_Wall,	100,	0,	1,	0},
	{RK_Dispatch,	0,	PR_FilingCabinets,	FU_Wall,	90,	0,	1,	0},
	{RK_Dispatch,	0,	PR_NoticeBoard,	FU_Wall,	80,	0,	1,	0},
	{RK_Dispatch,	0,	PR_WallClock,	FU_Wall,	90,	0,	1,	0},
	{RK_Dispatch,	0,	PR_Teletype,	FU_Wall,	70,	0,	1,	0},
	{RK_Dispatch,	0,	PR_WaterCooler,	FU_Corner,	60,	0,	1,	0},
	{RK_Dispatch,	0,	PR_WasteBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Dispatch,	0,	PR_HamRadio,	FU_Wall,	60,	0,	1,	0},
	{RK_Dispatch,	0,	PR_Radiator,	FU_Wall,	50,	0,	1,	0},
	{RK_Dispatch,	0,	PR_RubberMat,	FU_Middle,	50,	0,	1,	0},
	{RK_Garage,	0,	PR_FuelPump,	FU_Wall,	100,	60,	2,	90},
	{RK_Garage,	0,	PR_VehicleLift,	FU_Middle,	100,	0,	5,	45},
	{RK_Garage,	0,	PR_ToolBoard,	FU_Wall,	100,	0,	3,	40},
	{RK_Garage,	0,	PR_Workbench,	FU_Wall,	100,	0,	3,	45},
	{RK_Garage,	0,	PR_AirCompressor,	FU_Wall,	100,	0,	2,	70},
	{RK_Garage,	0,	PR_TyreStack,	FU_Corner,	100,	0,	4,	35},
	{RK_Garage,	0,	PR_EngineHoist,	FU_Middle,	90,	24,	2,	80},
	{RK_Garage,	0,	PR_PartsBins,	FU_Wall,	100,	0,	3,	50},
	{RK_Garage,	0,	PR_SteelDrums,	FU_Corner,	100,	0,	3,	50},
	{RK_Garage,	0,	PR_Generator,	FU_Wall,	60,	40,	1,	0},
	{RK_Garage,	0,	PR_FireHose,	FU_Wall,	80,	40,	1,	0},
	{RK_Garage,	0,	PR_FuseCabinet,	FU_Wall,	80,	0,	1,	0},
	{RK_Garage,	0,	PR_PipeStack,	FU_Corner,	60,	0,	2,	50},
	{RK_Garage,	0,	PR_AirDuct,	FU_Corner,	60,	0,	1,	0},
	{RK_Garage,	0,	PR_CableReel,	FU_Corner,	50,	0,	1,	0},
	{RK_Garage,	0,	PR_FloorGrate,	FU_Middle,	100,	0,	3,	35},
	{RK_Garage,	0,	PR_FloorDrain,	FU_Middle,	70,	0,	2,	50},
	{RK_Garage,	0,	PR_RubberMat,	FU_Middle,	60,	0,	2,	50},
	{RK_ChargeRoom,	0,	PR_ChargeDesk,	FU_Manned,	100,	0,	2,	14},
	{RK_ChargeRoom,	0,	PR_WantedScreen,	FU_Wall,	100,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_WaitingBench,	FU_Wall,	100,	0,	3,	7},
	{RK_ChargeRoom,	0,	PR_NoticeBoard,	FU_Wall,	90,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_VendingMachine,	FU_Wall,	80,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_WallClock,	FU_Wall,	90,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_StreetBins,	FU_Corner,	60,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_HoldingBench,	FU_Wall,	100,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_HeightChart,	FU_Wall,	100,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_Radiator,	FU_Wall,	60,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_WasteBin,	FU_Corner,	50,	0,	1,	0},
	{RK_ChargeRoom,	0,	PR_RubberMat,	FU_Middle,	60,	0,	1,	0},
	{RK_Cell,	0,	PR_CellBunk,	FU_Wall,	100,	0,	1,	0},
	{RK_Cell,	0,	PR_SteelToilet,	FU_Corner,	100,	0,	1,	0},
	{RK_Cell,	0,	PR_CellLampGreen,	FU_Wall,	100,	0,	1,	0},
	{RK_Cell,	0,	PR_TallyMarks,	FU_Wall,	60,	0,	1,	0},
	{RK_Cell,	0,	PR_FloorDrain,	FU_Middle,	100,	0,	1,	0},
	{RK_Cell,	0,	PR_FoodTray,	FU_Middle,	45,	0,	1,	0},
	{RK_Interview,	0,	PR_InterviewTable,	FU_Middle,	100,	0,	1,	0},
	{RK_Interview,	0,	PR_SteelChair,	FU_Seat,	100,	0,	3,	0},
	{RK_Interview,	0,	PR_WallClock,	FU_Wall,	80,	0,	1,	0},
	{RK_Interview,	0,	PR_WaterCooler,	FU_Corner,	50,	8,	1,	0},
	{RK_Interview,	0,	PR_FilingCabinets,	FU_Corner,	50,	0,	1,	0},
	{RK_Interview,	0,	PR_ReelRecorder,	FU_Wall,	90,	0,	1,	0},
	{RK_Interview,	0,	PR_HeightChart,	FU_Wall,	40,	0,	1,	0},
	{RK_Interview,	0,	PR_Radiator,	FU_Wall,	40,	0,	1,	0},
	{RK_Interview,	0,	PR_WasteBin,	FU_Corner,	40,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_RadioConsole,	FU_Wall,	100,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_RadioConsole,	FU_Beside,	100,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_RadioConsole,	FU_Beside,	100,	14,	1,	0},
	{RK_RadioRoom,	0,	PR_SwivelChair,	FU_Seat,	100,	14,	1,	0},
	{RK_RadioRoom,	0,	PR_WallOfScreens,	FU_Wall,	100,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_Teletype,	FU_Wall,	100,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_WantedScreen,	FU_Wall,	80,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_WallClock,	FU_Wall,	90,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_ReelRecorder,	FU_Wall,	80,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_WasteBin,	FU_Corner,	60,	0,	1,	0},
	{RK_RadioRoom,	0,	PR_FloorCables,	FU_Middle,	90,	0,	1,	0},
	{RK_Evidence,	0,	PR_EvidenceCage,	FU_Wall,	100,	0,	5,	3},
	{RK_Evidence,	0,	PR_Safe,	FU_Corner,	90,	0,	1,	0},
	{RK_Evidence,	0,	PR_StockCrates,	FU_Corner,	90,	0,	1,	0},
	{RK_Evidence,	0,	PR_CardIndex,	FU_Wall,	70,	0,	1,	0},
	{RK_Evidence,	0,	PR_Dehumidifier,	FU_Corner,	60,	0,	1,	0},
	{RK_Evidence,	0,	PR_DeadSets,	FU_Corner,	40,	0,	1,	0},
	{RK_Ward,	0,	PR_NursesStation,	FU_Manned,	100,	16,	1,	0},
	{RK_Ward,	0,	PR_HospitalBed,	FU_Wall,	100,	0,	9,	4},
	{RK_Ward,	0,	PR_PatientMonitor,	FU_AtBed,	100,	0,	4,	8},
	{RK_Ward,	0,	PR_DripStand,	FU_AtBed,	100,	0,	5,	7},
	{RK_Ward,	0,	PR_WardScreen,	FU_Middle,	100,	10,	3,	12},
	{RK_Ward,	0,	PR_LinenTrolley,	FU_Wall,	100,	0,	1,	0},
	{RK_Ward,	0,	PR_WashBasin,	FU_Wall,	100,	0,	1,	0},
	{RK_Ward,	0,	PR_MedicineDrawers,	FU_Wall,	70,	16,	1,	0},
	{RK_Ward,	0,	PR_Television,	FU_Wall,	50,	16,	1,	0},
	{RK_Ward,	0,	PR_Wheelchair,	FU_Corner,	85,	0,	1,	0},
	{RK_Ward,	0,	PR_WeighingScales,	FU_Corner,	50,	0,	1,	0},
	{RK_Ward,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Ward,	0,	PR_Radiator,	FU_Wall,	80,	0,	2,	14},
	{RK_Theatre,	0,	PR_OperatingTable,	FU_Middle,	100,	0,	1,	0},
	{RK_Theatre,	0,	PR_PatientMonitor,	FU_Wall,	100,	0,	2,	0},
	{RK_Theatre,	0,	PR_InstrumentCabinet,	FU_Wall,	100,	0,	2,	0},
	{RK_Theatre,	0,	PR_DripStand,	FU_Corner,	100,	0,	2,	0},
	{RK_Theatre,	0,	PR_WashBasin,	FU_Wall,	100,	0,	1,	0},
	{RK_Theatre,	0,	PR_GasBottle,	FU_Corner,	80,	0,	1,	0},
	{RK_Theatre,	0,	PR_WallClock,	FU_Wall,	90,	0,	1,	0},
	{RK_Theatre,	0,	PR_AirDuct,	FU_Corner,	60,	0,	1,	0},
	{RK_Theatre,	0,	PR_RubbishBin,	FU_Corner,	70,	0,	1,	0},
	{RK_Theatre,	0,	PR_FloorDrain,	FU_Middle,	60,	0,	1,	0},
	{RK_Scanner,	0,	PR_BodyScanner,	FU_Wall,	100,	0,	1,	0},
	{RK_Scanner,	0,	PR_ControlDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_Scanner,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Scanner,	0,	PR_PatientMonitor,	FU_Wall,	100,	0,	1,	0},
	{RK_Scanner,	0,	PR_ControlCabinet,	FU_Corner,	100,	0,	1,	0},
	{RK_Scanner,	0,	PR_Wheelchair,	FU_Corner,	50,	0,	1,	0},
	{RK_Scanner,	0,	PR_PrivacyCurtain,	FU_Wall,	60,	0,	1,	0},
	{RK_Scanner,	0,	PR_FloorCables,	FU_Middle,	60,	0,	1,	0},
	{RK_Classroom,	0,	PR_SchoolDesk,	FU_DeskRows,	100,	0,	100,	0},
	{RK_Classroom,	0,	PR_LessonScreen,	FU_Ahead,	100,	0,	1,	0},
	{RK_Classroom,	0,	PR_TeachersConsole,	FU_Corner,	100,	0,	1,	0},
	{RK_Classroom,	0,	PR_Lockers,	FU_Wall,	100,	0,	2,	12},
	{RK_Classroom,	0,	PR_WallClock,	FU_Wall,	80,	0,	1,	0},
	{RK_Classroom,	0,	PR_NoticeBoard,	FU_Wall,	80,	0,	1,	0},
	{RK_Classroom,	0,	PR_Bookshelf,	FU_Wall,	60,	0,	1,	0},
	{RK_Classroom,	0,	PR_Blackboard,	FU_Wall,	80,	0,	1,	0},
	{RK_Classroom,	0,	PR_ScienceBench,	FU_Wall,	45,	0,	1,	0},
	{RK_Classroom,	0,	PR_Globe,	FU_Corner,	65,	0,	1,	0},
	{RK_Classroom,	0,	PR_CoatPegs,	FU_Wall,	70,	0,	1,	0},
	{RK_Classroom,	0,	PR_HomeComputer,	FU_Wall,	25,	14,	1,	0},
	{RK_Classroom,	0,	PR_Radiator,	FU_Wall,	90,	0,	2,	14},
	{RK_Classroom,	0,	PR_WasteBin,	FU_Corner,	80,	0,	1,	0},
	{RK_Nursery,	0,	PR_Cot,	FU_Wall,	100,	0,	4,	6},
	{RK_Nursery,	0,	PR_ClimbingFrame,	FU_Middle,	90,	16,	1,	0},
	{RK_Nursery,	0,	PR_PlayBlocks,	FU_Middle,	100,	0,	3,	9},
	{RK_Nursery,	0,	PR_LowTable,	FU_Middle,	90,	12,	1,	0},
	{RK_Nursery,	0,	PR_KitchenStool,	FU_Seat,	100,	12,	2,	0},
	{RK_Nursery,	0,	PR_Television,	FU_Wall,	90,	0,	1,	0},
	{RK_Nursery,	0,	PR_CoatHooks,	FU_Wall,	100,	0,	2,	12},
	{RK_Nursery,	0,	PR_Cupboard,	FU_Corner,	80,	0,	1,	0},
	{RK_Nursery,	0,	PR_Armchair,	FU_Corner,	80,	0,	1,	0},
	{RK_Nursery,	0,	PR_ToyBox,	FU_Wall,	100,	0,	3,	8},
	{RK_Nursery,	0,	PR_HighChair,	FU_Corner,	60,	0,	1,	0},
	{RK_Nursery,	0,	PR_Pram,	FU_Corner,	60,	0,	1,	0},
	{RK_Nursery,	0,	PR_CoatPegs,	FU_Wall,	50,	0,	1,	0},
	{RK_Nursery,	0,	PR_Radiator,	FU_Wall,	70,	0,	1,	0},
	{RK_Nursery,	0,	PR_RugRound,	FU_Middle,	95,	0,	1,	0},
	{RK_Nursery,	0,	PR_RugStripes,	FU_Middle,	60,	0,	1,	0},
	{RK_Turbines,	0,	PR_Turbine,	FU_Middle,	100,	0,	16,	24},
	{RK_Turbines,	0,	PR_ControlDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_Turbines,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Turbines,	0,	PR_Transformer,	FU_Corner,	100,	0,	4,	50},
	{RK_Turbines,	0,	PR_Switchgear,	FU_Wall,	100,	0,	14,	22},
	{RK_Turbines,	0,	PR_ControlCabinet,	FU_Wall,	100,	0,	5,	40},
	{RK_Turbines,	0,	PR_ValvePipes,	FU_Wall,	100,	0,	5,	40},
	{RK_Turbines,	0,	PR_WaterPump,	FU_Middle,	100,	60,	8,	60},
	{RK_Turbines,	0,	PR_SteelDrums,	FU_Corner,	90,	0,	2,	0},
	{RK_Turbines,	0,	PR_FireHose,	FU_Wall,	100,	0,	3,	90},
	{RK_Turbines,	0,	PR_PipeStack,	FU_Corner,	100,	0,	4,	50},
	{RK_Turbines,	0,	PR_AirDuct,	FU_Corner,	80,	0,	3,	70},
	{RK_Turbines,	0,	PR_FuseCabinet,	FU_Wall,	100,	0,	3,	70},
	{RK_Turbines,	0,	PR_FloorGrate,	FU_Middle,	100,	0,	8,	30},
	{RK_Turbines,	0,	PR_FloorDrain,	FU_Middle,	90,	0,	3,	70},
	{RK_Switchroom,	0,	PR_Switchgear,	FU_Wall,	100,	0,	5,	3},
	{RK_Switchroom,	0,	PR_Transformer,	FU_Corner,	100,	0,	1,	0},
	{RK_Switchroom,	0,	PR_FireGas,	FU_Corner,	100,	0,	1,	0},
	{RK_Switchroom,	0,	PR_FuseCabinet,	FU_Wall,	100,	0,	2,	5},
	{RK_Switchroom,	0,	PR_CableReel,	FU_Corner,	50,	0,	1,	0},
	{RK_Switchroom,	0,	PR_RubberMat,	FU_Middle,	80,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_ControlDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_ControlDesk,	FU_Beside,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_WallOfScreens,	FU_Wall,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_Switchgear,	FU_Wall,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_Teletype,	FU_Wall,	90,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_WallClock,	FU_Wall,	100,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_WaterCooler,	FU_Corner,	60,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_Oscilloscope,	FU_Wall,	45,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_WasteBin,	FU_Corner,	60,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_ReelRecorder,	FU_Wall,	40,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_FloorCables,	FU_Middle,	70,	0,	1,	0},
	{RK_ControlRoom,	0,	PR_RubberMat,	FU_Middle,	40,	0,	1,	0},
	{RK_Pumps,	0,	PR_SettlingTank,	FU_Corner,	100,	0,	4,	45},
	{RK_Pumps,	0,	PR_WaterPump,	FU_Rows,	100,	0,	55,	0},
	{RK_Pumps,	0,	PR_ValvePipes,	FU_Wall,	100,	0,	9,	18},
	{RK_Pumps,	0,	PR_SettlingTank,	FU_Rows,	100,	0,	25,	0},
	{RK_Pumps,	0,	PR_ControlCabinet,	FU_Wall,	100,	0,	4,	60},
	{RK_Pumps,	0,	PR_ControlDesk,	FU_Wall,	100,	0,	1,	0},
	{RK_Pumps,	0,	PR_SwivelChair,	FU_Seat,	100,	0,	1,	0},
	{RK_Pumps,	0,	PR_Switchgear,	FU_Wall,	100,	0,	2,	80},
	{RK_Pumps,	0,	PR_SteelDrums,	FU_Corner,	90,	0,	2,	0},
	{RK_Pumps,	0,	PR_FireHose,	FU_Wall,	100,	0,	1,	0},
	{RK_Pumps,	0,	PR_PipeStack,	FU_Corner,	100,	0,	4,	40},
	{RK_Pumps,	0,	PR_FuseCabinet,	FU_Wall,	90,	0,	2,	60},
	{RK_Pumps,	0,	PR_FloorGrate,	FU_Middle,	100,	0,	6,	30},
	{RK_Pumps,	0,	PR_FloorDrain,	FU_Middle,	100,	0,	3,	50},
	{RK_Shrine,	0,	PR_Altar,	FU_Wall,	100,	0,	1,	0},
	{RK_Shrine,	0,	PR_OfferingBox,	FU_Before,	100,	0,	1,	0},
	{RK_Shrine,	0,	PR_CandleRack,	FU_Wall,	100,	0,	3,	10},
	{RK_Shrine,	0,	PR_KneelingBench,	FU_Middle,	100,	0,	4,	7},
	{RK_Shrine,	0,	PR_NoticeBoard,	FU_Wall,	60,	0,	1,	0},
	{RK_Shrine,	0,	PR_BigPlant,	FU_Corner,	80,	0,	2,	0},
	{RK_Shrine,	0,	PR_PaperLamp,	FU_Corner,	100,	0,	3,	8},
	{RK_Shrine,	0,	PR_RugStripes,	FU_Middle,	70,	0,	1,	0},
	{RK_Shrine,	0,	PR_FloorNeon,	FU_Corner,	40,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_Boiler,	FU_Wall,	80,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_Chiller,	FU_Wall,	80,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_ControlCabinet,	FU_Wall,	80,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_WaterHeater,	FU_Corner,	60,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_FireGas,	FU_Corner,	60,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_SteelDrums,	FU_Corner,	50,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_PipeStack,	FU_Corner,	80,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_FuseCabinet,	FU_Wall,	70,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_AirDuct,	FU_Corner,	80,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_DripBucket,	FU_Corner,	20,	0,	1,	0},
	{RK_PlantRoom,	0,	PR_FloorGrate,	FU_Middle,	70,	0,	1,	0},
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

	uiProp = GetPlainProp(uiProp);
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
	if ((uiProp >= PR_RugStripes) && (uiProp <= PR_CellLampGreen))
	{
		return false;	//What fills rooms out.  Nothing's done with any of it.
	}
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
	case PR_OfficeDesk:
	case PR_TypingDesk:
	case PR_ScreenedDesk:
	case PR_PoolTerminal:
	case PR_SupervisorConsole:
	case PR_ManagerDesk:
	case PR_SecretaryDesk:
	case PR_LeftDesk:
	case PR_BoardTable:
	case PR_BoardTable + 1:
	case PR_MeetingTable:
	case PR_OperatorsConsole:
	case PR_TestDesk:
	case PR_Switchboard:
	case PR_MicroficheReader:
	case PR_CoatStand:
	case PR_WallClock:
	case PR_OverheadProjector:
	case PR_BoothTable:
	case PR_SongTable:
	case PR_CardTable:
	case PR_RepairBench:
	case PR_BarberMirror:
	case PR_StackedSets:
	case PR_StockCrates:
	case PR_SpeakerStack:
	case PR_LightTower:
	case PR_PatientMonitor:
	case PR_ArmLamp:
	case PR_ProjectionScreen:
	case PR_PaperBoxes:
	case PR_FireGas:
	case PR_LiftedFloor:
	case PR_QueueRail:
	case PR_TappedCables:
	case PR_Transformer:
	case PR_SteelDrums:
	case PR_WrappedPallet:
	case PR_SettlingTank:
	case PR_DripStand:
	case PR_WardScreen:
	case PR_InterviewTable:
	case PR_RadioConsole:
	case PR_ControlDesk:
	case PR_SchoolDesk:
	case PR_PlayBlocks:
	case PR_TyreStack:
	case PR_AirCompressor:
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone stands behind it who serves those in front, so that both sides are
// to be got to.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCounter(uint16 uiProp)
{
	return (uiProp == PR_ServingCounter) || (uiProp == PR_NoodleCounter) || (uiProp == PR_BarCounter) || (uiProp == PR_TillCounter) || (uiProp == PR_BarredCounter) ||
		(uiProp == PR_CoatCounter) || (uiProp == PR_PharmacyCounter) || (uiProp == PR_DeckBooth) || (uiProp == PR_DispatchDesk) || (uiProp == PR_ChargeDesk) || (uiProp == PR_NursesStation);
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
	return IsBoxed(uiProp) && (uiProp != PR_KitchenStool) && (uiProp != PR_KitchenChair) && (uiProp != PR_SteelChair) && (uiProp != PR_HighBackedChair) && (uiProp != PR_BarStool) && (uiProp != PR_BarberChair) &&
		(uiProp != PR_BoothBench);
}


//////////////////////////////////////////////////////////////////////////
//
// What there may be several of along the walls of a room but not side by side.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSpreadOut(uint16 uiProp)
{
	return (uiProp == PR_FireHose) || (uiProp == PR_WallClock) || (uiProp == PR_WallTelephone) || (uiProp == PR_WaterCooler) || (uiProp == PR_MovingBoxes) || (uiProp == PR_StackedSets) ||
		(uiProp == PR_WeldingScreen) || (uiProp == PR_HotPlate) || (uiProp == PR_AirCompressor);
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart things are in a line of them.  A place is in one game cell, so there are two in each if they're narrow.
// A bed has room beside it.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLineStep(uint16 uiProp, int32 iWidth)
{
	return ((iWidth > PATTERN_SIZE / 2) || (GetBedPlaces(uiProp) > 0) || (uiProp == PR_HospitalBed) || (uiProp == PR_TreatmentCouch)) ? PATTERN_SIZE : PATTERN_SIZE / 2;
}


//////////////////////////////////////////////////////////////////////////
//
// What stands out in a room and has a chair to its front.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDesk(uint16 uiProp)
{
	return (uiProp == PR_OfficeDesk) || (uiProp == PR_TypingDesk) || (uiProp == PR_ManagerDesk) || (uiProp == PR_SecretaryDesk);
}


//////////////////////////////////////////////////////////////////////////
//
// Sat at from every side, where a desk is only from its front.
//
//////////////////////////////////////////////////////////////////////////
static bool IsTable(uint16 uiProp)
{
	switch (uiProp)
	{
	case PR_KitchenTable:
	case PR_DiningTable:
	case PR_LongTable:
	case PR_LongTable + 1:
	case PR_CrateTable:
	case PR_BoardTable:
	case PR_BoardTable + 1:
	case PR_MeetingTable:
	case PR_CardTable:
	case PR_TableGame:
	case PR_InterviewTable:
		return true;
	default:
		return false;
	}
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
	miLine = -1;
	miLineStep = PATTERN_SIZE;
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
				if ((uiKind == RK_Bedroom) || (uiKind == RK_Studio) || (uiKind == RK_OpenPlan) || (uiKind == RK_Shack) || (uiKind == RK_Pods) || (uiKind == RK_Bunks) || (uiKind == RK_Squat))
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
	SInt32Vec2			sFrom;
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
	if (FindStart(&sFrom))
	{
		mcFloor.Reach(sFrom);
	}
	masThings.Kill();
	masThings.Init();

	if (iBeds > 0)
	{
		*piPut = (psRoom->uiKind == RK_Pods) ? PutPods() : PutBeds(iBeds);
	}
	uiHome = GetHomeKind(psRoom);
	bLast = true;
	for (ui = 0; ui < sizeof(gasFurnishings) / sizeof(SFurnishing); ui++)
	{
		psKind = &gasFurnishings[ui];
		if ((psKind->uiRoom != psRoom->uiKind) || ((psKind->uiHomes != 0) && ((psKind->uiHomes & HOME(uiHome)) == 0)) || (((psKind->eHow == FU_Seat) || (psKind->eHow == FU_Across) || (psKind->eHow == FU_Before)) && !bLast))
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
	EFurnishing		eHow;
	int32			iCells;
	int32			iMost;
	int32			i;

	iCells = mcFloor.GetRoom()->uiCells;
	if ((iCells < psKind->uiLeast) || (mcRandom.Next(0, 99) >= psKind->uiChance))
	{
		return;
	}
	iMost = (psKind->uiEach != 0) ? Lesser(Greater(iCells / psKind->uiEach, 1), psKind->uiMost) : psKind->uiMost;
	if ((psKind->eHow == FU_Seat) || (psKind->eHow == FU_Across))
	{
		PutSeats(psKind->uiProp, iMost, psKind->eHow == FU_Across);
		return;
	}
	if ((psKind->eHow == FU_Rows) || (psKind->eHow == FU_DeskRows))
	{
		PutRows(psKind->uiProp, psKind->uiMost, psKind->eHow == FU_DeskRows);
		return;
	}
	eHow = ((iMost > 1) && (((psKind->eHow == FU_Wall) && !IsSpreadOut(psKind->uiProp)) || (psKind->uiProp == PR_Shower))) ? FU_Line : psKind->eHow;
	miLine = -1;
	for (i = 0; (i < iMost) && PutOne(psKind->uiProp, eHow, IsUsed(psKind->uiProp)); i++)
	{
		miLine = (int32)masThings.NumElements() - 1;
		if ((psKind->uiProp == PR_GuardDesk) || (psKind->uiProp == PR_EmploymentCounter))
		{
			PutSeats(PR_SwivelChair, 1, true);
		}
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
	miLine = -1;
	bMore = true;
	while (bMore && (iPut < iBeds))
	{
		uiProp = PR_SingleBed;
		if (psRoom->uiKind == RK_Bunks)
		{
			uiProp = PR_BunkBed;
		}
		else if ((psRoom->uiKind == RK_Shack) || (psRoom->uiKind == RK_Squat))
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
			miLine = (int32)masThings.NumElements() - 1;

			//A bed that one has to themselves is only for one.
			iPut += Lesser(GetBedPlaces(masThings.Tail()->uiProp), iBeds - iPut);
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of pods that face each other, or stand back to back, whichever way across the room there are the most of them.
// Nobody sleeps there on anything else.  Returns how many can sleep in them.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutPods(void)
{
	static const SInt32Vec2	asAcross[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	int32					iMost;
	int32					iBest;
	int32					iPods;
	int32					i;
	bool					bLockers;

	bLockers = (mcFloor.GetRoom()->uiCells >= PODS_LOCKERS) && PutOne(PR_Lockers, FU_ByDoor, true);
	iMost = 0;
	iBest = 0;
	for (i = 0; i < CS_Max; i++)
	{
		iPods = PutPodRows(asAcross[i], false);
		if (iPods > iMost)
		{
			iMost = iPods;
			iBest = i;
		}
	}
	iPods = (iMost == 0) ? 0 : PutPodRows(asAcross[iBest], true);
	if (!bLockers)
	{
		PutOne(PR_Lockers, FU_ByDoor, true);
	}
	return iPods * GetBedPlaces(PR_SleepingPods);
}


//////////////////////////////////////////////////////////////////////////
//
// From one side of the room to the other: a row, an aisle, and a row that faces the first.  Where there's more room there's
// one behind that with its own aisle, and so on.  Returns how many there are, or how many there might be if they aren't put.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutPodRows(SInt32Vec2 sAcross, bool bPut)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sFirst;
	SInt32Vec2	sCell;
	uint8		uiAhead;	//The side that a pod's back is to if it faces across, and
	uint8		uiBack;		//if it faces back.
	int32		iAcross;
	int32		iAlong;
	int32		iAisle;
	int32		iRow;
	int32		iPods;
	int32		i;
	bool		bBack;

	psRoom = mcFloor.GetRoom();
	iAcross = (sAcross.x != 0) ? psRoom->uiWidth : psRoom->uiDepth;
	iAlong = (sAcross.x != 0) ? psRoom->uiDepth : psRoom->uiWidth;
	sFirst.Init(psRoom->uiX + ((sAcross.x < 0) ? iAcross - 1 : 0), psRoom->uiY + ((sAcross.y < 0) ? iAcross - 1 : 0));
	uiAhead = (uint8)((sAcross.x != 0) ? ((sAcross.x > 0) ? CS_West : CS_East) : ((sAcross.y > 0) ? CS_North : CS_South));
	uiBack = (uint8)((uiAhead + 2) & 3);
	iAisle = Lesser(PODS_AISLE, iAcross - 2);
	iPods = 0;
	bBack = false;
	for (iRow = 0; (iRow < iAcross) && (iAisle > 0); )
	{
		for (i = 0; i < iAlong; i++)
		{
			sCell.Init(sFirst.x + sAcross.x * iRow + abs(sAcross.y) * i, sFirst.y + sAcross.y * iRow + abs(sAcross.x) * i);
			if (IsPodPlace(sCell.x, sCell.y, bBack ? uiBack : uiAhead, iAisle))
			{
				iPods += PutPod(sCell.x, sCell.y, bBack ? uiBack : uiAhead, bPut) ? 1 : 0;
			}
		}
		if (bBack)
		{
			iRow++;		//The next is back to back with it.
		}
		else if (iAcross - iRow >= 2 * (iAisle + 1) + 1)
		{
			iRow += iAisle + 1;
		}
		else
		{
			//The last that faces back is by the other wall, however wide that leaves the aisle.
			iRow = (iRow + iAisle < iAcross - 1) ? iAcross - 1 : iAcross;
		}
		bBack = !bBack;
	}
	return iPods;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pod might be in a game cell: it's in the room with an aisle before it, and there's room for one beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsPodPlace(int32 x, int32 y, uint8 uiTurn, int32 iAisle)
{
	SInt32Vec2	sBack;
	SInt32Vec2	sBeside;
	int32		iSide;
	int32		i;
	bool		bBeside;

	sBack = GetSideStep((ECitySide)uiTurn);
	sBeside = GetSideStep((ECitySide)((uiTurn + 1) & 3));
	bBeside = false;
	for (iSide = -1; iSide <= 1; iSide++)
	{
		for (i = -iAisle; (i <= 0) && mcFloor.IsInRoom(x + sBeside.x * iSide + sBack.x * i, y + sBeside.y * iSide + sBack.y * i); i++)
		{
		}
		if ((iSide == 0) && (i <= 0))
		{
			return false;
		}
		bBeside = bBeside || ((iSide != 0) && (i > 0));
	}
	return bBeside;
}


//////////////////////////////////////////////////////////////////////////
//
// Its back is as near the wall as it goes.  If it isn't put, this is whether there's room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutPod(int32 x, int32 y, uint8 uiTurn, bool bPut)
{
	SFurnishPlace	sPlace;
	SInt32Vec2		sSize;
	int32			iX;
	int32			iY;

	sSize = mpcGrid->GetPropTable()->Get(PR_SleepingPods)->asSizes[uiTurn];
	iX = IsStripFilled(x, y, CS_West) ? 1 : 0;
	iY = IsStripFilled(x, y, CS_North) ? 1 : 0;
	if (uiTurn == CS_East)
	{
		iX = PATTERN_SIZE - sSize.x - (IsStripFilled(x, y, CS_East) ? 1 : 0);
	}
	else if (uiTurn == CS_South)
	{
		iY = PATTERN_SIZE - sSize.y - (IsStripFilled(x, y, CS_South) ? 1 : 0);
	}
	sPlace.sCorner.Init(x * PATTERN_SIZE + iX, y * PATTERN_SIZE + iY);
	sPlace.uiTurn = uiTurn;
	sPlace.iWorth = 0;
	return bPut ? TryPlace(PR_SleepingPods, true, &sPlace) : mcFloor.CanPut(PR_SleepingPods, uiTurn, sPlace.sCorner);
}



//////////////////////////////////////////////////////////////////////////
//
// They're in lines where a room's for nothing but sleeping many.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutBed(uint16 uiProp) { return PutOne(uiProp, (mcFloor.GetRoom()->uiKind == RK_Bunks) ? FU_Line : FU_Corner, true); }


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
			KeepLast(uiProp);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Up against each side of the last thing that isn't a seat in turn, or only
// the front of one that isn't a table, or its back if bAcross.  Returns how
// many there are.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutSeats(uint16 uiProp, int32 iMost, bool bAcross)
{
	bool	bDesk;
	int32	iPut;
	int32	iSide;
	int32	i;

	bDesk = !IsTable(masAt[0].uiProp);
	iPut = 0;
	if (bDesk && (uiProp == PR_BarStool))
	{
		//Side by side along a counter's front.
		while ((iPut < iMost) && PutSeat(uiProp, &masAt[0], 0, 1))
		{
			iPut++;
		}
		return iPut;
	}
	for (iSide = bAcross ? 1 : (bDesk ? 2 : 0); iSide < (bAcross ? 6 : (bDesk ? 3 : 8)); iSide += bAcross ? 4 : 1)
	{
		for (i = 0; (i < miAt) && (iPut < iMost); i++)
		{
			//A seat's back is to the side it's on, and all the sides are gone round twice.
			iPut += PutSeat(uiProp, &masAt[i], iSide * 2 + ((((iSide & 2) != 0) && !bDesk) ? 1 : 0)) ? 1 : 0;
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
// On the side that's so many quarter turns from a thing's front.  At a table that's in more game cells than one it may
// be drawn back a little, as nothing's across the edge of one.  It's in the middle of the side if there's room, or off it
// if iAlong is 1.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::PutSeat(uint16 uiProp, SFurnished* psAt, int32 iSide, int32 iAlong)
{
	static const int32	aiAlong[] = {0, -2, 2, -1, 1};
	SFurnished			sAt;
	SFurnishPlace		sPlace;
	SInt32Vec2			sSize;
	int32				iGap;
	int32				i;

	sAt = *psAt;
	sAt.uiTurn = (uint8)((sAt.uiTurn + iSide) & 3);
	sPlace.uiTurn = (uint8)((sAt.uiTurn + 2) & 3);
	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[sPlace.uiTurn];
	for (iGap = 0; iGap <= ((miAt > 1) ? SEAT_DRAWN_BACK : 0); iGap++)
	{
		for (i = iAlong; i < 5; i++)
		{
			sPlace.sCorner = GetInFront(&sAt, sSize, iGap);
			sPlace.sCorner.Init(sPlace.sCorner.x + (((sAt.uiTurn & 1) == 0) ? aiAlong[i] : 0), sPlace.sCorner.y + (((sAt.uiTurn & 1) != 0) ? aiAlong[i] : 0));
			if (TryPlace(uiProp, true, &sPlace))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What seats after it are drawn up to: all of the last thing.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::KeepLast(uint16 uiProp)
{
	SInt32Vec2	sSize;
	int32		i;

	sSize = GetThingSize(uiProp, masThings.Tail()->uiTurn);
	miAt = Lesser(sSize.x * sSize.y, 4);
	for (i = 0; i < miAt; i++)
	{
		masAt[i] = *masThings.Get(masThings.NumElements() - miAt + i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The side that the backs of what's in rows are to: those sat at it look to
// that.
//
//////////////////////////////////////////////////////////////////////////
uint8 CRoomFurnisher::GetRowTurn(SCityRoom* psRoom) { return (uint8)((psRoom->uiWidth >= psRoom->uiDepth) ? CS_North : CS_West); }


//////////////////////////////////////////////////////////////////////////
//
// In every other row of the room, all facing the same way, with gaps to walk through.  iShare of 100 of the stretches
// between the gaps that are left are filled with it, but for one now and then, and there's a chair to each if they're desks.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutRows(uint16 uiProp, int32 iShare, bool bDesks)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sCell;
	uint8		uiTurn;
	bool		bAcross;	//The rows go east and west.
	int32		iRow;
	int32		iRows;
	int32		iAlong;
	int32		iLength;
	int32		iFill;
	int32		iOwed;		//Of 100 of a stretch.

	psRoom = mcFloor.GetRoom();
	uiTurn = GetRowTurn(psRoom);
	bAcross = uiTurn == CS_North;
	iRows = bAcross ? psRoom->uiDepth : psRoom->uiWidth;
	iLength = bAcross ? psRoom->uiWidth : psRoom->uiDepth;
	iFill = (iShare == 100) ? 100 : (iShare * 100 / (100 - ROW_GAP_CHANCE));	//As many as if none were left out.
	iOwed = mcRandom.Next(0, 99);
	for (iRow = 1; iRow < iRows; iRow += 2)
	{
		for (iAlong = 0; iAlong < iLength; iAlong++)
		{
			sCell.Init(psRoom->uiX + (bAcross ? iAlong : iRow), psRoom->uiY + (bAcross ? iRow : iAlong));
			if ((iAlong % ROW_AISLE) == 0)
			{
				iOwed -= (iOwed >= 100) ? 100 : 0;
				iOwed += IsStretchFree(uiProp, sCell, uiTurn) ? iFill : 0;
			}
			if ((iOwed >= 100) && (iAlong % ROW_AISLE < ROW_STRETCH) && mcFloor.IsInRoom(sCell.x, sCell.y) && ((iShare == 100) || (mcRandom.Next(0, 99) >= ROW_GAP_CHANCE)))
			{
				PutRowCell(uiProp, sCell.x, sCell.y, uiTurn, bDesks);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for one anywhere in a stretch of a row from sFrom.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsStretchFree(uint16 uiProp, SInt32Vec2 sFrom, uint8 uiTurn)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sSize;
	SInt32Vec2	sCorner;
	int32		i;

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	for (i = 0; i < ROW_STRETCH; i++)
	{
		sCell.Init(sFrom.x + ((uiTurn == CS_North) ? i : 0), sFrom.y + ((uiTurn == CS_North) ? 0 : i));
		sCorner.Init(sCell.x * PATTERN_SIZE + (PATTERN_SIZE - sSize.x) / 2, sCell.y * PATTERN_SIZE + (PATTERN_SIZE - sSize.y) / 2);
		if (mcFloor.IsInRoom(sCell.x, sCell.y) && mcFloor.CanPut(uiProp, uiTurn, sCorner))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// In a game cell of a row: one, or two side by side of what an arcade or a classroom's packed with.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutRowCell(uint16 uiProp, int32 x, int32 y, uint8 uiTurn, bool bDesks)
{
	SFurnishPlace	sPlace;
	SInt32Vec2		sSize;
	SInt32Vec2		sSpare;
	int32			iStep;
	int32			i;

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	iStep = ((uiProp == PR_GameCabinet) || (uiProp == PR_SchoolDesk)) ? PATTERN_SIZE / 2 : PATTERN_SIZE;
	sPlace.uiTurn = uiTurn;
	sPlace.iWorth = 0;
	for (i = 0; i < PATTERN_SIZE; i += iStep)
	{
		if (uiTurn == CS_North)
		{
			sSpare.Init(i + (iStep - sSize.x) / 2, bDesks ? 1 : (PATTERN_SIZE - sSize.y) / 2);
		}
		else
		{
			sSpare.Init(bDesks ? 1 : (PATTERN_SIZE - sSize.x) / 2, i + (iStep - sSize.y) / 2);
		}
		sPlace.sCorner.Init(x * PATTERN_SIZE + sSpare.x, y * PATTERN_SIZE + sSpare.y);
		if (TryPlace(uiProp, IsUsed(uiProp), &sPlace))
		{
			KeepLast(uiProp);
			if (bDesks)
			{
				PutSeats((uiProp == PR_SchoolDesk) ? PR_SteelChair : PR_SwivelChair, 1, false);
			}
		}
	}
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
	miLineStep = GetLineStep(uiProp, mpcGrid->GetPropTable()->Get(uiProp)->asSizes[CS_North].x) * ((mcRandom.Next(0, 99) < LINE_GAP_CHANCE) ? 2 : 1);
	if (eHow == FU_Before)
	{
		for (iTurn = 0; iTurn < CS_Max; iTurn++)
		{
			sCorner = GetInFront(masThings.Tail(), mpcGrid->GetPropTable()->Get(uiProp)->asSizes[iTurn], (masThings.Tail()->uiProp == PR_BoothBench) ? KNEE_ROOM : WALK_BY);
			AddPlace(sCorner, (uint8)iTurn, (iTurn == masThings.Tail()->uiTurn) ? 2 : ((((iTurn ^ masThings.Tail()->uiTurn) & 1) == 0) ? 1 : 0));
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
				if ((eHow != FU_Ahead) || (iTurn == GetRowTurn(psRoom)))
				{
					FindWallPlaces(uiProp, eHow, x, y, (ECitySide)iTurn);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along a wall of a game cell: at each end of it and in the middle, or in a line where it's evenly spaced.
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
	int32				iWidth;
	int32				iStep;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	if (!IsWallAt(x, y, eSide) || (GetThingSize(uiProp, (uint8)eSide).x * GetThingSize(uiProp, (uint8)eSide).y > 1))
	{
		return;
	}
	sSize = psShape->asSizes[eSide];
	bUpright = (eSide == CS_East) || (eSide == CS_West);
	iIn = (IsStripFilled(x, y, eSide) ? 1 : 0) + ((eHow == FU_Manned) ? BEHIND_COUNTER : 0);
	iFrom = IsStripFilled(x, y, bUpright ? CS_North : CS_West) ? 1 : 0;
	iWidth = bUpright ? sSize.y : sSize.x;
	iStep = (iWidth > PATTERN_SIZE / 2) ? PATTERN_SIZE : PATTERN_SIZE / 2;
	iTo = PATTERN_SIZE - (IsStripFilled(x, y, bUpright ? CS_South : CS_East) ? 1 : 0) - iWidth;
	for (i = 0; (i < 3) && (iTo >= iFrom); i++)
	{
		iAlong = (i == 0) ? iFrom : ((i == 1) ? iTo : (iFrom + iTo) / 2);
		if (eHow == FU_Line)
		{
			iAlong = Lesser(Greater(i * iStep + (iStep - iWidth) / 2, iFrom), iTo);
		}
		if ((i > 0) && ((iAlong == iFrom) || ((eHow == FU_Line) && (i * iStep >= PATTERN_SIZE))))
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
// The nearer the middle of the room the better.  Those after the first of them are turned as it is and in line with it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindMiddlePlaces(uint16 uiProp, int32 x, int32 y)
{
	const SPropShape*	psShape;
	SCityRoom*			psRoom;
	SInt32Vec2			sCorner;
	SFurnished*			psLast;
	int32				iTurn;
	int32				iFar;
	int32				iWorth;
	int32				iX;
	int32				iY;
	bool				bOne;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	psRoom = mcFloor.GetRoom();
	bOne = GetThingSize(uiProp, 0).x * GetThingSize(uiProp, 0).y == 1;
	iFar = abs((x * 2 + 1) - (psRoom->uiX * 2 + psRoom->uiWidth)) + abs((y * 2 + 1) - (psRoom->uiY * 2 + psRoom->uiDepth));
	psLast = FindLast(uiProp);
	for (iTurn = 0; iTurn < CS_Max; iTurn++)
	{
		//More than one game cell of it is where it's made to be.
		sCorner = bOne ? SInt32Vec2((PATTERN_SIZE - psShape->asSizes[iTurn].x) / 2, (PATTERN_SIZE - psShape->asSizes[iTurn].y) / 2) : mpcGrid->GetPropTable()->Get(GetThingPart(uiProp, (uint8)iTurn, 0, 0))->asHomes[iTurn];
		if (IsDesk(uiProp))
		{
			//Its back is near the game cell's edge, so that there's room in it for a chair.
			switch (iTurn)
			{
			case CS_North:	sCorner.y = 1;												break;
			case CS_East:	sCorner.x = PATTERN_SIZE - 1 - psShape->asSizes[iTurn].x;	break;
			case CS_South:	sCorner.y = PATTERN_SIZE - 1 - psShape->asSizes[iTurn].y;	break;
			default:		sCorner.x = 1;												break;
			}
		}
		if (IsFlat(uiProp))
		{
			//Clear of the walls that are in the game cell itself.
			sCorner.x += ((sCorner.x == 0) && IsStripFilled(x, y, CS_West)) ? 1 : 0;
			sCorner.y += ((sCorner.y == 0) && IsStripFilled(x, y, CS_North)) ? 1 : 0;
		}
		sCorner.Init(x * PATTERN_SIZE + sCorner.x, y * PATTERN_SIZE + sCorner.y);
		iWorth = mcRandom.Next(0, WORTH_BY_CHANCE - 1) - iFar * 20;
		if (psLast != NULL)
		{
			iX = abs(x - (psLast->sCorner.x >> PATTERN_SHIFT));
			iY = abs(y - (psLast->sCorner.y >> PATTERN_SHIFT));
			iWorth = mcRandom.Next(0, WORTH_BY_CHANCE / 4) - iFar * 5 - (iX + iY) * 10 + ((iTurn == psLast->uiTurn) ? 120 : 0) + (((iX == 0) || (iY == 0)) ? 80 : 0);
		}
		AddPlace(sCorner, (uint8)iTurn, iWorth);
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

	if ((eHow == FU_Line) && (miLine >= 0))
	{
		return GetLineWorth(uiProp, sCorner, uiTurn);
	}
	if (eHow == FU_AtBed)
	{
		return GetBedsideWorth(uiProp, sCorner, uiTurn);
	}
	if (eHow == FU_ByDoor)
	{
		return (mcFloor.NumDoors() > 0) ? -abs(sCorner.x - mcFloor.GetDoor(0).x) - abs(sCorner.y - mcFloor.GetDoor(0).y) : 0;
	}
	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	sSize = psShape->asSizes[uiTurn];
	bNear = (uiTurn == CS_East) || (uiTurn == CS_South);
	bTall = psShape->iHeight + psShape->iHomeHeight - PROP_FOOT > TALL_THING;
	iWorth = mcRandom.Next(0, WORTH_BY_CHANCE - 1) - (bNear ? (bTall ? 70 : 25) : 0);

	//In a corner there's something at one end of it.
	sEnd.Init(sCorner.x + (((uiTurn & 1) == 0) ? -1 : 0), sCorner.y + (((uiTurn & 1) != 0) ? -1 : 0));
	bNear = !mcFloor.IsFree(sEnd);
	sEnd.Init(sCorner.x + (((uiTurn & 1) == 0) ? sSize.x : 0), sCorner.y + (((uiTurn & 1) != 0) ? sSize.y : 0));
	iWorth += (bNear || !mcFloor.IsFree(sEnd)) ? (((eHow == FU_Corner) || (eHow == FU_Line)) ? 80 : 20) : 0;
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
// Next to the last of the line, as far along as they're spaced, then as near that as there is on the same wall.  After that
// it's along another wall, from a corner if it can be.  What needs room beside it is only next to one if there's nowhere else.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetLineWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn)
{
	SFurnished*		psThing;
	SInt32Vec2		sSize;
	SInt32Vec2		sEnd;
	size			ui;
	int32			iAlong;
	int32			iBack;
	int32			iWorth;
	bool			bUpright;	//The wall goes north and south.

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	bUpright = (uiTurn & 1) != 0;
	iWorth = mcRandom.Next(0, WORTH_BY_CHANCE / 4);
	sEnd.Init(sCorner.x + (bUpright ? 0 : -1), sCorner.y + (bUpright ? -1 : 0));
	iWorth += !mcFloor.IsFree(sEnd) ? 40 : 0;
	sEnd.Init(sCorner.x + (bUpright ? 0 : sSize.x), sCorner.y + (bUpright ? sSize.y : 0));
	iWorth += !mcFloor.IsFree(sEnd) ? 40 : 0;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		//Those on the same wall have their backs to it, wherever it is in their game cells.
		psThing = masThings.Get(ui);
		if (psThing->uiTurn != uiTurn)
		{
			continue;
		}
		iBack = bUpright ? (sCorner.x - psThing->sCorner.x) : (sCorner.y - psThing->sCorner.y);
		iBack += ((uiTurn == CS_East) ? sSize.x - psThing->sSize.x : 0) + ((uiTurn == CS_South) ? sSize.y - psThing->sSize.y : 0);
		iAlong = bUpright ? abs(sCorner.y - psThing->sCorner.y) : abs(sCorner.x - psThing->sCorner.x);
		if (abs(iBack) > 1)
		{
			continue;
		}
		if ((ui == (size)miLine) && (psThing->uiProp == uiProp))
		{
			iWorth = mcRandom.Next(0, 1) + WORTH_OF_LINE - abs(iAlong - miLineStep) * 4;
		}
		if ((psThing->uiProp == uiProp) && (iAlong < GetLineStep(uiProp, bUpright ? sSize.y : sSize.x) - 1))
		{
			return iWorth - 2 * WORTH_OF_LINE;
		}
	}
	return iWorth;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside a bed that hasn't one yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetBedsideWorth(uint16 uiProp, SInt32Vec2 sCorner, uint8 uiTurn)
{
	SFurnished*		psThing;
	SFurnished*		psBed;
	SInt32Vec2		sSize;
	size			ui;
	int32			iBed;
	int32			iBest;
	int32			iGap;
	int32			iOther;		//From the bed to the nearest of what this is.

	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	iBest = 0;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psBed = masThings.Get(ui);
		iGap = Greater(Greater(sCorner.x - psBed->sCorner.x - psBed->sSize.x, psBed->sCorner.x - sCorner.x - sSize.x), Greater(sCorner.y - psBed->sCorner.y - psBed->sSize.y, psBed->sCorner.y - sCorner.y - sSize.y));
		if ((psBed->uiProp != PR_HospitalBed) || (psBed->uiTurn != uiTurn) || (iGap > PATTERN_SIZE / 2))
		{
			continue;
		}
		iOther = PATTERN_SIZE;
		for (iBed = 0; iBed < (int32)masThings.NumElements(); iBed++)
		{
			psThing = masThings.Get(iBed);
			if (psThing->uiProp == uiProp)
			{
				iOther = Lesser(iOther, Greater(abs(psThing->sCorner.x - psBed->sCorner.x), abs(psThing->sCorner.y - psBed->sCorner.y)));
			}
		}
		iBest = Greater(iBest, 100 + iOther * 10 - iGap * 10);
	}
	return iBest + mcRandom.Next(0, 9);
}


//////////////////////////////////////////////////////////////////////////
//
// The last of a prop that was put in the room, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SFurnished* CRoomFurnisher::FindLast(uint16 uiProp)
{
	size	ui;

	for (ui = masThings.NumElements(); ui > 0; ui--)
	{
		if (masThings.Get(ui - 1)->uiProp == uiProp)
		{
			return masThings.Get(ui - 1);
		}
	}
	return NULL;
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
	SInt32Vec2	sFirst;		//The north west of all its parts, and
	SInt32Vec2	sEnd;		//past their south east.
	SInt32Vec2	sHome;
	SInt32Vec3	sFine;
	SInt32Vec2	sCell;
	bool		bFits;
	int32		iDesign;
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

	mcFloor.KeepReached();
	sFirst = asParts[0].sCorner;
	sEnd = sFirst;
	for (i = 0; i < iParts; i++)
	{
		psPart = &asParts[i];
		sFirst.Init(Lesser(sFirst.x, psPart->sCorner.x), Lesser(sFirst.y, psPart->sCorner.y));
		sEnd.Init(Greater(sEnd.x, psPart->sCorner.x + psPart->sSize.x), Greater(sEnd.y, psPart->sCorner.y + psPart->sSize.y));
		Mark(psPart, true);
		masThings.Add(psPart);
	}
	if (!IsAllReached(sFirst, SInt32Vec2(sEnd.x - sFirst.x, sEnd.y - sFirst.y)))
	{
		mcFloor.PutBackReached();
		for (i = iParts - 1; i >= 0; i--)
		{
			Mark(&asParts[i], false);
			masThings.RemoveTail();
		}
		return false;
	}

	//All of a room's of a kind are alike.
	iDesign = mcFloor.GetRoom()->uiX * 31 + mcFloor.GetRoom()->uiY * 17 + mcFloor.GetRoom()->uiStorey * 7 + uiProp;
	for (i = 0; i < iParts; i++)
	{
		psPart = &asParts[i];
		sCell.Init(psPart->sCorner.x >> PATTERN_SHIFT, psPart->sCorner.y >> PATTERN_SHIFT);
		sFine.Init(psPart->sCorner.x & (PATTERN_SIZE - 1), psPart->sCorner.y & (PATTERN_SIZE - 1), mpcGrid->GetPropTable()->Get(psPart->uiProp)->iHomeHeight);
		mpcGrid->AddProp(sCell.x, sCell.y, mpcGrid->GetGroundLevel(sCell.x, sCell.y) + mcFloor.GetRoom()->uiStorey * LEVELS_IN_STOREY, sFine, GetPropDesign(psPart->uiProp, iDesign), psPart->uiTurn);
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
// Where the room's walked from: its first door, or the middle if it has none.
// False if there's nowhere to stand.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::FindStart(SInt32Vec2* psFrom)
{
	SCityRoom*	psRoom;

	if (mcFloor.NumDoors() > 0)
	{
		*psFrom = mcFloor.GetDoor(0);
		return true;
	}
	psRoom = mcFloor.GetRoom();
	psFrom->Init(psRoom->uiX * PATTERN_SIZE + psRoom->uiWidth * PATTERN_SIZE / 2, psRoom->uiY * PATTERN_SIZE + psRoom->uiDepth * PATTERN_SIZE / 2);
	return mcFloor.FindStand(*psFrom, psFrom);
}


//////////////////////////////////////////////////////////////////////////
//
// Every door from the first of them, and every thing that's used, now that
// something's been put within a rectangle.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsAllReached(SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	SInt32Vec2	sFrom;
	size		ui;

	if (!FindStart(&sFrom))
	{
		return false;
	}
	mcFloor.ReachPast(sFrom, sCorner, sSize);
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
// Whether someone can stand right up against it, on a side it's used from.  A counter that's served from has to be got
// behind as well, and a pod's front is clear from one end to the other.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsThingReached(SFurnished* psThing)
{
	int32	iSide;

	if (IsCounter(psThing->uiProp))
	{
		return IsSideReached(psThing, 0) && IsSideReached(psThing, 2);
	}
	if (psThing->uiProp == PR_SleepingPods)
	{
		return IsSideReached(psThing, 0, true);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((iSide == 2) || ((iSide != 0) && IsUsedInFront(psThing->uiProp)))
		{
			continue;	//Its back.
		}
		if (IsSideReached(psThing, iSide))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's so many quarter turns from its front: somewhere along it, or everywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsSideReached(SFurnished* psThing, int32 iSide, bool bAllAlong)
{
	SFurnished	sThing;
	SInt32Vec2	sPlace;
	int32		iAlong;
	int32		iHalf;

	sThing = *psThing;
	sThing.uiTurn = (uint8)((psThing->uiTurn + iSide) & 3);
	iHalf = (((sThing.uiTurn & 1) == 0) ? sThing.sSize.x : sThing.sSize.y) / 2 - (bAllAlong ? 1 : 0);	//Whoever stands there takes up a fine cell on each side.
	for (iAlong = -iHalf; iAlong <= iHalf; iAlong++)
	{
		sPlace = GetInFront(&sThing, SInt32Vec2(1, 1), 1);
		sPlace.Init(sPlace.x + (((sThing.uiTurn & 1) == 0) ? iAlong : 0), sPlace.y + (((sThing.uiTurn & 1) != 0) ? iAlong : 0));
		if (mcFloor.IsReached(sPlace) != bAllAlong)
		{
			return !bAllAlong;
		}
	}
	return bAllAlong;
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

