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
#include "CityChance.h"
#include "OpenGround.h"
#include "PropBoxes.h"
#include "TableRows.h"
#include "NeonDesigns.h"
#include "OutdoorSpots.h"
#include "PropGroups.h"
#include "ServiceParking.h"


#define GROUP_EVERY		4		//Game cells from one group's place to the next's.
#define GROUP_TRIES		4
#define GROUND_EVERY	5
#define GROUND_TRIES	5
#define SQUARE_LEAST	7		//Game cells each way of a yard of the slum that has a stall as well as what people share,
#define COURT_LEAST		5		//and of one that only has that.
#define COURT_CELLS		18		//For each pair of toilets.
#define COURT_MOST		4
#define SHACK_THINGS	2		//How many things stand by a shack at most,
#define SHACK_THING_CHANCE	45	//and in how many of 100 places beside one there's any.
#define SHACK_RUSTED		18	//The same, of the lengths of its roof's edge.
#define SHACK_LAMPS		40		//In how many of 100 there's a string of lamps, and how far up the wall.
#define SHACK_LAMPS_UP	12
#define SHACK_TUBES		45		//In how many of 100 of those it's neon tubes instead.
#define GROUP_NOT_PUT	INT32_MIN	//For the height of the top of one of a group's things.

//What's asked of a place, after CH_RoofGroup or CH_GroundGroup: whether it has a group is asked with nothing more.
#define CHANCE_PICK		10		//Which group, the hundreds, and as many more as there are tries,
#define CHANCE_PICK_LOW	20		//and the rest of it.
#define CHANCE_TURNED	30
#define CHANCE_ROUND	31
#define CHANCE_DESIGN	40		//Which of a thing's designs, asked of the thing's own place.


//How many places in a hundred that could have a group have one.
static const int32	gaiRoofChances[LU_Max] = {0, 0, 0, 62, 90, 66, 64, 72, 45, 55, 85, 62, 42, 80, 0, 88, 40};


static const SPropGroup	gasRoofGroups[] =
{
	//                      Vacant	Park	Cars	Offices	Data	Hotel	Shops	Flats	School	Clinic	Police	Factory	Store	Power	Yard	Stack
	{"cooling plant",		{0,		0,		0,		20,		30,		14,		10,		3,		10,		16,		8,		24,		12,		16,		0},
		{{PR_BigCooler, 0, 0, CS_North, 0}, {PR_RoofDuct, 2, 0, CS_West, 0}, {PR_RoofDuct, 2, 1, CS_West, 0}, {PR_RoofPipes, 0, 2, CS_North, 0}, {PR_RoofPipes, 1, 2, CS_North, 0}, {PR_RoofCoolerRow, 2, 2, CS_North, 0}, {PR_Max}}},
	{"coolers",				{0,		0,		0,		14,		30,		14,		10,		8,		12,		14,		8,		14,		12,		10,		0},
		{{PR_RoofCoolerRow, 0, 0, CS_North, 0}, {PR_RoofCoolerRow, 1, 0, CS_North, 0}, {PR_RoofCoolerRow, 2, 0, CS_North, 0}, {PR_RoofPipes, 0, 1, CS_North, 0}, {PR_RoofPipes, 1, 1, CS_North, 0}, {PR_Max}}},
	{"water",				{0,		0,		0,		8,		0,		22,		16,		24,		16,		12,		6,		14,		12,		12,		0},
		{{PR_WaterTank, 0, 0, CS_North, 0}, {PR_RoofHut, 2, 0, CS_North, 0}, {PR_RoofPipes, 1, 2, CS_West, 0}, {PR_Max}}},
	{"cradle dish",			{0,		0,		0,		10,		20,		6,		0,		0,		0,		4,		16,		2,		0,		8,		0},
		{{PR_CradleDish, 0, 0, CS_North, 0}, {PR_ComputerCabinet, 2, 0, CS_West, 0}, {PR_ComputerCabinet, 2, 1, CS_West, 0}, {PR_Max}}},
	{"radar",				{0,		0,		0,		6,		10,		2,		0,		0,		0,		2,		26,		2,		4,		10,		0},
		{{PR_RadarDome, 0, 0, CS_North, 0}, {PR_BarScanner, 2, 0, CS_North, 0}, {PR_ComputerCabinet, 0, 2, CS_North, 0}, {PR_MeshDish, 2, 2, CS_North, 0}, {PR_Max}}},
	{"scanners",			{0,		0,		0,		6,		8,		4,		3,		0,		0,		2,		16,		6,		6,		12,		0},
		{{PR_MeshDish, 0, 0, CS_North, 0}, {PR_RoofHut, 1, 0, CS_North, 0}, {PR_BarScanner, 2, 1, CS_West, 0}, {PR_Max}}},
	{"mast",				{0,		0,		0,		14,		14,		8,		4,		2,		0,		4,		14,		8,		4,		12,		0},
		{{PR_LatticeMast, 0, 0, CS_North, 0}, {PR_MastTop, 0, 0, CS_North, 1}, {PR_ComputerCabinet, 1, 0, CS_North, 0}, {PR_DrumRelay, 0, 1, CS_North, 0}, {PR_Max}}},
	{"relays",				{0,		0,		0,		12,		12,		8,		6,		2,		4,		8,		14,		6,		8,		10,		0},
		{{PR_DrumRelay, 0, 0, CS_North, 0}, {PR_DipoleRing, 1, 0, CS_North, 0}, {PR_WhipAerials, 0, 1, CS_North, 0}, {PR_CombAerial, 2, 1, CS_North, 0}, {PR_Max}}},
	{"aerials",				{0,		0,		0,		8,		6,		10,		10,		8,		6,		8,		14,		4,		6,		6,		0},
		{{PR_WhipAerials, 0, 0, CS_North, 0}, {PR_CombAerial, 1, 0, CS_West, 0}, {PR_DipoleRing, 1, 1, CS_North, 0}, {PR_Max}}},
	{"home aerials",		{0,		0,		0,		0,		0,		10,		24,		44,		8,		2,		0,		2,		2,		0,		0,		26},
		{{PR_HomeAerials, 0, 0, CS_North, 0}, {PR_HomeAerials, 1, 1, CS_West, 0}, {PR_CombAerial, 2, 0, CS_North, 0}, {PR_Max}}},
	{"skylights",			{0,		0,		0,		8,		0,		6,		14,		8,		26,		14,		0,		18,		28,		0,		0},
		{{PR_Skylight, 0, 0, CS_North, 0}, {PR_Skylight, 1, 0, CS_North, 0}, {PR_Skylight, 2, 0, CS_North, 0}, {PR_Max}}},
	{"computers",			{0,		0,		0,		12,		44,		0,		0,		0,		2,		6,		10,		2,		0,		14,		0},
		{{PR_ComputerCabinet, 0, 0, CS_North, 0}, {PR_ComputerCabinet, 1, 0, CS_North, 0}, {PR_ComputerCabinet, 2, 0, CS_North, 0}, {PR_RoofCoolerRow, 0, 1, CS_North, 0}, {PR_RoofDuct, 1, 1, CS_North, 0}, {PR_RoofDuct, 2, 1, CS_North, 0}, {PR_Max}}},
	{"stair head",			{0,		0,		0,		8,		6,		10,		12,		14,		12,		10,		6,		8,		8,		6,		0},
		{{PR_RoofHut, 0, 0, CS_North, 0}, {PR_RoofPipes, 1, 0, CS_West, 0}, {PR_RoofPipes, 1, 1, CS_West, 0}, {PR_Max}}},
	{"sun deck",			{0,		0,		0,		0,		0,		24,		4,		14,		0,		0,		0,		0,		0,		0,		0},
		{{PR_Lounger, 0, 0, CS_North, 0}, {PR_Lounger, 1, 0, CS_North, 0}, {PR_BigPlant, 2, 0, CS_North, 0}, {PR_LowTable, 1, 1, CS_North, 0}, {PR_Max}}},
	{"generator",			{0,		0,		0,		4,		10,		4,		8,		10,		4,		10,		10,		16,		8,		10,		0,		6},
		{{PR_Generator, 0, 0, CS_North, 0}, {PR_GasBottle, 1, 0, CS_North, 0}, {PR_WaterDrum, 1, 1, CS_North, 0}, {PR_Max}}},
	{"neon",				{0,		0,		0,		3,		0,		12,		14,		0,		0,		0,		0,		0,		0,		0,		0},
		{{PR_RoofNeon, 0, 0, CS_North, 0}, {PR_Max}}},
	{"cyan neon",			{0,		0,		0,		4,		2,		8,		12,		0,		0,		6,		0,		2,		0,		0,		0},
		{{PR_RoofNeonCyan, 0, 0, CS_North, 0}, {PR_Max}}},
	{"billboard",			{0,		0,		0,		6,		0,		6,		14,		2,		0,		0,		0,		2,		2,		0,		0},
		{{PR_BigBillboard, 0, 0, CS_North, 0}, {PR_Max}}},
	{"garden",				{0,		0,		0,		8,		0,		18,		18,		30,		14,		10,		0,		2,		2,		0,		0,		6},
		{{PR_RoofGarden, 0, 0, CS_North, 0}, {PR_RoofGarden, 1, 0, CS_North, 0}, {PR_WaterDrum, 2, 0, CS_North, 0}, {PR_Max}}},
	{"washing",				{0,		0,		0,		0,		0,		8,		14,		30,		0,		2,		0,		0,		0,		0,		0,		22},
		{{PR_WashingLine, 0, 0, CS_North, 0}, {PR_WashingLine, 1, 0, CS_North, 0}, {PR_WashingLine, 0, 1, CS_North, 0}, {PR_Max}}},
	{"lounge",				{0,		0,		0,		4,		0,		12,		14,		26,		4,		0,		0,		4,		4,		0,		0,		6},
		{{PR_RoofLounge, 0, 0, CS_North, 0}, {PR_RoofLounge, 0, 1, CS_South, 0}, {PR_RoofGarden, 1, 0, CS_North, 0}, {PR_Max}}},
	{"tank platform",		{0,		0,		0,		6,		4,		14,		12,		26,		10,		12,		4,		24,		14,		14,		0},
		{{PR_TankPlatform, 0, 0, CS_North, 0}, {PR_RoofPipes, 2, 0, CS_West, 0}, {PR_RoofPipes, 2, 1, CS_West, 0}, {PR_Max}}},
	{"catwalk",				{0,		0,		0,		12,		18,		8,		8,		4,		6,		12,		8,		26,		14,		22,		0},
		{{PR_CatwalkSteps, 0, 0, CS_West, 0}, {PR_RoofCatwalk, 1, 0, CS_North, 0}, {PR_CatwalkSteps, 3, 0, CS_East, 0}, {PR_BigCooler, 0, 1, CS_North, 0}, {PR_RoofCoolerRow, 2, 1, CS_North, 0}, {PR_RoofCoolerRow, 3, 1, CS_North, 0}, {PR_Max}}, true},
	{"catwalk from hut",	{0,		0,		0,		12,		18,		8,		8,		4,		6,		12,		8,		26,		14,		22,		0},
		{{PR_RoofHut, 0, 0, CS_West, 0}, {PR_CatwalkSteps, 1, 0, CS_West, 0}, {PR_RoofCatwalk, 2, 0, CS_North, 0}, {PR_CatwalkSteps, 4, 0, CS_East, 0}, {PR_TankPlatform, 5, 0, CS_North, 0}, {PR_RoofPipes, 1, 1, CS_North, 0}, {PR_RoofPipes, 2, 1, CS_North, 0}, {PR_RoofPipes, 3, 1, CS_North, 0}, {PR_RoofPipes, 4, 1, CS_North, 0}, {PR_Max}}, true},
	{"tracking dish",		{0,		0,		0,		12,		24,		4,		0,		0,		2,		4,		20,		2,		0,		10,		0},
		{{PR_TrackingDish, 0, 0, CS_North, 0}, {PR_ComputerCabinet, 2, 0, CS_West, 0}, {PR_DrumRelay, 2, 1, CS_North, 0}, {PR_Max}}},
	{"tin tank",		{0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		30},
		{{PR_TinTank, 0, 0, CS_North, 0}, {PR_RoofPipes, 1, 0, CS_West, 0}, {PR_Max}}},
	{"roof scrap",		{0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		26},
		{{PR_RoofScrap, 0, 0, CS_North, 0}, {PR_RoofScrap, 1, 1, CS_East, 0}, {PR_Max}}},
	{"herb bath",		{0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		0,		24},
		{{PR_RoofHerbBath, 0, 0, CS_North, 0}, {PR_WaterDrum, 1, 0, CS_North, 0}, {PR_Max}}},
};


//How many places in a hundred on each sort of open ground have a group.
static const int32	gaiGroundChances[GP_Max] = {68, 72, 66, 54, 54, 72, 78, 44, 82, 64};


static const SPropGroup	gasGroundGroups[] =
{
	//                      Vacant	Shops	Flats	Houses	Core	Workshop Works	Park	Undercroft
	{"workshop",			{4,		10,		4,		4,		0,		40,		20,		0,		26},
		{{PR_EngineHoist, 0, 0, CS_North, 0}, {PR_WeldingBench, 1, 0, CS_North, 0}, {PR_TyreStack, 2, 0, CS_North, 0}, {PR_CrateStack, 2, 1, CS_North, 0}, {PR_Max}}},
	{"tyres",				{12,	4,		4,		4,		0,		24,		8,		0,		14},
		{{PR_TyreStack, 0, 0, CS_North, 0}, {PR_TyreStack, 1, 0, CS_North, 0}, {PR_Pallets, 0, 1, CS_North, 0}, {PR_Max}}},
	{"stores",				{6,		16,		0,		0,		8,		26,		34,		0,		20},
		{{PR_CrateStack, 0, 0, CS_North, 0}, {PR_CrateStack, 1, 0, CS_North, 0}, {PR_Pallets, 2, 0, CS_North, 0}, {PR_Pallets, 0, 1, CS_West, 0}, {PR_Max}}},
	{"skip",				{12,	14,		10,		8,		14,		20,		22,		0,		12},
		{{PR_Skip, 0, 0, CS_North, 0}, {PR_BagPile, 1, 0, CS_North, 0}, {PR_Pallets, 2, 0, CS_North, 0}, {PR_Max}}},
	{"market",				{0,		28,		16,		0,		4,		0,		0,		0,		14},
		{{PR_MarketTable, 0, 0, CS_North, 0}, {PR_MarketElectronicsStall, 1, 0, CS_North, 0}, {PR_MarketTable, 2, 0, CS_North, 0}, {PR_FoodStall, 0, 2, CS_North, 0}, {PR_MarketUmbrella, 2, 2, CS_North, 0}, {PR_Max}}},
	{"small market",		{0,		30,		12,		4,		0,		4,		0,		0,		8},
		{{PR_MarketElectronicsStall, 0, 0, CS_North, 0}, {PR_MarketTable, 0, 1, CS_North, 0}, {PR_BagPile, 1, 0, CS_North, 0}, {PR_MarketUmbrella, 1, 1, CS_North, 0}, {PR_Max}}},
	{"night market",		{0,		26,		14,		0,		4,		6,		0,		0,		14},
		{{PR_FishStall, 0, 0, CS_North, 0}, {PR_TeaCart, 2, 0, CS_North, 0}, {PR_PartsStall, 0, 2, CS_North, 0}, {PR_Max}}},
	{"dumpling bar",		{0,		16,		10,		0,		8,		6,		0,		4,		8},
		{{PR_DumplingBar, 0, 0, CS_North, 0}, {PR_TeaCart, 2, 0, CS_North, 0}, {PR_Max}}},
	{"cafe",				{0,		24,		16,		4,		16,		2,		0,		18,		0},
		{{PR_TeaCart, 0, 0, CS_North, 0}, {PR_CafeUmbrella, 2, 0, CS_North, 0}, {PR_CafeUmbrella, 1, 2, CS_North, 0}, {PR_Max}}},
	{"noodle bar",			{0,		18,		10,		0,		10,		6,		0,		4,		6},
		{{PR_NoodleBar, 0, 0, CS_North, 0}, {PR_VendingMachine, 2, 0, CS_North, 0}, {PR_Max}}},
	{"corner",				{0,		18,		14,		8,		14,		4,		0,		8,		0},
		{{PR_PhoneBooth, 0, 0, CS_North, 0}, {PR_Newsstand, 1, 0, CS_North, 0}, {PR_VendingMachine, 2, 0, CS_North, 0}, {PR_Max}}},
	{"bank",				{0,		10,		6,		4,		16,		0,		0,		0,		0},
		{{PR_CashMachine, 0, 0, CS_North, 0}, {PR_PhoneBooth, 1, 0, CS_North, 0}, {PR_CameraPole, 0, 1, CS_North, 0}, {PR_Max}}},
	{"playground",			{6,		0,		26,		22,		0,		0,		0,		18,		0},
		{{PR_ScrapClimber, 0, 0, CS_North, 0}, {PR_ParkBench, 2, 0, CS_North, 0}, {PR_Max}}},
	{"hoop",				{12,	4,		24,		22,		0,		4,		0,		14,		8},
		{{PR_BasketballHoop, 0, 0, CS_North, 0}, {PR_Max}}},
	{"washing",				{0,		4,		30,		36,		0,		0,		0,		0,		0},
		{{PR_WashingLine, 0, 0, CS_North, 0}, {PR_WashingLine, 1, 0, CS_North, 0}, {PR_WashingLine, 0, 2, CS_North, 0}, {PR_Max}}},
	{"shrine",				{6,		8,		14,		20,		6,		0,		0,		28,		2},
		{{PR_Shrine, 0, 0, CS_North, 0}, {PR_ParkBench, 0, 2, CS_South, 0}, {PR_Max}}},
	{"guards",				{0,		0,		0,		0,		26,		4,		16,		0,		0},
		{{PR_GuardBooth, 0, 0, CS_North, 0}, {PR_CameraPole, 1, 0, CS_North, 0}, {PR_Bollards, 0, 1, CS_North, 0}, {PR_Bollards, 1, 1, CS_North, 0}, {PR_Max}}},
	{"substation",			{4,		6,		8,		8,		12,		12,		20,		0,		0},
		{{PR_Substation, 0, 0, CS_North, 0}, {PR_JunctionBox, 2, 0, CS_North, 0}, {PR_Max}}},
	{"exchange",			{0,		6,		8,		4,		14,		4,		4,		0,		0},
		{{PR_ExchangeCabinet, 0, 0, CS_North, 0}, {PR_ExchangeCabinet, 1, 0, CS_North, 0}, {PR_JunctionBox, 2, 0, CS_North, 0}, {PR_Max}}},
	{"ground dish",			{0,		0,		0,		0,		24,		6,		18,		0,		0},
		{{PR_WireFenceCorner, 0, 0, CS_North, 0}, {PR_WireFence, 1, 0, CS_North, 0}, {PR_WireFence, 2, 0, CS_North, 0}, {PR_WireFenceCorner, 3, 0, CS_East, 0},
		{PR_WireFence, 0, 1, CS_West, 0}, {PR_WireFence, 0, 2, CS_West, 0}, {PR_WireFence, 3, 1, CS_East, 0}, {PR_WireFence, 3, 2, CS_East, 0},
		{PR_WireFenceCorner, 0, 3, CS_West, 0}, {PR_WireFenceGate, 1, 3, CS_South, 0}, {PR_WireFence, 2, 3, CS_South, 0}, {PR_WireFenceCorner, 3, 3, CS_South, 0},
		{PR_CradleDish, 1, 1, CS_North, 0}, {PR_Max}}, true},
	{"ground mast",			{0,		0,		0,		0,		8,		6,		14,		0,		0},
		{{PR_LatticeMast, 0, 0, CS_North, 0}, {PR_LatticeMast, 0, 0, CS_North, 1}, {PR_MastTop, 0, 0, CS_North, 2}, {PR_JunctionBox, 1, 0, CS_North, 0}, {PR_Max}}},
	{"camp",				{34,	4,		6,		0,		0,		6,		4,		0,		26},
		{{PR_TarpShelter, 0, 0, CS_North, 0}, {PR_TarpShelter, 1, 0, CS_North, 0}, {PR_OilDrum, 1, 1, CS_North, 0}, {PR_BagPile, 2, 0, CS_North, 0}, {PR_Max}}},
	{"dump",				{28,	0,		6,		4,		0,		8,		8,		0,		18},
		{{PR_BagPile, 0, 0, CS_North, 0}, {PR_BagPile, 1, 0, CS_North, 0}, {PR_TyreStack, 0, 1, CS_North, 0}, {PR_TallWeeds, 1, 1, CS_North, 0}, {PR_Max}}},
	{"thicket",				{36,	0,		6,		10,		0,		2,		2,		0,		0},
		{{PR_PlumbagoShrubThin, 0, 0, CS_North, 0}, {PR_TallWeeds, 1, 0, CS_North, 0}, {PR_Weeds, 0, 1, CS_North, 0}, {PR_TallWeeds, 1, 1, CS_East, 0}, {PR_Weeds, 2, 1, CS_West, 0}, {PR_TallWeeds, 2, 0, CS_South, 0}, {PR_Max}}},
	{"loudspeakers",		{0,		6,		8,		4,		6,		6,		10,		8,		0},
		{{PR_Loudspeakers, 0, 0, CS_North, 0}, {PR_Max}}},
	{"freight",				{0,		0,		0,		0,		0,		14,		34,		0,		18},
		{{PR_RustContainer, 0, 0, CS_North, 0}, {PR_TealContainer, 0, 1, CS_North, 0}, {PR_TealContainer, 0, 0, CS_North, 1}, {PR_Pallets, 0, 2, CS_North, 0}, {PR_Max}}},
	{"burnt car",			{22,	0,		6,		2,		0,		8,		8,		0,		16},
		{{PR_BurntCar, 0, 0, CS_North, 0}, {PR_TallWeeds, 1, 0, CS_North, 0}, {PR_TyreStack, 1, 1, CS_North, 0}, {PR_Max}}},
	{"car on blocks",		{12,	0,		10,		14,		0,		16,		4,		0,		16,		10},
		{{PR_CarOnBlocks, 0, 0, CS_North, 0}, {PR_TyreStack, 1, 0, CS_North, 0}, {PR_OilDrum, 1, 1, CS_North, 0}, {PR_Max}}},
	{"covered car",			{4,		4,		14,		22,		6,		10,		2,		0,		14},
		{{PR_CoveredCar, 0, 0, CS_North, 0}, {PR_Max}}},
	{"clamped van",			{2,		10,		6,		6,		12,		8,		4,		0,		10},
		{{PR_ClampedVan, 0, 0, CS_South, 0}, {PR_Cones, 1, 1, CS_North, 0}, {PR_Max}}},
	{"cable works",			{6,		4,		4,		4,		12,		10,		14,		0,		6,		5},
		{{PR_CableDrum, 0, 0, CS_North, 0}, {PR_CableDrum, 1, 0, CS_West, 0}, {PR_SitePump, 0, 1, CS_North, 0}, {PR_LightMast, 1, 1, CS_North, 0}, {PR_Max}}},
	{"building work",		{10,	8,		10,		10,		10,		14,		12,		0,		2},
		{{PR_Scaffolding, 0, 0, CS_North, 0}, {PR_CementMixer, 0, 1, CS_North, 0}, {PR_Pallets, 1, 1, CS_North, 0}, {PR_TrestleLamp, 2, 1, CS_North, 0}, {PR_Max}}},
	{"steam pipes",			{0,		0,		0,		0,		6,		12,		22,		0,		0},
		{{PR_SteamBridge, 0, 0, CS_North, 0}, {PR_SteamBridge, 2, 0, CS_North, 0}, {PR_SteamBridge, 4, 0, CS_North, 0}, {PR_Max}}},
	{"steel pipes",			{4,		0,		0,		0,		0,		16,		26,		0,		10,		5},
		{{PR_SteelPipes, 0, 0, CS_North, 0}, {PR_SteelCoils, 0, 1, CS_North, 0}, {PR_Max}}},
	{"steel coils",			{0,		0,		0,		0,		0,		12,		24,		0,		8},
		{{PR_SteelCoils, 0, 0, CS_North, 0}, {PR_SteelCoils, 0, 1, CS_North, 0}, {PR_GasCylinders, 2, 0, CS_North, 0}, {PR_Max}}},
	{"gantry crane",		{0,		0,		0,		0,		0,		10,		26,		0,		0},
		{{PR_GantryCrane, 0, 0, CS_North, 0}, {PR_CrateStack, 1, 1, CS_North, 0}, {PR_Max}}},
	{"conveyor",			{0,		0,		0,		0,		0,		8,		24,		0,		0},
		{{PR_CoalConveyor, 0, 0, CS_North, 0}, {PR_OilDrum, 0, 1, CS_North, 0}, {PR_Max}}},
	{"silo",				{0,		0,		0,		0,		0,		10,		26,		0,		0},
		{{PR_Silo, 0, 0, CS_North, 0}, {PR_Silo, 2, 0, CS_North, 0}, {PR_Max}}},
	{"weighbridge",			{0,		0,		0,		0,		0,		8,		18,		0,		0},
		{{PR_Weighbridge, 0, 0, CS_North, 0}, {PR_Cones, 2, 0, CS_North, 0}, {PR_Max}}},
	{"siding",				{4,		0,		0,		0,		0,		4,		16,		0,		4},
		{{PR_BufferStop, 0, 0, CS_North, 0}, {PR_RelayCabinet, 1, 0, CS_North, 0}, {PR_SteelPipes, 0, 1, CS_North, 0}, {PR_Max}}},
	{"road stores",			{4,		0,		0,		0,		4,		8,		10,		0,		22},
		{{PR_CrashBarrels, 0, 0, CS_North, 0}, {PR_CrashBarrels, 1, 0, CS_North, 0}, {PR_Cones, 0, 1, CS_North, 0}, {PR_RoadSign, 1, 1, CS_North, 0}, {PR_Max}}},
	{"trolleys",			{10,	12,		10,		4,		0,		0,		0,		0,		12,		18},
		{{PR_ShoppingTrolley, 0, 0, CS_North, 0}, {PR_AlleyMattress, 0, 1, CS_North, 0}, {PR_BagPile, 1, 0, CS_North, 0}, {PR_Max}}},
	{"drinks",				{0,		22,		14,		6,		10,		4,		0,		6,		12,		8},
		{{PR_FoodStall, 0, 0, CS_North, 0}, {PR_BarrelTable, 0, 1, CS_North, 0}, {PR_BarrelTable, 2, 1, CS_North, 0}, {PR_NeonTotem, 2, 0, CS_North, 0}, {PR_Max}}},
	{"bandstand",			{0,		0,		4,		0,		2,		0,		0,		34,		0},
		{{PR_Bandstand, 0, 0, CS_North, 0}, {PR_ParkBench, 0, 3, CS_South, 0}, {PR_Max}}},
	{"statue",				{0,		2,		2,		1,		8,		0,		0,		6,		0},
		{{PR_Statue, 0, 0, CS_North, 0}, {PR_Max}}},
	{"picnic tables",		{0,		0,		18,		14,		2,		0,		0,		34,		0},
		{{PR_PicnicTable, 0, 0, CS_North, 0}, {PR_PicnicTable, 2, 1, CS_North, 0}, {PR_Max}}},
	{"chess tables",		{0,		4,		16,		6,		6,		0,		0,		30,		0},
		{{PR_ChessTable, 0, 0, CS_North, 0}, {PR_ChessTable, 1, 0, CS_West, 0}, {PR_Max}}},
	{"swings",				{4,		0,		24,		20,		0,		0,		0,		36,		0},
		{{PR_Swings, 0, 0, CS_North, 0}, {PR_Slide, 0, 2, CS_North, 0}, {PR_Max}}},
	{"slide",				{2,		0,		18,		18,		0,		0,		0,		26,		0},
		{{PR_Slide, 0, 0, CS_North, 0}, {PR_ParkBench, 2, 0, CS_West, 0}, {PR_Max}}},
};


//What everybody in the slum shares, on each of its squares and courts, and as many more toilets as there's room for, every other pair of
//them with a tap.
static const SPropGroup	gsAlleyWater = {"alley water",	{0},
	{{PR_AlleyToilet, 0, 0, CS_North, 0}, {PR_AlleyToilet, 1, 0, CS_North, 0}, {PR_AlleyTap, 2, 0, CS_North, 0}, {PR_Max}},	true};


static const SPropGroup	gsAlleyToilets = {"alley toilets",	{0},
	{{PR_AlleyToilet, 0, 0, CS_North, 0}, {PR_AlleyToilet, 1, 0, CS_North, 0}, {PR_Max}},	true};


//One of these is on each square as well.
static const SPropGroup	gasSlumStalls[] =
{
	{"slum noodles",	{0},	{{PR_NoodleBar, 0, 0, CS_North, 0}, {PR_Max}},		true},
	{"slum food",		{0},	{{PR_FoodStall, 0, 0, CS_North, 0}, {PR_Max}},		true},
	{"slum dumplings",	{0},	{{PR_DumplingBar, 0, 0, CS_North, 0}, {PR_Max}},	true},
};


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The buildings have been built and fitted.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcPlan = pcBuildings->GetPlan();
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::Kill(void)
{
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcPlan = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How something is when its group's turned: what faced south faces east.  A
// corner has two sides, that change places.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetTurnTurned(uint16 uiProp, uint8 uiTurn)
{
	return (uint8)((uiProp == PR_WireFenceCorner) ? (CS_Max - uiTurn) % CS_Max : CS_West - uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells a group covers, as it is in its table.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetGroupSize(const SPropGroup* psGroup)
{
	const SGroupItem*	psItem;
	SInt32Vec2			sSize;
	SInt32Vec2			sItem;
	int32				i;

	sSize.Init(0, 0);
	for (i = 0; (i < PROP_GROUP_ITEMS) && (psGroup->asItems[i].uiProp != PR_Max); i++)
	{
		psItem = &psGroup->asItems[i];
		sItem = GetThingSize(psItem->uiProp, psItem->uiTurn);
		sSize.Init(Greater(sSize.x, psItem->uiX + sItem.x), Greater(sSize.y, psItem->uiY + sItem.y));
	}
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Where an item goes when its group's north west corner is at (x, y): its own
// north west game cell, how many game cells it covers, and its turn.  iWay is
// of GROUP_TURNED and GROUP_ROUND.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetItemPlace(const SPropGroup* psGroup, int32 iItem, int32 x, int32 y, int32 iWay, SInt32Vec2* psCell, SInt32Vec2* psSize)
{
	const SGroupItem*	psItem;
	SInt32Vec2			sAt;
	SInt32Vec2			sGroup;
	uint8				uiTurn;

	psItem = &psGroup->asItems[iItem];
	uiTurn = psItem->uiTurn;
	sAt.Init(psItem->uiX, psItem->uiY);
	*psSize = GetThingSize(psItem->uiProp, uiTurn);
	if ((iWay & GROUP_ROUND) != 0)
	{
		sGroup = GetGroupSize(psGroup);
		sAt.Init(sGroup.x - sAt.x - psSize->x, sGroup.y - sAt.y - psSize->y);
		uiTurn = (uint8)((uiTurn + CS_Max / 2) % CS_Max);
	}
	if ((iWay & GROUP_TURNED) != 0)
	{
		sAt.Init(sAt.y, sAt.x);
		uiTurn = GetTurnTurned(psItem->uiProp, uiTurn);
		*psSize = GetThingSize(psItem->uiProp, uiTurn);
	}
	psCell->Init(x + sAt.x, y + sAt.y);
	return uiTurn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size GetRoofGroups(const SPropGroup** ppasGroups)
{
	*ppasGroups = gasRoofGroups;
	return NUM_ROWS(gasRoofGroups);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a group's things is a garden on a roof, which somebody has to be able to come out to.
//
//////////////////////////////////////////////////////////////////////////
static bool HasGarden(const SPropGroup* psGroup)
{
	int32	i;

	for (i = 0; (i < PROP_GROUP_ITEMS) && (psGroup->asItems[i].uiProp != PR_Max); i++)
	{
		if (psGroup->asItems[i].uiProp == PR_RoofGarden)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of a lot's roofs that FitRoof first tries to put a group with a garden at.  They're known as soon as the lot is, so that the stair
// can be taken up to a roof that's to have one before the building's divided.
//
//////////////////////////////////////////////////////////////////////////
void FindRoofGardens(SLayoutLot* psLot, CArrayTemplate<SInt32Vec2>* pasDest)
{
	const SPropGroup*	psGroup;
	SInt32Vec2			sCell;
	int32				iPick;
	int32				x;
	int32				y;

	for (y = psLot->cRect.GetTop() + 1; y < psLot->cRect.GetBottom() - 1; y += GROUP_EVERY)
	{
		for (x = psLot->cRect.GetLeft() + 1; x < psLot->cRect.GetRight() - 1; x += GROUP_EVERY)
		{
			if (GetChance(x, y, CH_RoofGroup) < gaiRoofChances[psLot->eUse])
			{
				iPick = GetChance(x, y, CH_RoofGroup + CHANCE_PICK) * 100 + GetChance(x, y, CH_RoofGroup + CHANCE_PICK_LOW);
				psGroup = PickGroup(gasRoofGroups, NUM_ROWS(gasRoofGroups), psLot->eUse, iPick);
				if ((psGroup != NULL) && HasGarden(psGroup))
				{
					sCell.Init(x + iPick % 2, y + iPick / 2 % 2);
					pasDest->Add(&sCell);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size GetGroundGroups(const SPropGroup** ppasGroups)
{
	*ppasGroups = gasGroundGroups;
	return NUM_ROWS(gasGroundGroups);
}


//////////////////////////////////////////////////////////////////////////
//
// iChance may be anything from 0 up.  NULL if there's none for there.
//
//////////////////////////////////////////////////////////////////////////
const SPropGroup* PickGroup(const SPropGroup* pasGroups, size uiGroups, int32 iWhere, int32 iChance)
{
	size	ui;

	ui = PickWeighted(&pasGroups->aiWeights[iWhere], sizeof(SPropGroup), uiGroups, iChance);
	return (ui < uiGroups) ? &pasGroups[ui] : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A stove's pipe or an aerial on the roof of every shack, and beside it what won't go in.  A stack's homes are as much shacks as one on
// its own is, but only what's on its roof is.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitShacks(void)
{
	SLayoutLot*		psLot;
	SLotBuilding*	psBuilding;
	SCityRoom*		psRoom;
	SLotRooms*		psRooms;
	size			uiLot;
	size			uiRoom;

	for (uiLot = 0; uiLot < mpcLayout->GetLots()->NumElements(); uiLot++)
	{
		psLot = mpcLayout->GetLots()->Get(uiLot);
		psBuilding = mpcPlan->GetBuilding(uiLot);
		psRooms = ((mpcPlan->GetRooms() != NULL) && (psBuilding->iUnits > 0)) ? mpcPlan->GetRooms()->GetLot(uiLot) : NULL;
		for (uiRoom = 0; (psRooms != NULL) && (uiRoom < psRooms->uiRooms); uiRoom++)
		{
			psRoom = mpcPlan->GetRooms()->GetRoom(psRooms->uiFirstRoom + uiRoom);
			if ((psRoom->uiKind == RK_Shack) && ((psBuilding->eKind != BK_Stack) || (psBuilding->asUnits[0].bRoofHead && (psRoom->uiStorey == psBuilding->asUnits[0].iStoreys - 1))))
			{
				FitShack(psLot, (uint16)(psRooms->uiFirstRoom + uiRoom), psRoom->uiStorey);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up to SHACK_THINGS of its things, each beside a wall of it that's not the door's, where there's a way left past them.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitShack(SLayoutLot* psLot, uint16 uiRoom, int32 iStorey)
{
	static const uint16			auiThings[] = {PR_OilDrum, PR_BagPile, PR_WaterDrum, PR_WashingLine, PR_OilDrum, PR_WashingLine};
	CArrayTemplate<SInt32Vec2>	asTops;
	CCityRooms*					pcRooms;
	SInt32Vec2					sBeside;
	SInt32Vec2					sBeyond;
	SInt32Vec2					sTop;
	uint16						uiProp;
	size						ui;
	int32						iChance;
	int32						iThings;
	int32						iSide;
	int32						x;
	int32						y;

	pcRooms = mpcPlan->GetRooms();
	asTops.Init();
	iThings = 0;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			if ((mpcPlan->GetStoreys(x, y) != iStorey + 1) || (pcRooms->GetRoomAt(x, y, iStorey) != uiRoom))
			{
				continue;
			}
			sTop.Init(x, y);
			asTops.Add(&sTop);
			for (iSide = 0; (iSide < CS_Max) && (iThings < SHACK_THINGS); iSide++)
			{
				sBeside = GetBeside(x, y, (ECitySide)iSide);
				sBeyond = GetBeside(sBeside.x, sBeside.y, (ECitySide)iSide);
				iChance = GetChance(sBeside.x, sBeside.y, CH_ShackThing);
				if (((pcRooms->GetCell(x, y, iStorey)->uiRoofDoors & (1 << iSide)) == 0) && (iChance < SHACK_THING_CHANCE) && IsBesideShack(psLot, sBeside, iStorey) && IsBesideShack(psLot, sBeyond, iStorey))
				{
					uiProp = auiThings[iChance % NUM_ROWS(auiThings)];
					iThings += mcPlacer.PutThing(sBeside.x, sBeside.y, GetStandHeight(sBeside, iStorey), GetPropDesign(uiProp, iChance), (uint8)GetOppositeSide((ECitySide)iSide)) ? 1 : 0;
				}
			}
		}
	}
	if (asTops.NumElements() > 0)
	{
		iChance = GetChance(asTops.Get(0)->x, asTops.Get(0)->y, CH_ShackTop);
		sTop = *asTops.Get(iChance % asTops.NumElements());
		for (ui = 0; ui < asTops.NumElements(); ui++)
		{
			FitShackRoof(*asTops.Get(ui), iStorey, ((asTops.Get(ui)->x == sTop.x) && (asTops.Get(ui)->y == sTop.y)) ? ((iChance < 65) ? PR_ShackStovePipe : PR_ShackAerial) : PR_Max);
		}
		if (GetChance(asTops.Get(0)->x, asTops.Get(0)->y, CH_ShackLamps) < SHACK_LAMPS)
		{
			HangShackLamps(&asTops, iStorey);
		}
	}
	asTops.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a shack's roof over that storey, that another's isn't to stick out over.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::HasShackRoof(SInt32Vec2 sCell, int32 iStorey)
{
	SBuildingFeatures	sFeatures;

	return mpcGrid->IsInside(sCell.x, sCell.y) && mpcBuildings->GetFeatures(sCell.x, sCell.y, (iStorey + 1) * LEVELS_IN_STOREY, &sFeatures) && (sFeatures.uiPart == BP_Roof) && IsShackRoofThing(sFeatures.uiThing);
}


//////////////////////////////////////////////////////////////////////////
//
// What sticks out past its walls and its corners there, and whatever's on the roof, or PR_Max.  That stands on the
// upper of the two steps in a game cell, with its back up the slope.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitShackRoof(SInt32Vec2 sCell, int32 iStorey, uint16 uiOn)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sBeside;
	ECitySide			eFalls;
	uint16				uiEaves;
	int32				iCeiling;
	int32				iLow;		//Over the roof at the lower edge of the cell, and at its upper.
	int32				iHigh;
	int32				iSide;
	int32				iFoot;

	mpcBuildings->GetFeatures(sCell.x, sCell.y, (iStorey + 1) * LEVELS_IN_STOREY, &sFeatures);
	if (!IsShackRoofThing(sFeatures.uiThing))
	{
		if (uiOn != PR_Max)
		{
			mcPlacer.PutThing(sCell.x, sCell.y, GetStandHeight(sCell, iStorey + 1), uiOn, CS_North);		//It's a storey of the building's own.
		}
		return;
	}
	eFalls = (ECitySide)sFeatures.uiSide;
	iCeiling = mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey + 1);
	iLow = iCeiling + GetShackRoofTop(&sFeatures, 0);
	iHigh = iCeiling + GetShackRoofTop(&sFeatures, PATTERN_SIZE - 1);
	if (uiOn != PR_Max)
	{
		mcPlacer.PutThing(sCell.x, sCell.y, iHigh, uiOn, (uint8)GetOppositeSide(eFalls));
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((sFeatures.uiWalls & (1 << iSide)) == 0)
		{
			continue;
		}
		uiEaves = (GetChance(sCell.x, sCell.y, CH_ShackEaves + iSide) < SHACK_RUSTED) ? PR_ShackEavesRusted : PR_ShackEaves;
		iFoot = ((iSide == eFalls) ? iLow : iHigh) - 1;
		if ((iHigh > iLow) && (IsAlongX((ECitySide)iSide) != IsAlongX(eFalls)))
		{
			uiEaves = (uint16)((eFalls == GetSideAfter(iSide)) ? PR_ShackEavesLeft : PR_ShackEavesRight);
			iFoot = iLow - 1;
		}
		sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
		if (!HasShackRoof(sBeside, iStorey))
		{
			mcPlacer.PutPastWall(sCell.x, sCell.y, (ECitySide)iSide, iFoot, uiEaves);
		}
		if (((sFeatures.uiWalls & (1 << GetSideAfter(iSide))) != 0) && !HasShackRoof(GetBeside(sBeside.x, sBeside.y, GetSideAfter(iSide)), iStorey))
		{
			//Its sheets go the way that the roof's do, from the edge that it falls to or from.
			iFoot = ((iSide == eFalls) || (GetSideAfter(iSide) == eFalls)) ? iLow : iHigh;
			mcPlacer.PutPastCorner(sCell.x, sCell.y, (ECitySide)iSide, iFoot - 1, (IsAlongX((ECitySide)iSide) != IsAlongX(eFalls)) ? PR_ShackEavesCorner : PR_ShackEavesCornerAcross);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Under the edge of the roof along one of the walls that are seen, where there's no door: a string of lamps, or, every other game cell, a tube that
// somebody bent.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::HangShackLamps(CArrayTemplate<SInt32Vec2>* pasTops, int32 iStorey)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sCell;
	SInt32Vec2			sBeside;
	ECitySide			eSide;
	uint16				uiProp;
	size				ui;
	int32				iTube;

	eSide = ((GetChance(pasTops->Get(0)->x, pasTops->Get(0)->y, CH_ShackLamps) & 1) != 0) ? CS_South : CS_East;
	iTube = GetChance(pasTops->Get(0)->x, pasTops->Get(0)->y, CH_ShackTube);
	uiProp = (iTube < SHACK_TUBES) ? (uint16)(PR_ShackTubePink + iTube % STANDING_COLOURS) : (uint16)PR_ShackLamps;
	for (ui = 0; ui < pasTops->NumElements(); ui++)
	{
		sCell = *pasTops->Get(ui);
		mpcBuildings->GetFeatures(sCell.x, sCell.y, iStorey * LEVELS_IN_STOREY, &sFeatures);
		sBeside = GetBeside(sCell.x, sCell.y, eSide);
		if (((sFeatures.uiWalls & (1 << eSide)) != 0) && !mpcPlan->HasRoofDoor(sCell.x, sCell.y, eSide, iStorey) && mpcLayout->IsInside(sBeside.x, sBeside.y) && ((uiProp == PR_ShackLamps) || (((sCell.x + sCell.y) & 1) == 0)))
		{
			mcPlacer.Put(sBeside.x, sBeside.y, mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey) + SHACK_LAMPS_UP, uiProp, (uint8)GetOppositeSide(eSide));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's ground, or roof if the shack's on one, that something may be left on.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::IsBesideShack(SLayoutLot* psLot, SInt32Vec2 sCell, int32 iStorey)
{
	if (!mpcLayout->IsInside(sCell.x, sCell.y) || (mpcLayout->GetLotAt(sCell.x, sCell.y) != psLot))
	{
		return false;
	}
	return (iStorey == 0) ? IsOpenGround(sCell.x, sCell.y, mpcLayout->GetCell(sCell.x, sCell.y)->uiLot) : IsOpenRoof(sCell.x, sCell.y, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// What something stands on there: the ground, or the roof of iStorey storeys.
//
//////////////////////////////////////////////////////////////////////////
int32 CPropGroups::GetStandHeight(SInt32Vec2 sCell, int32 iStorey) { return ((iStorey == 0) ? mpcGrid->GetGroundHeight(sCell.x, sCell.y) : mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey)) + PROP_FOOT; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitRoofs(void)
{
	size	ui;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		if (mpcPlan->GetBuilding(ui)->iUnits > 0)
		{
			FitRoof(mpcLayout->GetLots()->Get(ui));
			PutRoofGardens(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The places for groups are in rows, but each is moved a little so that
// they don't look it.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitRoof(SLayoutLot* psLot)
{
	const SPropGroup*	psGroup;
	int32				iPick;
	int32				iWay;
	int32				x;
	int32				y;
	int32				i;

	for (y = psLot->cRect.GetTop() + 1; y < psLot->cRect.GetBottom() - 1; y += GROUP_EVERY)
	{
		for (x = psLot->cRect.GetLeft() + 1; x < psLot->cRect.GetRight() - 1; x += GROUP_EVERY)
		{
			if (GetChance(x, y, CH_RoofGroup) >= gaiRoofChances[psLot->eUse])
			{
				continue;
			}

			//Where one doesn't fit it may the other way round, or another may.
			iWay = PickWay(x, y, CH_RoofGroup);
			for (i = 0; i < GROUP_TRIES; i++)
			{
				iPick = GetChance(x, y, CH_RoofGroup + CHANCE_PICK + i) * 100 + GetChance(x, y, CH_RoofGroup + CHANCE_PICK_LOW + i);
				psGroup = PickGroup(gasRoofGroups, NUM_ROWS(gasRoofGroups), psLot->eUse, iPick);
				if ((psGroup == NULL) || PutOnRoof(psGroup, x + iPick % 2, y + iPick / 2 % 2, iWay) || PutOnRoof(psGroup, x + iPick % 2, y + iPick / 2 % 2, iWay ^ GROUP_ROUND))
				{
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A roof that the stair was taken up to for a garden has one, wherever there's room for it, if the place that wanted it has none now that the
// stair's head stands there.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::PutRoofGardens(size uiLot)
{
	const SPropGroup*	psGarden;
	SLotBuilding*		psBuilding;
	SLayoutLot*			psLot;
	SCityProp*			psProp;
	size				uiProps;
	size				ui;
	int32				iUnit;
	int32				iRoof;
	int32				iPass;
	int32				x;
	int32				y;
	bool				bGarden;

	psGarden = NULL;
	for (ui = NUM_ROWS(gasRoofGroups); ui > 0; ui--)
	{
		psGarden = HasGarden(&gasRoofGroups[ui - 1]) ? &gasRoofGroups[ui - 1] : psGarden;
	}
	psLot = mpcLayout->GetLots()->Get(uiLot);
	psBuilding = mpcPlan->GetBuilding(uiLot);
	for (iUnit = 0; (psGarden != NULL) && (iUnit < psBuilding->iUnits); iUnit++)
	{
		if (!psBuilding->asUnits[iUnit].bRoofGarden)
		{
			continue;
		}
		iRoof = psBuilding->asUnits[iUnit].iStoreys - 1;
		bGarden = false;
		for (iPass = 0; (iPass < 2) && !bGarden; iPass++)
		{
			for (y = psLot->cRect.GetTop(); (y < psLot->cRect.GetBottom()) && !bGarden; y++)
			{
				for (x = psLot->cRect.GetLeft(); (x < psLot->cRect.GetRight()) && !bGarden; x++)
				{
					if ((mpcPlan->GetUnitNumber(x, y) != iUnit) || (mpcPlan->GetStoreys(x, y) != iRoof))
					{
						continue;
					}
					for (uiProps = mpcGrid->GetProps(x, y, &psProp); (iPass == 0) && (uiProps > 0); uiProps--, psProp++)
					{
						bGarden = bGarden || (psProp->uiProp == PR_RoofGarden);
					}
					bGarden = bGarden || ((iPass == 1) && (PutOnRoof(psGarden, x, y, 0) || PutOnRoof(psGarden, x, y, GROUP_TURNED)));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a door opens onto the roof that a game cell is of, anywhere on it, so that somebody can come out to what's there.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::IsRoofComeOutOn(SInt32Vec2 sCell, int32 iStoreys)
{
	CArrayTemplate<SInt32Vec2>	asRoof;
	SInt32Vec2					sBeside;
	SInt32Vec2					sAt;
	size						ui;
	int32						iSide;
	bool						bDoor;

	bDoor = false;
	asRoof.Init();
	asRoof.Add(&sCell);
	for (ui = 0; (ui < asRoof.NumElements()) && !bDoor; ui++)
	{
		sAt = *asRoof.Get(ui);
		bDoor = mpcPlan->IsBeforeRoofDoor(sAt.x, sAt.y, iStoreys);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sBeside = GetBeside(sAt.x, sAt.y, (ECitySide)iSide);
			if (mpcLayout->IsInside(sBeside.x, sBeside.y) && (mpcLayout->GetCell(sBeside.x, sBeside.y)->uiLot == mpcLayout->GetCell(sCell.x, sCell.y)->uiLot) && (mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Lot) &&
				(mpcPlan->GetStoreys(sBeside.x, sBeside.y) == iStoreys) && (asRoof.Find(&sBeside) == ARRAY_ELEMENT_NOT_FOUND))
			{
				asRoof.Add(&sBeside);
			}
		}
	}
	asRoof.Kill();
	return bDoor;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way a group at (x, y) is put down.  iChance is CH_RoofGroup or
// CH_GroundGroup.
//
//////////////////////////////////////////////////////////////////////////
int32 CPropGroups::PickWay(int32 x, int32 y, int32 iChance)
{
	return ((GetChance(x, y, iChance + CHANCE_TURNED) < 50) ? GROUP_TURNED : 0) | ((GetChance(x, y, iChance + CHANCE_ROUND) < 50) ? GROUP_ROUND : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a flat roof that many storeys up with no parapet at any
// side, that no door opens on to.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::IsOpenRoof(int32 x, int32 y, int32 iStoreys)
{
	SBuildingFeatures	sFeatures;

	if (!mpcLayout->IsInside(x, y) || (mpcLayout->GetGround(x, y) != CG_Lot) || (iStoreys == 0) || (mpcPlan->GetStoreys(x, y) != iStoreys))
	{
		return false;
	}
	mpcBuildings->GetFeatures(x, y, iStoreys * LEVELS_IN_STOREY, &sFeatures);
	return (sFeatures.uiWalls == 0) && (sFeatures.uiStyle != BS_WorksPanels) && !IsPitchedRoof(sFeatures.uiThing) && !mpcPlan->IsBeforeRoofDoor(x, y, iStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// With its north west corner at (x, y).  False if there's no room for its
// first, which needn't be at that corner, or if it has a garden and no door opens onto the roof.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::PutOnRoof(const SPropGroup* psGroup, int32 x, int32 y, int32 iWay)
{
	SGroupGround	sGround;
	SInt32Vec2		sFirst;
	SInt32Vec2		sCell;
	SInt32Vec2		sSize;
	uint8			uiTurn;
	int32			i;
	int32			j;

	GetItemPlace(psGroup, 0, x, y, iWay, &sFirst, &sSize);
	if (!mpcLayout->IsInside(sFirst.x, sFirst.y))
	{
		return false;
	}
	sGround.iStoreys = mpcPlan->GetStoreys(sFirst.x, sFirst.y);
	sGround.uiLot = 0;
	if (!IsOpenRoof(sFirst.x, sFirst.y, sGround.iStoreys) || (HasGarden(psGroup) && !IsRoofComeOutOn(sFirst, sGround.iStoreys)))
	{
		return false;
	}
	sGround.iHeight = mpcGrid->GetStoreyHeight(sFirst.x, sFirst.y, sGround.iStoreys);
	for (i = 0; psGroup->bWhole && (i < PROP_GROUP_ITEMS) && (psGroup->asItems[i].uiProp != PR_Max); i++)
	{
		uiTurn = GetItemPlace(psGroup, i, x, y, iWay, &sCell, &sSize);
		for (j = 0; j < sSize.x * sSize.y; j++)
		{
			if (!IsOpenRoof(sCell.x + j % sSize.x, sCell.y + j / sSize.x, sGround.iStoreys))
			{
				return false;
			}
		}
		if (!mcPlacer.CanPutThing(sCell.x, sCell.y, sGround.iHeight + PROP_FOOT, psGroup->asItems[i].uiProp, uiTurn))
		{
			return false;
		}
	}
	return PutItems(psGroup, x, y, iWay, &sGround);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a group's things may be on a game cell.  What's on another of the group is where that already is.  Earth is shown as a broken concrete
// floor in places, which only weeds come up through.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::IsOpenFor(const SGroupItem* psItem, int32 x, int32 y, const SGroupGround* psGround)
{
	uint16	uiGround;

	if (psGround->iStoreys > 0)
	{
		return IsOpenRoof(x, y, psGround->iStoreys);
	}
	uiGround = mpcGrid->GetGroundKind(x, y);
	if (IsRooted(psItem->uiProp) && (IsHardGround(uiGround) || ((uiGround == FK_Earth) && !IsWeed(psItem->uiProp))))
	{
		return false;
	}
	return ((psItem->uiOn > 0) || IsOpenGround(x, y, psGround->uiLot)) && (mpcGrid->GetGroundHeight(x, y) == psGround->iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a group's things that there's room for, some of them on others.  False if there isn't for its first.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::PutItems(const SPropGroup* psGroup, int32 x, int32 y, int32 iWay, const SGroupGround* psGround)
{
	const SGroupItem*	psItem;
	SInt32Vec2			sCell;
	SInt32Vec2			sSize;
	uint8				uiTurn;
	bool				bPut;
	int32				aiTops[PROP_GROUP_ITEMS];
	int32				iDesign;
	int32				iFoot;
	int32				i;
	int32				j;

	iDesign = ((psGround->iStoreys > 0) ? CH_RoofGroup : CH_GroundGroup) + CHANCE_DESIGN;
	for (i = 0; (i < PROP_GROUP_ITEMS) && (psGroup->asItems[i].uiProp != PR_Max); i++)
	{
		psItem = &psGroup->asItems[i];
		uiTurn = GetItemPlace(psGroup, i, x, y, iWay, &sCell, &sSize);
		iFoot = (psItem->uiOn == 0) ? psGround->iHeight + PROP_FOOT : aiTops[psItem->uiOn - 1];
		bPut = (iFoot != GROUP_NOT_PUT);
		for (j = 0; j < sSize.x * sSize.y; j++)
		{
			bPut = bPut && IsOpenFor(psItem, sCell.x + j % sSize.x, sCell.y + j / sSize.x, psGround);
		}
		bPut = bPut && mcPlacer.PutThing(sCell.x, sCell.y, iFoot, GetPropDesign(psItem->uiProp, GetChance(sCell.x, sCell.y, iDesign)), uiTurn);
		aiTops[i] = bPut ? iFoot + mpcGrid->GetPropTable()->Get(psItem->uiProp)->iHeight : GROUP_NOT_PUT;
		if ((i == 0) && !bPut)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What sort of open ground a lot has, GP_Max if nothing's put on it.  A
// yard that's shared is its district's.
//
//////////////////////////////////////////////////////////////////////////
EGroundPlace CPropGroups::GetGroundPlace(SLayoutLot* psLot)
{
	static const EGroundPlace	aeUses[LU_Max] = {GP_Vacant, GP_Park, GP_Max, GP_Core, GP_Core, GP_Core, GP_Shops, GP_Flats, GP_Flats, GP_Core, GP_Core, GP_Works, GP_Workshops, GP_Works, GP_Max, GP_Max, GP_Max, GP_Max, GP_Max, GP_Undercroft, GP_Max};
	static const EGroundPlace	aeDistricts[CD_Max] = {GP_Core, GP_Shops, GP_Flats, GP_Houses, GP_Workshops, GP_Works, GP_Slum};

	if (psLot->eUse == LU_Yard)
	{
		return aeDistricts[mpcLayout->GetDistrictOf(psLot)];
	}
	return aeUses[psLot->eUse];
}


//////////////////////////////////////////////////////////////////////////
//
// The same as on the roofs, on what isn't built on.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitGrounds(void)
{
	size	ui;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		FitGround(mpcLayout->GetLots()->Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As FitRoof, over the whole of a lot: what's built on isn't open ground.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitGround(SLayoutLot* psLot)
{
	const SPropGroup*	psGroup;
	EGroundPlace		ePlace;
	int32				iPick;
	int32				iWay;
	int32				x;
	int32				y;
	int32				i;

	ePlace = GetGroundPlace(psLot);
	if (ePlace == GP_Max)
	{
		return;
	}
	if (ePlace == GP_Slum)
	{
		FitSquare(psLot);
	}
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y += GROUND_EVERY)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x += GROUND_EVERY)
		{
			if (GetChance(x, y, CH_GroundGroup) >= gaiGroundChances[ePlace])
			{
				continue;
			}

			iWay = PickWay(x, y, CH_GroundGroup);
			for (i = 0; i < GROUND_TRIES; i++)
			{
				iPick = GetChance(x, y, CH_GroundGroup + CHANCE_PICK + i) * 100 + GetChance(x, y, CH_GroundGroup + CHANCE_PICK_LOW + i);
				psGroup = PickGroup(gasGroundGroups, NUM_ROWS(gasGroundGroups), ePlace, iPick);
				if ((psGroup == NULL) || PutOnGround(psGroup, x + iPick % 2, y + iPick / 2 % 2, iWay) || PutOnGround(psGroup, x + iPick % 2, y + iPick / 2 % 2, iWay ^ GROUP_ROUND))
				{
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A yard of the slum that's large enough is a court, with a tap and toilets, and if it's larger still a square, with a stall too.
//
//////////////////////////////////////////////////////////////////////////
void CPropGroups::FitSquare(SLayoutLot* psLot)
{
	int32	iChance;
	int32	iAcross;
	int32	iPairs;
	int32	i;

	iAcross = GetShortSide(&psLot->cRect);
	if (iAcross < COURT_LEAST)
	{
		return;
	}
	iChance = GetChance(psLot->cRect.GetLeft(), psLot->cRect.GetTop(), CH_SlumSquare);
	PutOnSquare(&gsAlleyWater, psLot, iChance);
	if (iAcross >= SQUARE_LEAST)
	{
		PutOnSquare(&gasSlumStalls[iChance % NUM_ROWS(gasSlumStalls)], psLot, iChance * 7 % 100);
	}
	iPairs = Lesser(psLot->cRect.GetWidth() * psLot->cRect.GetHeight() / COURT_CELLS, COURT_MOST);
	for (i = 1; i < iPairs; i++)
	{
		PutOnSquare(((i % 2) == 0) ? &gsAlleyWater : &gsAlleyToilets, psLot, iChance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the first place from iChance hundredths of the way over it that leaves room to come to it from the south and by its ends.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::PutOnSquare(const SPropGroup* psGroup, SLayoutLot* psLot, int32 iChance)
{
	SInt32Vec2	sSize;
	size		uiLot;
	int32		iCells;
	int32		iAt;
	int32		i;
	int32		x;
	int32		y;
	int32		iX;
	int32		iY;
	bool		bRoom;

	sSize = GetGroupSize(psGroup);
	uiLot = mpcLayout->GetCell(psLot->cRect.GetLeft(), psLot->cRect.GetTop())->uiLot;
	iCells = psLot->cRect.GetWidth() * psLot->cRect.GetHeight();
	for (i = 0; i < iCells; i++)
	{
		iAt = (iCells * iChance / 100 + i) % iCells;
		x = psLot->cRect.GetLeft() + iAt % psLot->cRect.GetWidth();
		y = psLot->cRect.GetTop() + iAt / psLot->cRect.GetWidth();
		bRoom = true;
		for (iY = y; (iY <= y + sSize.y) && bRoom; iY++)
		{
			for (iX = x - 1; (iX <= x + sSize.x) && bRoom; iX++)
			{
				bRoom = IsOpenGround(iX, iY, uiLot);
			}
		}
		if (bRoom && PutOnGround(psGroup, x, y, 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether people stand there to use what's to the north of it and looks south, as all that's shared in the slum does: a tap, or
// any part of a stall.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::IsUsedFrom(int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;
	uint16		uiProp;

	if (!mpcLayout->IsInside(x, y - 1))
	{
		return false;
	}
	for (uiProps = mpcGrid->GetProps(x, y - 1, &psProp); uiProps > 0; uiProps--)
	{
		uiProp = GetPlainProp(psProp->uiProp);
		if ((GetPropTurn(psProp) == CS_North) && (IsUsedOutdoors(uiProp) || ((GetThingSize((uint16)(uiProp - 1), CS_North).x > 1) && IsUsedOutdoors((uint16)(uiProp - 1)))))
		{
			return true;
		}
		psProp++;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's level ground of that lot with nothing on it, where nobody
// has to pass: not a path, and not before a door or what somebody uses.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::IsOpenGround(int32 x, int32 y, size uiLot)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sStep;
	int32				iSide;

	if (!mpcLayout->IsInside(x, y) || (mpcLayout->GetGround(x, y) != CG_Lot) || (mpcLayout->GetCell(x, y)->uiLot != uiLot) || mpcPlan->IsBuilt(x, y, 0) || mpcPlan->IsWay(x, y) || mpcPlan->IsBeforeRoofDoor(x, y, 0) || IsParkEdge(mpcLayout, x, y) || IsBeforeServiceVehicle(mpcLayout, mpcGrid, x, y))
	{
		return false;
	}
	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if ((sFeatures.uiYard == YK_Path) || (sFeatures.uiYard == YK_Water) || (sFeatures.uiYard == YK_Canal) || (sFeatures.uiThing == YT_Post) || (mpcGrid->GetSlope(x, y) != SLOPE_FLAT) || mpcGrid->HasProps(x, y) || IsUsedFrom(x, y))
	{
		return false;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (mpcLayout->IsInside(x + sStep.x, y + sStep.y) && mpcPlan->IsBuilt(x + sStep.x, y + sStep.y, 0))
		{
			mpcBuildings->GetFeatures(x + sStep.x, y + sStep.y, 0, &sFeatures);
			if ((IsDoorOpening(sFeatures.uiOpening) || (sFeatures.uiOpening == WO_Shutter)) && (sFeatures.uiSide == GetOppositeSide((ECitySide)iSide)))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As on a roof.  False if there's no room for its first, or that's a plant and nothing grows there.
//
//////////////////////////////////////////////////////////////////////////
bool CPropGroups::PutOnGround(const SPropGroup* psGroup, int32 x, int32 y, int32 iWay)
{
	SGroupGround		sGround;
	SInt32Vec2			sFirst;
	SInt32Vec2			sCell;
	SInt32Vec2			sSize;
	int32				i;
	int32				j;

	GetItemPlace(psGroup, 0, x, y, iWay, &sFirst, &sSize);
	if (!mpcLayout->IsInside(sFirst.x, sFirst.y))
	{
		return false;
	}
	sGround.iStoreys = 0;
	sGround.uiLot = mpcLayout->GetCell(sFirst.x, sFirst.y)->uiLot;
	sGround.iHeight = mpcGrid->GetGroundHeight(sFirst.x, sFirst.y);
	for (i = 0; psGroup->bWhole && (i < PROP_GROUP_ITEMS) && (psGroup->asItems[i].uiProp != PR_Max); i++)
	{
		GetItemPlace(psGroup, i, x, y, iWay, &sCell, &sSize);
		for (j = 0; j < sSize.x * sSize.y; j++)
		{
			if (!IsOpenGround(sCell.x + j % sSize.x, sCell.y + j / sSize.x, sGround.uiLot) || (mpcGrid->GetGroundHeight(sCell.x + j % sSize.x, sCell.y + j / sSize.x) != sGround.iHeight))
			{
				return false;
			}
		}
	}
	return PutItems(psGroup, x, y, iWay, &sGround);
}

