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
#include <stdlib.h>
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "TableRows.h"
#include "RoomSpots.h"
#include "CityUnits.h"


#define BALCONY_FLOOR	4	//Quarters of a fine cell from the bottom of one to where somebody stands.
#define QUARTER			(WALK_UNITS / 4)
#define BATH_DEEP		15					//Quarters of a fine cell that whoever's in a bath sits under the water: it's up to their shoulders.
#define SEAT_LEG_ROOM	2					//Fine cells.  A seat with something nearer in front of it isn't sat in.
#define STEP_OFF_FAR	9					//The same, from the middle of a seat or a bed to where it's got off to,
#define STEP_OFF_BACK	4					//and how much further than over its back they'd rather go.
#define TABLE_REACH		3					//The same, from the front of a seat to a table that's eaten at from it.
#define DANCE_APART		3					//The same, between those who dance,
#define DANCE_FAR		9					//and how far from the middle of the floor they do.
#define DANCE_ACROSS	(DANCE_FAR * 2 / DANCE_APART + 1)
#define DANCE_WORTH		140
#define WORK_REACH		4					//The same.  Nobody works at what they can't get as near as this to.


//What's bathed in, and how each of those who do sits in it.  In quarters of a fine cell.
struct SBathKind
{
	uint16	uiProp;
	int32	iSurface;	//The water's, over the floor.
	int32	iAlong;		//How far they are from its middle towards its right, when its back is to the north,
	int32	aiOut[2];	//and from its back.
	uint8	uiFaces;	//How many sides on from its back they look to.
};


static const SBathKind	gasBathKinds[] =
{
	{PR_Bath,			10,		0,		{11, 11},	2},
	{PR_BathPool,		8,		-5,		{10, 20},	1},		//Two at each end, who look across to the others.
	{PR_BathPool + 1,	8,		5,		{10, 20},	3},
};


//What's only looked at, from in front of it.
static const SSpotKind	gsLookedAt = {PR_Max, SU_Stand, BEHAVIOUR_NONE, 0, 0, AT_Here, 1, 0, 0, 0, 0};


//A counter is one thing to whoever's before it and another to whoever's behind.
static const SSpotKind	gasSpotKinds[] =
{
	//Prop.				Use.		Task.				Need.			Amount.	At.				Places.	Apart.	Out.	High.	Upper.
	{PR_Mattress,		SU_Lie,		PTA_GoToBed,		CN_Tiredness,	220,	AT_Here,		1,		0,		17,		3,		0},
	{PR_SingleBed,		SU_Lie,		PTA_GoToBed,		CN_Tiredness,	240,	AT_Here,		1,		0,		20,		8,		0},
	{PR_DoubleBed,		SU_Lie,		PTA_GoToBed,		CN_Tiredness,	240,	AT_Here,		2,		7,		20,		8,		0},
	{PR_BigBed,			SU_Lie,		PTA_GoToBed,		CN_Tiredness,	250,	AT_Here,		2,		7,		20,		8,		0},
	{PR_BunkBed,		SU_Lie,		PTA_GoToBed,		CN_Tiredness,	240,	AT_Here,		2,		0,		19,		8,		25},
	{PR_SleepingPods,	SU_Lie,		PTA_GoToBed,		CN_Tiredness,	240,	AT_Here,		2,		0,		0,		6,		28},
	{PR_Cot,			SU_Lie,		BEHAVIOUR_NONE,		0,				0,		AT_Here,		1,		0,		0,		8,		0},
	{PR_KitchenStool,	SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		1,		0,		0,		0,		0},
	{PR_KitchenChair,	SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		1,		0,		0,		0,		0},
	{PR_SteelChair,		SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		1,		0,		0,		0,		0},
	{PR_SwivelChair,	SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		1,		0,		0,		0,		0},
	{PR_HighBackedChair,	SU_Sit,	PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		1,		0,		0,		0,		0},
	{PR_Armchair,		SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		1,		0,		10,		0,		0},
	{PR_Sofa,			SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		2,		6,		11,		0,		0},
	{PR_SunkenSofa,		SU_Sit,		PTA_SitAbout,		NEED_NONE,		0,		PAT_Seat,		2,		6,		13,		0,		0},
	{PR_Toilet,			SU_Sit,		PTA_Toilet,			CN_Toilet,		255,	AT_Here,		1,		0,		9,		0,		0},
	{PR_Shower,			SU_In,		PTA_Shower,			CN_Dirt,		255,	AT_Here,		1,		0,		10,		4,		0},
	{PR_Bath,			SU_Sit,		PTA_Bathe,			CN_Dirt,		255,	AT_Here,		1,		0,		0,		0,		0},		//gasBathKinds.
	{PR_WashBasin,		SU_Stand,	PTA_WashDressed,	CN_Dirt,		110,	AT_Here,		1,		0,		0,		0,		0},
	{PR_RowOfBasins,	SU_Stand,	PTA_WashDressed,	CN_Dirt,		110,	AT_Here,		2,		7,		0,		0,		0},
	{PR_WaterDrum,		SU_Stand,	PTA_WashDressed,	CN_Dirt,		120,	AT_Here,		1,		0,		0,		0,		0},
	{PR_KitchenSink,	SU_Stand,	PTA_WashDressed,	CN_Dirt,		50,		AT_Here,		1,		0,		0,		0,		0},
	{PR_Cooker,			SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Cooker,		1,		0,		0,		0,		0},
	{PR_Kitchenette,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Cooker,		1,		0,		0,		0,		0},
	{PR_HotPlate,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Cooker,		1,		0,		0,		0,		0},
	{PR_Fridge,			SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Larder,		1,		0,		0,		0,		0},
	{PR_SmallFridge,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Larder,		1,		0,		0,		0,		0},
	{PR_Wardrobe,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Wardrobe,	1,		0,		0,		0,		0},
	{PR_Lockers,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Wardrobe,	1,		0,		0,		0,		0},
	{PR_ClothesRack,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Wardrobe,	1,		0,		0,		0,		0},
	{PR_WashingMachine,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Washer,		1,		0,		0,		0,		0},
	{PR_RubbishBin,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Bin,		1,		0,		0,		0,		0},
	{PR_StreetBins,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Bins,		1,		0,		0,		0,		0},
	{PR_Bookshelf,		SU_Stand,	PTA_Read,			CN_Fun,			75,		AT_Here,		1,		0,		0,		0,		0},
	{PR_HiFi,			SU_Stand,	PTA_Music,			CN_Fun,			75,		AT_Here,		1,		0,		0,		0,		0},
	{PR_Radio,			SU_Stand,	PTA_Music,			CN_Fun,			55,		AT_Here,		1,		0,		0,		0,		0},
	{PR_VendingMachine,	SU_Stand,	PTA_EatFromMachine,	CN_Hunger,		110,	AT_Here,		1,		0,		0,		0,		0},
	{PR_ServingCounter,	SU_Stand,	PTA_EatOut,			CN_Hunger,		180,	AT_Here,		2,		7,		0,		0,		0},
	{PR_ServingCounter,	SU_Behind,	BEHAVIOUR_NONE,		0,				0,		PAT_Post,		2,		7,		0,		0,		0},
	{PR_EmploymentCounter,	SU_Stand,	PTA_FindWork,	NEED_NONE,		0,		AT_Here,		1,		0,		0,		0,		0},
	{PR_SortingTable,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Post,		2,		7,		0,		0,		0},
	{PR_FilingCabinets,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_CardIndex,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_Photocopier,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_WaterCooler,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_Pigeonholes,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_RollingShelves,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_MicroficheReader,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_TubeStation,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_Mainframe,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_TapeDrive,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_DiskDrives,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_TapeRack,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_LinePrinter,	SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_CardReader,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_Teletype,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_SwitchRack,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_CableFrame,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_TestDesk,		SU_Stand,	BEHAVIOUR_NONE,		0,				0,		PAT_Round,		1,		0,		0,		0,		0},
	{PR_NoodleCounter,	SU_Stand,	PTA_EatOut,	CN_Hunger,	180,	AT_Here,	2,	7,	0,	0,	0},
	{PR_NoodleCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_WokRange,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_BarStool,	SU_Sit,	PTA_SitAbout,	NEED_NONE,	0,	PAT_Seat,	1,	0,	0,	4,	0},
	{PR_BoothBench,	SU_Sit,	PTA_SitAbout,	NEED_NONE,	0,	PAT_Seat,	2,	7,	0,	0,	0},
	{PR_WaitingBench,	SU_Sit,	PTA_SitAbout,	NEED_NONE,	0,	PAT_Seat,	3,	5,	0,	0,	0},
	{PR_HoldingBench,	SU_Sit,	PTA_SitAbout,	NEED_NONE,	0,	PAT_Seat,	2,	6,	6,	0,	0},
	{PR_TreatmentCouch,	SU_Sit,	PTA_SitAbout,	NEED_NONE,	0,	PAT_Seat,	1,	0,	23,	3,	0},		//On the end of it, for whoever's next.
	{PR_WeightsBench,	SU_Sit,	PTA_LiftWeights,	CN_Fun,	70,	AT_Here,	1,	0,	15,	0,	0},
	{PR_BarCounter,	SU_Stand,	PTA_Drink,	CN_Company,	110,	AT_Here,	2,	7,	0,	0,	0},
	{PR_BarCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_TillCounter,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Till,	1,	0,	0,	0,	0},
	{PR_TillCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_GoodsShelves,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_ColdCabinet,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_DrinksFridge,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_MagazineRack,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_FoodShelves,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_VegetableStand,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_FreezerChest,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_TrolleyBay,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Trolley,	1,	0,	0,	0,	0},
	{PR_BeltTill,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Till,	1,	0,	0,	0,	0},
	{PR_BeltTill,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_ToyShelves,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_ToyTable,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_BarredCounter,	SU_Stand,	PTA_Pawn,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_GlassCase,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_ShelfOfSets,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_StackedSets,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_MarketElectronics,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_HallPartsStall,	SU_Stand,	PTA_BuyThing,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_BarredCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_BankCounter,	SU_Stand,	PTA_Bank,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_BankCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_SalesDesk,	SU_Stand,	PTA_BuyCar,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_KeyBoard,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_SlipDesk,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_VaultDoor,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_DepositBoxes,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_CoinWashers,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Washer,	2,	7,	0,	0,	0},
	{PR_BathPool,	SU_Sit,	PTA_BatheOut,	CN_Dirt,	255,	AT_Here,	2,	6,	0,	0,	0},		//gasBathKinds.
	{PR_BathPool + 1,	SU_Sit,	PTA_BatheOut,	CN_Dirt,	255,	AT_Here,	2,	6,	0,	0,	0},
	{PR_ShowerRow,	SU_In,	PTA_ShowerOut,	CN_Dirt,	240,	AT_Here,	3,	5,	7,	2,	0},
	{PR_BarberChair,	SU_Sit,	PTA_Haircut,	NEED_NONE,	0,	AT_Here,	1,	0,	8,	2,	0},
	{PR_BarberChair,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_GameCabinet,	SU_Stand,	PTA_PlayMachine,	CN_Fun,	95,	AT_Here,	1,	0,	0,	0,	0},
	{PR_Pinball,	SU_Stand,	PTA_PlayMachine,	CN_Fun,	95,	AT_Here,	1,	0,	0,	0,	0},
	{PR_PoolTable,	SU_Stand,	PTA_PlayPool,	CN_Fun,	110,	AT_Here,	1,	0,	0,	0,	0},		//One at each side of each of its halves.
	{PR_PoolTable,	SU_Behind,	PTA_PlayPool,	CN_Fun,	110,	AT_Here,	1,	0,	0,	0,	0},
	{PR_PoolTable + 1,	SU_Stand,	PTA_PlayPool,	CN_Fun,	110,	AT_Here,	1,	0,	0,	0,	0},
	{PR_PoolTable + 1,	SU_Behind,	PTA_PlayPool,	CN_Fun,	110,	AT_Here,	1,	0,	0,	0,	0},
	{PR_RouletteTable,	SU_Stand,	PTA_PlayRoulette,	CN_Fun,	110,	AT_Here,	2,	8,	0,	0,	0},
	{PR_RouletteTable,	SU_Behind,	PTA_PlayRoulette,	CN_Fun,	110,	AT_Here,	2,	8,	0,	0,	0},
	{PR_OneArmedBandit,	SU_Stand,	PTA_PlayBandit,	CN_Fun,	80,	AT_Here,	1,	0,	0,	0,	0},
	{PR_TableGame,	SU_Stand,	PTA_PlayMachine,	CN_Fun,	95,	AT_Here,	1,	0,	0,	0,	0},
	{PR_ChangeMachine,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_DeckBooth,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_CoatCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_SurgicalChair,	SU_Sit,	PTA_SeeMedic,	NEED_NONE,	0,	AT_Here,	1,	0,	10,	2,	0},
	{PR_SurgicalChair,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_PharmacyCounter,	SU_Stand,	PTA_BuyMedicine,	NEED_NONE,	0,	AT_Here,	2,	7,	0,	0,	0},
	{PR_PharmacyCounter,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_HallStall,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_HallStall,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Till,	1,	0,	0,	0,	0},
	{PR_HallStall,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_FishStall,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Goods,	1,	0,	0,	0,	0},
	{PR_FishStall,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Till,	1,	0,	0,	0,	0},
	{PR_FishStall,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_HallPartsStall,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_MarketElectronics,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_StampingPress,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_Furnace,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_AssemblyBench,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_Lathe,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_DrillPress,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_WeldingBench,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_Workbench,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_FloorScales,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_VehicleLift,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_VehicleLiftVan,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_OperatingTable,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_InstrumentCabinet,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_TeachersConsole,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_Altar,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_DispatchDesk,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_ChargeDesk,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_NursesStation,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_Post,	1,	0,	0,	0,	0},
	{PR_ControlCabinet,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_RobotArm,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_PartsBins,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_ToolBoard,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_Conveyor,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_TimeClock,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_PalletRack,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_WrappedPallet,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_Forklift,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_FuelPump,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_EngineHoist,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_AirCompressor,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_EvidenceCage,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_RiotRack,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_WantedScreen,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_PatientMonitor,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_DripStand,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_LinenTrolley,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_MedicineDrawers,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_LessonScreen,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_PlayBlocks,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_Turbine,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_Turbine + 1,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_WaterPump,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_Transformer,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_Switchgear,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_ControlDesk,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_ValvePipes,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_SettlingTank,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_CandleRack,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_RadioConsole,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_HealingTank,	SU_In,	PTA_BeHealed,	NEED_NONE,	0,	AT_Here,	1,	0,	0,	0,	0},
	{PR_HospitalBed,	SU_Lie,	PTA_LieInWard,	NEED_NONE,	0,	AT_Here,	1,	0,	19,	9,	0},
	{PR_HospitalBed,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Round,	1,	0,	0,	0,	0},
	{PR_TelephoneTable,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Phone,	1,	0,	0,	0,	0},
	{PR_WallTelephone,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Phone,	1,	0,	0,	0,	0},
	{PR_CellBunk,	SU_Lie,	BEHAVIOUR_NONE,	0,	0,	PAT_Cell,	1,	0,	6,	7,	0},
	{PR_PrisonBunk,	SU_Lie,	BEHAVIOUR_NONE,	0,	0,	CPA_PrisonBunk,	2,	1,	6,	9,	28},
	{PR_CanteenTable,	SU_Sit,	BEHAVIOUR_NONE,	0,	0,	PAT_PrisonSeat,	2,	8,	26,	0,	0},
	{PR_CanteenTable,	SU_Sit,	BEHAVIOUR_NONE,	0,	0,	PAT_PrisonSeat,	2,	8,	6,	0,	0},		//Those behind it.
	{PR_CanteenTable + 1,	SU_Sit,	BEHAVIOUR_NONE,	0,	0,	PAT_PrisonSeat,	2,	8,	26,	0,	0},
	{PR_CanteenTable + 1,	SU_Sit,	BEHAVIOUR_NONE,	0,	0,	PAT_PrisonSeat,	2,	8,	6,	0,	0},
	{PR_VisitingBooth,	SU_Sit,	BEHAVIOUR_NONE,	0,	0,	PAT_Booth,	1,	0,	24,	0,	0},
	{PR_VisitingBooth,	SU_Behind,	BEHAVIOUR_NONE,	0,	0,	PAT_BoothInside,	1,	0,	0,	0,	0},
	{PR_OfferingBox,	SU_Stand,	BEHAVIOUR_NONE,	0,	0,	PAT_Till,	1,	0,	0,	0,	0},
	{PR_KneelingBench,	SU_Stand,	PTA_Pray,	CN_Fun,	40,	AT_Here,	2,	6,	0,	0,	0},
};


//////////////////////////////////////////////////////////////////////////
//
// What's watched from a seat, the caretaker's screens not among them.
//
//////////////////////////////////////////////////////////////////////////
bool IsTelevision(uint16 uiProp)
{
	return (uiProp == PR_Television) || (uiProp == PR_TelevisionCrate) || (uiProp == PR_BigTelevision) || (uiProp == PR_WallOfScreens);
}


//////////////////////////////////////////////////////////////////////////
//
// What a meal's eaten at.  One that's too low isn't among them, nor a desk.
//
//////////////////////////////////////////////////////////////////////////
bool IsEatenAt(uint16 uiProp)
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
	case PR_NoodleCounter:
	case PR_BarCounter:
	case PR_BoothTable:
	case PR_CardTable:
	case PR_FoldingTable:
	case PR_CanteenTable:
	case PR_CanteenTable + 1:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where food's kept in a home that has no fridge.
//
//////////////////////////////////////////////////////////////////////////
bool IsLarder(uint16 uiProp)
{
	return (uiProp == PR_KitchenCounter) || (uiProp == PR_Kitchenette) || (uiProp == PR_HotPlate) || (uiProp == PR_Cooker);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a place behind it for whoever serves at it, so that nobody works from in front.
//
//////////////////////////////////////////////////////////////////////////
bool IsWorkedFromBehind(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasSpotKinds); ui++)
	{
		if ((gasSpotKinds[ui].uiProp == uiProp) && (gasSpotKinds[ui].eUse == SU_Behind))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's at work has a place at it, which someone has to be able to get to.
//
//////////////////////////////////////////////////////////////////////////
bool IsWorkedAt(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasSpotKinds); ui++)
	{
		if ((gasSpotKinds[ui].uiProp == uiProp) && ((gasSpotKinds[ui].uiAt == PAT_Round) || (gasSpotKinds[ui].uiAt == PAT_Post)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody does something at it, whatever it is.
//
//////////////////////////////////////////////////////////////////////////
bool IsUsed(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasSpotKinds); ui++)
	{
		if (gasSpotKinds[ui].uiProp == uiProp)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a bed of any kind.
//
//////////////////////////////////////////////////////////////////////////
bool IsLainOn(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasSpotKinds); ui++)
	{
		if ((gasSpotKinds[ui].uiProp == uiProp) && (gasSpotKinds[ui].eUse == SU_Lie))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The three outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::Init(CCityGrid* pcGrid, CCityRooms* pcRooms, CIndoorWays* pcWays)
{
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpcWays = pcWays;
	mcFloor.Init(pcGrid, pcRooms);
	muiRoom = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::Kill(void)
{
	mcFloor.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Marks what of the room can be walked to from its door.  False if none of it can.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomSpots::ReachRoom(void)
{
	SInt32Vec2	sPlace;

	if (!mcFloor.FindStart(&sPlace, true))
	{
		return false;
	}
	mcFloor.Reach(sPlace);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the room's to pasDest: those of its things in the order they stand there, and then some of its floor's, the
// nearest its middle first.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::Find(CArrayTemplate<SRoomSpot>* pasDest, uint16 uiRoom)
{
	SCityRoom*	psRoom;
	SRoomCell*	psCell;
	SCityProp*	psProp;
	size		uiProps;
	int32		iLevel;
	int32		x;
	int32		y;

	psRoom = mpcRooms->GetRoom(uiRoom);
	if ((psRoom->uiKind == RK_Core) || (psRoom->uiKind == RK_None) || (psRoom->uiCells == 0))
	{
		return;
	}
	muiRoom = uiRoom;
	mcFloor.Load(uiRoom);
	if (!ReachRoom())
	{
		return;
	}
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = mpcRooms->GetCell(x, y, psRoom->uiStorey);
			if ((psCell == NULL) || (psCell->uiRoom != uiRoom))
			{
				continue;
			}
			iLevel = mpcGrid->GetStoreyLevel(x, y, psRoom->uiStorey);
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				if (psProp->uiLevel == iLevel)
				{
					AddThing(pasDest, psProp, mpcGrid->GetPropPlace(x, y, psProp));
				}
				psProp++;
			}
			AddBalconies(pasDest, x, y, psRoom->uiStorey);
		}
	}
	AddFloor(pasDest, psRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// One that answers no need, that no task asks for and that's nobody's own.
//
//////////////////////////////////////////////////////////////////////////
void InitSpot(SRoomSpot* psSpot, uint16 uiRoom, uint16 uiProp, ESpotUse eUse)
{
	memset(psSpot, 0, sizeof(SRoomSpot));
	psSpot->uiOffer = ITEM_NONE;
	psSpot->uiRoom = uiRoom;
	psSpot->uiProp = uiProp;
	psSpot->uiTask = BEHAVIOUR_NONE;
	psSpot->uiAt = AT_Here;
	psSpot->uiUse = (uint8)eUse;
}


//////////////////////////////////////////////////////////////////////////
//
// What's done there, and how much of which need that meets.
//
//////////////////////////////////////////////////////////////////////////
void SetSpotNeed(SRoomSpot* psSpot, uint16 uiTask, uint8 uiNeed, uint8 uiAmount)
{
	psSpot->uiTask = uiTask;
	psSpot->uiNeed = uiNeed;
	psSpot->uiAmount = uiAmount;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for what nobody bathes in.
//
//////////////////////////////////////////////////////////////////////////
static const SBathKind* FindBathKind(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasBathKinds); ui++)
	{
		if (gasBathKinds[ui].uiProp == uiProp)
		{
			return &gasBathKinds[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How high the water is over the place of whoever's in a thing, in WALK_UNITS.  0 if there's none in it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetWaterOver(uint16 uiProp) { return (FindBathKind(uiProp) != NULL) ? BATH_DEEP * QUARTER : 0; }


//////////////////////////////////////////////////////////////////////////
//
// A place on a thing, in WALK_UNITS: iAlong its middle to the east or the south and iOut from its back, which are in
// quarters of a fine cell, as iHigh is over what it stands on.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetOnThing(SInt32Vec3 sCorner, SInt32Vec2 sSize, uint8 uiTurn, int32 iAlong, int32 iOut, int32 iHigh)
{
	SInt32Vec3	sDest;
	SInt32Vec2	sBack;
	int32		iDeep;
	bool		bAcross;

	bAcross = !IsAlongX(uiTurn);
	iDeep = (bAcross ? sSize.y : sSize.x) * WALK_UNITS;
	iOut = (iOut == 0) ? 0 : iDeep / 2 - iOut * QUARTER;	//How far to its back from its middle.
	sBack = GetSideStep((ECitySide)uiTurn);
	sDest.x = sCorner.x * WALK_UNITS + sSize.x * WALK_UNITS / 2 + sBack.x * iOut + (bAcross ? iAlong * QUARTER : 0);
	sDest.y = sCorner.y * WALK_UNITS + sSize.y * WALK_UNITS / 2 + sBack.y * iOut + (bAcross ? 0 : iAlong * QUARTER);
	sDest.z = sCorner.z * WALK_UNITS + iHigh * QUARTER;
	return sDest;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way somebody who's on a thing faces, or their feet are if they lie on it.  Mostly it's away from its back.  Whoever's on a bunk in
// a cell lies along the wall, and a stool in front of a table faces that, as does one behind it.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetFacingOn(uint16 uiProp, uint8 uiTurn, bool bBehind)
{
	switch (uiProp)
	{
	case PR_CellBunk:
	case PR_PrisonBunk:
		return (uint8)((uiTurn + 1) & (CS_Max - 1));
	case PR_CanteenTable:
	case PR_CanteenTable + 1:
	case PR_VisitingBooth:
		return bBehind ? (uint8)GetOppositeSide((ECitySide)uiTurn) : uiTurn;
	default:
		return (uint8)GetOppositeSide((ECitySide)uiTurn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing in the way straight from a place on a thing to one beside it, but that thing itself.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomSpots::IsStepClear(SInt32Vec3 sBody, SInt32Vec3 sCorner, SInt32Vec2 sSize, SInt32Vec2 sStand)
{
	SInt32Vec3	sTo;
	SInt32Vec2	sAt;
	int32		iFar;
	int32		i;

	sTo = GetFineMiddle(sStand, 0);
	iFar = Greater(Greater(abs(sTo.x - sBody.x), abs(sTo.y - sBody.y)), 1);
	for (i = 0; i <= iFar; i += QUARTER / 4)
	{
		sAt.Init((sBody.x + (sTo.x - sBody.x) * i / iFar) / WALK_UNITS, (sBody.y + (sTo.y - sBody.y) * i / iFar) / WALK_UNITS);
		if (((sAt.x < sCorner.x) || (sAt.x >= sCorner.x + sSize.x) || (sAt.y < sCorner.y) || (sAt.y >= sCorner.y + sSize.y)) && !mcFloor.IsFree(sAt))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they get off a seat or a bed to, and on to it from: where they'd stand before it, unless they'd go through something on the way,
// as at a desk.  Then it's as near as can be to one side of it, or behind it if there's no room there.  That's left as it was if
// there's nowhere at all.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::FindStepOff(SInt32Vec3 sBody, SInt32Vec3 sCorner, SInt32Vec2 sSize, uint8 uiTurn, SInt32Vec2* psStand)
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sBack;
	SInt32Vec2	sPlace;
	SInt32Vec2	sFar;
	int32		iFar;
	int32		iBest;
	int32		x;
	int32		y;

	if (IsStepClear(sBody, sCorner, sSize, *psStand))
	{
		return;
	}
	sMiddle = GetWalkFine(sBody);
	sBack = GetSideStep((ECitySide)uiTurn);
	iBest = INT32_MAX;
	for (y = -STEP_OFF_FAR; y <= STEP_OFF_FAR; y++)
	{
		for (x = -STEP_OFF_FAR; x <= STEP_OFF_FAR; x++)
		{
			sPlace.Init(sMiddle.x + x, sMiddle.y + y);
			sFar.Init(abs(x), abs(y));
			iFar = sFar.x + sFar.y + (((x * sBack.x + y * sBack.y) * 2 > Greater(sFar.x, sFar.y)) ? STEP_OFF_BACK : 0);
			if ((iFar < iBest) && mcFloor.IsReached(sPlace) && IsStepClear(sBody, sCorner, sSize, sPlace))
			{
				iBest = iFar;
				*psStand = sPlace;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a seat's drawn up to something that can be eaten at.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomSpots::IsTableBefore(SCityProp* psProp, SInt32Vec3 sCorner)
{
	SCityProp*	psOther;
	SInt32Vec3	sOther;
	SInt32Vec2	sSize;
	SInt32Vec2	sOtherSize;
	SInt32Vec2	sFront;
	SInt32Vec2	sCell;
	size		uiProps;
	uint8		uiTurn;
	int32		x;
	int32		y;

	uiTurn = GetPropTurn(psProp);
	sSize = mpcGrid->GetPropTable()->Get(psProp->uiProp)->asSizes[uiTurn];
	sFront = GetWalkFine(GetOnThing(sCorner, sSize, uiTurn, 0, (!IsAlongX(uiTurn) ? sSize.y : sSize.x) * 4 + TABLE_REACH * 2, 0));
	sCell.Init(sFront.x / PATTERN_SIZE, sFront.y / PATTERN_SIZE);
	for (y = sCell.y - 1; y <= sCell.y + 1; y++)
	{
		for (x = sCell.x - 1; x <= sCell.x + 1; x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psOther); uiProps > 0; uiProps--, psOther++)
			{
				sOther = mpcGrid->GetPropPlace(x, y, psOther);
				sOtherSize = mpcGrid->GetPropTable()->Get(psOther->uiProp)->asSizes[GetPropTurn(psOther)];
				if (IsEatenAt(GetPlainProp(psOther->uiProp)) && (psOther->uiLevel == psProp->uiLevel) && (sFront.x >= sOther.x - 1) && (sFront.x <= sOther.x + sOtherSize.x) && (sFront.y >= sOther.y - 1) && (sFront.y <= sOther.y + sOtherSize.y))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Along it with their back to one end, and in the water.  A thing's left is to the west when its back is to the north, and goes round with that.
//
//////////////////////////////////////////////////////////////////////////
static void PutInBath(SRoomSpot* psSpot, const SBathKind* psBath, SInt32Vec3 sCorner, SInt32Vec2 sSize, uint8 uiTurn)
{
	int32	iAlong;

	iAlong = ((uiTurn == CS_North) || (uiTurn == CS_East)) ? psBath->iAlong : -psBath->iAlong;
	psSpot->sBody = GetOnThing(sCorner, sSize, uiTurn, iAlong, psBath->aiOut[psSpot->uiPlace], psBath->iSurface - BATH_DEEP);
	psSpot->uiBodyFacing = (uint8)((uiTurn + psBath->uiFaces) & (CS_Max - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// One for each of those who can use it at once, if it can be got to.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::AddKind(CArrayTemplate<SRoomSpot>* pasDest, SCityProp* psProp, SInt32Vec3 sCorner, const SSpotKind* psKind)
{
	SRoomSpot			sSpot;
	SInt32Vec3			sNear;
	SInt32Vec2			sStand;
	SInt32Vec2			sSize;
	uint8				uiTurn;
	int32				iDeep;
	int32				iAlong;
	int32				iPlaces;
	int32				iFar;
	int32				i;
	bool				bWork;
	bool				bBehind;

	uiTurn = GetPropTurn(psProp);
	sSize = mpcGrid->GetPropTable()->Get(psProp->uiProp)->asSizes[uiTurn];
	if (psKind->eUse == SU_Lie)
	{
		GetWholeThing(mpcGrid->GetPropTable(), psProp->uiProp, uiTurn, &sCorner, &sSize);
	}
	iDeep = !IsAlongX(uiTurn) ? sSize.y : sSize.x;
	iPlaces = psKind->uiPlaces;
	InitSpot(&sSpot, muiRoom, GetPlainProp(psProp->uiProp), psKind->eUse);
	SetSpotNeed(&sSpot, psKind->uiTask, psKind->uiNeed, psKind->uiAmount);
	sSpot.uiAt = psKind->uiAt;
	bBehind = (sSpot.uiUse == SU_Behind) || ((sSpot.uiAt == PAT_PrisonSeat) && (psKind->uiOut < iDeep * 2));
	sSpot.uiFacing = bBehind ? (uint8)GetOppositeSide((ECitySide)uiTurn) : uiTurn;
	sSpot.uiBodyFacing = GetFacingOn(sSpot.uiProp, uiTurn, bBehind);
	sSpot.bAtTable = (sSpot.uiUse == SU_Sit) && IsTableBefore(psProp, sCorner);
	bWork = (sSpot.uiAt == PAT_Round) || (sSpot.uiAt == PAT_Post);
	for (i = 0; i < iPlaces; i++)
	{
		iAlong = (iPlaces > 1) ? (i * 2 + 1 - iPlaces) * (int32)psKind->uiApart : 0;
		//In front of it, but beside a bed.
		sNear = GetOnThing(sCorner, sSize, uiTurn, iAlong, (sSpot.uiUse == SU_Lie) ? 0 : (bBehind ? -6 : iDeep * 4 + 6), 0);
		if (!mcFloor.FindStand(GetWalkFine(sNear), &sStand, true))
		{
			continue;	//The others may still do.
		}
		iFar = abs(sNear.x / WALK_UNITS - sStand.x) + abs(sNear.y / WALK_UNITS - sStand.y);
		if (((sSpot.uiUse == SU_Sit) && (psKind->uiOut != 0) && (sSpot.uiAt == PAT_Seat) && (iFar > SEAT_LEG_ROOM)) || (bWork && (iFar > WORK_REACH)))
		{
			continue;	//The others may still do.
		}
		sSpot.uiPlace = (uint8)i;
		if ((sSpot.uiUse == SU_Stand) || (sSpot.uiUse == SU_Behind))
		{
			sSpot.sBody = GetFineMiddle(sStand, sCorner.z * WALK_UNITS);
		}
		else
		{
			sSpot.sBody = GetOnThing(sCorner, sSize, uiTurn, iAlong, psKind->uiOut, ((i == 1) && (psKind->uiUpper != 0)) ? psKind->uiUpper : psKind->uiHigh);
			if (FindBathKind(sSpot.uiProp) != NULL)
			{
				PutInBath(&sSpot, FindBathKind(sSpot.uiProp), sCorner, sSize, uiTurn);
			}
			FindStepOff(sSpot.sBody, sCorner, sSize, uiTurn, &sStand);
		}
		sSpot.sPlace = MakeCityPlace(sStand, mpcRooms->GetRoom(muiRoom)->uiStorey);
		pasDest->Add(&sSpot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything it's for.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::AddThing(CArrayTemplate<SRoomSpot>* pasDest, SCityProp* psProp, SInt32Vec3 sCorner)
{
	size	ui;
	uint16	uiProp;

	uiProp = GetPlainProp(psProp->uiProp);
	if (IsTelevision(uiProp) || (uiProp == PR_HomeTerminal))
	{
		AddKind(pasDest, psProp, sCorner, &gsLookedAt);
		return;
	}
	for (ui = 0; ui < NUM_ROWS(gasSpotKinds); ui++)
	{
		if (gasSpotKinds[ui].uiProp == uiProp)
		{
			AddKind(pasDest, psProp, sCorner, &gasSpotKinds[ui]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out on each balcony that there's a door to from a game cell of the room.  They go as far as the door, and stand in the middle of it when they're on it,
// looking out.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::AddBalconies(CArrayTemplate<SRoomSpot>* pasDest, int32 x, int32 y, int32 iStorey)
{
	SRoomSpot	sSpot;
	SCityProp*	psProp;
	SInt32Vec3	sCorner;
	SInt32Vec2	sBeside;
	SInt32Vec2	sStand;
	size		uiProps;
	uint8		uiTurn;
	int32		iFloor;
	int32		iSide;

	iFloor = mpcGrid->GetStoreyHeight(x, y, iStorey);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (!mpcGrid->IsInside(sBeside.x, sBeside.y))
		{
			continue;
		}
		uiTurn = (uint8)GetOppositeSide((ECitySide)iSide);
		for (uiProps = mpcGrid->GetProps(sBeside.x, sBeside.y, &psProp); uiProps > 0; uiProps--, psProp++)
		{
			if (!IsBalcony(psProp->uiProp) || (GetPropTurn(psProp) != uiTurn))
			{
				continue;
			}
			sCorner = mpcGrid->GetPropPlace(sBeside.x, sBeside.y, psProp);
			if ((sCorner.z != iFloor) || !mcFloor.FindStand(GetBesideWall(SInt32Vec2(x, y), (ECitySide)iSide, -2), &sStand, true))
			{
				continue;
			}
			InitSpot(&sSpot, muiRoom, psProp->uiProp, SU_In);
			sSpot.uiAt = CPA_Balcony;
			sSpot.uiFacing = (uint8)iSide;
			sSpot.uiBodyFacing = (uint8)iSide;
			sSpot.sBody = GetOnThing(sCorner, mpcGrid->GetPropTable()->Get(psProp->uiProp)->asSizes[uiTurn], uiTurn, 0, 0, BALCONY_FLOOR);
			sSpot.sPlace = MakeCityPlace(sStand, iStorey);
			pasDest->Add(&sSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to stand on the floor, looking a different way from the one before
// it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::AddFloorSpot(CArrayTemplate<SRoomSpot>* pasDest, SRoomSpot* psSpot, SInt32Vec2 sStand, int32 iPlace, int32 iTurn)
{
	int32	iStorey;

	iStorey = mcFloor.GetStorey();
	psSpot->uiPlace = (uint8)iPlace;
	psSpot->uiFacing = (uint8)((iTurn * 3 + 1) & 3);
	psSpot->uiBodyFacing = psSpot->uiFacing;
	psSpot->sPlace = MakeCityPlace(sStand, iStorey);
	psSpot->sBody = GetFineMiddle(sStand, mpcWays->GetFloorHeight(sStand, iStorey));
	pasDest->Add(psSpot);
}


//////////////////////////////////////////////////////////////////////////
//
// Apart from one another, so that those who only stand about don't do it in one place.  A club's is danced on.
//
//////////////////////////////////////////////////////////////////////////
void CRoomSpots::AddFloor(CArrayTemplate<SRoomSpot>* pasDest, SCityRoom* psRoom)
{
	static const int32	aaiApart[ROOM_FLOOR_SPOTS][2] = { {0, 0}, {5, 1}, {-4, 3}, {1, 6} };
	SRoomSpot			sSpot;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sStand;
	int32				i;

	InitSpot(&sSpot, muiRoom, 0, SU_Floor);
	sMiddle = mcFloor.GetMiddle();
	for (i = 0; i < ROOM_FLOOR_SPOTS; i++)
	{
		if (mcFloor.FindStand(SInt32Vec2(sMiddle.x + aaiApart[i][0], sMiddle.y + aaiApart[i][1]), &sStand, true))
		{
			AddFloorSpot(pasDest, &sSpot, sStand, i, i);
		}
	}
	if (psRoom->uiKind != RK_Club)
	{
		return;
	}
	SetSpotNeed(&sSpot, PTA_Dance, CN_Fun, DANCE_WORTH);
	for (i = 0; i < DANCE_ACROSS * DANCE_ACROSS; i++)
	{
		sStand.Init(sMiddle.x - DANCE_FAR + i % DANCE_ACROSS * DANCE_APART, sMiddle.y - DANCE_FAR + i / DANCE_ACROSS * DANCE_APART);
		if (mcFloor.CanStand(sStand) && mcFloor.IsReached(sStand))
		{
			AddFloorSpot(pasDest, &sSpot, sStand, ROOM_FLOOR_SPOTS + i, i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether crates are kept on it or by it.
//
//////////////////////////////////////////////////////////////////////////
bool HoldsGoods(uint16 uiProp)
{
	return (uiProp == PR_PalletRack) || (uiProp == PR_WrappedPallet) || (uiProp == PR_PartsBins) || (uiProp == PR_Conveyor);
}

