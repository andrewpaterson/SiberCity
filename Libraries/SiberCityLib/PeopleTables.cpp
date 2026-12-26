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
#include "PeopleTables.h"


//Written by scripts/peoplemodels/people.py, as the pictures in Pictures/People are.  Change them there.


const SPersonPose	gasPersonPoses[PO_Max] =
{
	{0, 1, 0, 1},	//Standing
	{0, 1, 17, 1},	//StandingForward
	{0, 1, 18, 1},	//StandingToHead
	{0, 1, 19, 1},	//StandingReaching
	{0, 1, 20, 1},	//StandingInPockets
	{1, 1, 0, 1},	//Leaning
	{1, 1, 18, 1},	//LeaningToHead
	{1, 1, 20, 1},	//LeaningInPockets
	{2, 8, 1, 8},	//Walking
	{2, 8, 17, 1},	//WalkingForward
	{2, 8, 18, 1},	//WalkingToHead
	{2, 8, 20, 1},	//WalkingInPockets
	{10, 8, 0, 1},	//Dawdling
	{10, 8, 18, 1},	//DawdlingToHead
	{10, 8, 20, 1},	//DawdlingInPockets
	{18, 8, 9, 8},	//Running
	{18, 8, 21, 1},	//RunningForward
	{26, 1, 0, 1},	//Sitting
	{26, 1, 17, 1},	//SittingForward
	{26, 1, 18, 1},	//SittingToHead
	{26, 1, 19, 1},	//SittingReaching
	{27, 1, 22, 1},	//CrouchingForward
	{27, 1, 23, 1},	//CrouchingReaching
	{28, 1, 24, 1},	//Lying
};


static const char* const	gaszLegsStyles[] =
{
	"heavy boots",
	"trainers",
	"shoes",
	"strapped boots",
	"sandals",
	"bare",
	"armour",
};


static const char* const	gaszMiddleStyles[] =
{
	"cargo trousers",
	"slim trousers",
	"suit trousers",
	"shorts",
	"skirt",
	"work trousers",
	"tight trousers",
	"mesh leggings",
	"strapped trousers",
	"towel",
	"bare",
	"coat",
	"dress",
	"robe",
	"boiler suit",
	"armour",
};


static const char* const	gaszTopStyles[] =
{
	"padded jacket",
	"cropped jacket",
	"vest",
	"hooded top",
	"work shirt",
	"suit jacket",
	"blouse",
	"t-shirt",
	"school blazer",
	"cardigan",
	"tight suit",
	"mesh top",
	"gang jacket",
	"bare",
	"coat",
	"dress",
	"robe",
	"boiler suit",
	"armour",
};


static const char* const	gaszPackStyles[] =
{
	"rucksack",
	"radio pack",
	"courier's box",
	"tool roll",
	"baby sling",
	"blanket",
};


static const char* const	gaszHeadStyles[] =
{
	"short hair",
	"long hair",
	"bob",
	"tied hair",
	"shaved",
	"mohawk",
	"hood",
	"cap",
	"beanie",
	"visor",
	"goggles",
	"headset",
	"gas mask",
	"helmet",
	"lamp helmet",
	"wrap",
	"school cap",
};


const SPersonSlot	gasPersonSlots[PS_Max] =
{
	{"Legs", gaszLegsStyles, 7, 29, 24, 30, 54, 44},
	{"Middle", gaszMiddleStyles, 16, 29, 22, 36, 50, 44},
	{"Top", gaszTopStyles, 19, 25, 26, 26, 54, 42},
	{"Pack", gaszPackStyles, 6, 4, 26, 26, 52, 46},
	{"Head", gaszHeadStyles, 17, 2, 12, 14, 24, 28},
};


const SPersonJoint	gaaasPersonHips[PB_Max][PERSON_FACES][PERSON_LEG_FRAMES] =
{
	{
		{{0, -23, 0}, {-2, -23, -3}, {0, -22, 0}, {0, -22, 0}, {0, -23, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -23, 0}, {0, -22, 0}, {0, -22, 0}, {0, -23, 0}, {0, -23, 0}, {0, -23, 0}, {0, -22, 0}, {0, -23, 0}, {0, -23, 0}, {0, -23, 0}, {0, -20, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -20, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -14, 0}, {0, -9, 0}, {0, -3, 0}},
		{{0, -23, 0}, {2, -22, 3}, {0, -21, 0}, {0, -22, 0}, {0, -23, 0}, {0, -22, 0}, {0, -21, 0}, {0, -22, 0}, {0, -23, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -23, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -23, 0}, {0, -22, 0}, {0, -20, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -20, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -14, 0}, {0, -9, 0}, {0, -3, 0}},
	},
	{
		{{0, -22, 0}, {-2, -23, -3}, {0, -21, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -21, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -19, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -19, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -14, 0}, {0, -9, 0}, {0, -3, 0}},
		{{0, -22, 0}, {2, -21, 3}, {0, -21, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -21, 0}, {0, -21, 0}, {0, -22, 0}, {0, -21, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -22, 0}, {0, -19, 0}, {0, -20, 0}, {0, -21, 0}, {0, -20, 0}, {0, -19, 0}, {0, -20, 0}, {0, -21, 0}, {0, -20, 0}, {0, -14, 0}, {0, -9, 0}, {0, -3, 0}},
	},
	{
		{{0, -14, 0}, {-2, -14, -3}, {0, -13, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -13, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -12, 0}, {0, -13, 0}, {0, -14, 0}, {0, -13, 0}, {0, -12, 0}, {0, -13, 0}, {0, -14, 0}, {0, -13, 0}, {0, -11, 0}, {0, -6, 0}, {0, -3, 0}},
		{{0, -14, 0}, {2, -13, 3}, {0, -13, 0}, {0, -13, 0}, {0, -14, 0}, {0, -13, 0}, {0, -13, 0}, {0, -13, 0}, {0, -14, 0}, {0, -13, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -14, 0}, {0, -12, 0}, {0, -13, 0}, {0, -14, 0}, {0, -13, 0}, {0, -12, 0}, {0, -13, 0}, {0, -14, 0}, {0, -13, 0}, {0, -11, 0}, {0, -6, 0}, {0, -3, 0}},
	},
};


const SPersonJoint	gaaasPersonHeads[PB_Max][PERSON_FACES][PERSON_ARM_FRAMES] =
{
	{
		{{0, -18, 0}, {1, -18, 1}, {1, -18, 1}, {1, -18, 1}, {1, -18, 1}, {1, -18, 1}, {1, -18, 1}, {1, -18, 1}, {1, -18, 1}, {3, -17, 5}, {3, -17, 5}, {3, -17, 5}, {3, -17, 5}, {3, -17, 5}, {3, -17, 5}, {3, -17, 5}, {3, -17, 5}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {3, -17, 5}, {5, -15, 8}, {5, -15, 8}, {-13, -10, -20}},
		{{0, -18, 0}, {-1, -19, -1}, {-1, -19, -1}, {-1, -19, -1}, {-1, -19, -1}, {-1, -19, -1}, {-1, -19, -1}, {-1, -19, -1}, {-1, -19, -1}, {-3, -20, -5}, {-3, -20, -5}, {-3, -20, -5}, {-3, -20, -5}, {-3, -20, -5}, {-3, -20, -5}, {-3, -20, -5}, {-3, -20, -5}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {-3, -20, -5}, {-5, -20, -8}, {-5, -20, -8}, {13, 3, 20}},
	},
	{
		{{0, -18, 0}, {1, -17, 1}, {1, -17, 1}, {1, -17, 1}, {1, -17, 1}, {1, -17, 1}, {1, -17, 1}, {1, -17, 1}, {1, -17, 1}, {3, -16, 4}, {3, -16, 4}, {3, -16, 4}, {3, -16, 4}, {3, -16, 4}, {3, -16, 4}, {3, -16, 4}, {3, -16, 4}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {3, -16, 4}, {5, -14, 8}, {5, -14, 8}, {-12, -9, -19}},
		{{0, -18, 0}, {-1, -18, -1}, {-1, -18, -1}, {-1, -18, -1}, {-1, -18, -1}, {-1, -18, -1}, {-1, -18, -1}, {-1, -18, -1}, {-1, -18, -1}, {-3, -19, -4}, {-3, -19, -4}, {-3, -19, -4}, {-3, -19, -4}, {-3, -19, -4}, {-3, -19, -4}, {-3, -19, -4}, {-3, -19, -4}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {0, -18, 0}, {-3, -19, -4}, {-5, -19, -8}, {-5, -19, -8}, {12, 3, 19}},
	},
	{
		{{0, -13, 0}, {0, -12, 1}, {0, -12, 1}, {0, -12, 1}, {0, -12, 1}, {0, -12, 1}, {0, -12, 1}, {0, -12, 1}, {0, -12, 1}, {2, -11, 3}, {2, -11, 3}, {2, -11, 3}, {2, -11, 3}, {2, -11, 3}, {2, -11, 3}, {2, -11, 3}, {2, -11, 3}, {0, -13, 0}, {0, -13, 0}, {0, -13, 0}, {0, -13, 0}, {2, -11, 3}, {3, -10, 5}, {3, -10, 5}, {-8, -7, -13}},
		{{0, -13, 0}, {0, -13, -1}, {0, -13, -1}, {0, -13, -1}, {0, -13, -1}, {0, -13, -1}, {0, -13, -1}, {0, -13, -1}, {0, -13, -1}, {-2, -13, -3}, {-2, -13, -3}, {-2, -13, -3}, {-2, -13, -3}, {-2, -13, -3}, {-2, -13, -3}, {-2, -13, -3}, {-2, -13, -3}, {0, -13, 0}, {0, -13, 0}, {0, -13, 0}, {0, -13, 0}, {-2, -13, -3}, {-3, -13, -5}, {-3, -13, -5}, {8, 1, 13}},
	},
};


const SPersonJoint	gaasPersonHands[PB_Max][PERSON_FACES] =
{
	{{7, -1, 12}, {-7, -8, -12}},
	{{7, -1, 11}, {-7, -8, -11}},
	{{5, 0, 8}, {-5, -5, -8}},
};


const uint8	gauiPersonHeadFrames[PERSON_ARM_FRAMES] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
const uint8	gauiPersonPackFrames[PERSON_ARM_FRAMES] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 2, 2, 3};


const uint8	gauiPersonShins[WM_Max] = {PT_Cloth, PT_Cloth, PT_Cloth, PT_Skin, PT_Skin, PT_Cloth, PT_Cloth, PT_Skin, PT_Cloth, PT_Skin, PT_Skin, PT_Under, PT_Skin, PT_Under, PT_Cloth, PT_Cloth};
