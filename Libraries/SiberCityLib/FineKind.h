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
#ifndef __FINE_KIND_H__
#define __FINE_KIND_H__
#include "BaseLib/PrimitiveTypes.h"


#define KIND_SOLID			0x01	//Nothing passes through it.
#define KIND_WALKABLE		0x02	//Someone can stand on top of it.
#define KIND_SEE_THROUGH	0x04
#define KIND_USED			0x08	//It can be operated or read: a door, a terminal, a sign.
#define KIND_LIT			0x10	//It gives light.
#define KIND_INSIDE			0x20	//It's of the walls between rooms, which are left low where a storey is looked down into.


//What a kind becomes on the W65C816: 16 of them, so a fine cell there is 4 bits.
enum EFineClass
{
	FC_Air,
	FC_Ground,
	FC_Pavement,
	FC_Road,
	FC_Water,
	FC_Wall,
	FC_Glass,
	FC_Door,
	FC_Stair,
	FC_Pole,
	FC_Barrier,
	FC_Machine,
	FC_Display,
	FC_Cable,
	FC_Vehicle,
	FC_Plant,

	FC_Max,
};


//What a fine cell is, a kind of thing and not only a material.  A cell says nothing else of itself: something lit and
//the same thing dark are two kinds.
//
//A new kind goes at the end of the list, whatever it's a kind of.  A finished picture is found by a hash of its cells'
//kinds, so a kind whose number changed would lose every picture it's in.
enum EFineKind
{
	//Nothing.
	FK_Air,

	//Ground and street.
	FK_Earth,
	FK_Asphalt,
	FK_WetAsphalt,
	FK_PaintedRoadLine,
	FK_YellowRoadLine,
	FK_CrossingStripe,
	FK_ConcreteKerb,
	FK_DroppedKerb,
	FK_Gutter,
	FK_PavingSlab,
	FK_TactilePaving,
	FK_Cobble,
	FK_DrainGrate,
	FK_ManholeCover,
	FK_SteelRoadPlate,
	FK_CableTrenchCover,
	FK_TramRail,
	FK_Puddle,
	FK_OilStain,
	FK_Gravel,
	FK_Grass,
	FK_Rubbish,
	FK_NewspaperPile,
	FK_CardboardBox,
	FK_BrokenGlass,

	//Walls and structure.
	FK_Concrete,
	FK_Brick,
	FK_DarkBrick,
	FK_CinderBlock,
	FK_CorrugatedSteel,
	FK_RustedCorrugatedSteel,
	FK_RivetedPlate,
	FK_GlazedTile,
	FK_Plaster,
	FK_SteelGirder,
	FK_ConcreteColumn,
	FK_RetainingWall,
	FK_RockFace,
	FK_GlassPane,
	FK_LitGlassPane,
	FK_WiredGlass,
	FK_GlassBlock,
	FK_MirroredGlass,
	FK_WindowFrame,
	FK_BoardedWindow,
	FK_Door,
	FK_SteelDoor,
	FK_RevolvingDoor,
	FK_Turnstile,
	FK_RollerShutter,
	FK_GarageDoor,
	FK_SecurityGrille,
	FK_LiftDoor,
	FK_LiftCallPanel,
	FK_FloorSlab,
	FK_FloorTile,
	FK_WoodenFloor,
	FK_Carpet,
	FK_RaisedFloorTile,
	FK_RoofingFelt,
	FK_RoofGravel,
	FK_CopingStone,
	FK_StairStep,
	FK_Ramp,
	FK_EscalatorTread,
	FK_FireEscapeStep,
	FK_LadderRung,
	FK_Railing,
	FK_CatwalkGrating,

	//Street furniture.
	FK_Pole,
	FK_LampPost,
	FK_StreetLamp,
	FK_TrafficLight,
	FK_LitTrafficLight,
	FK_TrafficStopSign,
	FK_StreetNameSign,
	FK_Bollard,
	FK_Bench,
	FK_Bin,
	FK_BusShelter,
	FK_FireHydrant,
	FK_PostBox,
	FK_ParkingMeter,
	FK_BikeRack,
	FK_ChainLinkFence,
	FK_BarbedWire,
	FK_ConcreteBarrier,

	//Computing.
	FK_ComputerTerminalDisplay,
	FK_AmberTerminalDisplay,
	FK_Keyboard,
	FK_TerminalStand,
	FK_TeletypePrinter,
	FK_LinePrinter,
	FK_FanFoldPaperStack,
	FK_PaperTapePunch,
	FK_PunchCardReader,
	FK_CardHopper,
	FK_CardSorter,
	FK_MainframeCabinet,
	FK_FrontPanelWithToggleSwitches,
	FK_ReelToReelTapeDrive,
	FK_DiskPackDrive,
	FK_CoreMemoryFrame,
	FK_CardCage,
	FK_PatchPanel,
	FK_WireWrapBackplane,
	FK_RibbonCable,
	FK_CableTray,
	FK_MachineRoomAirConditioner,
	FK_VentGrille,
	FK_CoolingPipe,
	FK_HalonCylinder,

	//Public machines.
	FK_PublicTerminalBooth,
	FK_CoinSlot,
	FK_CardSlot,
	FK_ReceiptPrinter,
	FK_Payphone,
	FK_AcousticCoupler,
	FK_PhoneBooth,
	FK_IntercomGrille,
	FK_CashMachine,
	FK_TicketMachine,
	FK_VendingMachine,
	FK_Jukebox,
	FK_ArcadeCabinet,
	FK_PinballTable,
	FK_TimeClock,
	FK_PneumaticTubeStation,
	FK_MicroficheReader,

	//Displays and signs.
	FK_NeonTube,
	FK_BlueNeonTube,
	FK_NeonSign,
	FK_FluorescentTube,
	FK_BacklitSignBox,
	FK_SevenSegmentLEDDisplay,
	FK_NixieTubeDisplay,
	FK_SplitFlapBoard,
	FK_DotBulbScrollingSign,
	FK_CRTTelevision,
	FK_WallOfCRTs,
	FK_RooftopBillboard,
	FK_Poster,
	FK_Graffiti,
	FK_IndicatorLamp,
	FK_WarningBeacon,
	FK_PilotLight,

	//Surveillance and security.
	FK_CCTVCamera,
	FK_MonitorBank,
	FK_LoudspeakerHorn,
	FK_KeypadLock,
	FK_CardSwipeLock,
	FK_GuardBooth,
	FK_Searchlight,
	FK_AlarmBell,
	FK_RadioAntenna,
	FK_MicrowaveDish,
	FK_RelayMast,
	FK_Aerial,

	//Power and wiring.
	FK_OverheadCable,
	FK_CableBundle,
	FK_JunctionBox,
	FK_FuseBox,
	FK_Transformer,
	FK_SubstationFence,
	FK_Insulator,
	FK_Generator,
	FK_BatteryRack,
	FK_KnifeSwitch,
	FK_Conduit,
	FK_Drainpipe,
	FK_SteamPipe,
	FK_SteamVent,
	FK_ValveWheel,
	FK_GasMeter,

	//Vehicles and transit.
	FK_CarBody,
	FK_TaxiBody,
	FK_Wheel,
	FK_Headlight,
	FK_TailLight,
	FK_Windscreen,
	FK_Bus,
	FK_Tram,
	FK_MonorailBeam,
	FK_MonorailPylon,
	FK_PlatformEdge,
	FK_PetrolPump,
	FK_ChargingPost,

	//Interiors.
	FK_Desk,
	FK_SwivelChair,
	FK_FilingCabinet,
	FK_CardIndexDrawer,
	FK_Shelf,
	FK_Counter,
	FK_BarStool,
	FK_BoothSeat,
	FK_NoodleStandHotplate,
	FK_Fridge,
	FK_Bunk,
	FK_Locker,
	FK_Sink,
	FK_Toilet,
	FK_ShowerTray,
	FK_Phone,
	FK_ReelTapeRecorder,
	FK_RadioSet,
	FK_DeskFan,
	FK_Ashtray,

	//Decay and life.
	FK_Rust,
	FK_PeelingPaint,
	FK_CrackedConcrete,
	FK_Moss,
	FK_Weed,
	FK_PottedPlant,
	FK_TreeTrunk,
	FK_Leaves,
	FK_PlanterBox,
	FK_Water,
	FK_CanalWall,
	FK_SmogVent,
	FK_FireInAnOilDrum,

	//Added since, of any of these.
	FK_CyanLitGlassPane,
	FK_BlindLitGlassPane,
	FK_CapsuleShell,
	FK_RibbedConcrete,
	FK_PatchedSheet,
	FK_WorksPanel,
	FK_InsidePlaster,
	FK_InsidePanel,
	FK_InsideTile,
	FK_InsideConcrete,
	FK_InsideSheet,
	FK_InsideDoor,
	FK_DoorFrame,
	FK_PatternedCarpet,
	FK_Lino,
	FK_BareFloor,
	FK_InsidePartition,
	FK_InsideNeon,
	FK_TreadPlate,
	FK_LitFloor,
	FK_ServiceHatch,
	FK_PatchyGrass,
	FK_DryGrass,
	FK_CellBars,
	FK_GlassDoor,
	FK_ContainerWall,
	FK_WeldedPlate,
	FK_OldCapsule,
	FK_TinRoof,
	FK_LiftGlass,
	FK_GoodsLiftFrame,

	//Stairs indoors (IsIndoorStair), and up to a platform: what's trodden on, what holds it up and what's held on to, of concrete and steel.
	FK_ConcreteTread,
	FK_SteelTread,
	FK_ConcreteStair,
	FK_SteelStair,
	FK_Banister,
	FK_NewelPost,			//Where a banister ends, or meets a railing.
	FK_LandingRailing,		//Round the hole that a flight comes up in.

	//A shack's (IsShackRoof), of whatever sheets there were: its walls, and its roof with its ribs along y or along x.
	FK_ShackSheet,
	FK_RustedShackSheet,
	FK_ShackRoof,
	FK_ShackRoofAcross,

	FK_AlleyGutter,			//Down the middle of an alley.  A road's is FK_Gutter.

	FK_VaultDoor,			//Where an FK_InsideDoor is for any other room.

	FK_SunkConcrete,		//The canal's bed, and its walls as far up as the water.

	FK_Fill,				//What the city was built up on.
	FK_Topsoil,				//The ground's layers (CGroundLayers), as are the rest and FK_Gravel.
	FK_Clay,
	FK_Silt,
	FK_Sand,
	FK_BrokenRock,
	FK_Bedrock,

	FK_Max,
};


struct SFineKind
{
	EFineKind		eKind;
	const char*		szWords;	//What PixelLab is told it is.
	uint8			uiRed;		//Its colour in a guide.
	uint8			uiGreen;
	uint8			uiBlue;
	EFineClass		eClass;
	uint8			uiFlags;	//KIND_... flags.
	uint8			uiJoints;	//It's laid in pieces this many fine cells long, or is all one if 0.
};


inline bool	IsShackSheet(uint16 uiKind) { return (uiKind == FK_ShackSheet) || (uiKind == FK_RustedShackSheet); }
inline bool	IsShackRoof(uint16 uiKind) { return (uiKind == FK_ShackRoof) || (uiKind == FK_ShackRoofAcross); }


const SFineKind*	GetFineKind(uint16 uiKind);
bool				IsFineKindSolid(uint16 uiKind);
bool				IsStreetDoorKind(uint16 uiKind);
bool				IsDoorKind(uint16 uiKind);
bool				IsSlidingDoorKind(uint16 uiKind);
bool				IsRisingDoorKind(uint16 uiKind);
bool				IsHardGround(uint16 uiKind);
bool				IsNaturalKind(uint16 uiKind);
bool				IsIndoorStair(uint16 uiKind);
bool				IsIndoorTread(uint16 uiKind);
const char*			GetFineClassName(EFineClass eClass);


extern const SFineKind	gasFineKinds[];


#endif // __FINE_KIND_H__

