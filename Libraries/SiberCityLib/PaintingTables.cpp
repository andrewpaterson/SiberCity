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
#include "PaintingTables.h"
#include "PersonWear.h"


//Written by scripts/peoplepainted/gamesheets.py, as the pictures in Pictures/People/Painted are.  Change them there.


const SPersonPose	gasPaintingPoses[PO_Max] =
{
	{0, 1, 0, 1},	//Standing
	{1, 1, 1, 1},	//StandingForward
	{2, 1, 2, 1},	//StandingToHead
	{3, 1, 3, 1},	//StandingReaching
	{4, 1, 4, 1},	//StandingInPockets
	{5, 1, 5, 1},	//Leaning
	{6, 1, 6, 1},	//LeaningToHead
	{7, 1, 7, 1},	//LeaningInPockets
	{22, 8, 22, 8},	//Walking
	{22, 8, 8, 1},	//WalkingForward
	{22, 8, 9, 1},	//WalkingToHead
	{22, 8, 10, 1},	//WalkingInPockets
	{22, 8, 11, 1},	//Dawdling
	{22, 8, 12, 1},	//DawdlingToHead
	{22, 8, 13, 1},	//DawdlingInPockets
	{30, 8, 30, 8},	//Running
	{30, 8, 14, 1},	//RunningForward
	{15, 1, 15, 1},	//Sitting
	{16, 1, 16, 1},	//SittingForward
	{17, 1, 17, 1},	//SittingToHead
	{18, 1, 18, 1},	//SittingReaching
	{19, 1, 19, 1},	//CrouchingForward
	{20, 1, 20, 1},	//CrouchingReaching
	{21, 1, 21, 1},	//Lying
};


const SPaintingCell	gasPaintingCells[PP_Max] =
{
	{28, 33, 52, 46, PAINTING_FRAMES},
	{28, 30, 52, 59, PAINTING_FRAMES},
	{28, 31, 54, 46, PAINTING_FRAMES},
	{13, 10, 26, 22, PAINTING_HEAD_FRAMES},
};


const SPersonPainting	gasPersonPaintings[PERSON_PAINTINGS] =
{
	{
		"worker", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_LampHelmet) | PAINTING_BIT(WH_Helmet),
		PAINTING_BIT(WT_BoilerSuit),
		PAINTING_BIT(WM_BoilerSuit),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		PAINTING_BIT(WP_RadioPack),
	},
	{
		"drifter", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Bob) | PAINTING_BIT(WH_ShortHair),
		PAINTING_BIT(WT_CroppedJacket) | PAINTING_BIT(WT_HoodedTop),
		PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"executive", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_ShortHair) | PAINTING_BIT(WH_Headset) | PAINTING_BIT(WH_TiedHair),
		PAINTING_BIT(WT_SuitJacket),
		PAINTING_BIT(WM_SuitTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"singer", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_LongHair),
		PAINTING_BIT(WT_Dress),
		PAINTING_BIT(WM_Dress),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"punk", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Mohawk),
		PAINTING_BIT(WT_Vest) | PAINTING_BIT(WT_CroppedJacket) | PAINTING_BIT(WT_HoodedTop),
		PAINTING_BIT(WM_CargoTrousers) | PAINTING_BIT(WM_Skirt),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"courier", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Hood),
		PAINTING_BIT(WT_HoodedTop),
		PAINTING_BIT(WM_WorkTrousers) | PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		PAINTING_BIT(WP_CouriersBox),
	},
	{
		"operator", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Headset),
		PAINTING_BIT(WT_Blouse),
		PAINTING_BIT(WM_Skirt),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"scavenger", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_GasMask),
		PAINTING_BIT(WT_PaddedJacket),
		PAINTING_BIT(WM_CargoTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		PAINTING_BIT(WP_Rucksack),
	},
	{
		"mechanic", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Cap),
		PAINTING_BIT(WT_WorkShirt) | PAINTING_BIT(WT_Vest) | PAINTING_BIT(WT_Cardigan),
		PAINTING_BIT(WM_WorkTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"seer", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Wrap),
		PAINTING_BIT(WT_Robe),
		PAINTING_BIT(WM_Robe),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"bruiser", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Shaved),
		PAINTING_BIT(WT_TShirt),
		PAINTING_BIT(WM_Shorts),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"guard", PB_Man, true, PERSON_CLOTHS,
		PAINTING_BIT(WH_Helmet),
		PAINTING_BIT(WT_Armour),
		PAINTING_BIT(WM_Armour),
		PAINTING_BIT(WL_Armour),
		0,
	},
	{
		"runner", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Visor) | PAINTING_BIT(WH_Goggles) | PAINTING_BIT(WH_GasMask) | PAINTING_BIT(WH_Mohawk),
		PAINTING_BIT(WT_Vest),
		PAINTING_BIT(WM_CargoTrousers) | PAINTING_BIT(WM_Shorts),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"grandmother", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_TiedHair) | PAINTING_BIT(WH_ShortHair),
		PAINTING_BIT(WT_Cardigan),
		PAINTING_BIT(WM_Skirt),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"student", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Beanie) | PAINTING_BIT(WH_LongHair) | PAINTING_BIT(WH_Bob) | PAINTING_BIT(WH_Wrap),
		PAINTING_BIT(WT_SchoolBlazer),
		PAINTING_BIT(WM_SuitTrousers) | PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"teenager", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_SchoolCap) | PAINTING_BIT(WH_Cap) | PAINTING_BIT(WH_Beanie),
		PAINTING_BIT(WT_SchoolBlazer),
		PAINTING_BIT(WM_Skirt),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		PAINTING_BIT(WP_Rucksack),
	},
	{
		"pilot", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Goggles) | PAINTING_BIT(WH_Visor) | PAINTING_BIT(WH_Headset),
		PAINTING_BIT(WT_HoodedTop) | PAINTING_BIT(WT_CroppedJacket),
		PAINTING_BIT(WM_CargoTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"loader", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Hood),
		PAINTING_BIT(WT_PaddedJacket) | PAINTING_BIT(WT_HoodedTop),
		PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"docker", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Cap) | PAINTING_BIT(WH_SchoolCap),
		PAINTING_BIT(WT_TShirt) | PAINTING_BIT(WT_WorkShirt),
		PAINTING_BIT(WM_WorkTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"child", PB_Child, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Beanie) | PAINTING_BIT(WH_ShortHair) | PAINTING_BIT(WH_LongHair) | PAINTING_BIT(WH_Bob) | PAINTING_BIT(WH_TiedHair) | PAINTING_BIT(WH_Shaved) | PAINTING_BIT(WH_Mohawk) | PAINTING_BIT(WH_Cap) | PAINTING_BIT(WH_Hood) | PAINTING_BIT(WH_Wrap) | PAINTING_BIT(WH_Visor) | PAINTING_BIT(WH_Goggles) | PAINTING_BIT(WH_Headset) | PAINTING_BIT(WH_GasMask),
		PAINTING_BIT(WT_PaddedJacket) | PAINTING_BIT(WT_CroppedJacket),
		PAINTING_BIT(WM_CargoTrousers) | PAINTING_BIT(WM_SlimTrousers) | PAINTING_BIT(WM_SuitTrousers) | PAINTING_BIT(WM_WorkTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"schoolchild", PB_Child, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_SchoolCap) | PAINTING_BIT(WH_Cap),
		PAINTING_BIT(WT_SchoolBlazer),
		PAINTING_BIT(WM_Shorts) | PAINTING_BIT(WM_Skirt),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		PAINTING_BIT(WP_Rucksack),
	},
	{
		"homewoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_TShirt),
		PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"homewoman2", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_TShirt),
		PAINTING_BIT(WM_Shorts),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"officewoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_SuitJacket),
		PAINTING_BIT(WM_SuitTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"workwoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_WorkShirt),
		PAINTING_BIT(WM_WorkTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		PAINTING_BIT(WP_ToolRoll),
	},
	{
		"boilerwoman", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_LampHelmet) | PAINTING_BIT(WH_Helmet),
		PAINTING_BIT(WT_BoilerSuit),
		PAINTING_BIT(WM_BoilerSuit),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"guardwoman", PB_Woman, true, PERSON_CLOTHS,
		PAINTING_BIT(WH_Visor) | PAINTING_BIT(WH_Helmet),
		PAINTING_BIT(WT_Armour),
		PAINTING_BIT(WM_Armour),
		PAINTING_BIT(WL_Armour),
		0,
	},
	{
		"medicwoman", PB_Woman, false, PERSON_CLOTH_MEDICAL,
		0,
		PAINTING_BIT(WT_Coat),
		PAINTING_BIT(WM_Coat),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"homeman", PB_Man, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_TShirt),
		PAINTING_BIT(WM_SlimTrousers) | PAINTING_BIT(WM_Shorts),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"robeman", PB_Man, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Robe),
		PAINTING_BIT(WM_Robe),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"robewoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Robe),
		PAINTING_BIT(WM_Robe),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"medicman", PB_Man, false, PERSON_CLOTH_MEDICAL,
		0,
		PAINTING_BIT(WT_Coat),
		PAINTING_BIT(WM_Coat),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"medicoveralls", PB_Man, false, PERSON_CLOTH_MEDICAL,
		0,
		PAINTING_BIT(WT_BoilerSuit),
		PAINTING_BIT(WM_BoilerSuit),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"hoodchild", PB_Child, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_HoodedTop),
		PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"dresschild", PB_Child, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Dress),
		PAINTING_BIT(WM_Dress),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"homechild", PB_Child, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_TShirt),
		PAINTING_BIT(WM_Shorts) | PAINTING_BIT(WM_SlimTrousers),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"coatman", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Visor),
		PAINTING_BIT(WT_Coat),
		PAINTING_BIT(WM_Coat),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"coatwoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Coat),
		PAINTING_BIT(WM_Coat),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"suitwoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_TightSuit),
		PAINTING_BIT(WM_TightTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"suitman", PB_Man, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_TightSuit),
		PAINTING_BIT(WM_TightTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"suitwoman2", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_LongHair),
		PAINTING_BIT(WT_TightSuit),
		PAINTING_BIT(WM_TightTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"meshwoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_MeshTop),
		PAINTING_BIT(WM_TightTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"meshman", PB_Man, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_MeshTop),
		PAINTING_BIT(WM_CargoTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"meshwoman2", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_CroppedJacket),
		PAINTING_BIT(WM_MeshLeggings),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"gangwoman", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_LongHair),
		PAINTING_BIT(WT_GangJacket),
		PAINTING_BIT(WM_StrappedTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"gangman", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Mohawk),
		PAINTING_BIT(WT_GangJacket),
		PAINTING_BIT(WM_StrappedTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"gangwoman2", PB_Woman, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_LongHair),
		PAINTING_BIT(WT_GangJacket),
		PAINTING_BIT(WM_StrappedTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"gangman2", PB_Man, false, PERSON_CLOTHS,
		PAINTING_BIT(WH_Shaved),
		PAINTING_BIT(WT_GangJacket),
		PAINTING_BIT(WM_StrappedTrousers),
		PAINTING_BIT(WL_HeavyBoots) | PAINTING_BIT(WL_Trainers) | PAINTING_BIT(WL_Shoes) | PAINTING_BIT(WL_StrappedBoots),
		0,
	},
	{
		"towelwoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Bare),
		PAINTING_BIT(WM_Towel),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"towelman", PB_Man, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Bare),
		PAINTING_BIT(WM_Towel),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"barewoman", PB_Woman, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Bare),
		PAINTING_BIT(WM_Bare),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"bareman", PB_Man, false, PERSON_CLOTHS,
		0,
		PAINTING_BIT(WT_Bare),
		PAINTING_BIT(WM_Bare),
		PAINTING_BIT(WL_Sandals) | PAINTING_BIT(WL_Bare),
		0,
	},
	{
		"pack radio woman", PB_Woman, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_RadioPack),
	},
	{
		"pack radio child", PB_Child, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_RadioPack),
	},
	{
		"pack box woman", PB_Woman, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_CouriersBox),
	},
	{
		"pack box child", PB_Child, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_CouriersBox),
	},
	{
		"pack roll man", PB_Man, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_ToolRoll),
	},
	{
		"pack roll child", PB_Child, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_ToolRoll),
	},
	{
		"pack blanket man", PB_Man, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_Blanket),
	},
	{
		"pack blanket woman", PB_Woman, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_Blanket),
	},
	{
		"pack blanket child", PB_Child, false, PERSON_CLOTHS,
		0,
		0,
		0,
		0,
		PAINTING_BIT(WP_Blanket),
	},
};


const SPaintingJoints	gaaasPaintingJoints[PERSON_PAINTINGS][PERSON_FACES][PAINTING_FRAMES] =
{
	//Worker
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -24, 0}, {1, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -25, 0}, {1, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -18, 4}}, {{0, -22, 0}, {3, -18, 4}}, {{0, -23, 0}, {3, -18, 4}}, {{1, -20, 0}, {2, -18, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{0, -23, 0}, {3, -18, 4}}, {{0, -22, 0}, {3, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -23, 0}, {-1, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-4, -20, -4}}, {{0, -22, 0}, {-4, -19, -4}}, {{0, -21, 0}, {-4, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Drifter
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{-1, -24, 0}, {1, -20, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -21, 0}, {1, -20, 1}}, {{0, -23, 0}, {1, -18, 1}}, {{-1, -23, 0}, {1, -20, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -22, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -19, 4}}, {{1, -19, 0}, {3, -19, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{-1, -22, 0}, {3, -17, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-1, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Executive
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -24, 0}, {0, -20, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{-1, -22, 0}, {4, -18, 4}}, {{0, -21, 0}, {3, -21, 4}}, {{1, -20, 0}, {3, -20, 4}}, {{0, -21, 0}, {4, -18, 4}}, {{-1, -22, 0}, {4, -17, 4}}, {{-1, -21, 0}, {3, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-3, -18, -4}}, {{-1, -20, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Singer
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{-1, -20, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{1, -20, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{-1, -20, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{1, -21, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{1, -20, 0}, {-3, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -20, -4}}, {{0, -19, 0}, {-3, -20, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Punk
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -25, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{-1, -23, 0}, {4, -19, 4}}, {{0, -23, 0}, {3, -18, 4}}, {{1, -21, 0}, {2, -17, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{0, -24, 0}, {3, -17, 4}}, {{0, -23, 0}, {3, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Courier
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{-1, -25, 0}, {1, -19, 1}}, {{0, -24, 0}, {1, -19, 1}}, {{1, -22, 0}, {0, -19, 1}}, {{0, -23, 0}, {1, -19, 1}}, {{0, -24, 0}, {1, -20, 1}}, {{-1, -23, 0}, {1, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{-1, -22, 0}, {5, -19, 4}}, {{1, -21, 0}, {3, -18, 4}}, {{1, -21, 0}, {3, -18, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{0, -20, 0}, {3, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -23, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{0, -22, 0}, {-4, -19, -4}}, {{0, -22, 0}, {-4, -19, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{0, -22, 0}, {-5, -19, -4}}, {{-1, -21, 0}, {-4, -20, -4}}, {{0, -21, 0}, {-4, -19, -4}}},
	},
	//Operator
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -15, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -14, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{1, -21, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{1, -23, 0}, {-1, -18, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Scavenger
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -21, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{0, -22, 0}, {3, -19, 4}}, {{0, -23, 0}, {3, -18, 4}}, {{1, -19, 0}, {2, -19, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{0, -22, 0}, {3, -18, 4}}, {{0, -21, 0}, {3, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -23, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -21, -4}}, {{1, -22, 0}, {-4, -21, -4}}, {{0, -23, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-4, -20, -4}}, {{0, -22, 0}, {-3, -21, -4}}, {{0, -21, 0}, {-3, -22, -4}}},
	},
	//Mechanic
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -25, 0}, {1, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{-1, -25, 0}, {1, -18, 1}}, {{0, -22, 0}, {0, -21, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -18, 4}}, {{-1, -22, 0}, {4, -20, 4}}, {{-1, -22, 0}, {4, -20, 4}}, {{1, -21, 0}, {2, -18, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{-1, -22, 0}, {4, -20, 4}}, {{-1, -21, 0}, {4, -19, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{-1, -20, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Seer
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -17, 4}}, {{0, -22, 0}, {2, -16, 4}}, {{1, -19, 0}, {1, -16, 4}}, {{1, -21, 0}, {1, -15, 4}}, {{0, -22, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -17, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-2, -18, -4}}, {{-1, -21, 0}, {-1, -17, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -20, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Bruiser
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -25, 0}, {0, -21, 1}}, {{0, -24, 0}, {0, -21, 1}}, {{1, -22, 0}, {-1, -19, 1}}, {{0, -23, 0}, {0, -20, 1}}, {{0, -24, 0}, {0, -22, 1}}, {{0, -22, 0}, {0, -21, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -19, 0}, {3, -17, 4}}, {{-1, -21, 0}, {4, -17, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{1, -20, 0}, {2, -17, 4}}, {{0, -20, 0}, {3, -16, 4}}, {{-1, -21, 0}, {4, -17, 4}}, {{-1, -20, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -23, 0}, {-1, -18, -1}}, {{0, -21, 0}, {0, -21, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-4, -20, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{1, -21, 0}, {-4, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{-1, -20, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Guard
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -25, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -24, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{-1, -23, 0}, {4, -17, 4}}, {{-1, -23, 0}, {4, -17, 4}}, {{1, -20, 0}, {2, -18, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{0, -23, 0}, {3, -17, 4}}, {{-1, -22, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{-2, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -25, 0}, {0, -18, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -22, 0}, {-3, -20, -4}}, {{0, -23, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-4, -19, -4}}, {{-1, -22, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -21, -4}}},
	},
	//Runner
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -17, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -18, -4}}, {{-1, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Grandmother
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{0, -20, 0}, {2, -17, 4}}, {{1, -18, 0}, {1, -17, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{1, -22, 0}, {-1, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -19, 0}, {-2, -20, -4}}, {{-1, -19, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}},
	},
	//Student
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{-1, -25, 0}, {1, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{-1, -23, 0}, {1, -19, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{-1, -23, 0}, {4, -17, 4}}, {{-1, -22, 0}, {4, -19, 4}}, {{1, -20, 0}, {2, -18, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{0, -23, 0}, {3, -18, 4}}, {{-1, -22, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -22, 0}, {-3, -19, -4}}, {{1, -21, 0}, {-4, -20, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}},
	},
	//Teenager
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -16, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -16, 4}}, {{0, -23, 0}, {2, -19, 4}}, {{0, -23, 0}, {2, -18, 4}}, {{1, -19, 0}, {1, -17, 4}}, {{0, -23, 0}, {2, -15, 4}}, {{0, -24, 0}, {2, -17, 4}}, {{0, -21, 0}, {2, -17, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -18, -4}}, {{-2, -20, 0}, {-2, -18, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}},
	},
	//Pilot
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -23, 0}, {1, -19, 1}}, {{-1, -23, 0}, {1, -19, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{-1, -24, 0}, {1, -18, 1}}, {{-1, -23, 0}, {1, -19, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{-1, -24, 0}, {4, -18, 4}}, {{-1, -22, 0}, {4, -20, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{-1, -24, 0}, {4, -18, 4}}, {{-1, -22, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {-1, -17, -1}}, {{0, -23, 0}, {-1, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -22, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -21, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-3, -21, -4}}, {{0, -20, 0}, {-3, -21, -4}}},
	},
	//Loader
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -21, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{0, -22, 0}, {2, -16, 4}}, {{0, -21, 0}, {3, -19, 4}}, {{1, -19, 0}, {2, -17, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -17, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{-1, -19, 0}, {-1, -19, -4}}, {{-1, -19, 0}, {-2, -19, -4}}, {{-1, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}},
	},
	//Docker
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -25, 0}, {1, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{-1, -22, 0}, {4, -20, 4}}, {{0, -22, 0}, {3, -21, 4}}, {{0, -21, 0}, {3, -19, 4}}, {{0, -22, 0}, {3, -18, 4}}, {{0, -24, 0}, {3, -18, 4}}, {{-1, -22, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{1, -21, 0}, {-4, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-4, -19, -4}}, {{-1, -19, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Child
	{
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -3, 0}, {-8, -7, -13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{1, -13, 0}, {-1, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{-1, -14, 0}, {3, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -12, 0}, {2, -13, 3}}, {{0, -15, 0}, {2, -11, 3}}, {{0, -13, 0}, {2, -12, 3}}},
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -3, 0}, {8, 2, 13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -12, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{1, -14, 0}, {-1, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -12, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -14, -3}}},
	},
	//Schoolchild
	{
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -3, 0}, {-8, -7, -13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -14, 0}, {2, -11, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}},
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -3, 0}, {8, 2, 13}}, {{0, -13, 0}, {0, -13, 0}}, {{1, -13, 0}, {-1, -14, 0}}, {{1, -15, 0}, {-1, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{1, -13, 0}, {-1, -13, 0}}, {{1, -13, 0}, {-1, -14, 0}}, {{1, -15, 0}, {-1, -13, 0}}, {{1, -13, 0}, {-1, -14, 0}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -14, -3}}},
	},
	//Homewoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{1, -21, 0}, {-1, -18, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{-1, -21, 0}, {4, -17, 4}}, {{1, -19, 0}, {3, -17, 4}}, {{0, -21, 0}, {3, -16, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{-1, -22, 0}, {3, -15, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{1, -21, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Homewoman2
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{-1, -21, 0}, {2, -14, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{-1, -21, 0}, {4, -20, 4}}, {{1, -19, 0}, {4, -19, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{-1, -21, 0}, {2, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{1, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {1, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}},
	},
	//Officewoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{-1, -21, 0}, {4, -17, 4}}, {{1, -19, 0}, {2, -17, 4}}, {{0, -20, 0}, {3, -15, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}},
	},
	//Workwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{0, -22, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -17, 4}}, {{1, -18, 0}, {1, -17, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -16, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-1, -18, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}},
	},
	//Boilerwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -25, 0}, {0, -19, 1}}, {{-1, -24, 0}, {1, -18, 1}}, {{0, -21, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{-1, -24, 0}, {1, -19, 1}}, {{-1, -23, 0}, {1, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{-1, -22, 0}, {4, -17, 4}}, {{0, -20, 0}, {3, -16, 4}}, {{0, -21, 0}, {3, -15, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{1, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}, {{0, -20, 0}, {-2, -20, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Guardwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{-1, -24, 0}, {1, -18, 1}}, {{0, -23, 0}, {1, -18, 1}}, {{1, -21, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{-1, -23, 0}, {3, -15, 4}}, {{-1, -21, 0}, {3, -17, 4}}, {{1, -19, 0}, {2, -17, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{-1, -23, 0}, {3, -15, 4}}, {{0, -22, 0}, {2, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{1, -22, 0}, {-1, -18, -1}}, {{1, -22, 0}, {-1, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -18, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -19, 0}, {-3, -19, -4}}},
	},
	//Medicwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -16, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{-1, -22, 0}, {3, -15, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{-1, -22, 0}, {3, -15, 4}}, {{0, -21, 0}, {2, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{1, -21, 0}, {-1, -18, -1}}, {{1, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -18, -4}}, {{-1, -19, 0}, {-2, -19, -4}}, {{0, -18, 0}, {-2, -20, -4}}},
	},
	//Homeman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{-1, -24, 0}, {1, -20, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -25, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -21, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -19, 0}, {3, -19, 4}}, {{-1, -21, 0}, {4, -19, 4}}, {{0, -22, 0}, {4, -19, 4}}, {{1, -21, 0}, {4, -20, 4}}, {{1, -21, 0}, {4, -18, 4}}, {{0, -20, 0}, {4, -19, 4}}, {{-1, -20, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -25, 0}, {0, -18, -1}}, {{0, -24, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -20, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -21, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-3, -21, -4}}, {{0, -20, 0}, {-3, -21, -4}}},
	},
	//Robeman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -24, 0}, {0, -22, 1}}, {{-1, -24, 0}, {1, -23, 1}}, {{0, -24, 0}, {0, -21, 1}}, {{0, -24, 0}, {0, -22, 1}}, {{0, -25, 0}, {0, -22, 1}}, {{0, -24, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -22, 0}, {3, -16, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{1, -21, 0}, {2, -16, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -22, 0}, {3, -16, 4}}, {{0, -21, 0}, {3, -17, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{1, -23, 0}, {-2, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{1, -22, 0}, {-1, -18, -1}}, {{0, -23, 0}, {-1, -18, -1}}, {{0, -23, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Robewoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -24, 0}, {1, -21, 1}}, {{0, -25, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -25, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -15, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{1, -22, 0}, {0, -18, -1}}, {{1, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -18, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Medicman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{1, -20, 0}, {2, -17, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{0, -22, 0}, {3, -18, 4}}, {{1, -21, 0}, {3, -16, 4}}, {{1, -20, 0}, {2, -17, 4}}, {{-1, -22, 0}, {4, -17, 4}}, {{0, -22, 0}, {3, -17, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{-1, -22, 0}, {1, -19, -1}}, {{0, -20, 0}, {0, -20, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-2, -20, -4}}, {{-1, -21, 0}, {-2, -20, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{-1, -20, 0}, {-3, -20, -4}}},
	},
	//Medicoveralls
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -24, 0}, {1, -19, 1}}, {{-1, -24, 0}, {1, -19, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -18, 4}}, {{-1, -24, 0}, {4, -18, 4}}, {{-1, -22, 0}, {4, -19, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{-1, -22, 0}, {4, -17, 4}}, {{-1, -24, 0}, {4, -18, 4}}, {{-1, -22, 0}, {4, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -22, 0}, {-3, -20, -4}}, {{0, -22, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{-1, -22, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -21, -4}}},
	},
	//Hoodchild
	{
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -3, 0}, {-8, -7, -13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{-1, -15, 0}, {1, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{-1, -14, 0}, {3, -12, 3}}, {{-1, -13, 0}, {3, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{-1, -13, 0}, {3, -12, 3}}, {{-1, -14, 0}, {3, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}},
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -3, 0}, {8, 2, 13}}, {{0, -13, 0}, {0, -13, 0}}, {{1, -13, 0}, {-1, -14, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{-1, -12, 0}, {-1, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -12, -3}}, {{0, -12, 0}, {-2, -14, -3}}},
	},
	//Dresschild
	{
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -3, 0}, {-8, -7, -13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{-1, -15, 0}, {1, -13, 0}}, {{-1, -15, 0}, {1, -12, 0}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{-1, -13, 0}, {3, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{-1, -12, 0}, {3, -12, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{-1, -14, 0}, {3, -11, 3}}, {{0, -13, 0}, {2, -12, 3}}},
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -3, 0}, {8, 2, 13}}, {{0, -13, 0}, {0, -13, 0}}, {{1, -14, 0}, {-1, -13, 0}}, {{1, -15, 0}, {-1, -13, 0}}, {{1, -13, 0}, {-1, -14, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{1, -15, 0}, {-1, -13, 0}}, {{1, -13, 0}, {-1, -14, 0}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{-1, -12, 0}, {-1, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}},
	},
	//Homechild
	{
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{-2, -14, -3}, {0, -13, -1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -14, 0}, {0, -12, 1}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -6, 0}, {3, -10, 5}}, {{0, -3, 0}, {-8, -7, -13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{0, -15, 0}, {0, -13, 0}}, {{0, -15, 0}, {0, -12, 0}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{0, -14, 0}, {2, -12, 3}}, {{-1, -12, 0}, {3, -13, 3}}, {{0, -12, 0}, {2, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}, {{-1, -15, 0}, {3, -12, 3}}, {{0, -13, 0}, {2, -12, 3}}},
		{{{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{2, -13, 3}, {0, -12, 1}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -14, 0}, {0, -13, -1}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -11, 0}, {0, -13, 0}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -6, 0}, {-3, -13, -5}}, {{0, -3, 0}, {8, 2, 13}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -13, 0}}, {{0, -14, 0}, {0, -13, 0}}, {{0, -13, 0}, {0, -14, 0}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -11, 0}, {-2, -14, -3}}, {{0, -13, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}, {{0, -12, 0}, {-2, -13, -3}}},
	},
	//Coatman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{1, -23, 0}, {-1, -17, 1}}, {{1, -22, 0}, {-1, -19, 1}}, {{0, -24, 0}, {0, -19, 1}}, {{1, -24, 0}, {-1, -18, 1}}, {{1, -23, 0}, {-1, -17, 1}}, {{1, -23, 0}, {-1, -18, 1}}, {{1, -23, 0}, {-1, -19, 1}}, {{1, -23, 0}, {-1, -19, 1}}, {{0, -22, 0}, {3, -15, 4}}, {{0, -22, 0}, {3, -16, 4}}, {{0, -22, 0}, {3, -17, 4}}, {{0, -23, 0}, {3, -16, 4}}, {{0, -22, 0}, {3, -15, 4}}, {{0, -22, 0}, {3, -16, 4}}, {{0, -21, 0}, {3, -18, 4}}, {{0, -22, 0}, {3, -17, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{1, -23, 0}, {-1, -17, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -21, 0}, {-3, -18, -4}}, {{0, -23, 0}, {-3, -17, -4}}, {{1, -22, 0}, {-4, -17, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -20, -4}}},
	},
	//Coatwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{1, -21, 0}, {-1, -17, 1}}, {{1, -22, 0}, {-1, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{1, -21, 0}, {-1, -17, 1}}, {{1, -22, 0}, {-1, -17, 1}}, {{1, -20, 0}, {-1, -20, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -15, 4}}, {{-1, -19, 0}, {3, -17, 4}}, {{-1, -20, 0}, {3, -17, 4}}, {{-1, -19, 0}, {3, -16, 4}}, {{0, -19, 0}, {2, -15, 4}}, {{-1, -19, 0}, {3, -17, 4}}, {{0, -21, 0}, {2, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{-1, -22, 0}, {1, -18, -1}}, {{1, -19, 0}, {-1, -22, -1}}, {{1, -21, 0}, {-1, -19, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -20, 0}, {0, -20, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -19, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-3, -19, -4}}},
	},
	//Suitwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -25, 0}, {0, -18, 1}}, {{0, -23, 0}, {1, -19, 1}}, {{0, -21, 0}, {1, -19, 1}}, {{0, -23, 0}, {1, -18, 1}}, {{0, -24, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{3, -21, 0}, {-1, -14, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -17, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -17, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{1, -22, 0}, {-1, -17, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{1, -23, 0}, {-1, -18, -1}}, {{1, -21, 0}, {-1, -19, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{1, -22, 0}, {-1, -18, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{2, -21, 0}, {-2, -19, -1}}, {{0, -20, 0}, {-2, -18, -4}}, {{-1, -21, 0}, {-1, -18, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -17, 0}, {-2, -22, -4}}, {{-2, -16, 0}, {0, -22, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-1, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}},
	},
	//Suitman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{-1, -22, 0}, {1, -18, 1}}, {{-1, -22, 0}, {1, -20, 1}}, {{-1, -25, 0}, {1, -21, 1}}, {{-1, -24, 0}, {1, -22, 1}}, {{0, -22, 0}, {0, -22, 1}}, {{-1, -23, 0}, {1, -20, 1}}, {{-1, -25, 0}, {1, -21, 1}}, {{-1, -23, 0}, {1, -20, 1}}, {{0, -22, 0}, {3, -15, 4}}, {{-1, -19, 0}, {4, -17, 4}}, {{-3, -20, 0}, {6, -18, 4}}, {{-3, -21, 0}, {6, -18, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{-1, -19, 0}, {4, -17, 4}}, {{-3, -19, 0}, {6, -18, 4}}, {{-3, -21, 0}, {6, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{1, -21, 0}, {-1, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{2, -23, 0}, {-2, -19, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -19, 0}, {0, -21, -1}}, {{1, -21, 0}, {-1, -20, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-4, -18, -4}}, {{-1, -20, 0}, {-3, -20, -4}}, {{-1, -20, 0}, {-5, -19, -4}}, {{-1, -18, 0}, {-6, -20, -4}}, {{-1, -19, 0}, {-4, -20, -4}}, {{0, -20, 0}, {-4, -20, -4}}},
	},
	//Suitwoman2
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{-1, -18, 0}, {1, -20, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{3, -20, 0}, {-1, -15, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{0, -21, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -16, 4}}, {{0, -21, 0}, {2, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{1, -21, 0}, {-1, -18, -1}}, {{0, -20, 0}, {0, -20, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{1, -19, 0}, {-1, -20, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-1, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Meshwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{-1, -22, 0}, {1, -17, 1}}, {{-1, -23, 0}, {1, -18, 1}}, {{-1, -23, 0}, {1, -18, 1}}, {{0, -21, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -17, 1}}, {{-1, -23, 0}, {1, -18, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{1, -20, 0}, {1, -15, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{-2, -22, 0}, {3, -16, 4}}, {{-1, -22, 0}, {3, -16, 4}}, {{0, -19, 0}, {2, -17, 4}}, {{-1, -19, 0}, {2, -17, 4}}, {{-2, -22, 0}, {2, -16, 4}}, {{-1, -22, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{1, -22, 0}, {-1, -17, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -18, 0}, {0, -21, -1}}, {{0, -20, 0}, {0, -20, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-2, -16, -4}}, {{0, -21, 0}, {-2, -16, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -20, 0}, {-1, -20, -4}}, {{-1, -21, 0}, {-1, -17, -4}}, {{-2, -20, 0}, {-1, -17, -4}}, {{-1, -21, 0}, {-2, -18, -4}}, {{0, -22, 0}, {-2, -18, -4}}},
	},
	//Meshman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{-1, -22, 0}, {1, -18, 1}}, {{-1, -22, 0}, {1, -19, 1}}, {{-2, -24, 0}, {2, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-2, -24, 0}, {2, -18, 1}}, {{-1, -22, 0}, {1, -19, 1}}, {{1, -22, 0}, {2, -15, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{-2, -21, 0}, {5, -18, 4}}, {{-1, -21, 0}, {4, -18, 4}}, {{1, -20, 0}, {2, -17, 4}}, {{-1, -20, 0}, {4, -17, 4}}, {{-2, -21, 0}, {5, -18, 4}}, {{-1, -21, 0}, {4, -19, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{-1, -3, 0}, {13, 3, 20}}, {{1, -21, 0}, {-1, -19, -1}}, {{-1, -21, 0}, {1, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -18, 0}, {0, -22, -1}}, {{1, -20, 0}, {-1, -20, -1}}, {{1, -21, 0}, {-2, -20, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-2, -18, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-2, -20, -4}}, {{-1, -17, 0}, {-2, -23, -4}}, {{-1, -18, 0}, {-4, -22, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Meshwoman2
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{-1, -22, 0}, {1, -16, 1}}, {{-1, -22, 0}, {1, -17, 1}}, {{-2, -22, 0}, {2, -18, 1}}, {{-2, -23, 0}, {2, -17, 1}}, {{-1, -21, 0}, {1, -17, 1}}, {{-1, -22, 0}, {1, -17, 1}}, {{-2, -22, 0}, {2, -18, 1}}, {{-2, -22, 0}, {2, -18, 1}}, {{0, -20, 0}, {2, -15, 4}}, {{-1, -19, 0}, {3, -15, 4}}, {{-2, -21, 0}, {4, -15, 4}}, {{-3, -21, 0}, {5, -16, 4}}, {{-1, -19, 0}, {3, -16, 4}}, {{-2, -19, 0}, {4, -15, 4}}, {{-3, -19, 0}, {5, -16, 4}}, {{-2, -21, 0}, {4, -15, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{1, -22, 0}, {-1, -17, -1}}, {{0, -21, 0}, {-1, -19, -1}}, {{0, -23, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -21, 0}, {-1, -18, -1}}, {{0, -21, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{1, -22, 0}, {-1, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -17, 0}, {-2, -21, -4}}, {{1, -21, 0}, {-3, -19, -4}}, {{2, -20, 0}, {-4, -20, -4}}, {{1, -18, 0}, {-3, -20, -4}}, {{1, -19, 0}, {-3, -19, -4}}, {{1, -21, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-2, -20, -4}}},
	},
	//Gangwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -18, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{-2, -19, 0}, {4, -16, 4}}, {{-3, -19, 0}, {5, -16, 4}}, {{-3, -22, 0}, {5, -14, 4}}, {{-3, -22, 0}, {5, -15, 4}}, {{-3, -18, 0}, {5, -17, 4}}, {{-3, -18, 0}, {5, -17, 4}}, {{-3, -21, 0}, {5, -15, 4}}, {{-3, -21, 0}, {5, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -22, 0}, {0, -17, -1}}, {{-1, -21, 0}, {1, -18, -1}}, {{0, -23, 0}, {0, -17, -1}}, {{-1, -21, 0}, {1, -19, -1}}, {{-1, -20, 0}, {1, -19, -1}}, {{-1, -21, 0}, {1, -18, -1}}, {{0, -23, 0}, {0, -17, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{-1, -21, 0}, {-1, -19, -4}}, {{-1, -22, 0}, {-2, -20, -4}}, {{-3, -23, 0}, {-1, -20, -4}}, {{-2, -20, 0}, {-2, -23, -4}}, {{-2, -22, 0}, {-2, -21, -4}}, {{-1, -21, 0}, {-2, -20, -4}}, {{0, -18, 0}, {-2, -20, -4}}},
	},
	//Gangman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{1, -22, 0}, {-1, -18, 1}}, {{0, -21, 0}, {0, -21, 1}}, {{0, -24, 0}, {0, -20, 1}}, {{0, -23, 0}, {0, -20, 1}}, {{1, -22, 0}, {-1, -19, 1}}, {{1, -23, 0}, {-1, -19, 1}}, {{0, -24, 0}, {0, -20, 1}}, {{0, -22, 0}, {0, -21, 1}}, {{-1, -20, 0}, {4, -17, 4}}, {{-3, -18, 0}, {6, -20, 4}}, {{-3, -22, 0}, {6, -19, 4}}, {{-3, -20, 0}, {7, -21, 4}}, {{-1, -20, 0}, {5, -18, 4}}, {{-2, -18, 0}, {5, -20, 4}}, {{-3, -19, 0}, {6, -21, 4}}, {{-3, -20, 0}, {6, -20, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{-1, -20, 0}, {1, -20, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{-1, -22, 0}, {1, -20, -1}}, {{-1, -18, 0}, {1, -23, -1}}, {{0, -20, 0}, {0, -20, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {0, -22, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-2, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-3, -19, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Gangwoman2
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{-1, -22, 0}, {1, -18, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{-1, -23, 0}, {1, -18, 1}}, {{1, -20, 0}, {1, -15, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{1, -18, 0}, {2, -17, 4}}, {{-1, -19, 0}, {3, -16, 4}}, {{-2, -19, 0}, {4, -17, 4}}, {{-1, -21, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{1, -22, 0}, {-1, -17, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{-2, -21, 0}, {2, -19, -1}}, {{-1, -21, 0}, {1, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -20, -4}}, {{0, -20, 0}, {-1, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}},
	},
	//Gangman2
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{-2, -23, 0}, {2, -17, 1}}, {{-2, -22, 0}, {2, -19, 1}}, {{-3, -24, 0}, {3, -19, 1}}, {{-3, -24, 0}, {3, -18, 1}}, {{-2, -22, 0}, {2, -18, 1}}, {{-2, -23, 0}, {2, -18, 1}}, {{-3, -24, 0}, {3, -19, 1}}, {{-3, -22, 0}, {3, -20, 1}}, {{-1, -22, 0}, {4, -15, 4}}, {{-2, -21, 0}, {5, -17, 4}}, {{-3, -21, 0}, {6, -22, 4}}, {{-2, -24, 0}, {5, -20, 4}}, {{-2, -20, 0}, {5, -22, 4}}, {{-2, -18, 0}, {5, -23, 4}}, {{-3, -22, 0}, {6, -22, 4}}, {{-2, -23, 0}, {5, -20, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{-1, -22, 0}, {1, -19, -1}}, {{0, -24, 0}, {0, -18, -1}}, {{-2, -22, 0}, {3, -20, -1}}, {{-1, -20, 0}, {2, -20, -1}}, {{-1, -22, 0}, {1, -18, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -22, 0}, {-3, -18, -4}}, {{0, -21, 0}, {-3, -18, -4}}, {{-1, -22, 0}, {-3, -20, -4}}, {{-1, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-4, -19, -4}}},
	},
	//Towelwoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{-1, -23, 0}, {1, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{-1, -21, 0}, {3, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -16, 4}}, {{-1, -20, 0}, {3, -15, 4}}, {{-1, -21, 0}, {3, -15, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{1, -21, 0}, {0, -19, -1}}, {{1, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -20, -4}}, {{0, -19, 0}, {-2, -20, -4}}},
	},
	//Towelman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -24, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{-1, -22, 0}, {4, -17, 4}}, {{-1, -21, 0}, {4, -18, 4}}, {{0, -21, 0}, {3, -16, 4}}, {{0, -21, 0}, {3, -16, 4}}, {{0, -21, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -19, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{1, -23, 0}, {-1, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -20, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-3, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Barewoman
	{
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{-2, -23, -3}, {-1, -18, -1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -22, 0}, {1, -17, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -9, 0}, {5, -14, 8}}, {{0, -3, 0}, {-12, -9, -19}}, {{0, -21, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{-1, -23, 0}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -17, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -19, 0}, {2, -16, 4}}, {{0, -20, 0}, {2, -15, 4}}, {{-1, -21, 0}, {3, -15, 4}}, {{-1, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {2, -17, 4}}, {{0, -21, 0}, {2, -15, 4}}, {{-1, -20, 0}, {3, -15, 4}}, {{-1, -20, 0}, {3, -16, 4}}},
		{{{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{0, -22, 0}, {0, -18, 0}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{2, -21, 3}, {1, -17, 1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -22, 0}, {-1, -18, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -14, 0}, {0, -17, 0}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -9, 0}, {-5, -19, -8}}, {{0, -3, 0}, {12, 3, 19}}, {{0, -21, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -22, 0}, {0, -17, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -19, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -22, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -20, -4}}, {{0, -21, 0}, {-2, -19, -4}}, {{0, -20, 0}, {-2, -19, -4}}},
	},
	//Bareman
	{
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{-2, -23, -3}, {-1, -19, -2}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -22, 0}, {1, -18, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -9, 0}, {5, -15, 8}}, {{0, -3, 0}, {-13, -9, -20}}, {{0, -22, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -19, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -23, 0}, {0, -19, 1}}, {{1, -22, 0}, {-1, -18, 1}}, {{0, -23, 0}, {0, -18, 1}}, {{0, -24, 0}, {0, -18, 1}}, {{0, -22, 0}, {0, -20, 1}}, {{0, -20, 0}, {3, -17, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{-1, -22, 0}, {4, -17, 4}}, {{-1, -21, 0}, {4, -18, 4}}, {{1, -21, 0}, {2, -16, 4}}, {{0, -20, 0}, {3, -17, 4}}, {{-1, -21, 0}, {4, -17, 4}}, {{0, -21, 0}, {3, -18, 4}}},
		{{{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{0, -23, 0}, {0, -19, 0}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{2, -22, 3}, {1, -17, 2}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -22, 0}, {-1, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -14, 0}, {0, -18, 0}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -9, 0}, {-5, -20, -8}}, {{0, -3, 0}, {13, 3, 20}}, {{0, -21, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -18, -1}}, {{0, -23, 0}, {0, -19, -1}}, {{0, -22, 0}, {0, -19, -1}}, {{0, -20, 0}, {-3, -19, -4}}, {{0, -21, 0}, {-3, -19, -4}}, {{0, -20, 0}, {-3, -20, -4}}, {{0, -21, 0}, {-4, -19, -4}}, {{0, -20, 0}, {-4, -20, -4}}, {{0, -20, 0}, {-4, -20, -4}}, {{0, -20, 0}, {-4, -20, -4}}, {{0, -20, 0}, {-3, -20, -4}}},
	},
	//Pack radio woman
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack radio child
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack box woman
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack box child
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack roll man
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack roll child
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack blanket man
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack blanket woman
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
	//Pack blanket child
	{
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
		{{{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}, {{0, 0, 0}, {0, 0, 0}}},
	},
};
