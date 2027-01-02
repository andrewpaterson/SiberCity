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
#include "TableRows.h"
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
	{FK_Earth,							"earth",							18,		25,		30,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Asphalt,						"asphalt",							62,		74,		78,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_WetAsphalt,						"wet asphalt",						13,		21,		27,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PaintedRoadLine,				"painted road line",				82,	101,	90,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_YellowRoadLine,					"yellow road line",					169,	119,	57,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CrossingStripe,					"crossing stripe",					84,	104,	95,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteKerb,					"concrete kerb",					59,	78,	78,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_DroppedKerb,					"dropped kerb",						51,	69,	71,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_Gutter,							"gutter",							84,		99,		96,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PavingSlab,						"paving slab",						40,	57,	61,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_TactilePaving,					"tactile paving",					66,	82,	75,		FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 2},
	{FK_Cobble,							"cobble",							17,		25,		31,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_DrainGrate,						"drain grate",						66,		68,		66,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ManholeCover,					"manhole cover",					14,		20,		25,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SteelRoadPlate,					"steel road plate",					33,	47,	52,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CableTrenchCover,				"cable trench cover",				27,	39,	44,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 0},
	{FK_TramRail,						"tram rail",						40,	57,	62,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Puddle,							"puddle",							23,		37,		43,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_OilStain,						"oil stain",						9,		13,		19,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Gravel,							"gravel",							30,	43,	48,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Grass,							"grass",							38,		70,	56,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Rubbish,						"rubbish",							20,	28,		33,		FC_Barrier,		KIND_SOLID, 0},
	{FK_NewspaperPile,					"newspaper pile",					47,	64,	66,	FC_Barrier,		KIND_SOLID, 0},
	{FK_CardboardBox,					"cardboard box",					59,	76,	74,		FC_Barrier,		KIND_SOLID, 0},
	{FK_BrokenGlass,					"broken glass",						47,	67,	70,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},

	//Walls and structure.
	{FK_Concrete,						"concrete",							72,	92,	87,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Brick,							"brick",							20,	26,		32,		FC_Wall,		KIND_SOLID, 0},
	{FK_DarkBrick,						"dark brick",						12,		16,		21,		FC_Wall,		KIND_SOLID, 0},
	{FK_CinderBlock,					"cinder block",						62,	81,	79,	FC_Wall,		KIND_SOLID, 0},
	{FK_CorrugatedSteel,				"corrugated steel",					57,	77,	78,	FC_Wall,		KIND_SOLID, 0},
	{FK_RustedCorrugatedSteel,			"rusted corrugated steel",			52,	70,		71,		FC_Wall,		KIND_SOLID, 0},
	{FK_RivetedPlate,					"riveted plate",					47,		65,		69,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_GlazedTile,						"glazed tile",						57,	78,	79,	FC_Wall,		KIND_SOLID, 0},
	{FK_Plaster,						"plaster",							69,	87,	83,	FC_Wall,		KIND_SOLID, 0},
	{FK_SteelGirder,					"steel girder",						30,	44,		50,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteColumn,					"concrete column",					77,	98,	90,	FC_Wall,		KIND_SOLID, 0},
	{FK_RetainingWall,					"retaining wall",					42,	59,	62,		FC_Wall,		KIND_SOLID, 0},
	{FK_RockFace,						"rock face",						30,		43,		48,		FC_Wall,		KIND_SOLID, 0},
	{FK_GlassPane,						"glass pane",						28,		44,	51,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_LitGlassPane,					"lit glass pane",					238,	162,	84,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_LIT, 0},
	{FK_WiredGlass,						"wired glass",						37,		55,	61,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_GlassBlock,						"glass block",						62,	87,	85,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_MirroredGlass,					"mirrored glass",					26,		41,		48,	FC_Glass,		KIND_SOLID, 0},
	{FK_WindowFrame,					"window frame",						14,		20,		26,		FC_Wall,		KIND_SOLID, 0},
	{FK_BoardedWindow,					"boarded window",					37,	50,		54,		FC_Wall,		KIND_SOLID, 0},
	{FK_Door,							"door",								39,	54,		58,		FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_SteelDoor,						"steel door",						36,		53,		58,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_RevolvingDoor,					"revolving door",					33,	45,	49,		FC_Door,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_Turnstile,						"turnstile",						50,	68,	71,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_RollerShutter,					"roller shutter",					60,	80,	79,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_GarageDoor,						"garage door",						51,	70,	72,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_SecurityGrille,					"security grille",					23,		34,		40,		FC_Wall,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_LiftDoor,						"lift door",						47,	65,	68,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_LiftCallPanel,					"lift call panel",					45,	60,	60,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_FloorSlab,						"floor slab",						38,	53,	58,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_FloorTile,						"floor tile",						47,	64,	67,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_WoodenFloor,					"wooden floor",						34,	47,		51,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Carpet,							"carpet",							25,		35,		42,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RaisedFloorTile,				"raised floor tile",				59,	78,	78,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RoofingFelt,					"roofing felt",						14,		22,		27,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RoofGravel,						"roof gravel",						27,		39,		45,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CopingStone,					"coping stone",						59,	78,	78,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_StairStep,						"stair step",						47,	64,	67,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Ramp,							"ramp",								32,	45,	50,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_EscalatorTread,					"escalator tread",					30,	44,	50,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_FireEscapeStep,					"fire escape step",					52,		70,		72,		FC_Stair,		KIND_SOLID | KIND_WALKABLE | KIND_SEE_THROUGH, 0},
	{FK_LadderRung,						"ladder rung",						16,		23,		29,		FC_Stair,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_Railing,						"railing",							66,		86,		84,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CatwalkGrating,					"catwalk grating",					40,		56,		60,		FC_Stair,		KIND_SOLID | KIND_WALKABLE | KIND_SEE_THROUGH, 0},

	//Street furniture.
	{FK_Pole,							"pole",								17,		25,		31,		FC_Pole,		KIND_SOLID, 0},
	{FK_LampPost,						"lamp post",						24,		35,		41,		FC_Pole,		KIND_SOLID, 0},
	{FK_StreetLamp,						"street lamp",						255,	232,	142,	FC_Pole,		KIND_SOLID | KIND_LIT, 0},
	{FK_TrafficLight,					"traffic light",					13,		20,		25,		FC_Pole,		KIND_SOLID | KIND_USED, 0},
	{FK_LitTrafficLight,				"lit traffic light",				180,	95,		86,		FC_Pole,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_TrafficStopSign,				"traffic stop sign",				24,	29,		35,		FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_StreetNameSign,					"street name sign",					18,		28,		36,	FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_Bollard,						"bollard",							11,		16,		21,		FC_Barrier,		KIND_SOLID, 0},
	{FK_Bench,							"bench",							37,	53,		58,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Bin,							"bin",								25,		37,		42,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BusShelter,						"bus shelter",						23,		34,	40,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_FireHydrant,					"fire hydrant",						29,	35,		40,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_PostBox,						"post box",							20,	24,		29,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ParkingMeter,					"parking meter",					28,	41,	47,	FC_Pole,		KIND_SOLID | KIND_USED, 0},
	{FK_BikeRack,						"bike rack",						33,	47,	53,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ChainLinkFence,					"chain-link fence",					112,	134,	116,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_BarbedWire,						"barbed wire",						24,	35,	41,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_ConcreteBarrier,				"concrete barrier",					46,	62,	65,	FC_Barrier,		KIND_SOLID, 0},

	//Computing.
	{FK_ComputerTerminalDisplay,		"computer terminal display",		118,		191,	158,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_AmberTerminalDisplay,			"amber terminal display",			200,	151,	93,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_Keyboard,						"keyboard",							75,	94,	88,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_TerminalStand,					"terminal stand",					36,	50,	54,	FC_Machine,		KIND_SOLID, 0},
	{FK_TeletypePrinter,				"teletype printer",					40,	56,	60,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_LinePrinter,					"line printer",						38,	54,	60,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_FanFoldPaperStack,				"fan-fold paper stack",				94,	115,	99,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PaperTapePunch,					"paper tape punch",					32,	45,	49,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PunchCardReader,				"punch card reader",				44,	61,	66,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardHopper,						"card hopper",						30,	44,	50,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSorter,						"card sorter",						38,	54,	60,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_MainframeCabinet,				"mainframe cabinet",				34,		52,		58,	FC_Machine,		KIND_SOLID, 0},
	{FK_FrontPanelWithToggleSwitches,	"front panel with toggle switches",	62,	75,		76,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReelToReelTapeDrive,			"reel-to-reel tape drive",			105,	124,	110,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_DiskPackDrive,					"disk pack drive",					45,	65,	68,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CoreMemoryFrame,				"core memory frame",				29,	39,	43,		FC_Machine,		KIND_SOLID, 0},
	{FK_CardCage,						"card cage",						21,	30,		35,		FC_Machine,		KIND_SOLID, 0},
	{FK_PatchPanel,						"patch panel",						15,		21,		27,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_WireWrapBackplane,				"wire-wrap backplane",				138,	146,	112,		FC_Machine,		KIND_SOLID, 0},
	{FK_RibbonCable,					"ribbon cable",						50,	68,	71,	FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CableTray,						"cable tray",						24,	35,	41,	FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_MachineRoomAirConditioner,		"machine room air conditioner",		88,	107,	97,	FC_Machine,		KIND_SOLID, 0},
	{FK_VentGrille,						"vent grille",						12,		17,		22,		FC_Wall,		KIND_SOLID, 0},
	{FK_CoolingPipe,					"cooling pipe",						71,		89,	83,	FC_Cable,		KIND_SOLID, 0},
	{FK_HalonCylinder,					"halon cylinder",					26,	32,		37,		FC_Cable,		KIND_SOLID, 0},

	//Public machines.
	{FK_PublicTerminalBooth,			"public terminal booth",			15,		24,		30,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CoinSlot,						"coin slot",						45,	60,	60,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSlot,						"card slot",						9,		12,		17,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReceiptPrinter,					"receipt printer",					47,	64,	67,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Payphone,						"payphone",							8,		11,		16,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_AcousticCoupler,				"acoustic coupler",					15,		22,		27,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PhoneBooth,						"phone booth",						22,	27,		33,		FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_IntercomGrille,					"intercom grille",					38,	53,	58,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CashMachine,					"cash machine",						33,	48,	55,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_TicketMachine,					"ticket machine",					35,	47,	49,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_VendingMachine,					"vending machine",					147,	71,		85,		FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_Jukebox,						"jukebox",							175,	101,	131,	FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_ArcadeCabinet,					"arcade cabinet",					94,	66,		135,	FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_PinballTable,					"pinball table",					153,	124,	65,		FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_TimeClock,						"time clock",						29,	41,	46,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PneumaticTubeStation,			"pneumatic tube station",			39,	53,	56,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_MicroficheReader,				"microfiche reader",				32,	45,	50,	FC_Machine,		KIND_SOLID | KIND_USED, 0},

	//Displays and signs.
	{FK_NeonTube,						"neon tube",						192,	142,		187,	FC_Display,		KIND_LIT, 0},
	{FK_BlueNeonTube,					"blue neon tube",					118,		191,	195,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_NeonSign,						"neon sign",						192,	142,		187,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_FluorescentTube,				"fluorescent tube",					147,	201,	203,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_BacklitSignBox,					"backlit sign box",					111,	75,	122,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_SevenSegmentLEDDisplay,			"seven-segment LED display",		177,	54,		48,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_NixieTubeDisplay,				"nixie tube display",				185,	99,	46,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_SplitFlapBoard,					"split-flap board",					8,		10,		15,		FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_DotBulbScrollingSign,			"dot-bulb scrolling sign",			189,	145,	70,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_CRTTelevision,					"CRT television",					108,	135,	157,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_WallOfCRTs,						"wall of CRTs",						91,	144,	149,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_RooftopBillboard,				"rooftop billboard",				62,	87,	85,	FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_Poster,							"poster",							48,	63,	64,	FC_Wall,		KIND_SOLID, 0},
	{FK_Graffiti,						"graffiti",							32,	47,	50,		FC_Wall,		KIND_SOLID, 0},
	{FK_IndicatorLamp,					"indicator lamp",					81,		179,	81,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_WarningBeacon,					"warning beacon",					187,	115,		86,		FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_PilotLight,						"pilot light",						180,	95,		86,		FC_Display,		KIND_SOLID | KIND_LIT, 0},

	//Surveillance and security.
	{FK_CCTVCamera,						"CCTV camera",						49,	67,	70,	FC_Pole,		KIND_SOLID, 0},
	{FK_MonitorBank,					"monitor bank",						90,		109,	128,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_LoudspeakerHorn,				"loudspeaker horn",					36,	51,	56,	FC_Pole,		KIND_SOLID, 0},
	{FK_KeypadLock,						"keypad lock",						29,	42,	47,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSwipeLock,					"card swipe lock",					13,		19,		24,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_GuardBooth,						"guard booth",						27,	39,	44,		FC_Wall,		KIND_SOLID, 0},
	{FK_Searchlight,					"searchlight",						204,	204,	171,	FC_Pole,		KIND_SOLID | KIND_LIT, 0},
	{FK_AlarmBell,						"alarm bell",						28,	35,		40,		FC_Display,		KIND_SOLID, 0},
	{FK_RadioAntenna,					"radio antenna",					59,	78,	78,	FC_Pole,		KIND_SOLID, 0},
	{FK_MicrowaveDish,					"microwave dish",					91,	111,	100,	FC_Pole,		KIND_SOLID, 0},
	{FK_RelayMast,						"relay mast",						27,	36,		41,		FC_Pole,		KIND_SOLID, 0},
	{FK_Aerial,							"aerial",							45,	62,	66,	FC_Pole,		KIND_SOLID | KIND_SEE_THROUGH, 0},

	//Power and wiring.
	{FK_OverheadCable,					"overhead cable",					7,		9,		14,		FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CableBundle,					"cable bundle",						8,		11,		16,		FC_Cable,		KIND_SOLID, 0},
	{FK_JunctionBox,					"junction box",						26,	38,	43,	FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_FuseBox,						"fuse box",							30,	44,	49,	FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_Transformer,					"transformer",						22,		32,	38,		FC_Machine,		KIND_SOLID, 0},
	{FK_SubstationFence,				"substation fence",					28,	41,	46,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_Insulator,						"insulator",						26,	35,		39,		FC_Cable,		KIND_SOLID, 0},
	{FK_Generator,						"generator",						23,	33,	37,		FC_Machine,		KIND_SOLID, 0},
	{FK_BatteryRack,					"battery rack",						14,		21,		27,		FC_Machine,		KIND_SOLID, 0},
	{FK_KnifeSwitch,					"knife switch",						32,	43,	47,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Conduit,						"conduit",							34,	49,	55,	FC_Cable,		KIND_SOLID, 0},
	{FK_Drainpipe,						"drainpipe",						12,		17,		22,		FC_Cable,		KIND_SOLID, 0},
	{FK_SteamPipe,						"steam pipe",						58,	84,	86,	FC_Cable,		KIND_SOLID, 0},
	{FK_SteamVent,						"steam vent",						65,	85,	83,	FC_Cable,		KIND_SOLID, 0},
	{FK_ValveWheel,						"valve wheel",						24,	29,		34,		FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_GasMeter,						"gas meter",						34,	48,	52,	FC_Cable,		KIND_SOLID | KIND_USED, 0},

	//Vehicles and transit.
	{FK_CarBody,						"car body",							34,		52,		58,	FC_Vehicle,		KIND_SOLID, 0},
	{FK_TaxiBody,						"taxi body",						42,	56,	56,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Wheel,							"wheel",							6,		8,		13,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Headlight,						"headlight",						208,	198,	165,	FC_Vehicle,		KIND_SOLID | KIND_LIT, 0},
	{FK_TailLight,						"tail light",						180,	86,		82,		FC_Vehicle,		KIND_SOLID | KIND_LIT, 0},
	{FK_Windscreen,						"windscreen",						26,		41,	48,	FC_Vehicle,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_Bus,							"bus",								27,	33,		39,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Tram,							"tram",								19,		30,	35,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_MonorailBeam,					"monorail beam",					34,	49,	54,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_MonorailPylon,					"monorail pylon",					30,	42,	48,	FC_Wall,		KIND_SOLID, 0},
	{FK_PlatformEdge,					"platform edge",					51,	67,	64,		FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PetrolPump,						"petrol pump",						31,	39,		44,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ChargingPost,					"charging post",					25,		38,	43,		FC_Machine,		KIND_SOLID | KIND_USED, 0},

	//Interiors.
	{FK_Desk,							"desk",								38,	53,		57,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_SwivelChair,					"swivel chair",						17,		25,		31,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_FilingCabinet,					"filing cabinet",					43,	61,	64,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_CardIndexDrawer,				"card index drawer",				29,	40,	44,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Shelf,							"shelf",							34,	48,		52,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Counter,						"counter",							26,	36,	41,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BarStool,						"bar stool",						23,	31,		35,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BoothSeat,						"booth seat",						18,	23,		29,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_NoodleStandHotplate,			"noodle-stand hotplate",			15,		22,		28,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Fridge,							"fridge",							77,	98,	91,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Bunk,							"bunk",								36,		52,	58,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Locker,							"locker",							36,		53,	59,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Sink,							"sink",								83,	104,	96,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Toilet,							"toilet",							88,	108,	98,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ShowerTray,						"shower tray",						73,	94,	90,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Phone,							"phone",							8,		11,		16,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReelTapeRecorder,				"reel tape recorder",				29,	41,	47,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_RadioSet,						"radio set",						20,	27,		32,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_DeskFan,						"desk fan",							39,	56,	61,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Ashtray,						"ashtray",							27,	39,	45,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},

	//Decay and life.
	{FK_Rust,							"rust",								19,	25,		29,		FC_Wall,		KIND_SOLID, 0},
	{FK_PeelingPaint,					"peeling paint",					42,	58,	62,	FC_Wall,		KIND_SOLID, 0},
	{FK_CrackedConcrete,				"cracked concrete",					25,	36,	41,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Moss,							"moss",								30,		45,	48,		FC_Plant,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Weed,							"weed",								34,		50,	52,		FC_Plant,		KIND_SEE_THROUGH, 0},
	{FK_PottedPlant,					"potted plant",						19,		30,	34,		FC_Plant,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_TreeTrunk,						"tree trunk",						22,		30,		35,		FC_Plant,		KIND_SOLID, 0},
	{FK_Leaves,							"leaves",							40,		72,	60,		FC_Plant,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_PlanterBox,						"planter box",						25,	35,	40,		FC_Barrier,		KIND_SOLID, 0},
	{FK_Water,							"water",							12,		19,		26,	FC_Water,		KIND_SEE_THROUGH, 0},
	{FK_CanalWall,						"canal wall",						19,		28,		34,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SmogVent,						"smog vent",						33,		47,		52,		FC_Wall,		KIND_SOLID, 0},
	{FK_FireInAnOilDrum,				"fire in an oil drum",				201,	129,	72,		FC_Barrier,		KIND_SOLID | KIND_LIT, 0},
	{FK_CyanLitGlassPane,				"cyan-lit glass pane",				84,	146,	146,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_LIT, 0},
	{FK_BlindLitGlassPane,				"window with lit blinds",				206,	112,	54,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_LIT, 0},
	{FK_CapsuleShell,					"capsule shell",					84,		90,		84,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RibbedConcrete,					"ribbed concrete",					74,		78,		84,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PatchedSheet,					"patched sheet",					70,		66,		58,		FC_Wall,		KIND_SOLID, 0},
	{FK_WorksPanel,						"works panel",						46,		56,		68,		FC_Wall,		KIND_SOLID, 0},
	{FK_InsidePlaster,					"painted plaster",					92,		96,		88,		FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_InsidePanel,					"wall panelling",					88,		66,		50,		FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_InsideTile,						"wall tiles",						84,		112,	108,	FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_InsideConcrete,					"bare concrete wall",				62,		70,		74,		FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_InsideSheet,					"steel partition",					60,		74,		84,		FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_InsideDoor,						"inside door",						104,	62,		40,		FC_Door,		KIND_USED | KIND_INSIDE, 0},
	{FK_DoorFrame,						"door frame",						44,		50,		54,		FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_PatternedCarpet,				"patterned carpet",					66,		40,		34,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Lino,							"kitchen lino",						70,		62,		46,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_BareFloor,						"bare floor",						48,		56,		58,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_InsidePartition,				"glazed partition",					96,		122,	122,	FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_InsideNeon,						"neon wall",						52,		58,		72,		FC_Wall,		KIND_SOLID | KIND_INSIDE, 0},
	{FK_TreadPlate,						"tread plate",						50,		62,		68,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_LitFloor,						"lit floor",						112,	64,		104,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ServiceHatch,					"service hatch",					36,		53,		58,	FC_Wall,		KIND_SOLID, 0},
	{FK_PatchyGrass,					"patchy grass",						42,		66,	52,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_DryGrass,						"dry grass",						62,		62,	44,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CellBars,						"cell bars",						112,	130,	130,	FC_Wall,		KIND_SOLID | KIND_SEE_THROUGH | KIND_INSIDE, 0},
	{FK_GlassDoor,						"glass door",						58,		92,		100,	FC_Door,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_ContainerWall,					"container wall",					52,		92,		92,		FC_Wall,		KIND_SOLID, 0},
	{FK_WeldedPlate,					"welded plate",						72,		82,		80,		FC_Wall,		KIND_SOLID, 0},
	{FK_OldCapsule,						"old capsule",						142,	142,	126,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_TinRoof,						"tin roof",							80,		92,		88,		FC_Wall,		KIND_SOLID, 0},
	{FK_LiftGlass,						"clear glass in a steel frame",		96,		118,	122,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_GoodsLiftFrame,					"yellow steel",						186,	142,	66,		FC_Wall,		KIND_SOLID, 0},
	{FK_ConcreteTread,					"worn concrete stair tread",		66,		84,		82,		FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SteelTread,						"steel stair tread",				60,		78,		84,		FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteStair,					"side of a concrete stair",			54,		70,		70,		FC_Wall,		KIND_SOLID, 0},
	{FK_SteelStair,						"side of a steel stair",			42,		56,		62,		FC_Wall,		KIND_SOLID, 0},
	{FK_Banister,						"steel banister",					110,	132,	130,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_NewelPost,						"steel newel post",					96,		116,	116,	FC_Barrier,		KIND_SOLID, 0},
	{FK_LandingRailing,					"steel landing railing",			110,	132,	130,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_ShackSheet,						"shack wall of odd corrugated sheets",	72,		94,		98,		FC_Wall,		KIND_SOLID, 0},
	{FK_RustedShackSheet,				"shack wall of rusted corrugated sheets",	112,	70,		50,		FC_Wall,		KIND_SOLID, 0},
	{FK_ShackRoof,						"shack roof of corrugated sheets",	84,		104,	106,	FC_Wall,		KIND_SOLID, 0},
	{FK_ShackRoofAcross,				"shack roof of corrugated sheets across",	84,		104,	106,	FC_Wall,		KIND_SOLID, 0},
	{FK_AlleyGutter,					"alley gutter",						19,		27,		32,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_VaultDoor,						"vault door",						112,	122,	128,		FC_Door,		KIND_USED | KIND_INSIDE, 0},
	{FK_SunkConcrete,					"concrete under the water",			50,		66,		63,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Fill,							"fill",								31,		37,		38,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Topsoil,						"topsoil",							27,		29,		26,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Clay,							"clay",								50,		42,		38,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Silt,							"silt",								40,		46,		42,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Sand,							"sand",								62,		58,		46,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_BrokenRock,						"broken rock",						36,		46,		50,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Bedrock,						"bedrock",							26,		36,		42,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
};
static_assert(NUM_ROWS(gasFineKinds) == FK_Max, "A row for each kind of fine cell.");


//////////////////////////////////////////////////////////////////////////
//
// Air for a number that is no kind's.
//
//////////////////////////////////////////////////////////////////////////
const SFineKind* GetFineKind(uint16 uiKind)
{
	return &gasFineKinds[(uiKind < FK_Max) ? uiKind : (uint16)FK_Air];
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
// A door to the outside, and any door.
//
//////////////////////////////////////////////////////////////////////////
bool IsStreetDoorKind(uint16 uiKind) { return (uiKind == FK_Door) || (uiKind == FK_SteelDoor) || (uiKind == FK_GlassDoor) || (uiKind == FK_RevolvingDoor); }
bool IsDoorKind(uint16 uiKind) { return (uiKind == FK_InsideDoor) || (uiKind == FK_VaultDoor) || IsStreetDoorKind(uiKind); }
bool IsSlidingDoorKind(uint16 uiKind) { return IsDoorKind(uiKind) || (uiKind == FK_LiftDoor); }
bool IsRisingDoorKind(uint16 uiKind) { return (uiKind == FK_RollerShutter) || (uiKind == FK_GarageDoor); }


//////////////////////////////////////////////////////////////////////////
//
// Ground that's been laid, which nothing grows out of while it's whole: a road's, a pavement's or a yard's concrete.
//
//////////////////////////////////////////////////////////////////////////
bool IsIndoorTread(uint16 uiKind) { return (uiKind >= FK_ConcreteTread) && (uiKind <= FK_SteelTread); }
bool IsIndoorStair(uint16 uiKind) { return (uiKind >= FK_ConcreteTread) && (uiKind <= FK_LandingRailing); }
bool IsHardGround(uint16 uiKind) { return (GetFineKind(uiKind)->eClass == FC_Road) || (GetFineKind(uiKind)->eClass == FC_Pavement) || (uiKind == FK_Concrete); }


//////////////////////////////////////////////////////////////////////////
//
// Ground that was there before the city, or that it was built up on, as it's found under it.
//
//////////////////////////////////////////////////////////////////////////
bool IsNaturalKind(uint16 uiKind) { return (uiKind == FK_Earth) || (uiKind == FK_RockFace) || (uiKind == FK_Gravel) || ((uiKind >= FK_Fill) && (uiKind <= FK_Bedrock)); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetFineClassName(EFineClass eClass)
{
	return (eClass < FC_Max) ? gaszFineClassNames[eClass] : "";
}

