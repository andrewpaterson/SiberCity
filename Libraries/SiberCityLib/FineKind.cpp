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
#include "CityLayout.h"
#include "FineKind.h"


#define KIND_GREY_TINT	20		//The most that a grey's red, green and blue are apart.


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


//In EFineKind's order.
const SFineKind	gasFineKinds[] =
{
	//Nothing.
	{FK_Air,							"air",								0,		0,		0,		FC_Air,			KIND_SEE_THROUGH, 0},

	//Ground and street.
	{FK_Earth,							"earth",							90,		70,		50,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Asphalt,						"asphalt",							62,		62,		66,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_WetAsphalt,						"wet asphalt",						42,		46,		60,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PaintedRoadLine,				"painted road line",				216,	212,	184,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_YellowRoadLine,					"yellow road line",					216,	168,	40,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CrossingStripe,					"crossing stripe",					232,	232,	224,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteKerb,					"concrete kerb",					196,	194,	184,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_DroppedKerb,					"dropped kerb",						178,	176,	167,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_Gutter,							"gutter",							44,		44,		48,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PavingSlab,						"paving slab",						150,	149,	144,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 4},
	{FK_TactilePaving,					"tactile paving",					200,	160,	64,		FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 2},
	{FK_Cobble,							"cobble",							92,		88,		80,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_DrainGrate,						"drain grate",						28,		28,		32,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ManholeCover,					"manhole cover",					80,		72,		64,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SteelRoadPlate,					"steel road plate",					104,	108,	116,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CableTrenchCover,				"cable trench cover",				120,	116,	108,	FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 0},
	{FK_TramRail,						"tram rail",						144,	152,	160,	FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Puddle,							"puddle",							48,		64,		88,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_OilStain,						"oil stain",						32,		28,		32,		FC_Road,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Gravel,							"gravel",							120,	112,	95,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Grass,							"grass",							60,		108,	48,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Rubbish,						"rubbish",							108,	96,		72,		FC_Barrier,		KIND_SOLID, 0},
	{FK_NewspaperPile,					"newspaper pile",					168,	164,	144,	FC_Barrier,		KIND_SOLID, 0},
	{FK_CardboardBox,					"cardboard box",					160,	124,	72,		FC_Barrier,		KIND_SOLID, 0},
	{FK_BrokenGlass,					"broken glass",						144,	176,	176,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},

	//Walls and structure.
	{FK_Concrete,						"concrete",							124,	122,	120,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Brick,							"brick",							140,	68,		48,		FC_Wall,		KIND_SOLID, 0},
	{FK_DarkBrick,						"dark brick",						92,		44,		40,		FC_Wall,		KIND_SOLID, 0},
	{FK_CinderBlock,					"cinder block",						132,	128,	120,	FC_Wall,		KIND_SOLID, 0},
	{FK_CorrugatedSteel,				"corrugated steel",					108,	120,	132,	FC_Wall,		KIND_SOLID, 0},
	{FK_RustedCorrugatedSteel,			"rusted corrugated steel",			132,	80,		44,		FC_Wall,		KIND_SOLID, 0},
	{FK_RivetedPlate,					"riveted plate",					88,		96,		104,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_GlazedTile,						"glazed tile",						168,	188,	172,	FC_Wall,		KIND_SOLID, 0},
	{FK_Plaster,						"plaster",							180,	168,	144,	FC_Wall,		KIND_SOLID, 0},
	{FK_SteelGirder,					"steel girder",						140,	60,		40,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_ConcreteColumn,					"concrete column",					144,	140,	132,	FC_Wall,		KIND_SOLID, 0},
	{FK_RetainingWall,					"retaining wall",					108,	104,	96,		FC_Wall,		KIND_SOLID, 0},
	{FK_RockFace,						"rock face",						88,		80,		76,		FC_Wall,		KIND_SOLID, 0},
	{FK_GlassPane,						"glass pane",						76,		144,	168,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_LitGlassPane,					"lit glass pane",					240,	208,	128,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_LIT, 0},
	{FK_WiredGlass,						"wired glass",						96,		136,	136,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_GlassBlock,						"glass block",						136,	176,	176,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_MirroredGlass,					"mirrored glass",					60,		88,		128,	FC_Glass,		KIND_SOLID, 0},
	{FK_WindowFrame,					"window frame",						60,		56,		52,		FC_Wall,		KIND_SOLID, 0},
	{FK_BoardedWindow,					"boarded window",					124,	92,		52,		FC_Wall,		KIND_SOLID, 0},
	{FK_Door,							"door",								108,	68,		40,		FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_SteelDoor,						"steel door",						80,		96,		108,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_RevolvingDoor,					"revolving door",					160,	136,	80,		FC_Door,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_Turnstile,						"turnstile",						168,	168,	176,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_RollerShutter,					"roller shutter",					124,	136,	144,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_GarageDoor,						"garage door",						104,	112,	120,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_SecurityGrille,					"security grille",					80,		84,		92,		FC_Wall,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_LiftDoor,						"lift door",						160,	164,	168,	FC_Door,		KIND_SOLID | KIND_USED, 0},
	{FK_LiftCallPanel,					"lift call panel",					200,	168,	80,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_FloorSlab,						"floor slab",						104,	100,	96,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_FloorTile,						"floor tile",						160,	156,	144,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_WoodenFloor,					"wooden floor",						124,	88,		52,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Carpet,							"carpet",							92,		52,		64,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RaisedFloorTile,				"raised floor tile",				176,	180,	184,	FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RoofingFelt,					"roofing felt",						52,		52,		58,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_RoofGravel,						"roof gravel",						96,		92,		84,		FC_Ground,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_CopingStone,					"coping stone",						160,	154,	140,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_StairStep,						"stair step",						140,	136,	128,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Ramp,							"ramp",								132,	128,	120,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_EscalatorTread,					"escalator tread",					120,	124,	132,	FC_Stair,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_FireEscapeStep,					"fire escape step",					60,		60,		68,		FC_Stair,		KIND_SOLID | KIND_WALKABLE | KIND_SEE_THROUGH, 0},
	{FK_LadderRung,						"ladder rung",						80,		80,		92,		FC_Stair,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_Railing,						"railing",							80,		88,		108,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CatwalkGrating,					"catwalk grating",					72,		76,		84,		FC_Stair,		KIND_SOLID | KIND_WALKABLE | KIND_SEE_THROUGH, 0},

	//Street furniture.
	{FK_Pole,							"pole",								80,		88,		92,		FC_Pole,		KIND_SOLID, 0},
	{FK_LampPost,						"lamp post",						60,		68,		72,		FC_Pole,		KIND_SOLID, 0},
	{FK_StreetLamp,						"street lamp",						248,	232,	160,	FC_Pole,		KIND_SOLID | KIND_LIT, 0},
	{FK_TrafficLight,					"traffic light",					48,		48,		48,		FC_Pole,		KIND_SOLID | KIND_USED, 0},
	{FK_LitTrafficLight,				"lit traffic light",				240,	64,		40,		FC_Pole,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_TrafficStopSign,				"traffic stop sign",				192,	40,		32,		FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_StreetNameSign,					"street name sign",					44,		92,		156,	FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_Bollard,						"bollard",							64,		60,		60,		FC_Barrier,		KIND_SOLID, 0},
	{FK_Bench,							"bench",							124,	88,		48,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Bin,							"bin",								60,		80,		64,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BusShelter,						"bus shelter",						88,		112,	120,	FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_FireHydrant,					"fire hydrant",						200,	60,		40,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_PostBox,						"post box",							168,	32,		32,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ParkingMeter,					"parking meter",					116,	120,	124,	FC_Pole,		KIND_SOLID | KIND_USED, 0},
	{FK_BikeRack,						"bike rack",						128,	132,	140,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ChainLinkFence,					"chain-link fence",					120,	128,	136,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_BarbedWire,						"barbed wire",						104,	104,	112,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_ConcreteBarrier,				"concrete barrier",					164,	160,	152,	FC_Barrier,		KIND_SOLID, 0},

	//Computing.
	{FK_ComputerTerminalDisplay,		"computer terminal display",		56,		224,	96,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_AmberTerminalDisplay,			"amber terminal display",			240,	160,	40,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_Keyboard,						"keyboard",							176,	168,	144,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_TerminalStand,					"terminal stand",					148,	140,	120,	FC_Machine,		KIND_SOLID, 0},
	{FK_TeletypePrinter,				"teletype printer",					160,	152,	128,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_LinePrinter,					"line printer",						136,	144,	160,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_FanFoldPaperStack,				"fan-fold paper stack",				224,	228,	208,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PaperTapePunch,					"paper tape punch",					140,	132,	104,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PunchCardReader,				"punch card reader",				152,	160,	168,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardHopper,						"card hopper",						120,	124,	132,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSorter,						"card sorter",						136,	148,	156,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_MainframeCabinet,				"mainframe cabinet",				60,		92,		140,	FC_Machine,		KIND_SOLID, 0},
	{FK_FrontPanelWithToggleSwitches,	"front panel with toggle switches",	176,	72,		56,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReelToReelTapeDrive,			"reel-to-reel tape drive",			196,	200,	204,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_DiskPackDrive,					"disk pack drive",					104,	136,	168,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CoreMemoryFrame,				"core memory frame",				168,	112,	56,		FC_Machine,		KIND_SOLID, 0},
	{FK_CardCage,						"card cage",						108,	96,		80,		FC_Machine,		KIND_SOLID, 0},
	{FK_PatchPanel,						"patch panel",						88,		76,		68,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_WireWrapBackplane,				"wire-wrap backplane",				200,	108,	60,		FC_Machine,		KIND_SOLID, 0},
	{FK_RibbonCable,					"ribbon cable",						168,	168,	176,	FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CableTray,						"cable tray",						104,	108,	112,	FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_MachineRoomAirConditioner,		"machine room air conditioner",		184,	192,	196,	FC_Machine,		KIND_SOLID, 0},
	{FK_VentGrille,						"vent grille",						72,		76,		80,		FC_Wall,		KIND_SOLID, 0},
	{FK_CoolingPipe,					"cooling pipe",						72,		136,	160,	FC_Cable,		KIND_SOLID, 0},
	{FK_HalonCylinder,					"halon cylinder",					192,	48,		40,		FC_Cable,		KIND_SOLID, 0},

	//Public machines.
	{FK_PublicTerminalBooth,			"public terminal booth",			56,		96,		108,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CoinSlot,						"coin slot",						192,	168,	88,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSlot,						"card slot",						48,		48,		56,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReceiptPrinter,					"receipt printer",					164,	164,	156,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Payphone,						"payphone",							40,		40,		48,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_AcousticCoupler,				"acoustic coupler",					88,		76,		72,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PhoneBooth,						"phone booth",						168,	48,		40,		FC_Glass,		KIND_SOLID | KIND_SEE_THROUGH | KIND_USED, 0},
	{FK_IntercomGrille,					"intercom grille",					140,	144,	148,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CashMachine,					"cash machine",						116,	132,	160,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_TicketMachine,					"ticket machine",					192,	136,	48,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_VendingMachine,					"vending machine",					192,	64,		88,		FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_Jukebox,						"jukebox",							216,	108,	152,	FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_ArcadeCabinet,					"arcade cabinet",					108,	60,		176,	FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_PinballTable,					"pinball table",					200,	152,	56,		FC_Machine,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_TimeClock,						"time clock",						140,	124,	92,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_PneumaticTubeStation,			"pneumatic tube station",			184,	144,	88,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_MicroficheReader,				"microfiche reader",				136,	132,	112,	FC_Machine,		KIND_SOLID | KIND_USED, 0},

	//Displays and signs.
	{FK_NeonTube,						"neon tube",						248,	60,		176,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_BlueNeonTube,					"blue neon tube",					56,		184,	248,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_NeonSign,						"neon sign",						248,	60,		120,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_FluorescentTube,				"fluorescent tube",					232,	240,	240,	FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_BacklitSignBox,					"backlit sign box",					240,	200,	72,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_SevenSegmentLEDDisplay,			"seven-segment LED display",		232,	40,		32,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_NixieTubeDisplay,				"nixie tube display",				240,	112,	32,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_SplitFlapBoard,					"split-flap board",					40,		40,		44,		FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_DotBulbScrollingSign,			"dot-bulb scrolling sign",			240,	176,	64,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_CRTTelevision,					"CRT television",					120,	160,	192,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_WallOfCRTs,						"wall of CRTs",						104,	144,	208,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_RooftopBillboard,				"rooftop billboard",				216,	192,	160,	FC_Display,		KIND_SOLID | KIND_USED, 0},
	{FK_Poster,							"poster",							192,	160,	112,	FC_Wall,		KIND_SOLID, 0},
	{FK_Graffiti,						"graffiti",							112,	168,	72,		FC_Wall,		KIND_SOLID, 0},
	{FK_IndicatorLamp,					"indicator lamp",					80,		224,	80,		FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_WarningBeacon,					"warning beacon",					248,	96,		32,		FC_Display,		KIND_SOLID | KIND_LIT, 0},
	{FK_PilotLight,						"pilot light",						240,	56,		40,		FC_Display,		KIND_SOLID | KIND_LIT, 0},

	//Surveillance and security.
	{FK_CCTVCamera,						"CCTV camera",						164,	168,	172,	FC_Pole,		KIND_SOLID, 0},
	{FK_MonitorBank,					"monitor bank",						96,		128,	160,	FC_Display,		KIND_SOLID | KIND_USED | KIND_LIT, 0},
	{FK_LoudspeakerHorn,				"loudspeaker horn",					136,	140,	144,	FC_Pole,		KIND_SOLID, 0},
	{FK_KeypadLock,						"keypad lock",						120,	124,	116,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_CardSwipeLock,					"card swipe lock",					64,		68,		76,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_GuardBooth,						"guard booth",						120,	124,	96,		FC_Wall,		KIND_SOLID, 0},
	{FK_Searchlight,					"searchlight",						240,	240,	200,	FC_Pole,		KIND_SOLID | KIND_LIT, 0},
	{FK_AlarmBell,						"alarm bell",						200,	56,		40,		FC_Display,		KIND_SOLID, 0},
	{FK_RadioAntenna,					"radio antenna",					160,	164,	168,	FC_Pole,		KIND_SOLID, 0},
	{FK_MicrowaveDish,					"microwave dish",					200,	204,	208,	FC_Pole,		KIND_SOLID, 0},
	{FK_RelayMast,						"relay mast",						152,	88,		76,		FC_Pole,		KIND_SOLID, 0},
	{FK_Aerial,							"aerial",							156,	160,	164,	FC_Pole,		KIND_SOLID | KIND_SEE_THROUGH, 0},

	//Power and wiring.
	{FK_OverheadCable,					"overhead cable",					32,		32,		36,		FC_Cable,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_CableBundle,					"cable bundle",						44,		40,		48,		FC_Cable,		KIND_SOLID, 0},
	{FK_JunctionBox,					"junction box",						108,	116,	112,	FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_FuseBox,						"fuse box",							120,	128,	120,	FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_Transformer,					"transformer",						92,		108,	96,		FC_Machine,		KIND_SOLID, 0},
	{FK_SubstationFence,				"substation fence",					112,	124,	112,	FC_Barrier,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_Insulator,						"insulator",						160,	88,		56,		FC_Cable,		KIND_SOLID, 0},
	{FK_Generator,						"generator",						112,	124,	60,		FC_Machine,		KIND_SOLID, 0},
	{FK_BatteryRack,					"battery rack",						72,		76,		88,		FC_Machine,		KIND_SOLID, 0},
	{FK_KnifeSwitch,					"knife switch",						176,	120,	64,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Conduit,						"conduit",							132,	136,	140,	FC_Cable,		KIND_SOLID, 0},
	{FK_Drainpipe,						"drainpipe",						64,		68,		60,		FC_Cable,		KIND_SOLID, 0},
	{FK_SteamPipe,						"steam pipe",						168,	156,	136,	FC_Cable,		KIND_SOLID, 0},
	{FK_SteamVent,						"steam vent",						192,	196,	196,	FC_Cable,		KIND_SOLID, 0},
	{FK_ValveWheel,						"valve wheel",						184,	48,		32,		FC_Cable,		KIND_SOLID | KIND_USED, 0},
	{FK_GasMeter,						"gas meter",						140,	140,	116,	FC_Cable,		KIND_SOLID | KIND_USED, 0},

	//Vehicles and transit.
	{FK_CarBody,						"car body",							40,		80,		140,	FC_Vehicle,		KIND_SOLID, 0},
	{FK_TaxiBody,						"taxi body",						224,	168,	32,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Wheel,							"wheel",							28,		28,		28,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Headlight,						"headlight",						240,	236,	192,	FC_Vehicle,		KIND_SOLID | KIND_LIT, 0},
	{FK_TailLight,						"tail light",						216,	40,		32,		FC_Vehicle,		KIND_SOLID | KIND_LIT, 0},
	{FK_Windscreen,						"windscreen",						88,		120,	136,	FC_Vehicle,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_Bus,							"bus",								184,	60,		48,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_Tram,							"tram",								60,		124,	80,		FC_Vehicle,		KIND_SOLID, 0},
	{FK_MonorailBeam,					"monorail beam",					136,	136,	132,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_MonorailPylon,					"monorail pylon",					124,	124,	120,	FC_Wall,		KIND_SOLID, 0},
	{FK_PlatformEdge,					"platform edge",					216,	192,	64,		FC_Pavement,	KIND_SOLID | KIND_WALKABLE, 0},
	{FK_PetrolPump,						"petrol pump",						200,	72,		56,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ChargingPost,					"charging post",					76,		140,	96,		FC_Machine,		KIND_SOLID | KIND_USED, 0},

	//Interiors.
	{FK_Desk,							"desk",								128,	96,		60,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_SwivelChair,					"swivel chair",						72,		64,		64,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_FilingCabinet,					"filing cabinet",					104,	116,	104,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_CardIndexDrawer,				"card index drawer",				152,	120,	72,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Shelf,							"shelf",							116,	88,		60,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Counter,						"counter",							140,	108,	72,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BarStool,						"bar stool",						152,	80,		48,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_BoothSeat,						"booth seat",						144,	44,		52,		FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_NoodleStandHotplate,			"noodle-stand hotplate",			80,		80,		80,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_Fridge,							"fridge",							208,	212,	208,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Bunk,							"bunk",								96,		108,	128,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Locker,							"locker",							88,		112,	128,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Sink,							"sink",								216,	220,	220,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Toilet,							"toilet",							224,	224,	220,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_ShowerTray,						"shower tray",						196,	208,	208,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Phone,							"phone",							48,		44,		44,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_ReelTapeRecorder,				"reel tape recorder",				128,	120,	112,	FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_RadioSet,						"radio set",						124,	84,		56,		FC_Machine,		KIND_SOLID | KIND_USED, 0},
	{FK_DeskFan,						"desk fan",							144,	152,	152,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},
	{FK_Ashtray,						"ashtray",							120,	116,	112,	FC_Barrier,		KIND_SOLID | KIND_USED, 0},

	//Decay and life.
	{FK_Rust,							"rust",								140,	72,		32,		FC_Wall,		KIND_SOLID, 0},
	{FK_PeelingPaint,					"peeling paint",					152,	160,	136,	FC_Wall,		KIND_SOLID, 0},
	{FK_CrackedConcrete,				"cracked concrete",					112,	108,	104,	FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Moss,							"moss",								76,		108,	52,		FC_Plant,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_Weed,							"weed",								88,		132,	60,		FC_Plant,		KIND_SEE_THROUGH, 0},
	{FK_PottedPlant,					"potted plant",						60,		124,	60,		FC_Plant,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_TreeTrunk,						"tree trunk",						88,		64,		48,		FC_Plant,		KIND_SOLID, 0},
	{FK_Leaves,							"leaves",							52,		116,	44,		FC_Plant,		KIND_SOLID | KIND_SEE_THROUGH, 0},
	{FK_PlanterBox,						"planter box",						124,	104,	88,		FC_Barrier,		KIND_SOLID, 0},
	{FK_Water,							"water",							32,		76,		116,	FC_Water,		KIND_SEE_THROUGH, 0},
	{FK_CanalWall,						"canal wall",						92,		96,		88,		FC_Wall,		KIND_SOLID | KIND_WALKABLE, 0},
	{FK_SmogVent,						"smog vent",						80,		84,		92,		FC_Wall,		KIND_SOLID, 0},
	{FK_FireInAnOilDrum,				"fire in an oil drum",				248,	128,	32,		FC_Barrier,		KIND_SOLID | KIND_LIT, 0},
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
// Whether it's a grey: stone, concrete, road or bare metal.
//
//////////////////////////////////////////////////////////////////////////
bool IsFineKindGrey(uint16 uiKind)
{
	const SFineKind*	psKind;
	int32				iMost;
	int32				iLeast;

	psKind = GetFineKind(uiKind);
	iMost = Greater(Greater(psKind->uiRed, psKind->uiGreen), psKind->uiBlue);
	iLeast = Lesser(Lesser(psKind->uiRed, psKind->uiGreen), psKind->uiBlue);
	return (uiKind != FK_Air) && (iMost - iLeast <= KIND_GREY_TINT);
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

