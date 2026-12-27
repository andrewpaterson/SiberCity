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


//What each chance is of.  A place gives the same answer to the same number, so two of a place that have one number go
//together.
enum EChance
{
	//How a lot's building is laid out.
	CH_BuildingStyle				= 1,
	CH_Shacks						= 2,
	CH_ShopHatch					= 2,
	CH_HouseRow						= 3,
	CH_Looks						= 4,
	CH_LooksLow						= 5,

	//What's seen of its storeys, its roofs and its yards.
	CH_BlankFront					= 90,
	CH_Front						= 100,	//And its storey.
	CH_RoomFront					= 120,
	CH_IndoorThing					= 200,	//And its storey.
	CH_RoofThing					= 300,
	CH_PitchedRoof					= 310,
	CH_GlassRoof					= 311,
	CH_LitRoof						= 312,
	CH_LitRoofCell					= 313,
	CH_YardThing					= 400,
	CH_SharedYardThing				= 410,
	CH_SharedYardSlab				= 411,
	CH_BenchTurn					= 412,
	CH_StepDown						= 500,	//And its side.
	CH_ParkedCar					= 500,
	CH_ParkedCarKind				= 501,
	CH_Desk							= 600,	//And its level.
	CH_LooseChair					= 600,	//And its level.
	CH_FrontPatch					= 700,	//And its storey.
	CH_Sign							= 800,
	CH_StandingCarColour			= 850,
	CH_FacadeWindow					= 1300,	//And its storey.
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
	CH_FlatsAgency					= 905,
	CH_Door							= 910,	//And its side, and 4 for each storey.
	CH_RoofDoor						= 930,	//The same.
	CH_WorksPlan					= 930,
	CH_Arch							= 931,
	CH_OfficeRoom					= 940,	//And the room.

	//What's between two buildings, and the slabs of the ground.
	CH_Crossing						= 940,
	CH_Slab							= 900,
	CH_SlabMirrored					= 901,

	//What's fitted to a building.
	CH_BalconyEvery					= 901,
	CH_Balconies					= 902,
	CH_HomeWall						= 910,	//And its storey.
	CH_ShopFront					= 930,
	CH_Awning						= 940,	//And its unit, as those below.
	CH_BladeSign					= 950,
	CH_BladeSignKind				= 960,
	CH_WorksPipes					= 970,	//And its side.
	CH_WorksPipesStorey				= 975,	//And its side.
	CH_SheetPipes					= 980,	//And its side, and 4 for each storey.
	CH_FireEscape					= 990,	//And its side.
	CH_FireEscapePlace				= 995,
	CH_TallSign						= 1000,
	CH_TallSignSide					= 1001,
	CH_TallSignKind					= 1002,
	CH_TallSignNeon					= 1003,
	CH_TallSignColour				= 1004,
	CH_Screen						= 1010,
	CH_ScreenShow					= 1011,
	CH_ScreenSide					= 1012,
	CH_Chimneys						= 1020,
	CH_Tanks						= 1021,
	CH_WorksThing					= 1022,
	CH_OverRoad						= 1030,
	CH_Poster						= 1050,	//And its side.
	CH_WorkWallEvery				= 1070,	//And its side.
	CH_WorkWallThings				= 1072,	//And its side.
	CH_WallLamps					= 1074,	//And its side.
	CH_Cradle						= 1076,
	CH_CradleSide					= 1077,
	CH_CradlePlace					= 1078,
	CH_WorkWall						= 1080,	//And its storey.
	CH_NeonStreet					= 1100,
	CH_FootTube						= 1110,
	CH_FootTubeColour				= 1111,
	CH_TopTube						= 1112,
	CH_TopTubeColour				= 1113,
	CH_NeonDoorway					= 1114,
	CH_NeonDoorwayColour			= 1115,
	CH_NeonCorner					= 1116,
	CH_NeonCornerColour				= 1117,
	CH_WetWall						= 1118,
	CH_NeonBlade					= 1120,	//And its unit.
	CH_NeonBladeColour				= 1130,	//And its unit.
	CH_ShopNeon						= 1140,
	CH_ShopNeonKind					= 1141,
	CH_ShopNeonColour				= 1142,	//And its unit, and up to 3.
	CH_NeonBanner					= 1150,
	CH_NeonBannerUp					= 1151,
	CH_NeonBannerColour				= 1152,	//And up to 3.
	CH_WallNeon						= 1160,
	CH_FlatNeonKind					= 1161,
	CH_FlatNeonColour				= 1162,	//And up to 6.
	CH_LongNeonKind					= 1163,
	CH_LongNeonColour				= 1164,	//And up to 6.
	CH_DeadSign						= 1170,	//And the sign.
	CH_Piers						= 1180,
	CH_PiersEvery					= 1181,
	CH_WidePipesEvery				= 1183,	//And its side.
	CH_WidePipes					= 1185,	//And its side.
	CH_WidePipeKind					= 1190,
	CH_TopEdge						= 1190,
	CH_WorksLedge					= 1191,	//And its side.
	CH_WorksLedgeStorey				= 1193,
	CH_LedgesEvery					= 1194,
	CH_Ledges						= 1195,
	CH_ShopShutter					= 1196,	//And its unit.

	//The groups of things on a roof and on the ground, with CHANCE_PICK and those after it.
	CH_RoofGroup					= 1000,
	CH_GroundGroup					= 1100,

	//What's along the lines, on the water and under them.
	CH_Moored						= 1100,
	CH_MooredTurned					= 1101,
	CH_MooredKind					= 1102,
	CH_ParkedUnder					= 1110,
	CH_ParkedUnderCar				= 1111,
	CH_ParkedUnderKind				= 1112,
	CH_ParkedUnderColour			= 1113,
	CH_LockGate						= 1120,
	CH_RowingBoat					= 1121,
	CH_QuayThing					= 1122,
	CH_CrossingTube					= 1130,

	//What's parked by the kerb.
	CH_Parked						= 1100,
	CH_ParkedStreet					= 1101,
	CH_ParkedKind					= 1102,
	CH_ParkedColour					= 1103,
	CH_ParkedService				= 1104,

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
	CH_WiresFar						= 1250,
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
	CH_GrassAir						= 1708,
	CH_VacantGrass					= 1709,
	CH_OpenEdge						= 1710,

	//What stands and lies on it.
	CH_BankThing					= 1800,
	CH_LotTree						= 1801,	//And which of the lot's 3.
	CH_Tree							= 1805,
	CH_OpenThing					= 1810,
	CH_YardWall						= 1811,
	CH_EdgePiece					= 1812,
	CH_LyingThing					= 1820,
	CH_WashingLine					= 1821,
	CH_LyingThingTurn				= 1822,
};


int32	GetChance(int32 x, int32 y, int32 iWhat);
int32	SumWeights(const int32* piWeight, size uiStride, size uiCount);
int32	SumWeights(const int32* paiWeights, size uiCount);
size	PickWeighted(const int32* piWeight, size uiStride, size uiCount, int32 iChance);
size	PickWeighted(const int32* paiWeights, size uiCount, int32 iChance);


#endif // __CITY_CHANCE_H__

