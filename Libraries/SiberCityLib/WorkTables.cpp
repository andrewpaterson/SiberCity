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
#include "CityTraffic.h"
#include "ProceduralLib/BehaviourWorld.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityFormat.h"
#include "Props.h"
#include "ShopTables.h"
#include "TableRows.h"
#include "WorkMovements.h"
#include "WorkTables.h"


#define DAYS_BUT_TWO	0x1f	//Monday to Friday.
#define ROUND_DAYS		0x0f	//Monday to Thursday: the rest of the week is somebody else's.
#define ROUND_OVER		15		//Minutes that one stays until the next is there.


static const SWorkKind	gasWorkKinds[] =
{
	//Room.				Home.	Thing.				Who.						Rank.	Task.				Dress.			Shifts.		Wage.			Most.	Opens.		Hands.
	{RK_Office,	HK_Police,	PR_SwivelChair,	"a detective",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Office,	150,	260,	0,	SV_None,	WV_Typing},
	{RK_Office,	HK_Prison,	PR_SwivelChair,	"a prison clerk",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Office,	85,	145,	0,	SV_None,	WV_Typing},
	{RK_LockerRoom,	HK_Prison,	PR_Lockers,	"a warder",	0,	PTA_Rounds,	PDR_Warder,	WS_Always,	90,	150,	6,	SV_None,	WV_None},
	{RK_Canteen,	HK_Prison,	PR_ServingCounter,	"a prison cook",	0,	PTA_Work,	PDR_Work,	WS_Always,	60,	95,	1,	SV_None,	WV_Cooking},
	{RK_Office,	HK_School,	PR_SwivelChair,	"a school clerk",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Office,	80,	140,	0,	SV_None,	WV_Typing},
	{RK_Surgery,	HK_Hospital,	PR_SurgicalChair,	"a doctor",	0,	PTA_Work,	PDR_Medical,	WS_Always,	220,	520,	0,	SV_Clinic,	WV_Tending},
	{RK_Pharmacy,	HK_Hospital,	PR_PharmacyCounter,	"a pharmacist",	0,	PTA_Work,	PDR_Medical,	WS_Always,	100,	190,	1,	SV_Pharmacy,	WV_Serving},
	{RK_Clinic,	HK_Hospital,	PR_TillCounter,	"a receptionist",	0,	PTA_Work,	PDR_Medical,	WS_Always,	60,	100,	1,	SV_None,	WV_Writing},
	{RK_Reception,		HK_None,	PR_SwivelChair,		"a guard",					0,		PTA_Rounds,			PDR_Work,		WS_Always,	75,		110,	1,	SV_None,	WV_None},
	{RK_Toilets,		HK_None,	PR_RowOfBasins,		"a cleaner",				0,		PTA_Rounds,			PDR_Work,		WS_Evening,	50,		80,		2,	SV_None,	WV_None},
	{RK_Canteen,		HK_None,	PR_ServingCounter,	"a canteen cook",			0,		PTA_Work,			PDR_Work,		WS_Early,	60,		95,		0,	SV_None,	WV_Cooking},
	{RK_Employment,		HK_None,	PR_SwivelChair,		"an employment clerk",		0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	90,		140,	0,	SV_None,	WV_Typing},
	{RK_PostRoom,		HK_None,	PR_SortingTable,	"a post clerk",				0,		PTA_Work,			PDR_Work,		WS_Early,	65,		100,	0,	SV_None,	WV_Stacking},
	{RK_Archive,		HK_None,	PR_SteelChair,		"an archivist",				0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	75,		115,	0,	SV_None,	WV_Typing},
	{RK_Manager,	HK_Shop,	PR_HighBackedChair,	"a bank manager",	2,	PTA_WorkAtDesk,	PDR_Office,	WS_Office,	260,	700,	1,	SV_None,	WV_Typing},
	{RK_Office,	HK_Shop,	PR_SwivelChair,	"a bank clerk",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Office,	80,	140,	0,	SV_None,	WV_Typing},
	{RK_Office,			HK_None,	PR_SwivelChair,		"a clerk",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	95,		170,	0,	SV_None,	WV_Typing},
	{RK_OpenOffice,		HK_None,	PR_SwivelChair,		"a clerk",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	80,		150,	0,	SV_None,	WV_Typing},
	{RK_Terminals,		HK_None,	PR_SwivelChair,		"a terminal operator",		0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	65,		110,	0,	SV_None,	WV_Typing},
	{RK_Supervisor,		HK_None,	PR_HighBackedChair,	"a supervisor",				1,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	140,	230,	0,	SV_None,	WV_Typing},
	{RK_Secretary,		HK_None,	PR_SwivelChair,		"a secretary",				1,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	110,	180,	0,	SV_None,	WV_Typing},
	{RK_Manager,		HK_None,	PR_HighBackedChair,	"a manager",				2,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	240,	950,	0,	SV_None,	WV_Typing},
	{RK_Operators,		HK_None,	PR_SwivelChair,		"a computer operator",		1,		PTA_WorkAtDesk,		PDR_Office,		WS_Always,	110,	190,	0,	SV_None,	WV_Typing},
	{RK_Operators,		HK_None,	PR_SteelChair,		"a tape clerk",				0,		PTA_Work,			PDR_Office,		WS_Always,	75,		120,	0,	SV_None,	WV_Stacking},
	{RK_Exchange,		HK_None,	PR_SwivelChair,		"a telephonist",			0,		PTA_WorkAtDesk,		PDR_Office,		WS_Always,	70,		115,	0,	SV_None,	WV_None},
	{RK_Exchange,		HK_None,	PR_SteelChair,		"an exchange engineer",		1,		PTA_Rounds,			PDR_Work,		WS_Always,	110,	190,	0,	SV_None,	WV_None},
	{RK_Agency,			HK_None,	PR_HighBackedChair,	"an agent",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	100,	400,	0,	SV_None,	WV_Typing},
	{RK_NoodleBar,	HK_None,	PR_NoodleCounter,	"a noodle cook",	0,	PTA_Work,	PDR_Work,	WS_Counter,	45,	80,	2,	SV_Eating,	WV_Cooking},
	{RK_Galley,	HK_None,	PR_WokRange,	"a kitchen hand",	0,	PTA_Work,	PDR_Work,	WS_Late,	35,	60,	1,	SV_None,	WV_Cooking},
	{RK_Bar,	HK_None,	PR_BarCounter,	"a barkeeper",	0,	PTA_Work,	PDR_Work,	WS_Late,	55,	95,	2,	SV_Bar,	WV_ServingDrinks},
	{RK_CardRoom,	HK_None,	PR_SteelChair,	"a moneylender",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Late,	180,	600,	1,	SV_Cards,	WV_None},
	{RK_CornerShop,	HK_None,	PR_TillCounter,	"a shopkeeper",	0,	PTA_Work,	PDR_Work,	WS_Counter,	50,	110,	1,	SV_Food,	WV_Serving},
	{RK_Supermarket,	HK_None,	PR_BeltTill,	"a cashier",	0,	PTA_Work,	PDR_Work,	WS_Counter,	45,	85,	1,	SV_Food,	WV_Serving},
	{RK_ToyShop,	HK_None,	PR_TillCounter,	"a toy seller",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	45,	100,	1,	SV_Goods,	WV_Serving},
	{RK_PawnShop,	HK_None,	PR_BarredCounter,	"a pawnbroker",	0,	PTA_Work,	PDR_Office,	WS_ShopDay,	90,	260,	1,	SV_Pawn,	WV_Serving},
	{RK_Bank,	HK_None,	PR_BankCounter,	"a bank teller",	0,	PTA_Work,	PDR_Office,	WS_Counter,	85,	150,	0,	SV_Bank,	WV_Serving},
	{RK_Bank,	HK_None,	PR_SwivelChair,	"a loan officer",	1,	PTA_WorkAtDesk,	PDR_Office,	WS_Counter,	120,	220,	0,	SV_Loans,	WV_Typing},
	{RK_Bank,	HK_None,	PR_SteelChair,	"a bank guard",	0,	PTA_CarryCash,	PDR_Work,	WS_Counter,	75,	120,	1,	SV_None,	WV_None},
	{RK_Showroom,	HK_None,	PR_SwivelChair,	"a car salesperson",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Counter,	90,	260,	0,	SV_Cars,	WV_Typing},
	{RK_ScooterShop,	HK_None,	PR_SwivelChair,	"a scooter salesperson",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_Counter,	60,	130,	0,	SV_Cars,	WV_Typing},
	{RK_ScooterShop,	HK_None,	PR_Workbench,	"a mechanic",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	60,	120,	0,	SV_None,	WV_Hammering},
	{RK_RepairShop,	HK_None,	PR_SwivelChair,	"a repairer",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_ShopDay,	60,	130,	2,	SV_Goods,	WV_None},
	{RK_Changing,	HK_None,	PR_TillCounter,	"a bath attendant",	0,	PTA_Work,	PDR_Work,	WS_Counter,	40,	70,	1,	SV_Baths,	WV_Serving},
	{RK_Barber,	HK_None,	PR_BarberChair,	"a barber",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	50,	110,	0,	SV_Barber,	WV_Tending},
	{RK_Games,	HK_None,	PR_ChangeMachine,	"an arcade minder",	0,	PTA_Rounds,	PDR_Work,	WS_Late,	40,	70,	1,	SV_Games,	WV_None},
	{RK_Club,	HK_None,	PR_DeckBooth,	"a DJ",	0,	PTA_Work,	PDR_Street,	WS_Late,	70,	220,	1,	SV_Club,	WV_None},
	{RK_Club,	HK_None,	PR_BarCounter,	"a barkeeper",	0,	PTA_Work,	PDR_Work,	WS_Late,	55,	95,	1,	SV_Bar,	WV_ServingDrinks},
	{RK_Club,	HK_None,	PR_CoatCounter,	"a cloakroom attendant",	0,	PTA_Work,	PDR_Work,	WS_Late,	40,	65,	1,	SV_None,	WV_Serving},
	{RK_Karaoke,	HK_None,	PR_TillCounter,	"a karaoke host",	0,	PTA_Work,	PDR_Office,	WS_Late,	50,	90,	1,	SV_Karaoke,	WV_Writing},
	{RK_Clinic,	HK_None,	PR_TillCounter,	"a receptionist",	0,	PTA_Work,	PDR_Office,	WS_Counter,	60,	100,	1,	SV_None,	WV_Writing},
	{RK_Surgery,	HK_None,	PR_SurgicalChair,	"a street medic",	0,	PTA_Work,	PDR_Medical,	WS_Counter,	160,	450,	1,	SV_Clinic,	WV_Tending},
	{RK_Pharmacy,	HK_None,	PR_PharmacyCounter,	"a pharmacist",	0,	PTA_Work,	PDR_Medical,	WS_Counter,	90,	180,	1,	SV_Pharmacy,	WV_Serving},
	{RK_Market,	HK_None,	PR_NoodleCounter,	"a noodle cook",	0,	PTA_Work,	PDR_Work,	WS_Counter,	45,	80,	2,	SV_Eating,	WV_Cooking},
	{RK_Market,	HK_None,	PR_HallStall,	"a stallholder",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	90,	0,	SV_Food,	WV_Serving},
	{RK_Market,	HK_None,	PR_HallPartsStall,	"a parts seller",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	100,	0,	SV_Goods,	WV_Serving},
	{RK_Market,	HK_None,	PR_MarketElectronics,	"a parts seller",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	100,	0,	SV_Goods,	WV_Serving},
	{RK_Market,	HK_None,	PR_SteelChair,	"a market guard",	0,	PTA_Rounds,	PDR_Work,	WS_ShopDay,	60,	100,	1,	SV_None,	WV_None},
	{RK_Market,	HK_None,	PR_FishStall,	"a fishmonger",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	85,	0,	SV_Food,	WV_Serving},
	{RK_FactoryFloor,	HK_None,	PR_StampingPress,	"a press operator",	0,	PTA_Work,	PDR_Work,	WS_Always,	75,	125,	0,	SV_None,	WV_PullingLever},
	{RK_FactoryFloor,	HK_None,	PR_Furnace,	"a furnaceman",	0,	PTA_Work,	PDR_Work,	WS_Always,	80,	135,	0,	SV_None,	WV_PullingLever},
	{RK_FactoryFloor,	HK_None,	PR_AssemblyBench,	"a line worker",	0,	PTA_Work,	PDR_Work,	WS_Always,	55,	100,	0,	SV_None,	WV_Assembling},
	{RK_FactoryFloor,	HK_None,	PR_ControlCabinet,	"a machine minder",	0,	PTA_Haul,	PDR_Work,	WS_Always,	85,	140,	2,	SV_None,	WV_None},
	{RK_Assembly,	HK_None,	PR_SwivelChair,	"an assembler",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_Early,	60,	110,	0,	SV_None,	WV_None},
	{RK_Foreman,	HK_None,	PR_SwivelChair,	"a foreman",	1,	PTA_WorkAtDesk,	PDR_Work,	WS_Always,	130,	210,	1,	SV_None,	WV_None},
	{RK_Workshop,	HK_None,	PR_Lathe,	"a turner",	0,	PTA_Work,	PDR_Work,	WS_Early,	80,	140,	0,	SV_None,	WV_Wiping},
	{RK_Workshop,	HK_None,	PR_DrillPress,	"a driller",	0,	PTA_Work,	PDR_Work,	WS_Early,	65,	110,	0,	SV_None,	WV_PullingLever},
	{RK_Workshop,	HK_None,	PR_WeldingBench,	"a welder",	0,	PTA_Work,	PDR_Work,	WS_Early,	80,	150,	0,	SV_None,	WV_Welding},
	{RK_Workshop,	HK_None,	PR_Workbench,	"a fitter",	0,	PTA_Work,	PDR_Work,	WS_Early,	70,	125,	0,	SV_None,	WV_Hammering},
	{RK_Workshop,	HK_None,	PR_StampingPress,	"a press operator",	0,	PTA_Work,	PDR_Work,	WS_Early,	75,	125,	0,	SV_None,	WV_PullingLever},
	{RK_Workshop,	HK_None,	PR_AssemblyBench,	"a fitter",	0,	PTA_Work,	PDR_Work,	WS_Early,	65,	115,	0,	SV_None,	WV_Hammering},
	{RK_Warehouse,	HK_None,	PR_PalletRack,	"a warehouse hand",	0,	PTA_Haul,	PDR_Work,	WS_Always,	50,	90,	5,	SV_None,	WV_None},
	{RK_Warehouse,	HK_None,	PR_FloorScales,	"a checker",	0,	PTA_Work,	PDR_Work,	WS_Early,	60,	100,	1,	SV_None,	WV_Writing},
	{RK_Dispatch,	HK_None,	PR_DispatchDesk,	"a dispatcher",	1,	PTA_Work,	PDR_Work,	WS_Always,	120,	200,	1,	SV_None,	WV_Writing},
	{RK_Garage,	HK_None,	PR_VehicleLift,	"a mechanic",	0,	PTA_Work,	PDR_Work,	WS_Early,	80,	150,	0,	SV_None,	WV_Hammering},
	{RK_Garage,	HK_None,	PR_VehicleLiftVan,	"a mechanic",	0,	PTA_Work,	PDR_Work,	WS_Early,	80,	150,	0,	SV_None,	WV_Hammering},
	{RK_Garage,	HK_None,	PR_Workbench,	"a mechanic",	0,	PTA_Work,	PDR_Work,	WS_Early,	75,	140,	0,	SV_None,	WV_Hammering},
	{RK_ChargeRoom,	HK_None,	PR_ChargeDesk,	"a desk sergeant",	1,	PTA_Work,	PDR_Police,	WS_Always,	150,	240,	1,	SV_None,	WV_Writing},
	{RK_RadioRoom,	HK_None,	PR_SwivelChair,	"a radio operator",	0,	PTA_WorkAtDesk,	PDR_Police,	WS_Always,	90,	150,	2,	SV_None,	WV_None},
	{RK_LockerRoom,	HK_Police,	PR_Lockers,	"a constable",	0,	PTA_Patrol,	PDR_Police,	WS_Always,	100,	170,	6,	SV_None,	WV_None},
	{RK_LockerRoom,	HK_Police,	PR_RiotRack,	"a constable",	0,	PTA_Patrol,	PDR_Police,	WS_Always,	100,	170,	6,	SV_None,	WV_None},
	{RK_LockerRoom,	HK_Police,	PR_WaitingBench,	"a constable",	0,	PTA_Patrol,	PDR_Police,	WS_Always,	100,	170,	6,	SV_None,	WV_None},
	{RK_Ward,	HK_None,	PR_NursesStation,	"a ward sister",	0,	PTA_Work,	PDR_Medical,	WS_Always,	100,	180,	1,	SV_Ward,	WV_Writing},
	{RK_Ward,	HK_None,	PR_LinenTrolley,	"a nurse",	0,	PTA_Rounds,	PDR_Medical,	WS_Always,	80,	140,	0,	SV_Ward,	WV_None},
	{RK_Theatre,	HK_None,	PR_OperatingTable,	"a surgeon",	0,	PTA_Work,	PDR_Medical,	WS_Office,	350,	900,	1,	SV_None,	WV_None},
	{RK_Theatre,	HK_None,	PR_InstrumentCabinet,	"a theatre nurse",	0,	PTA_Work,	PDR_Medical,	WS_Office,	100,	170,	1,	SV_None,	WV_Writing},
	{RK_Scanner,	HK_None,	PR_SwivelChair,	"a radiographer",	0,	PTA_WorkAtDesk,	PDR_Medical,	WS_Office,	130,	240,	1,	SV_None,	WV_Typing},
	{RK_Classroom,	HK_None,	PR_TeachersConsole,	"a teacher",	0,	PTA_Work,	PDR_Office,	WS_Office,	110,	200,	0,	SV_None,	WV_Writing},
	{RK_Nursery,	HK_None,	PR_PlayBlocks,	"a nursery nurse",	0,	PTA_Work,	PDR_Medical,	WS_Early,	65,	110,	1,	SV_None,	WV_Tending},
	{RK_Turbines,	HK_None,	PR_Turbine,	"a turbine hand",	0,	PTA_Rounds,	PDR_Work,	WS_Always,	85,	140,	3,	SV_None,	WV_None},
	{RK_Turbines,	HK_None,	PR_SwivelChair,	"a turbine operator",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_Always,	120,	200,	1,	SV_None,	WV_Typing},
	{RK_ControlRoom,	HK_None,	PR_SwivelChair,	"a station operator",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_Always,	120,	210,	2,	SV_None,	WV_Typing},
	{RK_Pumps,	HK_None,	PR_WaterPump,	"a pump hand",	0,	PTA_Rounds,	PDR_Work,	WS_Always,	75,	125,	2,	SV_None,	WV_None},
	{RK_Pumps,	HK_None,	PR_SwivelChair,	"a pump operator",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_Always,	110,	180,	1,	SV_None,	WV_Typing},
	{RK_Shrine,	HK_None,	PR_CandleRack,	"a shrine keeper",	0,	PTA_Work,	PDR_Street,	WS_ShopDay,	25,	60,	1,	SV_None,	WV_Wiping},
	//In the street.
	{RK_None,	HK_None,	PR_FoodStall,	"a food seller",	0,	PTA_Work,	PDR_Work,	WS_Stall,	35,	70,	0,	SV_Stall,	WV_Cooking},
	{RK_None,	HK_None,	PR_NoodleBar,	"a noodle seller",	0,	PTA_Work,	PDR_Work,	WS_Stall,	35,	75,	0,	SV_Stall,	WV_Cooking},
	{RK_None,	HK_None,	PR_DumplingBar,	"a dumpling seller",	0,	PTA_Work,	PDR_Work,	WS_Stall,	35,	75,	0,	SV_Stall,	WV_Cooking},
	{RK_None,	HK_None,	PR_TeaCart,	"a tea seller",	0,	PTA_Work,	PDR_Work,	WS_Stall,	30,	55,	0,	SV_Stall,	WV_ServingDrinks},
	{RK_None,	HK_None,	PR_MedicBag,	"a medic in the streets",	0,	PTA_StandReady,	PDR_StreetMedic,	WS_Round,	95,	165,	0,	SV_None,	WV_None},
	{RK_None,	HK_None,	PR_FlowerBed,	"a park keeper",	0,	PTA_KeepPark,	PDR_Work,	WS_Early,	45,	80,	0,	SV_None,	WV_Tending},
	//In what they drive.
	{RK_None,	HK_Shop,	PR_Max,	"a shop's driver",	0,	PTA_Deliver,	PDR_Work,	WS_ShopDay,	50,	95,	0,	SV_None,	WV_None},
	{RK_None,	HK_Warehouse,	PR_Max,	"a delivery driver",	0,	PTA_Deliver,	PDR_Work,	WS_Early,	70,	125,	0,	SV_None,	WV_None},
	{RK_None,	HK_Depot,	PR_Max,	"a refuse collector",	0,	PTA_Collect,	PDR_Work,	WS_Early,	55,	100,	0,	SV_None,	WV_None},
	{RK_None,	HK_Depot,	PR_Max,	"a bus driver",	0,	PTA_DriveBus,	PDR_Work,	WS_Early,	75,	130,	0,	SV_None,	WV_None},	//Their hours are the buses' (CBusShifts).
	{RK_None,	HK_Police,	PR_Max,	"a constable",	0,	PTA_PatrolFar,	PDR_Police,	WS_Always,	110,	180,	0,	SV_None,	WV_None},
	{RK_None,	HK_Police,	PR_Max,	"an enforcer",	1,	PTA_StandReady,	PDR_Enforcer,	WS_Always,	190,	280,	0,	SV_None,	WV_None},	//After the constable, who's found first.
	{RK_None,	HK_Hospital,	PR_Max,	"an ambulance driver",	0,	PTA_DriveAmbulance,	PDR_Medical,	WS_Always,	90,	150,	0,	SV_None,	WV_None},
	{RK_None,	HK_None,	PR_Max,	"a taxi driver",	0,	PTA_DriveTaxi,	PDR_Street,	WS_Late,	30,	60,	0,	SV_None,	WV_None},	//Before what's paid for each drive.
	//At a train station, in hours of their own (CFoundingServices::AddStationStaff).
	{RK_None,	HK_None,	PR_Max,	"a ticket seller",	0,	PTA_SellTickets,	PDR_Work,	WS_Early,	50,	85,	0,	SV_None,	WV_None},
	{RK_None,	HK_None,	PR_Max,	"a platform attendant",	0,	PTA_MindPlatform,	PDR_Work,	WS_Early,	55,	90,	0,	SV_None,	WV_None},
	//On a scooter, from somewhere that sells food.
	{RK_NoodleBar,	HK_None,	PR_Max,	"a courier",	0,	PTA_Deliver,	PDR_Street,	WS_Counter,	40,	70,	0,	SV_None,	WV_None},
};


//////////////////////////////////////////////////////////////////////////
//
// What's for one kind of home is found before what's for any.  WORK_KIND_NONE where nobody works at it.  A prison has only what's for one: its
// workshop and the rest are for those who are held there.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindWorkKind(uint8 uiRoom, uint8 uiHome, uint16 uiProp)
{
	uint8	ui;

	for (ui = 0; ui < NumWorkKinds(); ui++)
	{
		if ((gasWorkKinds[ui].uiRoom == uiRoom) && (gasWorkKinds[ui].uiProp == uiProp) && (((gasWorkKinds[ui].uiHome == HK_None) && (uiHome != HK_Prison)) || (gasWorkKinds[ui].uiHome == uiHome)))
		{
			return ui;
		}
	}
	return WORK_KIND_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The first that's for a task.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindWorkKindOf(uint16 uiTask)
{
	uint8	ui;

	for (ui = 0; (ui < NumWorkKinds()) && (gasWorkKinds[ui].uiTask != uiTask); ui++)
	{
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// And the first that's in a uniform.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindWorkKindIn(uint8 uiDress)
{
	uint8	ui;

	for (ui = 0; (ui < NumWorkKinds()) && (gasWorkKinds[ui].uiDress != uiDress); ui++)
	{
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever drives one kind of vehicle for a kind of workplace.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindDriverKind(uint8 uiHome, uint8 uiVehicle)
{
	switch (uiVehicle)
	{
	case VK_Bus:			return FindWorkKindOf(PTA_DriveBus);
	case VK_RubbishTruck:	return FindWorkKind(RK_None, HK_Depot, PR_Max);
	case VK_Police:			return FindWorkKind(RK_None, HK_Police, PR_Max);
	case VK_ArmouredVan:	return FindWorkKindIn(PDR_Enforcer);
	case VK_Ambulance:		return FindWorkKind(RK_None, HK_Hospital, PR_Max);
	case VK_Car:			return FindWorkKind(RK_None, HK_None, PR_Max);
	case VK_Scooter:		return FindWorkKind(RK_NoodleBar, HK_None, PR_Max);
	default:				return FindWorkKind(RK_None, (uint8)((uiHome == HK_Shop) ? HK_Shop : HK_Warehouse), PR_Max);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* GetWorkKind(uint8 uiKind) { return &gasWorkKinds[uiKind]; }
uint8 NumWorkKinds(void) { return (uint8)NUM_ROWS(gasWorkKinds); }


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a building's rooms that no firm has is only for those who work there, and those they serve.
//
//////////////////////////////////////////////////////////////////////////
bool IsStaffRoom(uint8 uiRoom)
{
	return (uiRoom == RK_Canteen) || (uiRoom == RK_Employment);
}


//////////////////////////////////////////////////////////////////////////
//
// How many posts there are at each place.
//
//////////////////////////////////////////////////////////////////////////
int32 NumWorkShifts(uint8 uiShifts)
{
	return (uiShifts == WS_Round) ? WORK_SHIFTS_MOST : (((uiShifts == WS_Always) || (uiShifts == WS_Night) || (uiShifts == WS_Counter)) ? 2 : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The hours of one post, which uiChance varies a little.  The second shift is the night's, or a shop's evening.
//
//////////////////////////////////////////////////////////////////////////
void MakeWorkHours(STimetableEntry* psDest, uint8 uiShifts, int32 iShift, uint32 uiChance)
{
	uint8	uiSooner;

	psDest->uiWhat = 0;
	psDest->uiStrength = 0;
	psDest->uiChance = TIMETABLE_CERTAIN;
	psDest->uiVary = 5;
	psDest->uiDays = DAYS_BUT_TWO;
	switch (uiShifts)
	{
	case WS_Early:
		psDest->uiFrom = (uint16)(6 * 60 + 30 + 15 * (uiChance % 3));
		psDest->uiTo = (uint16)(psDest->uiFrom + 9 * 60);
		break;
	case WS_Evening:
		psDest->uiFrom = (uint16)(17 * 60 + 15 * (uiChance % 5));
		psDest->uiTo = (uint16)((psDest->uiFrom + 8 * 60) % MINUTES_IN_DAY);
		break;
	case WS_Always:
		uiSooner = (uint8)(uiChance % DAYS_IN_WEEK);
		psDest->uiDays = (uint8)(((DAYS_BUT_TWO << uiSooner) | (DAYS_BUT_TWO >> (DAYS_IN_WEEK - uiSooner))) & DAYS_ALL);
		psDest->uiFrom = (uint16)((iShift == 0) ? 7 * 60 : 19 * 60);
		psDest->uiTo = (uint16)((iShift == 0) ? 17 * 60 : 5 * 60);
		break;
	case WS_Round:
		psDest->uiDays = (uint8)((iShift < 2) ? ROUND_DAYS : (DAYS_ALL & ~ROUND_DAYS));
		psDest->uiFrom = (uint16)(((iShift & 1) == 0) ? 7 * 60 : 19 * 60);
		psDest->uiTo = (uint16)(((iShift & 1) == 0) ? 19 * 60 + ROUND_OVER : 7 * 60 + ROUND_OVER);
		break;
	case WS_Night:
		psDest->uiDays = (uint8)((iShift == 0) ? ROUND_DAYS : (DAYS_ALL & ~ROUND_DAYS));
		psDest->uiFrom = NIGHT_FROM;
		psDest->uiTo = 7 * 60;
		break;
	case WS_Counter:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % DAYS_IN_WEEK)));
		psDest->uiFrom = (uint16)((iShift == 0) ? 7 * 60 : 15 * 60);
		psDest->uiTo = (uint16)(psDest->uiFrom + 8 * 60 + 15);
		break;
	case WS_ShopDay:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % DAYS_IN_WEEK)));
		psDest->uiFrom = (uint16)(9 * 60 + 15 * (uiChance % 7));
		psDest->uiTo = (uint16)(psDest->uiFrom + 9 * 60);
		break;
	case WS_Late:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % 5)));
		psDest->uiFrom = (uint16)(16 * 60 + 30 * (uiChance % 5));
		psDest->uiTo = (uint16)((psDest->uiFrom + 8 * 60 + 30) % MINUTES_IN_DAY);
		break;
	case WS_Stall:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % DAYS_IN_WEEK)));
		psDest->uiFrom = (uint16)(((iShift == 0) ? 10 * 60 + 30 : 16 * 60) + 15 * (uiChance % 5));
		psDest->uiTo = (uint16)((psDest->uiFrom + 10 * 60) % MINUTES_IN_DAY);
		break;
	default:
		psDest->uiFrom = (uint16)(8 * 60 + 15 * (uiChance % 8));
		psDest->uiTo = (uint16)(psDest->uiFrom + 8 * 60 + 15 * ((uiChance >> 8) % 7));
		break;
	}
}

