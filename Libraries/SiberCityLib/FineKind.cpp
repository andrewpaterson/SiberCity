/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "FineKind.h"


static const char* const	gaszFineClassNames[] =
{
	"air",
	"ground",
	"pavement",
	"road",
	"water",
	"wall",
	"glass",
	"door",
	"stair",
	"pole",
	"barrier",
	"machine",
	"display",
	"cable",
	"vehicle",
	"plant",
};


//In EFineKind's order.  The colours are of the city at dusk, taken from the art in Pictures/Concept: dark steel and concrete,
//and little that's bright but what's lit, which is cyan, violet or a small warm light.
const SFineKind	gasFineKinds[] =
{
	//Nothing.
	{FK_Air,							"air",								0,		0,		0,		FC_Air,			KIND_SEE_THROUGH, 0},

	//Ground and street.
	{FK_Earth,							"earth",							59,		52,		46,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Asphalt,						"asphalt",							72,		76,		78,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_WetAsphalt,						"wet asphalt",						38,		48,		58,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PaintedRoadLine,				"painted road line",				138,	134,	114,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_YellowRoadLine,					"yellow road line",					154,	122,	74,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CrossingStripe,					"crossing stripe",					134,	138,	130,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteKerb,					"concrete kerb",					111,	116,	114,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_DroppedKerb,					"dropped kerb",						102,	107,	105,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_Gutter,							"gutter",							30,		33,		38,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PavingSlab,						"paving slab",						90,	94,	92,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_TactilePaving,					"tactile paving",					138,	114,	80,		FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 2},
	{FK_Cobble,							"cobble",							52,		54,		54,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_DrainGrate,						"drain grate",						24,		26,		29,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ManholeCover,					"manhole cover",					44,		45,		45,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SteelRoadPlate,					"steel road plate",					76,	82,	86,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CableTrenchCover,				"cable trench cover",				70,	71,	72,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 0},
	{FK_TramRail,						"tram rail",						88,	94,	101,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Puddle,							"puddle",							47,		74,		86,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_OilStain,						"oil stain",						30,		33,		38,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Gravel,							"gravel",							76,	76,	72,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Grass,							"grass",							62,		74,	58,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Rubbish,						"rubbish",							58,	58,		53,		FC_Barrier,		KIND_SOLID, 0},
	{FK_NewspaperPile,					"newspaper pile",					100,	101,	94,	FC_Barrier,		KIND_SOLID, 0},
	{FK_CardboardBox,					"cardboard box",					125,	110,	93,		FC_Barrier,		KIND_SOLID, 0},
	{FK_BrokenGlass,					"broken glass",						88,	108,	111,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},

	//Walls and structure.
	{FK_Concrete,						"concrete",							122,	127,	125,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Brick,							"brick",							70,	50,		47,		FC_Wall,		KIND_SOLID, 0},
	{FK_DarkBrick,						"dark brick",						46,		34,		36,		FC_Wall,		KIND_SOLID, 0},
	{FK_CinderBlock,					"cinder block",						116,	118,	111,	FC_Wall,		KIND_SOLID, 0},
	{FK_CorrugatedSteel,				"corrugated steel",					104,	116,	122,	FC_Wall,		KIND_SOLID, 0},
	{FK_RustedCorrugatedSteel,			"rusted corrugated steel",			108,	106,		102,		FC_Wall,		KIND_SOLID, 0},
	{FK_RivetedPlate,					"riveted plate",					92,		104,		112,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_GlazedTile,						"glazed tile",						100,	120,	122,	FC_Wall,		KIND_SOLID, 0},
	{FK_Plaster,						"plaster",							125,	122,	112,	FC_Wall,		KIND_SOLID, 0},
	{FK_SteelGirder,					"steel girder",						72,	79,		84,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteColumn,					"concrete column",					128,	132,	125,	FC_Wall,		KIND_SOLID, 0},
	{FK_RetainingWall,					"retaining wall",					92,	96,	94,		FC_Wall,		KIND_SOLID, 0},
	{FK_RockFace,						"rock face",						76,		76,		76,		FC_Wall,		KIND_SOLID, 0},
	{FK_GlassPane,						"glass pane",						56,		84,	95,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_LitGlassPane,					"lit glass pane",					208,	164,	114,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_LIT, 0},
	{FK_WiredGlass,						"wired glass",						70,		98,	106,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_GlassBlock,						"glass block",						90,	133,	135,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_MirroredGlass,					"mirrored glass",					52,		80,		92,	FC_Glass,		KIND_SOLID, 0},
	{FK_WindowFrame,					"window frame",						42,		47,		51,		FC_Wall,		KIND_SOLID, 0},
	{FK_BoardedWindow,					"boarded window",					92,	84,		72,		FC_Wall,		KIND_SOLID, 0},
	{FK_Door,							"door",								90,	90,		86,		FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_SteelDoor,						"steel door",						76,		92,		96,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_RevolvingDoor,					"revolving door",					84,	79,	65,		FC_Door,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_Turnstile,						"turnstile",						101,	104,	112,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_RollerShutter,					"roller shutter",					111,	118,	116,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_GarageDoor,						"garage door",						100,	108,	110,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_SecurityGrille,					"security grille",					60,		66,		70,		FC_Wall,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_LiftDoor,						"lift door",						96,	102,	107,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_LiftCallPanel,					"lift call panel",					106,	97,	67,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_FloorSlab,						"floor slab",						86,	90,	89,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_FloorTile,						"floor tile",						98,	102,	100,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_WoodenFloor,					"wooden floor",						84,	80,		74,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Carpet,							"carpet",							70,		63,		76,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RaisedFloorTile,				"raised floor tile",				111,	116,	114,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RoofingFelt,					"roofing felt",						44,		49,		53,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RoofGravel,						"roof gravel",						68,		72,		74,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CopingStone,					"coping stone",						111,	116,	114,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_StairStep,						"stair step",						98,	102,	100,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Ramp,							"ramp",								77,	79,	79,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_EscalatorTread,					"escalator tread",					73,	78,	83,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_FireEscapeStep,					"fire escape step",					35,		38,		44,		FC_Stair,		KIND_SOLID | KIND_WALKABLE | KIND_SEE_THROUGH, 0},
	{FK_LadderRung,						"ladder rung",						48,		51,		58,		FC_Stair,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_Railing,						"railing",							72,		79,		84,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CatwalkGrating,					"catwalk grating",					43,		48,		53,		FC_Stair,		KIND_SOLID | KIND_WALKABLE | KIND_SEE_THROUGH, 0},

	//Street furniture.
	{FK_Pole,							"pole",								48,		54,		58,		FC_Pole,		KIND_SOLID, 0},
	{FK_LampPost,						"lamp post",						60,		68,		72,		FC_Pole,		KIND_SOLID, 0},
	{FK_StreetLamp,						"street lamp",						224,	188,	140,	FC_Pole,		KIND_SOLID | KIND_LIT, 0},
	{FK_TrafficLight,					"traffic light",					41,		46,		49,		FC_Pole,		KIND_SOLID | KIND_USED, 0},
	{FK_LitTrafficLight,				"lit traffic light",				200,	106,		96,		FC_Pole,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_TrafficStopSign,				"traffic stop sign",				91,	47,		48,		FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_StreetNameSign,					"street name sign",					42,		60,		82,	FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_Bollard,						"bollard",							36,		38,		41,		FC_Barrier,		KIND_SOLID, 0},
	{FK_Bench,							"bench",							84,	90,		90,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Bin,							"bin",								60,		72,		70,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BusShelter,						"bus shelter",						57,		67,	72,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_FireHydrant,					"fire hydrant",						96,	56,		53,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_PostBox,						"post box",							80,	41,		44,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ParkingMeter,					"parking meter",					70,	74,	79,	FC_Pole,		KIND_SOLID | KIND_USED, 0},
	{FK_BikeRack,						"bike rack",						78,	82,	88,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ChainLinkFence,					"chain-link fence",					94,	102,	106,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_BarbedWire,						"barbed wire",						63,	66,	71,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_ConcreteBarrier,				"concrete barrier",					98,	99,	98,	FC_Barrier,		KIND_SOLID, 0},

	//Computing.
	{FK_ComputerTerminalDisplay,		"computer terminal display",		132,		213,	176,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_AmberTerminalDisplay,			"amber terminal display",			223,	168,	104,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_Keyboard,						"keyboard",							128,	128,	122,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_TerminalStand,					"terminal stand",					85,	85,	81,	FC_Machine,		KIND_SOLID, 0},
	{FK_TeletypePrinter,				"teletype printer",					93,	92,	86,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_LinePrinter,					"line printer",						84,	90,	100,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_FanFoldPaperStack,				"fan-fold paper stack",				142,	151,	122,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PaperTapePunch,					"paper tape punch",					78,	79,	73,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PunchCardReader,				"punch card reader",				92,	99,	106,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardHopper,						"card hopper",						73,	78,	83,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSorter,						"card sorter",						83,	91,	98,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_MainframeCabinet,				"mainframe cabinet",				66,		94,		99,	FC_Machine,		KIND_SOLID, 0},
	{FK_FrontPanelWithToggleSwitches,	"front panel with toggle switches",	143,	100,		107,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReelToReelTapeDrive,			"reel-to-reel tape drive",			154,	156,	150,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_DiskPackDrive,					"disk pack drive",					80,	109,	110,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CoreMemoryFrame,				"core memory frame",				84,	69,	55,		FC_Machine,		KIND_SOLID, 0},
	{FK_CardCage,						"card cage",						60,	59,		57,		FC_Machine,		KIND_SOLID, 0},
	{FK_PatchPanel,						"patch panel",						48,		48,		48,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_WireWrapBackplane,				"wire-wrap backplane",				100,	74,	61,		FC_Machine,		KIND_SOLID, 0},
	{FK_RibbonCable,					"ribbon cable",						101,	104,	112,	FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CableTray,						"cable tray",						63,	67,	71,	FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_MachineRoomAirConditioner,		"machine room air conditioner",		140,	140,	130,	FC_Machine,		KIND_SOLID, 0},
	{FK_VentGrille,						"vent grille",						36,		40,		43,		FC_Wall,		KIND_SOLID, 0},
	{FK_CoolingPipe,					"cooling pipe",						132,		122,	106,	FC_Cable,		KIND_SOLID, 0},
	{FK_HalonCylinder,					"halon cylinder",					92,	51,		51,		FC_Cable,		KIND_SOLID, 0},

	//Public machines.
	{FK_PublicTerminalBooth,			"public terminal booth",			40,		55,		62,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CoinSlot,						"coin slot",						103,	97,	70,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSlot,						"card slot",						28,		31,		36,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReceiptPrinter,					"receipt printer",					98,	101,	100,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Payphone,						"payphone",							23,		26,		32,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_AcousticCoupler,				"acoustic coupler",					49,		48,		50,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PhoneBooth,						"phone booth",						81,	47,		48,		FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_IntercomGrille,					"intercom grille",					85,	89,	94,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CashMachine,					"cash machine",						75,	83,	97,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_TicketMachine,					"ticket machine",					94,	79,	55,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_VendingMachine,					"vending machine",					164,	79,		95,		FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_Jukebox,						"jukebox",							195,	113,	146,	FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_ArcadeCabinet,					"arcade cabinet",					105,	74,		151,	FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_PinballTable,					"pinball table",					170,	138,	73,		FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_TimeClock,						"time clock",						76,	74,	67,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PneumaticTubeStation,			"pneumatic tube station",			98,	87,	70,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_MicroficheReader,				"microfiche reader",				78,	79,	76,	FC_Machine,		KIND_SOLID | KIND_USED, 0},

	//Displays and signs.
	{FK_NeonTube,						"neon tube",						214,	158,		208,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_BlueNeonTube,					"blue neon tube",					132,		213,	217,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_NeonSign,						"neon sign",						214,	158,		208,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_FluorescentTube,				"fluorescent tube",					164,	224,	226,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_BacklitSignBox,					"backlit sign box",					124,	84,	136,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_SevenSegmentLEDDisplay,			"seven-segment LED display",		197,	60,		54,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_NixieTubeDisplay,				"nixie tube display",				206,	111,	52,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_SplitFlapBoard,					"split-flap board",					22,		25,		30,		FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_DotBulbScrollingSign,			"dot-bulb scrolling sign",			211,	162,	78,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_CRTTelevision,					"CRT television",					121,	151,	175,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_WallOfCRTs,						"wall of CRTs",						102,	161,	166,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_RooftopBillboard,				"rooftop billboard",				90,	133,	135,	FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_Poster,							"poster",							110,	98,	79,	FC_Wall,		KIND_SOLID, 0},
	{FK_Graffiti,						"graffiti",							69,	89,	63,		FC_Wall,		KIND_SOLID, 0},
	{FK_IndicatorLamp,					"indicator lamp",					90,		199,	90,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_WarningBeacon,					"warning beacon",					208,	128,		96,		FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_PilotLight,						"pilot light",						200,	106,		96,		FC_Display,		KIND_SOLID | KIND_LIT, 0},

	//Surveillance and security.
	{FK_CCTVCamera,						"CCTV camera",						99,	104,	110,	FC_Pole,		KIND_SOLID, 0},
	{FK_MonitorBank,					"monitor bank",						100,		122,	143,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_LoudspeakerHorn,				"loudspeaker horn",					82,	87,	91,	FC_Pole,		KIND_SOLID, 0},
	{FK_KeypadLock,						"keypad lock",						71,	76,	76,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSwipeLock,					"card swipe lock",					39,		43,		48,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_GuardBooth,						"guard booth",						68,	73,	67,		FC_Wall,		KIND_SOLID, 0},
	{FK_Searchlight,					"searchlight",						227,	227,	191,	FC_Pole,		KIND_SOLID | KIND_LIT, 0},
	{FK_AlarmBell,						"alarm bell",						96,	55,		53,		FC_Display,		KIND_SOLID, 0},
	{FK_RadioAntenna,					"radio antenna",					111,	116,	114,	FC_Pole,		KIND_SOLID, 0},
	{FK_MicrowaveDish,					"microwave dish",					140,	144,	138,	FC_Pole,		KIND_SOLID, 0},
	{FK_RelayMast,						"relay mast",						79,	63,		62,		FC_Pole,		KIND_SOLID, 0},
	{FK_Aerial,							"aerial",							94,	99,	104,	FC_Pole,		KIND_SOLID | KIND_SEE_THROUGH, 0},

	//Power and wiring.
	{FK_OverheadCable,					"overhead cable",					17,		20,		25,		FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CableBundle,					"cable bundle",						24,		26,		32,		FC_Cable,		KIND_SOLID, 0},
	{FK_JunctionBox,					"junction box",						65,	71,	72,	FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_FuseBox,						"fuse box",							73,	78,	79,	FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_Transformer,					"transformer",						57,		64,	64,		FC_Machine,		KIND_SOLID, 0},
	{FK_SubstationFence,				"substation fence",					68,	75,	74,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_Insulator,						"insulator",						80,	61,		54,		FC_Cable,		KIND_SOLID, 0},
	{FK_Generator,						"generator",						60,	67,	50,		FC_Machine,		KIND_SOLID, 0},
	{FK_BatteryRack,					"battery rack",						44,		48,		55,		FC_Machine,		KIND_SOLID, 0},
	{FK_KnifeSwitch,					"knife switch",						89,	74,	60,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Conduit,						"conduit",							80,	84,	89,	FC_Cable,		KIND_SOLID, 0},
	{FK_Drainpipe,						"drainpipe",						37,		41,		41,		FC_Cable,		KIND_SOLID, 0},
	{FK_SteamPipe,						"steam pipe",						99,	96,	90,	FC_Cable,		KIND_SOLID, 0},
	{FK_SteamVent,						"steam vent",						115,	122,	125,	FC_Cable,		KIND_SOLID, 0},
	{FK_ValveWheel,						"valve wheel",						88,	48,		46,		FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_GasMeter,						"gas meter",						80,	83,	79,	FC_Cable,		KIND_SOLID | KIND_USED, 0},

	//Vehicles and transit.
	{FK_CarBody,						"car body",							66,		94,		99,	FC_Vehicle,		KIND_SOLID, 0},
	{FK_TaxiBody,						"taxi body",						106,	92,	52,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Wheel,							"wheel",							14,		17,		20,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Headlight,						"headlight",						232,	220,	184,	FC_Vehicle,		KIND_SOLID | KIND_LIT, 0},
	{FK_TailLight,						"tail light",						200,	96,		92,		FC_Vehicle,		KIND_SOLID | KIND_LIT, 0},
	{FK_Windscreen,						"windscreen",						50,		80,	92,	FC_Vehicle,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_Bus,							"bus",								90,	55,		54,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Tram,							"tram",								44,		67,	56,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_MonorailBeam,					"monorail beam",					81,	84,	85,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_MonorailPylon,					"monorail pylon",					73,	76,	78,	FC_Wall,		KIND_SOLID, 0},
	{FK_PlatformEdge,					"platform edge",					112,	106,	61,		FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PetrolPump,						"petrol pump",						99,	62,		60,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ChargingPost,					"charging post",					54,		77,	66,		FC_Machine,		KIND_SOLID | KIND_USED, 0},

	//Interiors.
	{FK_Desk,							"desk",								92,	88,		80,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_SwivelChair,					"swivel chair",						50,		54,		58,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_FilingCabinet,					"filing cabinet",					90,	100,	98,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_CardIndexDrawer,				"card index drawer",				79,	72,	60,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Shelf,							"shelf",							84,	82,		76,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Counter,						"counter",							73,	66,	58,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BarStool,						"bar stool",						75,	56,		49,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BoothSeat,						"booth seat",						71,	43,		48,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_NoodleStandHotplate,			"noodle-stand hotplate",			47,		50,		53,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Fridge,							"fridge",							124,	133,	130,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Bunk,							"bunk",								76,		90,	100,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Locker,							"locker",							74,		92,	100,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Sink,							"sink",								129,	138,	141,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Toilet,							"toilet",							138,	141,	137,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ShowerTray,						"shower tray",						115,	132,	135,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Phone,							"phone",							26,		28,		31,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReelTapeRecorder,				"reel tape recorder",				74,	74,	75,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_RadioSet,						"radio set",						63,	54,		48,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_DeskFan,						"desk fan",							87,	93,	96,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Ashtray,						"ashtray",							70,	72,	74,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},

	//Decay and life.
	{FK_Rust,							"rust",								67,	49,		40,		FC_Wall,		KIND_SOLID, 0},
	{FK_PeelingPaint,					"peeling paint",					90,	97,	90,	FC_Wall,		KIND_SOLID, 0},
	{FK_CrackedConcrete,				"cracked concrete",					65,	67,	69,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Moss,							"moss",								70,		84,	64,		FC_Plant,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Weed,							"weed",								76,		90,	68,		FC_Plant,		KIND_SEE_THROUGH, 0},
	{FK_PottedPlant,					"potted plant",						44,		67,	50,		FC_Plant,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_TreeTrunk,						"tree trunk",						68,		58,		52,		FC_Plant,		KIND_SOLID, 0},
	{FK_Leaves,							"leaves",							56,		76,	64,		FC_Plant,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_PlanterBox,						"planter box",						68,	65,	63,		FC_Barrier,		KIND_SOLID, 0},
	{FK_Water,							"water",							30,		46,		62,	FC_Water,		KIND_SEE_THROUGH, 0},
	{FK_CanalWall,						"canal wall",						54,		58,		59,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SmogVent,						"smog vent",						76,		82,		86,		FC_Wall,		KIND_SOLID, 0},
	{FK_FireInAnOilDrum,				"fire in an oil drum",				224,	144,	80,		FC_Barrier,		KIND_SOLID | KIND_LIT, 0},
	{FK_CyanLitGlassPane,				"cyan-lit glass pane",				102,	161,	166,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_LIT, 0},
};


//////////////////////////////////////////////////////////////////////////
//
// Air for a number that is no kind's.
//
//////////////////////////////////////////////////////////////////////////
const SFineKind* GetFineKind(uint16 uiKind)
{
	return &gasFineKinds[(uiKind < FK_Max) ? uiKind : FK_Air];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool IsFineKindSolid(uint16 uiKind)
{
	return (GetFineKind(uiKind)->uiFlags & KIND_SOLID) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetFineClassName(EFineClass eClass)
{
	return (eClass < FC_Max) ? gaszFineClassNames[eClass] : "";
}

