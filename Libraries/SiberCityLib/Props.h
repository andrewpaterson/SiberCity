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
#ifndef __PROPS_H__
#define __PROPS_H__
#include "BaseLib/Int32Vec3.h"
#include "FinePattern.h"
#include "VehicleColours.h"


#define PROP_LEVELS		3		//As high as a lamp post.
#define PROP_FOOT		2		//The height of the ground's top, or a floor's or a roof's, in fine cells: what a prop stands on.
#define PROP_SIGNS		16		//Shops' signs: all one shape, each with its own picture.
#define PROP_BLADE_SIGNS	4
#define PROP_TALL_SIGNS		3
#define VEHICLE_KINDS		4		//That stand parked, and so are props.
#define SCREEN_SHOWS		6		//The pictures a big screen shows in turn.


//What stands in the city and is no part of it.  The numbers are the city's file's: a new one goes before the signs only
//with a new version of it.
enum EProp
{
	PR_LampPost,
	PR_TrafficLight,
	PR_Bin,
	PR_Hydrant,
	PR_ParkingMeter,
	PR_PublicTerminal,
	PR_StreetBench,
	PR_AlleyRubbish,
	PR_SteamVent,

	PR_Tree,
	PR_ParkBench,
	PR_CarNose,			//A vehicle is two, end to end: its nose and then its tail.
	PR_CarTail,
	PR_SaloonNose,
	PR_SaloonTail,
	PR_VanNose,
	PR_VanTail,
	PR_TruckNose,
	PR_TruckTail,
	PR_Rubbish,
	PR_OilDrum,

	PR_AirConditioner,
	PR_RoofVent,
	PR_Antenna,
	PR_Dish,
	PR_Billboard,

	PR_TerminalDesk,
	PR_Desk,
	PR_SwivelChair,
	PR_Mug,				//Smaller than a fine cell: it has only a picture.
	PR_Mainframe,
	PR_TapeDrive,
	PR_Shelf,
	PR_Bunk,
	PR_Machine,
	PR_IndoorBench,
	PR_Crates,

	PR_Balcony,			//The first that's hung on a wall.
	PR_BalconyPlants,
	PR_BalconyWashing,
	PR_BalconyCooler,
	PR_Gallery,			//One in each game cell along a wall.
	PR_GalleryCorner,
	PR_FireEscape,		//A storey of it, that another goes on.
	PR_WallCooler,
	PR_AwningStriped,
	PR_AwningCanvas,
	PR_AwningSteel,
	PR_WallDuct,
	PR_WallCables,
	PR_LoadingDock,
	PR_BladeSign,		//The first of PROP_BLADE_SIGNS.
	PR_TallSign = PR_BladeSign + PROP_BLADE_SIGNS,
	PR_BigScreen = PR_TallSign + PROP_TALL_SIGNS,	//Left half and then right, of each of SCREEN_SHOWS.

	PR_Walkway = PR_BigScreen + 2 * SCREEN_SHOWS,	//Its length of a game cell, as are the next two.
	PR_CoveredBridge,
	PR_CablesAcross,
	PR_Chimney,			//One goes on another.
	PR_Tank,

	PR_Boxed,			//The first that's made of the boxes in PropBoxes.cpp, some on more than one game cell.
	PR_WaterTank = PR_Boxed,
	PR_BigCooler = PR_WaterTank + 4,
	PR_ComputerCabinet = PR_BigCooler + 4,
	PR_Skylight,
	PR_RoofNeon,
	PR_RoofNeonCyan = PR_RoofNeon + 2,
	PR_BigBillboard = PR_RoofNeonCyan + 2,
	PR_MeshDish = PR_BigBillboard + 2,
	PR_BarScanner,
	PR_CradleDish,
	PR_RadarDome = PR_CradleDish + 4,
	PR_WhipAerials = PR_RadarDome + 4,
	PR_CombAerial,
	PR_LatticeMast,
	PR_MastTop,
	PR_DrumRelay,
	PR_DipoleRing,
	PR_HomeAerials,
	PR_RoofHut,
	PR_RoofPipes,
	PR_RoofDuct,
	PR_RoofCoolerRow,
	PR_FoodStall,
	PR_VendingMachine = PR_FoodStall + 2,
	PR_PhoneBooth,
	PR_JunctionBox,
	PR_BagPile,
	PR_RoadBarrier,
	PR_CableTrench,
	PR_BusShelter,
	PR_Newsstand = PR_BusShelter + 2,
	PR_NoodleBar,
	PR_TaxiPost = PR_NoodleBar + 2,
	PR_LampsAcross,
	PR_Skip,
	PR_CrateStack,
	PR_Pallets,
	PR_Bicycles,
	PR_TarpShelter,
	PR_TyreStack,
	PR_EngineHoist,
	PR_WeldingBench,
	PR_MarketTable,
	PR_MarketElectronics,
	PR_ScrapClimber,
	PR_BasketballHoop = PR_ScrapClimber + 4,
	PR_WashingLine,
	PR_Shrine,
	PR_GuardBooth,
	PR_Bollards,
	PR_CameraPole,
	PR_Loudspeakers,
	PR_CashMachine,
	PR_ExchangeCabinet,
	PR_Substation,
	PR_Weeds = PR_Substation + 4,
	PR_TallWeeds,
	PR_WirePole,
	PR_WirePoleFirst,
	PR_WirePoleLast,
	PR_StreetWires,
	PR_WireFence = PR_StreetWires + 6,
	PR_WireFenceCorner,
	PR_WireFenceGate,
	PR_FishStall,
	PR_PartsStall = PR_FishStall + 2,
	PR_TeaCart = PR_PartsStall + 2,
	PR_DumplingBar,
	PR_StepsTwo = PR_DumplingBar + 2,
	PR_StepsFour,
	PR_StepsSix,
	PR_StepsEight,
	PR_BargeBow,
	PR_BargeHold = PR_BargeBow + 4,
	PR_BargeScrap = PR_BargeHold + 4,
	PR_BargeStern = PR_BargeScrap + 4,
	PR_DockCrane = PR_BargeStern + 4,
	PR_RustContainer = PR_DockCrane + 6,
	PR_TealContainer = PR_RustContainer + 3,
	PR_Shack = PR_TealContainer + 3,
	PR_PlatformSign = PR_Shack + 4,
	PR_Mattress,
	PR_SingleBed,
	PR_DoubleBed,
	PR_BigBed,
	PR_Cot,
	PR_BunkBed,
	PR_SleepingPods,
	PR_KitchenStool,
	PR_KitchenChair,
	PR_SteelChair,
	PR_Armchair,
	PR_Sofa,
	PR_SunkenSofa,
	PR_Lounger,
	PR_LowTable,
	PR_KitchenTable,
	PR_DiningTable,
	PR_LongTable,
	PR_CrateTable = PR_LongTable + 2,
	PR_StudyDesk,
	PR_HomeTerminal,
	PR_DressingTable,
	PR_Wardrobe,
	PR_Bookshelf,
	PR_Sideboard,
	PR_Lockers,
	PR_ShoeRack,
	PR_CoatHooks,
	PR_Cupboard,
	PR_KeyBoard,
	PR_MovingBoxes,
	PR_Bottles,
	PR_Toilet,
	PR_WashBasin,
	PR_Shower,
	PR_Bath,
	PR_WashingMachine,
	PR_WaterHeater,
	PR_WaterDrum,
	PR_RowOfBasins,
	PR_KitchenSink,
	PR_Cooker,
	PR_KitchenCounter,
	PR_Kitchenette,
	PR_HotPlate,
	PR_Fridge,
	PR_SmallFridge,
	PR_KitchenIsland,
	PR_Television,
	PR_TelevisionCrate,
	PR_BigTelevision,
	PR_HiFi,
	PR_Radio,
	PR_TelephoneTable,
	PR_WallTelephone,
	PR_WallOfScreens,
	PR_CaretakerMonitors,
	PR_StandingFan,
	PR_FloorLamp,
	PR_BareBulb,
	PR_PotPlant,
	PR_BigPlant,
	PR_DrinksBar,
	PR_FrontDesk,
	PR_NoticeBoard,
	PR_Letterboxes,
	PR_FireHose,
	PR_ClothesRack,
	PR_Boiler,
	PR_Generator,
	PR_Workbench,
	PR_GasBottle,
	PR_StreetBins,
	PR_OfficeDesk,
	PR_TypingDesk,
	PR_ScreenedDesk,
	PR_PoolTerminal,
	PR_SupervisorConsole,
	PR_ManagerDesk,
	PR_HighBackedChair,
	PR_SecretaryDesk,
	PR_LeftDesk,
	PR_FilingCabinets,
	PR_CardIndex,
	PR_Safe,
	PR_CoatStand,
	PR_RollingShelves,
	PR_ArchiveBoxes,
	PR_Pigeonholes,
	PR_TapeRack,
	PR_DiskDrives,
	PR_LinePrinter,
	PR_CardReader,
	PR_OperatorsConsole,
	PR_Teletype,
	PR_PaperBoxes,
	PR_Chiller,
	PR_FireGas,
	PR_LiftedFloor,
	PR_SwitchRack,
	PR_CableFrame,
	PR_TestDesk,
	PR_Switchboard,
	PR_Photocopier,
	PR_WaterCooler,
	PR_WallClock,
	PR_TimeClock,
	PR_BoardTable,
	PR_MeetingTable = PR_BoardTable + 2,
	PR_OverheadProjector,
	PR_ProjectionScreen,
	PR_DrinksCabinet,
	PR_Turnstiles,
	PR_FloorBoard,
	PR_GuardDesk,
	PR_SortingTable,
	PR_PostTrolley,
	PR_TubeStation,
	PR_MicroficheReader,
	PR_ServingCounter,
	PR_TrayRack,
	PR_EmploymentCounter,
	PR_JobBoard,
	PR_QueueRail,
	PR_FireDrum,
	PR_TappedCables,
	PR_NoodleCounter,
	PR_WokRange,
	PR_StockPots,
	PR_MenuBoard,
	PR_DrinksFridge,
	PR_BarStool,
	PR_BarCounter,
	PR_BottleShelves,
	PR_BoothBench,
	PR_BoothTable,
	PR_Jukebox,
	PR_PoolTable,
	PR_CardTable = PR_PoolTable + 2,
	PR_GoodsShelves,
	PR_TillCounter,
	PR_ColdCabinet,
	PR_MagazineRack,
	PR_StockCrates,
	PR_GlassCase,
	PR_BarredCounter,
	PR_ShelfOfSets,
	PR_HallStall,
	PR_HallPartsStall,
	PR_RepairBench,
	PR_PartsDrawers,
	PR_StackedSets,
	PR_CoinWashers,
	PR_CoinDryers,
	PR_FoldingTable,
	PR_SoapMachine,
	PR_WaitingBench,
	PR_BathPool,
	PR_SaunaCabin = PR_BathPool + 2,
	PR_ShowerRow,
	PR_BarberChair,
	PR_BarberMirror,
	PR_GameCabinet,
	PR_Pinball,
	PR_TableGame,
	PR_ChangeMachine,
	PR_DeckBooth,
	PR_SpeakerStack,
	PR_LightTower,
	PR_CoatCounter,
	PR_KaraokeScreen,
	PR_SongTable,
	PR_TreatmentCouch,
	PR_SurgicalChair,
	PR_ArmLamp,
	PR_InstrumentCabinet,
	PR_PatientMonitor,
	PR_MedicineDrawers,
	PR_PharmacyCounter,
	PR_Lathe,
	PR_DrillPress,
	PR_StampingPress,
	PR_Conveyor,
	PR_AssemblyBench,
	PR_ControlCabinet,
	PR_RobotArm,
	PR_ToolBoard,
	PR_PartsBins,
	PR_Furnace,
	PR_WeldingScreen,
	PR_Forklift,
	PR_PalletRack,
	PR_WrappedPallet,
	PR_FloorScales,
	PR_SteelDrums,
	PR_DispatchDesk,
	PR_VehicleLift,
	PR_FuelPump = PR_VehicleLift + 2,
	PR_AirCompressor,
	PR_ChargeDesk,
	PR_RadioConsole,
	PR_CellBunk,
	PR_SteelToilet,
	PR_EvidenceCage,
	PR_RiotRack,
	PR_InterviewTable,
	PR_WantedScreen,
	PR_HospitalBed,
	PR_DripStand,
	PR_WardScreen,
	PR_NursesStation,
	PR_OperatingTable,
	PR_BodyScanner,
	PR_LinenTrolley,
	PR_SchoolDesk,
	PR_LessonScreen,
	PR_TeachersConsole,
	PR_PlayBlocks,
	PR_ClimbingFrame,
	PR_Altar,
	PR_CandleRack,
	PR_OfferingBox,
	PR_KneelingBench,
	PR_Transformer,
	PR_Switchgear,
	PR_ControlDesk,
	PR_Turbine,
	PR_WaterPump = PR_Turbine + 2,
	PR_ValvePipes,
	PR_SettlingTank,
	PR_Posters,
	PR_PostersTorn,
	PR_GraffitiOne,
	PR_GraffitiTwo,
	PR_AwningRound,
	PR_AwningLit,
	PR_AwningSlats,
	PR_WallRiser,
	PR_WallLouvres,
	PR_WallMachine,
	PR_WallLamp,
	PR_WallCradle,

	PR_OtherColours,	//The vehicles again, in each of their colours but the first: the four of a colour together.

	PR_PoliceCarNose = PR_OtherColours + VEHICLE_KINDS * 2 * (VEHICLE_COLOURS - 1),	//The city's own vehicles, in one colour each.
	PR_PoliceCarTail,
	PR_AmbulanceNose,
	PR_AmbulanceTail,
	PR_RubbishTruckNose,
	PR_RubbishTruckTail,

	PR_Sign,			//The first of PROP_SIGNS.

	PR_Max = PR_Sign + PROP_SIGNS,
};


//A prop's fine cells.  They're where it usually is in a game cell that it's by the north side of, but with its lowest at
//the bottom: its home.  Turned, it's by the side it was turned to.  A prop is placed by the north west corner of the
//cells it stands on.
struct SPropShape
{
	char			szName[24];				//Its picture's file's.
	int32			iLevels;
	int32			iHeight;				//In fine cells.
	int32			iHomeHeight;			//How high its lowest cell usually is.
	SInt32Vec2		asHomes[PATTERN_TURNS];	//Its corner in the game cell, in each turn.
	SInt32Vec2		asSizes[PATTERN_TURNS];	//How many fine cells it's across and deep.
	SFinePattern	asCells[PROP_LEVELS];
};


class CPropTable
{
protected:
	CArrayTemplate<SPropShape>	masShapes;		//By EProp.

public:
	void				Init(void);
	void				Kill(void);

	const SPropShape*	Get(uint16 uiProp);
	size				NumProps(void) const;
	uint16				GetKind(uint16 uiProp, uint8 uiTurn, int32 x, int32 y, int32 z);
	bool				Find(const char* szName, uint16* puiProp);

protected:
	void				Add(uint16 uiProp);
};


bool	IsVehicle(uint16 uiProp);
bool	IsHung(uint16 uiProp);
bool	IsWire(uint16 uiProp);		//Of a street's, high over whatever's under them.
uint16	GetOtherHalf(uint16 uiVehicle);
uint16	GetVehicleProp(uint8 uiKind, uint8 uiColour);
uint8	GetVehicleKind(uint16 uiVehicle);
uint8	GetVehicleColour(uint16 uiVehicle);
bool	IsTail(uint16 uiVehicle);
void	MakePropCells(uint16 uiProp, SFinePattern* pasLevels);


#endif // __PROPS_H__

