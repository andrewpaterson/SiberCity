/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "SiberCityLib/CityNumbers.h"
#include "PaintedGarments.h"
#include "PaintedPeople.h"
#include "PythonMath.h"


static const char* const	gaszOnePieces[] = {"dress", "robe", "coat", "lit coat", "house robe", "child dress"};
const SPaint				gasHair[HC_Max] = {{40, 38, 54}, {78, 52, 42}, {134, 48, 40}, {170, 176, 184}, {206, 84, 150}, {150, 112, 60}, {44, 74, 128}};
const SPaint				gasSkins[SC_Max] = {{226, 170, 140}, {196, 130, 92}, {140, 88, 64}, {100, 64, 50}};
static const SPaint			gsBag = {82, 84, 64};
static const SPaint			gsUnder = {66, 68, 78};
static const SPaint			gsMedicBand = {196, 200, 194};
static const SPaint			gsMesh = {40, 42, 54};
static const SShades		gsSteel = {{{16, 19, 30}, {42, 50, 68}, {76, 90, 112}, {118, 136, 156}, {196, 212, 222}}};
static const SShades		gsGun = {{{10, 12, 20}, {25, 29, 40}, {42, 49, 62}, {66, 77, 92}, {106, 120, 134}}};
static const SShades		gsDark = {{{6, 7, 12}, {15, 17, 24}, {27, 30, 40}, {42, 47, 60}, {66, 74, 88}}};
static const SShades		gsGap = {{{5, 7, 11}, {5, 7, 11}, {5, 7, 11}, {5, 7, 11}, {5, 7, 11}}};
static const SShades		gasAccents[AC_Max] =
{
	{{{0, 204, 226}, {0, 204, 226}, {34, 232, 246}, {34, 232, 246}, {150, 250, 255}}},	//Cyan
	{{{232, 140, 20}, {232, 140, 20}, {255, 176, 40}, {255, 176, 40}, {255, 232, 150}}},	//Amber
	{{{214, 24, 44}, {214, 24, 44}, {246, 48, 60}, {246, 48, 60}, {255, 140, 130}}},	//Red
	{{{220, 30, 140}, {220, 30, 140}, {250, 70, 170}, {250, 70, 170}, {255, 170, 220}}},	//Pink
	{{{60, 200, 70}, {60, 200, 70}, {110, 236, 96}, {110, 236, 96}, {200, 255, 170}}},	//Green
	{{{232, 84, 16}, {232, 84, 16}, {255, 118, 30}, {255, 118, 30}, {255, 200, 130}}},	//Orange
};


//How light each shade is, and how much colder.
static const float64	gaafShades[PAINTED_SHADES][2] = {{.26, .40}, {.50, .25}, {.78, .10}, {1.05, 0}, {1.40, -.08}};
static const float64	gafSkinShades[PAINTED_SHADES] = {.42, .62, .82, .98, 1.08};


//By EPaintedPerson.  Women who wear what the others didn't, and everyone who's in clothes for home, the wards, play, the street or a
//gang, come after the first 21, and most have the head of one of those.
const SPaintedPerson	gasPaintedPeople[PN_Max] =
{
	{},
	{"worker", FB_Man, "lamp helmet", "boiler suit", "boiler suit", "heavy boots", "radio pack", {150, 72, 34}, {}, {176, 120, 30}, {}, HC_Brown, SC_Pale, AC_Amber, WN_Pads | WN_Belt | WN_Greaves | WN_Wrist, PN_None, 0},
	{"drifter", FB_Woman, "bob", "cropped jacket", "slim trousers", "strapped boots", NULL, {168, 112, 34}, {40, 42, 52}, {}, {}, HC_Black, SC_Pale, AC_Cyan, WN_BackBox | WN_Belt | WN_Wrist | WN_Knees, PN_None, 0},
	{"executive", FB_Man, "short hair", "suit jacket", "suit trousers", "shoes", NULL, {44, 54, 72}, {34, 42, 56}, {}, {}, HC_Black, SC_Tan, AC_Amber, WN_Collar | WN_Wrist | WN_Seams | WN_ChestSet, PN_None, PG_Leather},
	{"singer", FB_Woman, "long hair", "dress", "dress", "shoes", NULL, {98, 34, 66}, {}, {}, {}, HC_White, SC_Brown, AC_Pink, WN_Collar | WN_Wrist | WN_Belt | WN_Seams, PN_None, 0},
	{"punk", FB_Man, "mohawk", "vest", "cargo trousers", "strapped boots", NULL, {52, 54, 64}, {58, 60, 48}, {}, {}, HC_Red, SC_Pale, AC_Green, WN_Pads | WN_Harness | WN_Wrist | WN_Knees | WN_BackBox, PN_None, 0},
	{"courier", FB_Man, "hood", "hooded top", "work trousers", "trainers", "courier's box", {56, 72, 62}, {44, 50, 62}, {56, 72, 62}, {120, 52, 34}, HC_Black, SC_Tan, AC_Orange, WN_ChestSet | WN_Wrist | WN_Belt, PN_None, 0},
	{"operator", FB_Woman, "headset", "blouse", "skirt", "shoes", NULL, {74, 92, 108}, {42, 42, 60}, {}, {}, HC_Red, SC_Pale, AC_Cyan, WN_Collar | WN_ChestSet | WN_Wrist | WN_Belt, PN_None, 0},
	{"scavenger", FB_Man, "gas mask", "padded jacket", "cargo trousers", "heavy boots", "rucksack", {84, 38, 62}, {46, 48, 54}, {}, {70, 78, 66}, HC_Brown, SC_Pale, AC_Orange, WN_Pads | WN_Belt | WN_Greaves | WN_Hose, PN_None, 0},
	{"mechanic", FB_Man, "cap", "work shirt", "work trousers", "heavy boots", NULL, {104, 84, 52}, {48, 58, 74}, {96, 44, 36}, {84, 62, 44}, HC_Brown, SC_Brown, AC_Amber, WN_Harness | WN_Wrist | WN_Belt | WN_Knees, PN_None, 0},
	{"seer", FB_Woman, "wrap", "robe", "robe", "strapped boots", NULL, {108, 76, 52}, {}, {124, 70, 40}, {}, HC_Black, SC_Dark, AC_Cyan, WN_Collar | WN_Belt | WN_BackBox | WN_Wrist, PN_None, 0},
	{"bruiser", FB_Man, "shaved", "t-shirt", "shorts", "heavy boots", NULL, {82, 86, 84}, {64, 58, 48}, {}, {}, HC_Black, SC_Brown, AC_Red, WN_Harness | WN_OnePad | WN_Wrist | WN_Knees | WN_Belt | WN_Bag, PN_None, PG_Leather},
	{"guard", FB_Man, "helmet", "armour", "armour", "armour", NULL, {58, 72, 104}, {}, {58, 72, 104}, {}, HC_Black, SC_Tan, AC_Red, WN_Belt | WN_BackBox | WN_ChestSet, PN_None, 0},
	{"runner", FB_Woman, "visor", "vest", "cargo trousers", "heavy boots", NULL, {76, 80, 52}, {48, 54, 48}, {}, {}, HC_Blue, SC_Tan, AC_Pink, WN_Harness | WN_Wrist | WN_Belt | WN_OnePad | WN_BackBox, PN_None, 0},
	{"grandmother", FB_Woman, "tied hair", "cardigan", "skirt", "shoes", NULL, {104, 60, 50}, {48, 54, 66}, {}, {}, HC_White, SC_Pale, AC_Amber, WN_ChestSet | WN_Collar | WN_Belt | WN_Bag, PN_None, 0},
	{"student", FB_Man, "beanie", "school blazer", "suit trousers", "trainers", NULL, {38, 50, 84}, {56, 58, 66}, {96, 52, 44}, {}, HC_Blond, SC_Pale, AC_Green, WN_Wrist | WN_BackBox | WN_Collar, PN_None, 0},
	{"teenager", FB_Woman, "school cap", "school blazer", "skirt", "strapped boots", "rucksack", {38, 50, 84}, {56, 58, 66}, {38, 50, 84}, {84, 46, 42}, HC_Brown, SC_Brown, AC_Pink, WN_Wrist | WN_Belt, PN_None, 0},
	{"pilot", FB_Man, "goggles", "hooded top", "cargo trousers", "strapped boots", NULL, {70, 62, 48}, {44, 50, 56}, {}, {}, HC_Brown, SC_Tan, AC_Orange, WN_Harness | WN_Belt | WN_Pads, PN_None, 0},
	{"loader", FB_Woman, "hood", "padded jacket", "slim trousers", "heavy boots", NULL, {44, 80, 90}, {46, 42, 54}, {44, 80, 90}, {}, HC_Black, SC_Brown, AC_Amber, WN_BackBox | WN_Belt | WN_Greaves | WN_Wrist, PN_None, PG_Leather},
	{"docker", FB_Man, "cap", "t-shirt", "work trousers", "strapped boots", NULL, {102, 48, 36}, {56, 62, 58}, {48, 60, 80}, {58, 64, 62}, HC_Black, SC_Dark, AC_Cyan, WN_Harness | WN_Wrist | WN_Knees | WN_Bag, PN_None, 0},
	{"child", FB_Child, "beanie", "padded jacket", "cargo trousers", "heavy boots", NULL, {134, 74, 30}, {48, 54, 62}, {56, 84, 90}, {}, HC_Brown, SC_Tan, AC_Green, WN_ChestSet | WN_Belt | WN_BackBox, PN_None, 0},
	{"schoolchild", FB_Child, "school cap", "school blazer", "shorts", "trainers", "rucksack", {38, 50, 84}, {62, 62, 70}, {38, 50, 84}, {104, 50, 40}, HC_Black, SC_Pale, AC_Amber, WN_Belt, PN_None, 0},
	{"homewoman", FB_Woman, "bob", "t-shirt", "slim trousers", "bare", NULL, {84, 98, 104}, {44, 48, 60}, {168, 112, 34}, {}, HC_Black, SC_Pale, AC_Cyan, WN_Wrist, PN_Drifter, 0},
	{"homewoman2", FB_Woman, "long hair", "t-shirt", "shorts", "sandals", NULL, {134, 46, 42}, {60, 64, 56}, {98, 34, 66}, {}, HC_White, SC_Brown, AC_Pink, 0, PN_Singer, 0},
	{"officewoman", FB_Woman, "headset", "suit jacket", "suit trousers", "shoes", NULL, {62, 72, 92}, {42, 48, 62}, {74, 92, 108}, {}, HC_Red, SC_Pale, AC_Cyan, WN_Collar | WN_Wrist | WN_Seams, PN_Operator, 0},
	{"workwoman", FB_Woman, "wrap", "work shirt", "work trousers", "heavy boots", "tool roll", {74, 90, 76}, {50, 54, 66}, {124, 70, 40}, {100, 70, 42}, HC_Black, SC_Dark, AC_Amber, WN_Harness | WN_Wrist | WN_Belt | WN_Knees, PN_Seer, PG_Leather},
	{"boilerwoman", FB_Woman, "bob", "boiler suit", "boiler suit", "heavy boots", NULL, {46, 80, 88}, {}, {168, 112, 34}, {}, HC_Black, SC_Pale, AC_Orange, WN_ChestSet | WN_Belt | WN_Greaves | WN_Wrist, PN_Drifter, 0},
	{"guardwoman", FB_Woman, "visor", "armour", "armour", "armour", NULL, {58, 72, 104}, {}, {76, 80, 52}, {}, HC_Blue, SC_Tan, AC_Red, WN_Belt | WN_BackBox | WN_ChestSet, PN_Runner, 0},
	{"medicwoman", FB_Woman, "tied hair", "coat", "coat", "heavy boots", NULL, {146, 154, 160}, {}, {104, 60, 50}, {}, HC_White, SC_Pale, AC_Green, WN_ChestSet | WN_Wrist | WN_Belt, PN_Grandmother, 0},
	{"homeman", FB_Man, "mohawk", "t-shirt", "slim trousers", "bare", NULL, {88, 94, 98}, {50, 56, 72}, {}, {}, HC_Red, SC_Pale, AC_Cyan, 0, PN_Punk, PG_Matched},
	{"robeman", FB_Man, "shaved", "house robe", "house robe", "sandals", NULL, {58, 72, 96}, {}, {}, {}, HC_Black, SC_Brown, AC_Amber, 0, PN_Bruiser, PG_Matched},
	{"robewoman", FB_Woman, "bob", "house robe", "house robe", "sandals", NULL, {108, 56, 66}, {}, {}, {}, HC_Black, SC_Pale, AC_Pink, 0, PN_Drifter, PG_Matched},
	{"medicman", FB_Man, "short hair", "coat", "coat", "shoes", NULL, {150, 160, 166}, {}, {}, {}, HC_Black, SC_Tan, AC_Cyan, WN_ChestSet | WN_Wrist | WN_Collar, PN_Executive, PG_Matched},
	{"medicoveralls", FB_Man, "goggles", "boiler suit", "boiler suit", "heavy boots", NULL, {140, 152, 150}, {}, {}, {}, HC_Brown, SC_Tan, AC_Red, WN_ChestSet | WN_Wrist | WN_Belt, PN_Pilot, PG_Matched | PG_Leather},
	{"hoodchild", FB_Child, "beanie", "hooded top", "slim trousers", "trainers", NULL, {92, 62, 104}, {50, 56, 66}, {56, 84, 90}, {}, HC_Brown, SC_Tan, AC_Cyan, WN_ChestSet, PN_Child, PG_Matched},
	{"dresschild", FB_Child, "school cap", "child dress", "child dress", "shoes", NULL, {134, 62, 46}, {}, {38, 50, 84}, {}, HC_Black, SC_Pale, AC_Amber, WN_Belt, PN_Schoolchild, PG_Matched},
	{"homechild", FB_Child, "beanie", "t-shirt", "long shorts", "bare", NULL, {70, 104, 96}, {62, 60, 84}, {56, 84, 90}, {}, HC_Brown, SC_Tan, AC_Green, 0, PN_Child, PG_Matched},
	{"coatman", FB_Man, "visor", "lit coat", "lit coat", "heavy boots", NULL, {26, 72, 78}, {}, {}, {}, HC_Black, SC_Pale, AC_Cyan, WN_Pads | WN_Sleeve | WN_Greaves | WN_BackBox, PN_None, PG_Matched},
	{"coatwoman", FB_Woman, "hood", "lit coat", "lit coat", "strapped boots", NULL, {58, 60, 80}, {}, {44, 80, 90}, {}, HC_Black, SC_Brown, AC_Amber, WN_OnePad | WN_Sleeve | WN_Knees | WN_Belt, PN_Loader, PG_Matched | PG_Leather},
	{"suitwoman", FB_Woman, "visor", "tight suit", "tight legs", "strapped boots", NULL, {44, 50, 74}, {44, 50, 74}, {}, {}, HC_Black, SC_Tan, AC_Cyan, WN_Collar | WN_Wrist | WN_Knees | WN_Belt, PN_Runner, PG_Matched},
	{"suitman", FB_Man, "shaved", "tight suit", "tight legs", "heavy boots", NULL, {60, 62, 66}, {60, 62, 66}, {}, {}, HC_Black, SC_Brown, AC_Orange, WN_Harness | WN_OnePad | WN_Greaves | WN_BackBox, PN_Bruiser, PG_Matched},
	{"suitwoman2", FB_Woman, "long hair", "tight suit", "tight legs", "strapped boots", NULL, {84, 48, 92}, {84, 48, 92}, {}, {}, HC_Black, SC_Pale, AC_Pink, WN_Wrist | WN_Belt, PN_None, PG_Matched},
	{"meshwoman", FB_Woman, "bob", "mesh top", "tight legs", "strapped boots", NULL, {116, 38, 62}, {40, 42, 54}, {}, {}, HC_Blond, SC_Brown, AC_Amber, WN_Belt | WN_Wrist | WN_Knees, PN_Singer, PG_Matched},
	{"meshman", FB_Man, "mohawk", "mesh top", "cargo trousers", "heavy boots", NULL, {38, 72, 76}, {52, 54, 60}, {}, {}, HC_Red, SC_Pale, AC_Green, WN_Harness | WN_Wrist | WN_Belt | WN_Greaves, PN_Punk, PG_Matched},
	{"meshwoman2", FB_Woman, "tied hair", "cropped jacket", "mesh legs", "strapped boots", NULL, {58, 66, 78}, {70, 40, 50}, {}, {}, HC_White, SC_Pale, AC_Red, WN_OnePad | WN_Belt | WN_BackBox, PN_Grandmother, PG_Matched},
	{"gangwoman", FB_Woman, "dreads", "gang jacket", "strapped trousers", "strapped boots", NULL, {44, 44, 54}, {36, 38, 48}, {}, {}, HC_Brown, SC_Pale, AC_Pink, WN_Spikes | WN_GangBelt | WN_Scarf, PN_None, PG_Matched | PG_Gang},
	{"gangman", FB_Man, "mohawk", "gang jacket", "strapped trousers", "heavy boots", NULL, {44, 44, 54}, {40, 40, 48}, {}, {}, HC_Pink, SC_Tan, AC_Pink, WN_Spikes | WN_GangBelt | WN_Scarf | WN_Knees, PN_None, PG_Matched | PG_Gang},
	{"gangwoman2", FB_Woman, "dreads", "gang jacket", "strapped trousers", "heavy boots", NULL, {52, 46, 42}, {38, 42, 44}, {}, {}, HC_Blue, SC_Brown, AC_Green, WN_GangBelt | WN_OnePad | WN_Knees, PN_None, PG_Matched | PG_Gang},
	{"gangman2", FB_Man, "shaved", "gang jacket", "strapped trousers", "strapped boots", NULL, {52, 46, 42}, {38, 42, 44}, {}, {}, HC_Black, SC_Dark, AC_Green, WN_Spikes | WN_GangBelt | WN_Scarf | WN_Wrist, PN_None, PG_Matched | PG_Gang},
	{"towelwoman", FB_Woman, "long hair", "wrapped towel", "towel", "bare", NULL, {70, 96, 108}, {70, 96, 108}, {98, 34, 66}, {}, HC_White, SC_Brown, AC_Pink, 0, PN_Singer, PG_Matched | PG_Bather},
	{"towelman", FB_Man, "mohawk", "bare", "towel", "bare", NULL, {70, 96, 108}, {70, 96, 108}, {52, 54, 64}, {}, HC_Red, SC_Pale, AC_Green, 0, PN_Punk, PG_Matched | PG_Bather},
	{"barewoman", FB_Woman, "bob", "bare", "bare", "bare", NULL, {70, 96, 108}, {70, 96, 108}, {168, 112, 34}, {}, HC_Black, SC_Pale, AC_Cyan, 0, PN_Drifter, PG_Matched | PG_Bather},
	{"bareman", FB_Man, "shaved", "bare", "bare", "bare", NULL, {70, 96, 108}, {70, 96, 108}, {82, 86, 84}, {}, HC_Black, SC_Brown, AC_Red, 0, PN_Bruiser, PG_Matched | PG_Bather},
	{"prisonman", FB_Man, "mohawk", "prison overalls", "prison overalls", "heavy boots", NULL, {176, 122, 44}, {}, {52, 54, 64}, {}, HC_Red, SC_Pale, AC_Cyan, 0, PN_Punk, PG_Matched},
	{"prisonwoman", FB_Woman, "bob", "prison overalls", "prison overalls", "heavy boots", NULL, {176, 122, 44}, {}, {168, 112, 34}, {}, HC_Black, SC_Pale, AC_Cyan, 0, PN_Drifter, PG_Matched},
	{"warderman", FB_Man, "peaked cap", "warder uniform", "warder uniform", "heavy boots", NULL, {74, 82, 60}, {}, {74, 82, 60}, {}, HC_Brown, SC_Pale, AC_Cyan, WN_Belt, PN_None, PG_Matched},
	{"warderwoman", FB_Woman, "peaked cap", "warder uniform", "warder uniform", "heavy boots", NULL, {74, 82, 60}, {}, {74, 82, 60}, {}, HC_Black, SC_Brown, AC_Cyan, WN_Belt, PN_None, PG_Matched},
	{"streetmedicman", FB_Man, "short hair", "medic jacket", "work trousers", "heavy boots", NULL, {150, 42, 44}, {94, 102, 112}, {}, {}, HC_Brown, SC_Tan, AC_Cyan, WN_Belt, PN_None, PG_Matched},
	{"streetmedicwoman", FB_Woman, "long hair", "medic jacket", "slim trousers", "heavy boots", NULL, {150, 42, 44}, {94, 102, 112}, {}, {}, HC_Blond, SC_Pale, AC_Cyan, WN_Belt, PN_None, PG_Matched | PG_LongHair},
	{"enforcer", FB_Man, "enforcer helmet", "enforcer armour", "enforcer armour", "armour", NULL, {82, 86, 92}, {}, {82, 86, 92}, {}, HC_Black, SC_Tan, AC_Red, WN_Belt | WN_BackBox | WN_ChestSet, PN_None, PG_Matched},
	{"tiedwoman", FB_Woman, "tied hair", "t-shirt", "slim trousers", "trainers", NULL, {74, 88, 96}, {50, 56, 66}, {104, 60, 50}, {}, HC_Brown, SC_Pale, AC_Cyan, 0, PN_None, PG_Matched},
	{"bobwoman", FB_Woman, "bob", "t-shirt", "slim trousers", "trainers", NULL, {74, 88, 96}, {50, 56, 66}, {168, 112, 34}, {}, HC_Red, SC_Pale, AC_Cyan, 0, PN_None, PG_Matched},
	{"shortwoman", FB_Woman, "short hair", "t-shirt", "slim trousers", "trainers", NULL, {74, 88, 96}, {50, 56, 66}, {168, 112, 34}, {}, HC_Black, SC_Pale, AC_Cyan, 0, PN_None, PG_Matched},
	{"oldbobwoman", FB_Woman, "bob", "t-shirt", "slim trousers", "trainers", NULL, {74, 88, 96}, {50, 56, 66}, {168, 112, 34}, {}, HC_White, SC_Pale, AC_Cyan, 0, PN_None, PG_Matched},
	{"oldlongwoman", FB_Woman, "long hair", "t-shirt", "slim trousers", "trainers", NULL, {74, 88, 96}, {50, 56, 66}, {98, 34, 66}, {}, HC_White, SC_Pale, AC_Cyan, 0, PN_None, PG_Matched | PG_LongHair},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* SPaintedPerson::GetGarment(EWardrobeSlot eSlot) const
{
	switch (eSlot)
	{
	case WS_Legs:	return szLegs;
	case WS_Middle:	return szMiddle;
	case WS_Top:	return szTop;
	case WS_Pack:	return szPack;
	default:		return szHead;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SFigureBuild* SPaintedPerson::GetBuild(void) const
{
	return &gasFigureBuilds[eBuild];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SPaintedPerson::Is(uint32 uiGroup) const
{
	return (uiGroups & uiGroup) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SPaintedPerson::IsOnePiece(void) const
{
	for (const char* szOnePiece : gaszOnePieces)
	{
		if (strcmp(szOnePiece, szMiddle) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsOnlyHead(EPaintedPerson ePerson)
{
	return ePerson >= PN_Whole;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPaintedPerson FindPerson(const char* szName)
{
	int32	i;

	for (i = PN_None + 1; i < PN_Max; i++)
	{
		if (strcmp(gasPaintedPeople[i].szName, szName) == 0)
		{
			return (EPaintedPerson)i;
		}
	}
	return PN_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 ShadeColour(int32 iColour, float64 fLight, float64 fCold, float64 fColdColour)
{
	return Greater(3, Lesser(250, (int32)(iColour * fLight * (1 - fCold) + fColdColour * fCold)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SShades MakeShades(const SPaint& sPaint)
{
	SShades	sShades;
	float64	fLight;
	float64	fCold;
	float64	fGrey;
	int32	i;

	for (i = 0; i < PAINTED_SHADES; i++)
	{
		fLight = gaafShades[i][0];
		fCold = PyGreater(0, gaafShades[i][1]);
		fGrey = (sPaint.r + sPaint.g + sPaint.b) / 3.0 * fLight;
		sShades.as[i] = Rgb(ShadeColour(sPaint.r, fLight, fCold, .70 * fGrey), ShadeColour(sPaint.g, fLight, fCold, 1.0 * fGrey), ShadeColour(sPaint.b, fLight, fCold, 1.35 * fGrey));
	}
	return sShades;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SShades GetSkinShades(const SPaint& sSkin)
{
	SShades	sShades;
	int32	i;

	for (i = 0; i < PAINTED_SHADES; i++)
	{
		sShades.as[i] = Rgb((int32)(sSkin.r * gafSkinShades[i]), (int32)(sSkin.g * gafSkinShades[i]), (int32)(sSkin.b * gafSkinShades[i]));
	}
	return sShades;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetCloth(const SPaintedPerson* psPerson, EWardrobeSlot eSlot)
{
	SPaint	sCloth;

	switch (eSlot)
	{
	case WS_Middle:	sCloth = psPerson->sMiddle;	break;
	case WS_Pack:	sCloth = psPerson->sPack;	break;
	case WS_Head:	sCloth = psPerson->sHead;	break;
	default:		sCloth = psPerson->sTop;	break;
	}
	return ((sCloth.r | sCloth.g | sCloth.b) == 0) ? psPerson->sTop : sCloth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SShades GetShades(const SPaintedPerson* psPerson, EWardrobeSlot eSlot, uint8 uiTag)
{
	if (uiTag == BT_Shin)
	{
		uiTag = FindPaintedGarment(WS_Middle, psPerson->szMiddle)->uiShin;
		eSlot = WS_Middle;
	}
	if ((uiTag == BT_Cloth) && (eSlot == WS_Legs) && (strcmp(psPerson->szLegs, "armour") != 0))
	{
		eSlot = WS_Middle;
	}
	switch (uiTag)
	{
	case BT_Skin:	return GetSkinShades(gasSkins[psPerson->eSkin]);
	case BT_Hair:	return MakeShades(gasHair[psPerson->eHair]);
	case BT_Light:	return gasAccents[((eSlot == WS_Head) && (psPerson->eHeadOf != PN_None)) ? gasPaintedPeople[psPerson->eHeadOf].eAccent : psPerson->eAccent];
	case BT_Cloth:	return MakeShades(GetCloth(psPerson, eSlot));
	case BT_Net:
	case BT_Mesh:	return MakeShades(gsMesh);
	case BT_Bag:	return MakeShades(gsBag);
	case BT_Under:	return MakeShades((strcmp(psPerson->szTop, "medic jacket") == 0) ? gsMedicBand : gsUnder);
	case BT_Trim:
	case BT_Gun:	return gsGun;
	case BT_Gap:	return gsGap;
	case BT_Dark:	return gsDark;
	default:		return gsSteel;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SShades GetShades(EPaintedPerson ePerson, EWardrobeSlot eSlot, uint8 uiTag)
{
	return GetShades(&gasPaintedPeople[ePerson], eSlot, uiTag);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint ShadeOf(const SShades& sShades, float64 fBright)
{
	return sShades.as[Greater(0, Lesser(PAINTED_SHADES - 1, (int32)(fBright * 5.0 + .1)))];
}

