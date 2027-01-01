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
#ifndef __CITY_CHANCE_H__
#define __CITY_CHANCE_H__
#include "BaseLib/PrimitiveTypes.h"


#define CHANCE_SIDES	4	//ECitySide's.
#define CHANCE_STOREYS	32	//More than any building has.
#define CHANCE_UNITS	6	//BUILDING_UNITS.
#define CHANCE_SIGNS	32	//More than ENeon has.
#define CHANCE_GROUP	50	//What PropGroups asks of a place for a group.


//What each chance is of.  A place gives the same answer to the same number, so two of a place that have one number go
//together, and no two here have.
enum EChance
{
	//How a lot's building is laid out.
	CH_BuildingStyle				= 1,
	CH_Shacks						= 2,
	CH_ShopHatch					= 6,
	CH_HouseRow						= 3,
	CH_Looks						= 4,
	CH_LooksLow						= 5,

	//What's seen of its storeys, its roofs and its yards.
	CH_BlankFront					= 90,
	CH_Front						= 100,	//And its storey.
	CH_RoomFront					= 180,
	CH_IndoorThing					= 200,	//And its storey.
	CH_RoofThing					= 300,
	CH_PitchedRoof					= 310,
	CH_GlassRoof					= 311,
	CH_YardThing					= 400,
	CH_SharedYardThing				= 410,
	CH_SharedYardSlab				= 411,
	CH_BenchTurn					= 412,
	CH_StepDown						= 500,	//And its side.
	CH_ParkedCar					= 510,
	CH_ParkedCarKind				= 511,
	CH_Desk							= 600,	//And its level.
	CH_LooseChair					= 650,	//And its level.
	CH_FrontPatch					= 700,	//And its storey.
	CH_Sign							= 800,
	CH_StandingCarColour			= 850,
	CH_WallWarm						= 1400,
	CH_WallGarage					= 1401,
	CH_WallBay						= 1402,
	CH_WallFirst					= 1403,
	CH_WallOdd						= 1404,
	CH_WallTop						= 1405,
	CH_WallBottom					= 1406,
	CH_WallWindow					= 1407,
	CH_WallOther					= 1408,
	CH_LaidHatch					= 1500,	//And its storey.

	//Its rooms.
	CH_Dormitory					= 900,
	CH_CapsuleFlats					= 901,
	CH_FirstOffice					= 902,
	CH_OfficePlan					= 903,
	CH_HouseAgency					= 905,
	CH_FlatsAgency					= 906,
	CH_WorksPlan					= 930,
	CH_Arch							= 931,
	CH_OfficeRoom					= 940,	//And the room.

	//What's along the streets.
	CH_StreetDesign					= 1190,
	CH_PavementPlace				= 1200,
	CH_Pavement						= 1201,
	CH_PavementPick					= 1202,	//And the try, as the next.
	CH_PavementPickLow				= 1210,
	CH_PavementDesign				= 1220,
	CH_Alley						= 1230,
	CH_AlleyPick					= 1231,
	CH_AlleyPickLow					= 1232,
	CH_AlleyDesign					= 1233,
	CH_DugUp						= 1240,
	CH_DugUpSide					= 1241,
	CH_DugUpPlace					= 1242,
	CH_DugUpPlaceLow				= 1243,
	CH_DugUpWorks					= 1244,
	CH_ShelterDesign				= 1250,
	CH_WiresFar						= 1252,
	CH_Wires						= 1251,

	//The open ground.
	CH_PlantAir						= 1700,
	CH_ParkPlan						= 1701,
	CH_ParkTree						= 1702,
	CH_ParkTreeRow					= 1703,
	CH_ParkCell						= 1704,
	CH_ParkPath						= 1705,
	CH_Garden						= 1707,
	CH_SunkenPark					= 1708,
	CH_GrassAir						= 1711,
	CH_VacantGrass					= 1709,
	CH_OpenEdge						= 1710,

	//What stands and lies on it.
	CH_BankThing					= 1800,
	CH_LotTree						= 1801,	//And which of the lot's 3.
	CH_Tree							= 1805,
	CH_OpenThing					= 1810,
	CH_YardWall						= 1811,
	CH_EdgePiece					= 1812,
	CH_Hedge						= 1813,
	CH_Shrub						= 1814,
	CH_LotShrub						= 1815,	//And which of the lot's 2.
	CH_LyingThing					= 1820,
	CH_WashingLine					= 1821,
	CH_LyingThingTurn				= 1822,

	//From here on nobody picks a number by hand: each comes after the one before, and after as many as that one goes on for.

	//The doors within its rooms.
	CH_Door							= 2000,	//And its side, and 4 for each storey.
	CH_RoofDoor						= CH_Door + CHANCE_SIDES * CHANCE_STOREYS,	//The same.

	//What's between two buildings, and the slabs of the ground.
	CH_Crossing						= CH_RoofDoor + CHANCE_SIDES * CHANCE_STOREYS,
	CH_Slab,
	CH_SlabMirrored,

	//What's fitted to a building.
	CH_BalconyEvery,
	CH_Balconies,
	CH_HomeWall,	//And its storey.
	CH_ShopFront					= CH_HomeWall + CHANCE_STOREYS,
	CH_Awning,	//And its unit.
	CH_BladeSign					= CH_Awning + CHANCE_UNITS,	//And its unit.
	CH_BladeSignKind				= CH_BladeSign + CHANCE_UNITS,	//And its unit.
	CH_WorksPipes					= CH_BladeSignKind + CHANCE_UNITS,	//And its side.
	CH_WorksPipesStorey				= CH_WorksPipes + CHANCE_SIDES,	//And its side.
	CH_SheetPipes					= CH_WorksPipesStorey + CHANCE_SIDES,	//And its side, and 4 for each storey.
	CH_FireEscape					= CH_SheetPipes + CHANCE_SIDES * CHANCE_STOREYS,	//And its side.
	CH_FireEscapePlace				= CH_FireEscape + CHANCE_SIDES,
	CH_TallSign,
	CH_TallSignSide,
	CH_TallSignKind,
	CH_TallSignNeon,
	CH_TallSignColour,
	CH_Screen,
	CH_ScreenShow,
	CH_ScreenSide,
	CH_Chimneys,
	CH_Tanks,
	CH_WorksThing,
	CH_OverRoad,
	CH_Poster,	//And its side.
	CH_WorkWallEvery				= CH_Poster + CHANCE_SIDES,	//And its side.
	CH_WorkWallThings				= CH_WorkWallEvery + CHANCE_SIDES,	//And its side.
	CH_WallLamps					= CH_WorkWallThings + CHANCE_SIDES,	//And its side.
	CH_Cradle						= CH_WallLamps + CHANCE_SIDES,
	CH_CradleSide,
	CH_CradlePlace,
	CH_WorkWall,	//And its storey.
	CH_NeonStreet					= CH_WorkWall + CHANCE_STOREYS,
	CH_FootTube,
	CH_FootTubeColour,
	CH_TopTube,
	CH_TopTubeColour,
	CH_NeonDoorway,
	CH_NeonDoorwayColour,
	CH_NeonCorner,
	CH_NeonCornerColour,
	CH_WetWall,
	CH_NeonBlade,	//And its unit.
	CH_NeonBladeColour				= CH_NeonBlade + CHANCE_UNITS,	//And its unit.
	CH_ShopNeon						= CH_NeonBladeColour + CHANCE_UNITS,
	CH_ShopNeonKind,
	CH_ShopNeonColour,	//And its unit, and up to 3.
	CH_NeonBanner					= CH_ShopNeonColour + CHANCE_UNITS + 3,
	CH_NeonBannerUp,
	CH_NeonBannerColour,	//And up to 3.
	CH_WallNeon						= CH_NeonBannerColour + 4,
	CH_FlatNeonKind,
	CH_FlatNeonColour,	//And up to 6.
	CH_LongNeonKind					= CH_FlatNeonColour + 7,
	CH_LongNeonColour,	//And up to 6.
	CH_DeadSign						= CH_LongNeonColour + 7,	//And the sign.
	CH_Piers						= CH_DeadSign + CHANCE_SIGNS,
	CH_PiersEvery,
	CH_WidePipesEvery,	//And its side.
	CH_WidePipes					= CH_WidePipesEvery + CHANCE_SIDES,	//And its side.
	CH_WidePipeKind					= CH_WidePipes + CHANCE_SIDES,
	CH_TopEdge,
	CH_WorksLedge,	//And its side.
	CH_WorksLedgeStorey				= CH_WorksLedge + CHANCE_SIDES,
	CH_LedgesEvery,
	CH_Ledges,
	CH_ShopShutter,	//And its unit.

	//The groups of things on a roof and on the ground, with CHANCE_PICK and those after it.
	CH_RoofGroup					= CH_ShopShutter + CHANCE_UNITS,
	CH_GroundGroup					= CH_RoofGroup + CHANCE_GROUP,

	//What's along the lines, on the water and under them.
	CH_Moored						= CH_GroundGroup + CHANCE_GROUP,
	CH_MooredTurned,
	CH_MooredKind,
	CH_ParkedUnder,
	CH_ParkedUnderCar,
	CH_ParkedUnderKind,
	CH_ParkedUnderColour,
	CH_LockGate,
	CH_RowingBoat,
	CH_QuayThing,
	CH_CrossingTube,

	//What's parked by the kerb.
	CH_Parked,
	CH_ParkedStreet,
	CH_ParkedKind,
	CH_ParkedColour,
	CH_ParkedService,

	//The slum's.
	CH_StackStyle,			//And its storey.
	CH_StackShop	= CH_StackStyle + CHANCE_STOREYS,
	CH_StackFitting,		//And its storey, by side.
	CH_StackEaves	= CH_StackFitting + CHANCE_STOREYS * CHANCE_SIDES,	//And its side.
	CH_StackLadder	= CH_StackEaves + CHANCE_SIDES,
	CH_StackLadderSide,
	CH_StackLadderPlace,
	CH_SlumTrestle,
	CH_SlumSquare,

	CH_UnderStair,
	CH_UnderStairThing,

	//Whether scooters stand where no car can.
	CH_ParkedScooters,

	//Where they stand on a pavement.
	CH_ScooterBay,

	//Which floors have burglar bars.
	CH_WindowBars,	//And the storey.

	//Which of a place's trees, finer than one in 100, as more than that are counted there.
	CH_PlaceTree	= CH_WindowBars + CHANCE_STOREYS,	//And which of the lot's 3.
	CH_PlaceStreetTree	= CH_PlaceTree + 3,

	//Which vacant lots have a shed or two, which places under the motorway have shacks, and which roofs.
	CH_LoneShacks	= CH_PlaceStreetTree + 3,
	CH_UnderShacks,
	CH_RoofShack,
	CH_RoofShackPlace,
	CH_RoofShackStyle,
	CH_ShackTop,
	CH_ShackThing,
	CH_ShackRoof,
	CH_ShackLamps,
	CH_ShackWindow,
	CH_ShackEaves	= CH_ShackWindow + CHANCE_STOREYS,	//And its side.

	//What neon there is that isn't on a wall.
	CH_ParkNeon		= CH_ShackEaves + 4,				//How much, and which of its places each is at.
	CH_ParkNeonKind	= CH_ParkNeon + 16,
	CH_StallNeon,
	CH_ShackTube,
};


int32	GetChance(int32 x, int32 y, int32 iWhat);
int32	SumWeights(const int32* piWeight, size uiStride, size uiCount);
int32	SumWeights(const int32* paiWeights, size uiCount);
size	PickWeighted(const int32* piWeight, size uiStride, size uiCount, int32 iChance);
size	PickWeighted(const int32* paiWeights, size uiCount, int32 iChance);


#endif // __CITY_CHANCE_H__

