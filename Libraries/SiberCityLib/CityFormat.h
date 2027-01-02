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
#ifndef __CITY_FORMAT_H__
#define __CITY_FORMAT_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/DataOnDisk.h"


//The city as the machine that runs it holds it, and as its file has it: plain structs with nothing in them but whole
//numbers of 8, 16 and 32 bits, the low byte first, so both sides compile this one header and a block read from the file
//is used as it is.  Nothing here allocates, and nothing here is one machine's alone.


#define PATTERN_SHIFT		3
#define PATTERN_SIZE		8		//Fine cells a side.
#define PATTERN_TURNS		4


#define REGION_SHIFT		4
#define REGION_SIZE			16		//Game cells a side.
#define REGION_COLUMNS		256


#define CLASS_BLOCK_BYTES	256


#define CITY_NONE			0xffff	//No road, lot, block, district, node or edge.


//What a game cell's ground is.  The three roads are in order of size, the largest first.
enum ECityGround
{
	CG_Arterial,
	CG_Street,
	CG_Alley,
	CG_Pavement,
	CG_Lot,

	CG_Max,
};


//North is towards y 0 and west towards x 0.  In the order a quarter turn takes one to the next.
enum ECitySide
{
	CS_North,
	CS_East,
	CS_South,
	CS_West,

	CS_Max,
};


enum ECityDistrict
{
	CD_DenseCommerce,	//Offices, hotels and big stores.
	CD_LightCommerce,	//Rows of shops, markets and bars.
	CD_DenseHousing,	//Blocks of flats.
	CD_LightHousing,	//Small houses and low flats.
	CD_LightIndustry,	//Workshops, warehouses, garages and loading yards.
	CD_Industry,		//Factories, power and machine halls.
	CD_Slum,			//Homes put up out of steel plates, containers and old capsules, on alleys.  It's cut off a block of another kind.

	CD_Max,
};


enum ELotUse
{
	LU_Vacant,
	LU_Park,
	LU_CarPark,
	LU_Offices,
	LU_DataHall,	//A computer bureau: mainframes that the city's terminals share.
	LU_Hotel,
	LU_Shops,
	LU_Apartments,
	LU_School,
	LU_Clinic,
	LU_Police,
	LU_Factory,
	LU_Warehouse,
	LU_PowerStation,
	LU_Yard,		//Shared by the buildings round it, and walked through.
	LU_Stack,		//Homes on homes, that whoever lives in them put up.
	LU_Prison,
	LU_Canal,		//Water.  This and the rest are a line's.
	LU_Arch,		//Under the railway.
	LU_Undercroft,	//Under the motorway.
	LU_Slip,		//A slip road, from a street up to the motorway.

	LU_Max,
};


//What goes right across the city, over or under its streets.
enum ELineKind
{
	LK_None,

	LK_Canal,
	LK_Railway,		//On a viaduct.
	LK_Motorway,	//On piers, higher still.

	LK_Max,
};


//What a room is for.
enum ERoomKind
{
	RK_None,			//Not a room: a floor that hasn't been divided.
	RK_Corridor,		//Everybody's, as are the next two.
	RK_Lobby,			//Between the street and the stair.
	RK_Core,			//The stair and the lift themselves.

	RK_Hall,			//A home's own.
	RK_Living,
	RK_Kitchen,
	RK_Bedroom,
	RK_Bathroom,
	RK_Studio,			//All of a home but its bathroom.
	RK_OpenPlan,
	RK_Shack,			//All of one.
	RK_SharedKitchen,	//Flatmates', that their bedrooms are off.

	RK_Pods,			//Sleeping pods, two high.
	RK_Bunks,
	RK_Common,			//A dormitory's or a capsule hotel's.
	RK_Washroom,
	RK_Store,
	RK_Bins,
	RK_Boiler,

	RK_Reception,		//An office building's way in from the street, with the guard's desk.
	RK_Toilets,
	RK_Canteen,
	RK_Employment,		//Where those without work go to be given some.
	RK_PostRoom,		//A firm's own, as are the rest.
	RK_Archive,
	RK_Office,			//A desk or two behind a door.
	RK_OpenOffice,
	RK_Meeting,
	RK_Terminals,		//A pool of them, and
	RK_Supervisor,		//the glass box it's watched from.
	RK_Secretary,		//In front of the manager's.
	RK_Manager,
	RK_Boardroom,
	RK_Machines,		//Mainframes.
	RK_Tapes,
	RK_Printers,
	RK_Operators,
	RK_Exchange,		//The telephones'.
	RK_Agency,			//All of a firm of one or two people.
	RK_Squat,			//An office floor that's been left and is lived on.

	RK_Passage,			//An arcade's, with shops along it.
	RK_NoodleBar,		//What a shop's customers come into, which says what it is, and what's behind.
	RK_Galley,			//A noodle bar's kitchen.
	RK_Bar,
	RK_CardRoom,		//Behind a bar.
	RK_CornerShop,
	RK_Stockroom,		//Any shop's.
	RK_PawnShop,
	RK_RepairShop,
	RK_Laundrette,
	RK_Changing,		//A bathhouse's, with its counter and lockers, and
	RK_Baths,			//its pools and showers.
	RK_Barber,
	RK_Games,			//Cabinets that take coins.
	RK_Club,
	RK_Karaoke,			//Its counter, and
	RK_Booth,			//the rooms behind that are sung in.
	RK_Clinic,			//Where those waiting sit, and
	RK_Surgery,			//where they're seen to.
	RK_Pharmacy,
	RK_Bank,			//Its tellers and those they serve, and
	RK_Vault,			//where what they pay in goes.
	RK_Showroom,		//A car dealer's.
	RK_ScooterShop,		//Where they're sold and mended.
	RK_Market,			//A hall of stalls.
	RK_Supermarket,		//Food by the trolley.
	RK_ToyShop,

	RK_FactoryFloor,	//Lines of machines.
	RK_Assembly,		//Benches that things are put together at.
	RK_Foreman,			//Looks over either, and has the clock that's punched.
	RK_Workshop,
	RK_LockerRoom,
	RK_PartsStore,
	RK_Warehouse,		//Racks and pallets.
	RK_Dispatch,		//What goes out and comes in is written down in it.
	RK_Garage,			//A depot's, with its lifts and pumps.
	RK_ChargeRoom,		//A police station's front desk.
	RK_Cell,
	RK_Interview,
	RK_RadioRoom,
	RK_Evidence,
	RK_Ward,
	RK_Theatre,			//What's operated in.
	RK_Scanner,
	RK_Classroom,
	RK_Nursery,
	RK_Turbines,
	RK_Switchroom,
	RK_ControlRoom,
	RK_Pumps,
	RK_Shrine,
	RK_PlantRoom,		//At the head of a building's stair, where nobody has a job.
	RK_PrisonCell,		//For two, and for longer than RK_Cell is.
	RK_Visiting,

	RK_Max,
};


//What sort of home it is, the lowest rung of the ladder first, or what sort of firm.
enum EHomeKind
{
	HK_None,
	HK_Squat,
	HK_Shack,
	HK_Pods,
	HK_Dormitory,
	HK_Studio,
	HK_HotelRoom,
	HK_Caretaker,
	HK_SharedFlat,
	HK_OverShop,
	HK_FamilyFlat,
	HK_House,
	HK_OpenPlan,
	HK_Penthouse,

	HK_Firm,			//The first that nobody lives in.
	HK_Bureau,			//A computer bureau.
	HK_Exchange,
	HK_Agency,
	HK_Shop,			//Of any kind: its first room says which.
	HK_Factory,			//The first of the works and the city's own.
	HK_Workshop,
	HK_Warehouse,
	HK_Depot,
	HK_Police,
	HK_Hospital,
	HK_School,
	HK_Station,			//Of power or water.
	HK_Shrine,
	HK_Prison,

	HK_Max,
};


#define SLOPE_FLAT			0
#define SLOPE_NORTH_WEST	0x01	//The corners raised one step above the column's base, a step being a fine cell.
#define SLOPE_NORTH_EAST	0x02
#define SLOPE_SOUTH_EAST	0x04
#define SLOPE_SOUTH_WEST	0x08
#define SLOPES				16
#define LEAN_DOWN			0x10	//With a slope: a pattern that leans by itself, over one that doesn't, down to which its bottom goes on,
#define LEAN_OVER			0x20	//or over air or another that leans.
#define GROUND_RISE_PARTS	16			//Of a fine cell, that GetGroundRise is in.
#define SLOPE_MASK			0x0f
#define GROUND_LEVELS_MOST	18		//Of a column's levels, under the ground: eight storeys, and one for what they stand on.
#define HIGHEST_STOREYS		20		//The most that any building has.
#define DEEPEST_STOREYS		8		//And the most of them under the ground.


#define RUN_TURN_MASK		0x03
#define RUN_LOOK_SHIFT		2


//The same pattern, in the same turn, for some levels of a column.
struct SCityRun
{
	uint16		uiPattern;
	uint8		uiTurn;			//And up RUN_LOOK_SHIFT the look of the building it's of, which a board needn't know of.
	uint8		uiLevels;
};
DATA_OF_FIXED_WIDTH(SCityRun, 4);


//What stands on one square of ground: its runs, from the ground up, are from uiFirstRun to the next column's.  Above the
//last of them is air.
struct SCityColumn
{
	uint16		uiFirstRun;
	uint16		uiBase;			//How high the bottom of its first level is, in fine cells: its ground, but for a foundation.
	uint8		uiSlope;		//SLOPE_... flags.
	uint8		uiUnder;		//How many of its levels are under the ground: its foundation's (GetGroundLevel).
};
DATA_OF_FIXED_WIDTH(SCityColumn, 6);


//A region is a block of the game grid that is read and held as one: these columns, x first, with one more after them
//that says only where the runs end, and then the runs.
struct SCityRegionColumns
{
	SCityColumn	asColumns[REGION_COLUMNS + 1];
};
DATA_OF_FIXED_WIDTH(SCityRegionColumns, 1542);


//What's in the ground under every column, as it was before the city: how thick each of its layers is at every GROUND_SAMPLE_SIZE game
//cells each way, from the land down, in the same order as the city's table of them.  Between those it's worked out (CGroundLayers).
#define GROUND_SAMPLE_SHIFT	3
#define GROUND_SAMPLE_SIZE	8		//Game cells.
#define GROUND_LAYERS_MOST	8		//In the table.

struct SCityGround
{
	uint16		uiLand;			//How high the land was, in fine cells as a column's base is, and
	uint16		uiWater;		//how high the water stands in it.
	uint8		auiThick[GROUND_LAYERS_MOST];	//Fine cells.
};
DATA_OF_FIXED_WIDTH(SCityGround, 12);


//The last is as deep as there's any ground, whatever its thickness says.
struct SCityGroundLayer
{
	uint16		uiKind;			//EFineKind.
	uint8		uiRough;		//How many fine cells its thickness is more by, here and there.
	uint8		uiFlags;		//GROUND_LAYER_...
};
DATA_OF_FIXED_WIDTH(SCityGroundLayer, 4);


#define GROUND_LAYER_SKIN	0x01	//Only right under ground that's open, however much was dug away or filled in there.


//Something that stands on a column and is no part of its patterns.  A region's are in the order of their columns, those
//of one column from its lowest level up, and those of one level as they're to be drawn, from the back to the front.
struct SCityProp
{
	uint16		uiProp;
	uint8		uiColumn;		//x + y * REGION_SIZE in the region.
	uint8		uiPlace;		//Where in the game cell the north west of what it stands on is, and its turn: PROP_PLACE_...
	uint8		uiLevel;		//Of the column, or as if it had more where it hangs over it, and
	uint8		uiHeight;		//how many fine cells up in it, and which way the rest of it is: PROP_HEIGHT_...
	uint8		uiState;		//The simulation's: PROP_GONE and PROP_BROKEN, or 0.
	uint8		uiPad;
};
DATA_OF_FIXED_WIDTH(SCityProp, 8);


#define PROP_GONE			0x01	//It isn't there for now, as it's nobody's.
#define PROP_BROKEN			0x02	//It looks as GetBrokenProp or GetSmashedProp says, until it's mended, or a bin as GetFullProp does, until it's emptied.
#define PROP_KEPT			0x04	//While the city's made: what stands there keeps a place for whoever's called to help (PARKING_FOR_HELP),
#define PROP_SCOOTERS		0x08	//or two for scooters, one behind the other.

#define PROP_PLACE_MASK		0x07
#define PROP_PLACE_Y_SHIFT	3
#define PROP_TURN_SHIFT		6
#define PROP_HEIGHT_MASK	0x0f
#define PROP_HEIGHT_LINKED	0x10	//It's one of two that are one thing, as a car is.  The other is in the next game cell,
#define PROP_LINK_SHIFT		5		//on this side, an ECitySide.


//Where a vehicle can stand: at a kerb, on the pavement if it's a scooter, in a car park, under the motorway or where the city keeps its own.  Among the props
//there's one there that's always PROP_GONE, so that nothing's put there and nobody walks through whatever stands there.
struct SParkingPlace
{
	uint16		uiX;			//The game cell that a vehicle's nose is in, or all of a scooter,
	uint16		uiY;
	uint8		uiLevel;		//and which level of that column's it stands on.
	uint8		uiFacing;		//ECitySide.
	int8		iAside;			//How many fine cells further east or south it is than that, across the way it points.
	uint8		uiKeptFor;		//The EVehicleKind that only stands there, PARKING_FOR_ANY, or another of those after it.
};
DATA_OF_FIXED_WIDTH(SParkingPlace, 8);


#define PARKING_FOR_ANY		0xff
#define PARKING_FOR_SALE	0xfe	//Only for what a car dealer has for sale,
#define PARKING_FOR_OLD		0xfd	//or one that sells cars which have been driven for years.
#define PARKING_FOR_SCOOTERS	0xfa	//Only for what a scooter shop has for sale, on the pavement.
#define PARKING_FOR_CALLS	0xf9	//A scooter's, by a school or shops, for whoever comes there: nobody keeps theirs in it at home.
#define PARKING_OUTSIDE		0xf8	//Where a road goes out of the city: what's in it is somewhere beyond that, and isn't seen.
#define PARKING_FOR_HELP	0xfc	//At the kerb, for ambulances and the police's cars to stop.
#define PARKING_IN_ROAD		0xfb	//In a lane, where nobody parks: an ambulance, a rubbish truck, or a van or a truck that brings something stops there for a while.


//A pattern's fine cells as their classes, two to a byte: x first, the even one in the low half, then y, then z.
struct SClassBlock
{
	uint8		auiClasses[CLASS_BLOCK_BYTES];
};
DATA_OF_FIXED_WIDTH(SClassBlock, 256);


//The file: a header, its sections in this struct's order, and then what's in them, each from a multiple of four bytes.
//A program that doesn't know a section passes over it.
#define CITY_FILE_MAGIC				0x59544353ul	//"SCTY"
#define CITY_FILE_VERSION			84
#define CITY_LEVELS_OVER			16		//How many levels over the city's highest column a prop may be: a chimney's on a roof, and what hangs over lower ground is higher in its column than its building.
#define CITY_SECTOR_SHIFT			9				//What's read or written by itself starts on one of the card's sectors.
#define CITY_SECTOR_BYTES			512

#define CITY_SECTION_PATTERNS		1	//SCityPattern, by the numbers the runs have.
#define CITY_SECTION_CLASS_BLOCKS	2	//SClassBlock.
#define CITY_SECTION_REGION_INDEX	5	//SCityRegionEntry, by x + y * the header's uiRegionsAcross.
#define CITY_SECTION_REGIONS		6	//Sectors: each region's SCityRegionColumns and then its runs.
#define CITY_SECTION_LOTS			7	//SCityLot.  This and the rest from a sector's start, for a simulation to write in.
#define CITY_SECTION_REGION_LOTS	8	//A uint16 for each region, and one more: where its lots start in the next section.
#define CITY_SECTION_LOT_NUMBERS	9	//uint16: the lots that any of each region is on.
#define CITY_SECTION_NODES			10	//SCityNode.
#define CITY_SECTION_EDGES			11	//SCityEdge.
#define CITY_SECTION_LAYERS			12	//Sectors: each layer's bytes, GetLayerSectors of them.
#define CITY_SECTION_PROP_KINDS		13	//SCityPropKind, by the numbers the props have.
#define CITY_SECTION_PROP_INDEX		15	//SCityRegionEntry, as the regions': its uiRuns are how many props.
#define CITY_SECTION_PROPS			16	//Sectors: each region's SCityProp, apart from the region for one to change without the other.
#define CITY_SECTION_LINES			17	//SCityLine.
#define CITY_SECTION_STATIONS		18	//SCityStation.
#define CITY_SECTION_ROOMS			19	//SCityRoom.
#define CITY_SECTION_HOMES			20	//SCityHome.

//The people (CityPeopleFormat.h).  In a city that nobody lives in yet these have nothing in them, but for a
//row for every lot in CITY_SECTION_LOT_HOMES and for every region in CITY_SECTION_ITEM_INDEX.
#define CITY_SECTION_TIME			21	//SCityTime: when all this is.
#define CITY_SECTION_LOT_HOMES		22	//SCityLotHomes, by lot.
#define CITY_SECTION_DWELLINGS		23	//SCityDwelling, a lot's together.
#define CITY_SECTION_HOUSEHOLDS		24	//SCityHousehold.
#define CITY_SECTION_PEOPLE			25	//SCityPerson, a household's together.
#define CITY_SECTION_TIES			26	//SCityTies, by person.
#define CITY_SECTION_POSTS			27	//SCityPost.
#define CITY_SECTION_HOLDERS		28	//SItemHolder.
#define CITY_SECTION_ITEM_INDEX		29	//SCityRegionEntry, as the props': its uiRuns are how many items.
#define CITY_SECTION_ITEMS			30	//Sectors: each region's SItem.

#define CITY_SECTION_BUS_STOPS		31	//SCityBusStop.
#define CITY_SECTION_BUS_LINES		32	//SCityBusLine, there and back.
#define CITY_SECTION_BUS_WAYS		33	//uint16: each line's nodes, and then the stops it calls at.

#define CITY_SECTION_VEHICLES		34	//SOwnedVehicle.
#define CITY_SECTION_CODES			35	//uint16, by SCityHome: what opens its door, 0 if that has no lock, and DOOR_STRONG added if it's a strong one.
#define CITY_SECTION_TOLD			36	//SToldCode.
#define CITY_SECTION_POCKETS		37	//uint16, by person: the cash that they've on them.
#define CITY_SECTION_PARKING		38	//SParkingPlace.
#define CITY_SECTION_OWNERS			39	//SOwner, by SCityHome, then by lot, and then the stalls'.
#define CITY_SECTION_CORPORATIONS	40	//SCorporation.
#define CITY_SECTION_PLACE_BOOKS	41	//SPlaceBook, by area from the first that isn't a dwelling, as an SPost's workplace is.
#define CITY_SECTION_BOOKS			42	//SCorporationBook, one to each SCorporation.
#define CITY_SECTION_PURSE			43	//SCityPurse, of which there's one.

#define CITY_SECTION_GROUND_LAYERS	44	//SCityGroundLayer, the top one first.  None if the city has no ground but earth.
#define CITY_SECTION_GROUND			45	//SCityGround, x first: one more each way than GROUND_SAMPLE_SIZE goes into the city.


struct SCitySection
{
	uint16		uiSection;		//CITY_SECTION_...
	uint16		uiItemBytes;
	uint32		uiItems;
	uint32		uiOffset;		//From the file's start.
};
DATA_OF_FIXED_WIDTH(SCitySection, 12);


struct SCityHeader
{
	uint32		uiMagic;
	uint16		uiVersion;
	uint16		uiSections;
	uint32		uiSeed;
	uint32		uiFileBytes;
	uint16		uiWidth;			//In game cells.
	uint16		uiDepth;
	uint16		uiRegionsAcross;
	uint16		uiRegionsDown;
	uint8		uiLevels;			//The highest column's.
	uint8		uiPad;
	uint16		uiLargestRegion;	//The bytes of the longest region, so a place for any of them can be set aside.
	uint16		uiMostProps;		//In a region.
	uint16		uiMostItems;		//The same.
};
DATA_OF_FIXED_WIDTH(SCityHeader, 32);


#define CITY_CLASS_BLOCK_NONE		0xffff


struct SCityPattern
{
	uint16		uiClassBlock;	//CITY_CLASS_BLOCK_NONE if all its fine cells are of uiOnlyClass.
	uint8		uiOnlyClass;
	uint8		uiLean;			//SLOPE_FLAT for nearly all.  Any other is what its picture's found by, and not its column's slope.
};
DATA_OF_FIXED_WIDTH(SCityPattern, 4);


#define PROP_CLASS_BLOCKS			3		//As many levels as the highest prop has: a lamp post.
#define PROP_SIZE_DEEP_SHIFT		4


//What a prop is.  Its fine cells are given not turned, by the north side of a game cell with its lowest at the bottom, and
//its turn takes them to another side as a pattern's does.
struct SCityPropKind
{
	uint16		auiClassBlocks[PROP_CLASS_BLOCKS];	//Its levels', CITY_CLASS_BLOCK_NONE over the last.
	uint8		uiHeight;							//In fine cells.
	uint8		uiPad;
	uint8		auiHomes[4];						//By turn, where its corner is in the game cell its cells are given in, as uiPlace.
	uint8		auiSizes[4];						//By turn, how many fine cells it's across and deep: x | y << PROP_SIZE_DEEP_SHIFT.
};
DATA_OF_FIXED_WIDTH(SCityPropKind, 16);


struct SCityRegionEntry
{
	uint16		uiSector;		//From CITY_SECTION_REGIONS' start.
	uint16		uiRuns;
};
DATA_OF_FIXED_WIDTH(SCityRegionEntry, 4);


//What a simulation reads and writes.  All are as many bytes as go into a sector, so that one can be changed on the card
//by writing the sector it's in.  What the generator doesn't know is 0.

//A lot, and the building on it.
struct SCityLot
{
	uint16		uiX;			//Its north west game cell.
	uint16		uiY;
	uint8		uiWidth;
	uint8		uiDepth;
	uint8		uiUse;			//ELotUse.
	uint8		uiStoreys;		//0 where nothing is built.
	uint8		uiFront;		//ECitySide.
	uint8		uiPad;
	uint16		uiHeight;		//Its ground's, in fine cells.
	uint16		uiDistrict;
	uint16		uiDoorX;		//The pavement in front of its door.
	uint16		uiDoorY;
	uint16		uiEdge;			//The road that's on.
	uint16		uiAlong;		//Game cells from the edge's first node.
	uint16		uiHomes;		//How many people can live there, and work there.
	uint16		uiJobs;
	uint16		uiPeople;		//How many do: the simulation's, as is all after.
	uint16		uiWorkers;
	uint8		uiServices;		//CITY_SERVICE_... flags.
	uint8		uiCondition;
};
DATA_OF_FIXED_WIDTH(SCityLot, 32);


#define CITY_SERVICE_POWER			0x01
#define CITY_SERVICE_WATER			0x02
#define CITY_SERVICE_DATA			0x04


//Some of a storey with walls round it.  Which game cells it has is the storey's to say.
struct SCityRoom
{
	uint16		uiLot;
	uint16		uiHome;			//CITY_NONE if it's everybody's.
	uint16		uiX;			//The north west game cell of what it's within.
	uint16		uiY;
	uint8		uiWidth;
	uint8		uiDepth;
	uint8		uiStorey;
	uint8		uiKind;			//ERoomKind.
	uint16		uiCells;		//How many game cells it is.
	uint16		uiState;		//The simulation's.
};
DATA_OF_FIXED_WIDTH(SCityRoom, 16);


//Where someone lives, or some do who each have a bed there.
struct SCityHome
{
	uint16		uiLot;
	uint16		uiFirstRoom;	//Its rooms are together, with everybody's stairs among them if it has more storeys than one.
	uint8		uiRooms;
	uint8		uiKind;			//EHomeKind.
	uint8		uiBeds;			//How many it's for.
	uint8		uiStorey;		//Its lowest.
	uint16		uiPeople;		//How many live there: the simulation's, as is all after.
	uint16		uiState;
	uint16		auiPad[2];
};
DATA_OF_FIXED_WIDTH(SCityHome, 16);


#define CITY_NODE_WAY_OUT			0x01	//The road leaves the city here.


//Where roads meet.
struct SCityNode
{
	uint16		uiX;			//The middle of both roads.
	uint16		uiY;
	uint16		auiEdges[4];	//By ECitySide, CITY_NONE where no road goes that way.
	uint8		uiKinds;		//A bit for each ECityGround that's here.
	uint8		uiFlags;		//CITY_NODE_...
	uint16		uiState;		//The simulation's: its lights.
};
DATA_OF_FIXED_WIDTH(SCityNode, 16);


//A length of road from one node to another, southwards or eastwards.
struct SCityEdge
{
	uint16		uiFrom;
	uint16		uiTo;
	uint16		uiLength;		//In game cells.
	uint8		uiKind;			//ECityGround.
	uint8		uiSide;			//The way it goes from uiFrom: CS_South or CS_East.
	uint8		uiLanes;		//Each way.
	uint8		uiCondition;	//The simulation's, as is all after.
	uint16		auiTraffic[2];	//On it from uiFrom, and from uiTo.
	uint16		uiPad;
};
DATA_OF_FIXED_WIDTH(SCityEdge, 16);


//The canal, the railway or the motorway: straight, right across the city or as long as a leg of the canal.
struct SCityLine
{
	uint16		uiX;			//The north west game cell of its strip.
	uint16		uiY;
	uint16		uiWidth;
	uint16		uiDepth;
	uint8		uiKind;			//ELineKind.
	uint8		uiAlongX;
	uint16		uiHeight;		//Its water's, or that of what runs on it, in fine cells.
	uint16		auiTraffic[2];	//Eastwards or southwards, and back: the simulation's, as is all after.
	uint8		uiCondition;
	uint8		auiPad[15];
};
DATA_OF_FIXED_WIDTH(SCityLine, 32);


//Where trains stop.
struct SCityStation
{
	uint16		uiX;			//The north west game cell of its platforms and what's between them.
	uint16		uiY;
	uint8		uiWidth;
	uint8		uiDepth;
	uint16		uiLine;
	uint16		uiHeight;		//Its platforms', in fine cells.
	uint16		auiWaiting[2];	//How many are, on the north or west platform and on the other: the simulation's, as is all after.
	uint8		uiCondition;
	uint8		uiPad;
};
DATA_OF_FIXED_WIDTH(SCityStation, 16);


//Where buses stop: the pavement by their front doors.
struct SCityBusStop
{
	uint16		uiX;
	uint16		uiY;
	uint8		uiSide;			//ECitySide: the way they go.
	uint8		uiCondition;	//The simulation's, as is all after.
	uint16		uiWaiting;		//How many are.
};
DATA_OF_FIXED_WIDTH(SCityBusStop, 8);


//One way along a line of buses, from one way out of the city to another.  The way back is the next, or the one before if
//this one's number is odd.
struct SCityBusLine
{
	uint16		uiFirst;		//Of its nodes among the ways, that its stops come straight after.
	uint16		uiNodes;
	uint16		uiStops;
	uint16		uiPad;
};
DATA_OF_FIXED_WIDTH(SCityBusLine, 8);


//A layer has a byte for each square of game cells this many a side, x first.
#define LAYER_SHIFT					3
#define LAYER_CELLS					8

#define CITY_LAYER_POWER			0
#define CITY_LAYER_WATER			1
#define CITY_LAYER_DATA				2	//The lines to the computer bureaus.
#define CITY_LAYER_TRAFFIC			3
#define CITY_LAYER_POLLUTION		4
#define CITY_LAYER_CRIME			5
#define CITY_LAYER_LAND_VALUE		6
#define CITY_LAYER_POPULATION		7	//As many as there are homes and jobs for, or if people live in it, who really does.
#define CITY_LAYER_JOBS				8
#define CITY_LAYERS					9


const SCityRun*	FindCityRun(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn, uint8 uiLevel);
uint8			GetColumnLevels(const SCityColumn* pasColumns, const SCityRun* pasRuns, uint16 uiColumn);
uint16			FindColumnProp(const SCityProp* pasProps, uint16 uiProps, uint8 uiColumn);
uint16			GetCornerHeight(const SCityColumn* psColumn, uint8 uiCorner);
uint8			GetBlockClass(const SClassBlock* psBlock, uint8 x, uint8 y, uint8 z);
uint16			FindCityLot(const SCityLot* pasLots, const uint16* puiRegionLots, const uint16* puiLotNumbers, uint16 uiX, uint16 uiY);
uint16			GetLayerSectors(uint16 uiWidth, uint16 uiDepth);
uint8			GetGroundLevel(const SCityColumn* psColumn);
size			GetRegionBytes(size uiRuns);
uint8			GetGroundRise(uint8 uiSlope, uint8 uiHalfX, uint8 uiHalfY);
int32			GetWholeRise(int32 iRise);


#endif // __CITY_FORMAT_H__

