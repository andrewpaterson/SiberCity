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
#ifndef __PEOPLE_TABLES_H__
#define __PEOPLE_TABLES_H__
#include "BaseLib/PrimitiveTypes.h"


//Written by "PaintCity people finish", as the pictures in Pictures/People are.  Change them there.


enum EPersonBuild
{
	PB_Man,
	PB_Woman,
	PB_Child,

	PB_Max,
};


//What's put together to make a person.
enum EPersonSlot
{
	PS_Legs,
	PS_Middle,
	PS_Top,
	PS_Pack,
	PS_Head,

	PS_Max,
};


//What a pixel of one is of.  A shin is whatever the middle over it has there.
enum EPersonTag
{
	PT_Skin,
	PT_Hair,
	PT_Cloth,
	PT_Trim,
	PT_Dark,
	PT_Metal,
	PT_Light,
	PT_Shin,
	PT_Under,

	PT_Max,
};


enum EPersonHead
{
	WH_ShortHair,
	WH_LongHair,
	WH_Bob,
	WH_TiedHair,
	WH_Shaved,
	WH_Mohawk,
	WH_Hood,
	WH_Cap,
	WH_Beanie,
	WH_Visor,
	WH_Goggles,
	WH_Headset,
	WH_GasMask,
	WH_Helmet,
	WH_LampHelmet,
	WH_Wrap,
	WH_SchoolCap,
	WH_PeakedCap,
	WH_EnforcerHelmet,

	WH_Max,
};


enum EPersonTop
{
	WT_PaddedJacket,
	WT_CroppedJacket,
	WT_Vest,
	WT_HoodedTop,
	WT_WorkShirt,
	WT_SuitJacket,
	WT_Blouse,
	WT_TShirt,
	WT_SchoolBlazer,
	WT_Cardigan,
	WT_TightSuit,
	WT_MeshTop,
	WT_GangJacket,
	WT_Bare,
	WT_MedicJacket,
	WT_Coat,
	WT_Dress,
	WT_Robe,
	WT_BoilerSuit,
	WT_Armour,
	WT_PrisonOveralls,
	WT_WarderUniform,
	WT_EnforcerArmour,

	WT_Max,
};


enum EPersonMiddle
{
	WM_CargoTrousers,
	WM_SlimTrousers,
	WM_SuitTrousers,
	WM_Shorts,
	WM_Skirt,
	WM_WorkTrousers,
	WM_TightTrousers,
	WM_MeshLeggings,
	WM_StrappedTrousers,
	WM_Towel,
	WM_Bare,
	WM_Coat,
	WM_Dress,
	WM_Robe,
	WM_BoilerSuit,
	WM_Armour,
	WM_PrisonOveralls,
	WM_WarderUniform,
	WM_EnforcerArmour,

	WM_Max,
};


enum EPersonLegs
{
	WL_HeavyBoots,
	WL_Trainers,
	WL_Shoes,
	WL_StrappedBoots,
	WL_Sandals,
	WL_Bare,
	WL_Armour,

	WL_Max,
};


enum EPersonPack
{
	WP_Rucksack,
	WP_RadioPack,
	WP_CouriersBox,
	WP_ToolRoll,
	WP_BabySling,
	WP_Blanket,

	WP_Max,
};


//Legs and arms, in the pairs that mean something.
enum EPersonPose
{
	PO_Standing,
	PO_StandingForward,
	PO_StandingToHead,
	PO_StandingReaching,
	PO_StandingInPockets,
	PO_Leaning,
	PO_LeaningToHead,
	PO_LeaningInPockets,
	PO_Walking,
	PO_WalkingForward,
	PO_WalkingToHead,
	PO_WalkingInPockets,
	PO_Dawdling,
	PO_DawdlingToHead,
	PO_DawdlingInPockets,
	PO_Running,
	PO_RunningForward,
	PO_Sitting,
	PO_SittingForward,
	PO_SittingToHead,
	PO_SittingReaching,
	PO_CrouchingForward,
	PO_CrouchingReaching,
	PO_SittingTypingRight,
	PO_SittingTypingLeft,
	PO_StandingHolding,
	PO_StandingOffering,
	PO_StandingPanLow,
	PO_StandingPanHigh,
	PO_StandingHammerHigh,
	PO_StandingHammerHalf,
	PO_StandingHammerLow,
	PO_StandingPulling,
	PO_StandingWritingIn,
	PO_StandingWritingOut,
	PO_StoopingWipingNear,
	PO_StoopingWipingOut,
	PO_StoopingWipingFar,
	PO_StoopingWipingIn,
	PO_StandingLifting,
	PO_BendingTending,
	PO_BendingTendingOut,
	PO_BendingTendingUp,
	PO_StoopingWelding,
	PO_StandingBowed,
	PO_WalkingBowed,
	PO_StandingEmbracing,
	PO_CrouchingCovering,
	PO_StandingHandsUp,
	PO_StandingAiming,
	PO_StandingAimingLong,
	PO_StandingGunLow,
	PO_WalkingGunLow,
	PO_StandingRaising,
	PO_FallingHit,
	PO_FallingKneeling,
	PO_FallingOnHands,
	PO_Fallen,
	PO_Lying,

	PO_Max,
};


#define PERSON_LEG_FRAMES		35
#define PERSON_ARM_FRAMES		58
#define PERSON_FACES			2		//Seen from the front, and from behind.
#define PERSON_NEAR_UNITS		8		//Of a fine cell further south and east.
#define PERSON_NEAR_MIDDLE		128
#define PERSON_FULL_COLOUR		190		//A set colour's brightest part, at 100 percent.


//Which of its slot's frames a pose is, from one and for as many as a walk has.
struct SPersonPose
{
	uint8	uiLegs;
	uint8	uiLegFrames;
	uint8	uiArms;
	uint8	uiArmFrames;
};


//Where a joint is from another, in pixels, and in PERSON_NEAR_UNITS.
struct SPersonJoint
{
	int8	iX;
	int8	iY;
	int8	iNear;
};


//How a slot's sheets are laid out: how many frames, and how far a picture goes from its joint.
struct SPersonSlot
{
	const char*			szFolder;
	const char* const*	paszStyles;
	uint8				uiStyles;
	uint8				uiFrames;
	uint8				uiLeft;
	uint8				uiUp;
	uint8				uiWidth;
	uint8				uiHeight;
};


extern const SPersonPose	gasPersonPoses[PO_Max];
extern const SPersonSlot	gasPersonSlots[PS_Max];
extern const SPersonJoint	gaaasPersonHips[PB_Max][PERSON_FACES][PERSON_LEG_FRAMES];		//From the feet's place.
extern const SPersonJoint	gaaasPersonHeads[PB_Max][PERSON_FACES][PERSON_ARM_FRAMES];		//From the hips.
extern const SPersonJoint	gaaasPersonHands[PB_Max][PERSON_FACES][PERSON_ARM_FRAMES];		//What's carried in front or worked with, from the hips.
extern const SPersonJoint	gaaasPersonTurnedHands[PB_Max][PERSON_FACES * 2][PERSON_ARM_FRAMES];	//The same of whoever's turned: TURNED_FACES.
extern const uint8			gauiPersonHeadFrames[PERSON_ARM_FRAMES];
extern const uint8			gauiPersonPackFrames[PERSON_ARM_FRAMES];
extern const uint8			gauiPersonShins[WM_Max];		//EPersonTag, that a middle has on the shins under it.


#endif // __PEOPLE_TABLES_H__
