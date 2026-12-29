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
#ifndef __PAINTED_PEOPLE_H__
#define __PAINTED_PEOPLE_H__
#include "FigurePoses.h"
#include "Paint.h"
#include "Wardrobe.h"


//Everyone who's been painted from their feet to their head, and then those who are only a head for other people to have: they're painted standing
//and lying, and the rest of them isn't anybody's.
enum EPaintedPerson
{
	PN_None,

	PN_Worker, PN_Drifter, PN_Executive, PN_Singer, PN_Punk, PN_Courier, PN_Operator, PN_Scavenger, PN_Mechanic, PN_Seer, PN_Bruiser, PN_Guard, PN_Runner, PN_Grandmother,
	PN_Student, PN_Teenager, PN_Pilot, PN_Loader, PN_Docker, PN_Child, PN_Schoolchild,
	PN_Homewoman, PN_Homewoman2, PN_Officewoman, PN_Workwoman, PN_Boilerwoman, PN_Guardwoman, PN_Medicwoman, PN_Homeman, PN_Robeman, PN_Robewoman, PN_Medicman, PN_Medicoveralls,
	PN_Hoodchild, PN_Dresschild, PN_Homechild, PN_Coatman, PN_Coatwoman, PN_Suitwoman, PN_Suitman, PN_Suitwoman2, PN_Meshwoman, PN_Meshman, PN_Meshwoman2,
	PN_Gangwoman, PN_Gangman, PN_Gangwoman2, PN_Gangman2, PN_Towelwoman, PN_Towelman, PN_Barewoman, PN_Bareman,
	PN_Prisonman, PN_Prisonwoman, PN_Warderman, PN_Warderwoman, PN_Streetmedicman, PN_Streetmedicwoman, PN_Enforcer,

	PN_Whole,
	PN_Tiedwoman = PN_Whole, PN_Bobwoman, PN_Shortwoman, PN_Oldbobwoman, PN_Oldlongwoman,

	PN_Max,
};


enum EHairColour
{
	HC_Black, HC_Brown, HC_Red, HC_White, HC_Pink, HC_Blond, HC_Blue,

	HC_Max,
};


enum ESkinColour
{
	SC_Pale, SC_Tan, SC_Brown, SC_Dark,

	SC_Max,
};


enum EAccentColour
{
	AC_Cyan, AC_Amber, AC_Red, AC_Pink, AC_Green, AC_Orange,

	AC_Max,
};


//Worn over their clothes: see PaintedGarments.cpp.
#define WN_Pads			0x00001
#define WN_OnePad		0x00002
#define WN_Spikes		0x00004
#define WN_Scarf		0x00008
#define WN_GangBelt		0x00010
#define WN_Sleeve		0x00020
#define WN_Wrist		0x00040
#define WN_Belt			0x00080
#define WN_ChestSet		0x00100
#define WN_Harness		0x00200
#define WN_Collar		0x00400
#define WN_BackBox		0x00800
#define WN_Bag			0x01000
#define WN_Hose			0x02000
#define WN_Seams		0x04000
#define WN_Knees		0x08000
#define WN_Greaves		0x10000

#define PG_Matched		0x01		//Their head was put on their own standing picture before that was painted, and their built poses are in the colours of what was painted.
#define PG_Bather		0x02		//At the baths, in a towel and out of it.
#define PG_Gang			0x04
#define PG_Leather		0x08		//Their straps, trousers or lit edges are too like their skin to be told from it.
#define PG_LongHair		0x10		//Their hair was painted further down their back than a head's cut, and is all the head's.

#define PAINTED_SHADES	5			//Of each colour, from dark to light.


struct SPaintedPerson
{
	const char*		szName;
	EFigureBuild	eBuild;
	const char*		szHead;			//Garments.
	const char*		szTop;
	const char*		szMiddle;
	const char*		szLegs;
	const char*		szPack;			//Or NULL.
	SPaint			sTop;			//Their colours.  Black is the top's.
	SPaint			sMiddle;
	SPaint			sHead;
	SPaint			sPack;
	EHairColour		eHair;
	ESkinColour		eSkin;
	EAccentColour	eAccent;
	uint32			uiWorn;			//WN_...
	EPaintedPerson	eHeadOf;		//Whose painted head they have, or PN_None if it's their own.
	uint32			uiGroups;		//PG_...

	const char*			GetGarment(EWardrobeSlot eSlot) const;
	const SFigureBuild*	GetBuild(void) const;
	bool				Is(uint32 uiGroup) const;
	bool				IsOnePiece(void) const;		//Whether their middle's a top as well.
};


struct SShades
{
	SPaint	as[PAINTED_SHADES];
};


extern const SPaintedPerson	gasPaintedPeople[PN_Max];
extern const SPaint			gasSkins[SC_Max];
extern const SPaint			gasHair[HC_Max];


bool			IsOnlyHead(EPaintedPerson ePerson);
EPaintedPerson	FindPerson(const char* szName);								//PN_None if there isn't one.
SShades			MakeShades(const SPaint& sPaint);							//Colder where it's dark.
SShades			GetShades(const SPaintedPerson* psPerson, EWardrobeSlot eSlot, uint8 uiTag);
SShades			GetShades(EPaintedPerson ePerson, EWardrobeSlot eSlot, uint8 uiTag);
SPaint			ShadeOf(const SShades& sShades, float64 fBright);			//Whichever of the five it's lit to.


#endif // __PAINTED_PEOPLE_H__

