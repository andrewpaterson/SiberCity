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
#ifndef __BUILDING_PATTERNS_H__
#define __BUILDING_PATTERNS_H__
#include "CityGrid.h"


#define ROOF_GLASS_Z		2		//A saw-toothed roof's glass, of its fine cells' heights,
#define ROOF_GLASS_END		6		//and past the last.
#define FLOOR_SURFACE_Z		1		//A storey's floor is at the pavement's height, over a slab.


enum EWindowShape
{
	WS_None,
	WS_Single,		//One to each game cell.
	WS_Ribbon,		//A band all along.
	WS_Curtain,		//The whole wall is glass.
	WS_Slot,		//High up, along a works' wall.
};


//By their places in gasBuildingStyles.
enum EBuildingStyle
{
	BS_ConcreteSlab,
	BS_GlassTower,
	BS_RustedSheet,
	BS_RivetedPanels,
	BS_PanelBlock,
	BS_GlazedTile,
	BS_SheetSteel,
	BS_ArmouredHall,
	BS_CapsuleShell,
	BS_RibbedConcrete,
	BS_PatchedSheet,
	BS_WorksPanels,
	BS_Container,	//The slum's, a storey of one on a storey of another.
	BS_WeldedPlate,
	BS_OldCapsule,
	BS_ShackSheet,	//A shack's (IsShackStyle), mostly grey and blue,
	BS_RustedShack,	//or mostly rust.

	BS_Max,
};


struct SBuildingStyle
{
	const char*		szName;
	uint16			uiWall;
	uint16			uiFrame;	//Round the windows and between their panes.
	uint16			uiGlass;
	EWindowShape	eWindow;
	uint16			uiFloor;
	uint16			uiRoof;
	uint16			uiParapet;
	uint16			uiLining;	//What its outside walls are seen to be from inside.
};


//What the inside walls and the floor of a room are.
enum EInsideFinish
{
	IF_Plaster,
	IF_Panels,
	IF_Tiles,
	IF_Concrete,
	IF_Sheet,
	IF_Partition,	//An office's, glass above and steel below.
	IF_Neon,		//Dark steel with a lit tube along it.

	IF_Max,
};


enum EInsideFloor
{
	IL_Style,		//The building's style's.
	IL_Carpet,
	IL_Tile,
	IL_Concrete,
	IL_Patterned,	//Carpet.
	IL_Lino,
	IL_Raised,		//Tiles with the cables under them.
	IL_Tread,		//Steel plate.
	IL_Lit,			//A club's, that lights up.

	IL_Max,
};


//What a game cell of a lot is.
enum EBuildingPart
{
	BP_None,		//Nothing's there.
	BP_Storey,		//Some of a storey: floor, with walls on the outside.
	BP_Roof,
	BP_StairFoot,	//The lower half of a flight of stairs, going up away from its side.
	BP_StairHead,
	BP_StairWell,	//Over the last flight, on the top storey: over its foot,
	BP_StairTop,	//and where it comes up.
	BP_Lift,		//Its doors are on its side.  Those of its walls that are outside ones are glass.
	BP_Yard,		//Open ground.
	BP_Post,		//Under what's built with its ground storey open.
};


//What a unit's stairs are made of.
enum EStairKind
{
	SK_Concrete,
	SK_Steel,

	SK_Max,
};


//What is in a storey's outside wall, on one side.
enum EWallOpening
{
	WO_Window,
	WO_Door,
	WO_GlassDoor,	//As wide as that, a shop's.
	WO_DoubleDoor,	//Two leaves that slide apart, in steel, or in glass if its front's WF_Lit.
	WO_Shop,		//A shop's window, which has a small sign over it, or its shutter down.
	WO_Shutter,		//As wide as a lorry, with its neighbours.
	WO_Blank,		//Another building is against it.
};


//What an outside wall shows where there's a window.
enum EWallFront
{
	WF_Dark,
	WF_Lit,
	WF_Fan,			//A cooling fan in its housing in place of the window.  A shop's is a shutter.
	WF_Blind,		//Lit behind blinds.
	WF_Pipe,		//No window, and a fat pipe going up.
	WF_Panel,		//No window at all.
	WF_Vents,		//Rows of louvres.
	WF_Cables,		//A bundle of them going up, through a box at every storey.
	WF_Hatch,		//A steel one that a man could get through.
	WF_Boarded,
	WF_Small,		//One that's small and high up,
	WF_SmallLit,
	WF_Pair,		//two narrow ones side by side,
	WF_PairLit,
	WF_Tall,		//and one the whole height of the storey, as a stair's is.
	WF_TallLit,
	WF_Garage,		//Only of a shutter's: a door of panels in place of it.  A shop's WF_Blind is one lit warmly.

	WF_Max,
};


//Whether it's something that a building's layout has on a wall in place of its style's window.
inline bool	IsWallPiece(int32 iFront) { return (iFront >= WF_Panel) && (iFront < WF_Garage); }


enum ERoofThing
{
	RT_None,
	RT_AirConditioner,
	RT_Vent,
	RT_Antenna,		//With the red lamp a tall building needs.
	RT_Dish,
	RT_Billboard,	//Facing its side.
	RT_Skylight,
	RT_SawLow,		//Half a tooth of a works' roof, going up to the east, in the pattern too.
	RT_SawHigh,		//The other half, with glass down its east side.
	RT_Sheet,		//Going up from its edges for a game cell and flat from there, in sheet steel,
	RT_Glass,		//or in glass, which is lit by the room under it.
	RT_Shack,		//All of it going down to its side, in sheets,
	RT_WideShack,	//or only half as steeply.

	RT_Max,
};


//Whether the roof slopes, from its edges up or all one way.
inline bool	IsPitchedRoof(int32 iThing) { return iThing >= RT_Sheet; }
inline bool	IsShackStyle(int32 iStyle) { return (iStyle == BS_ShackSheet) || (iStyle == BS_RustedShack); }


enum EIndoorThing
{
	IT_None,
	IT_Column,		//In the storey's pattern.
	IT_Desk,		//With a chair, and most with a terminal.
	IT_Mainframe,
	IT_TapeDrive,
	IT_Shelf,
	IT_Bunk,
	IT_Machine,
	IT_Bench,
	IT_Crate,

	IT_Max,
};


enum EYardKind
{
	YK_Earth,
	YK_Grass,
	YK_Path,
	YK_Slab,		//Concrete, to drive on.
	YK_Tarmac,
	YK_Gravel,
	YK_Water,
	YK_PatchyGrass,
	YK_DryGrass,
	YK_Canal,		//Water with no ground under it: that's the canal's foundation (MakeCanalPattern).

	YK_Max,
};


enum EYardThing
{
	YT_None,
	YT_Bench,
	YT_CarNose,		//Half a vehicle, its end at its side, in the order the props are.
	YT_CarTail,
	YT_SaloonNose,
	YT_SaloonTail,
	YT_VanNose,
	YT_VanTail,
	YT_TruckNose,
	YT_TruckTail,
	YT_BayLine,		//Only its painted lines, in the ground's pattern.
	YT_Weeds,
	YT_Rubbish,
	YT_Drum,		//With a fire in it.
	YT_Post,		//The foot of one, in the ground's pattern.

	YT_Max,
};


//All that a cell of a lot is made from: cells with the same features are the same pattern.  A mask has a bit for each
//ECitySide.
struct SBuildingFeatures
{
	uint8	uiPart;			//EBuildingPart.
	uint8	uiStyle;
	uint8	uiUpper;		//The upper of a storey's two levels.
	uint8	uiWalls;		//The sides with an outside wall, or a roof's parapet, or a yard's fence.
	uint8	uiBlank;		//Those of them another building is against.  A yard's: those that a line's painted along.  A saw-toothed roof's: its teeth's ends.
	uint8	uiOpening;		//EWallOpening of uiSide, the other walls having windows.  A yard's is WO_Door if the fence on uiSide has a gate.
	uint8	uiSide;
	uint8	uiFront;		//EWallFront of its windows, or its shop's.  ROOF_TERRACE for a roof that's one, and LIFT_GOODS for such a lift.
	uint8	uiThing;		//ERoofThing, EIndoorThing, EYardThing or EStairKind by the part.
	uint8	uiYard;			//EYardKind.  A shack's roof's: how many game cells it's in from its low side.
	uint8	uiBottom;		//The ground is under it, for a stair or a lift.
	uint8	uiInside;		//A roof's corners where only the game cell across from it is lower, each after its side; or the sides with an inside wall, north and west, up BUILDING_WAY_SHIFT those of them with a way through, and BUILDING_CORNER.
	uint8	uiInsideDoor;	//Those with a door in the way, and BUILDING_VAULT_SHIFT up those of them that are a vault's.
	uint8	uiFinish;		//EInsideFinish.
	uint8	uiFloor;		//EInsideFloor.
	uint8	uiBars;			//Those inside walls that are bars, with their doors, and BUILDING_CORNER if it is: a cell's.
	uint8	uiBandEnds;		//The outside walls whose band of windows (WS_Ribbon) ends in it, on the left seen from outside.
};


#define BUILDING_WAY_SHIFT	4
#define BUILDING_VAULT_SHIFT	4
#define BUILDING_CORNER		0x40	//With no inside wall of its own, but those of the game cells to its north and west meet at its corner.
#define GATE_LEAF			5	//Fine cells that the leaf of a gate in a yard's fence is long.
#define ROOF_TERRACE		1	//With a fence round it.
#define LIFT_GOODS			1	//With wide doors in a yellow frame.
#define SHACK_ROOF_LOW		2	//Fine cells from a shack's ceiling to over the lowest of its roof,
#define SHACK_ROOF_RUN		4	//and how far in from there each step up of one is,
#define SHACK_ROOF_WIDE		8	//or of a wide one.


bool	IsLitFront(uint8 uiFront);
bool	IsShackRoofThing(int32 iThing);
bool	IsSheetRoof(const SBuildingFeatures* psFeatures);		//Flat sheets that go out over the walls, with no parapet: a stack's.
int32	GetShackRoofTop(const SBuildingFeatures* psFeatures, int32 iFineIn);		//Over its ceiling.
bool		CanHaveFan(const SBuildingStyle* psStyle);
void	MakeBuildingPattern(SBuildingFeatures* psFeatures, SFinePattern* psPattern);
bool	GetBuildingProp(SBuildingFeatures* psFeatures, uint16* puiProp, uint8* puiTurn);


extern const SBuildingStyle		gasBuildingStyles[BS_Max];
bool	IsDoorOpening(uint8 uiOpening);


#endif // __BUILDING_PATTERNS_H__

