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
#ifndef __PEOPLE_SHEETS_H__
#define __PEOPLE_SHEETS_H__
#include "BaseLib/Chars.h"
#include "FigurePicture.h"


#define PERSON_PACK_LEANS		6
#define PERSON_HEAD_FRAMES		2		//Upright, and laid down.
#define PERSON_SET_COLOUR		95		//A set colour's 1, at full brightness.
#define PERSON_NEAR				8		//How much brighter the right half of a sheet is for each fine cell further south and east.
#define PERSON_NEAR_AT_JOINT	128


//Arms that tops are drawn in, one after another from the frame 0 of each.
struct SArmFrames
{
	const char*	szName;
	EArmPose	ePose;
	int32		iFrames;
	float64		fLean;
	int32		iHeadFrame;
	int32		iPackFrame;
};


//One of a slot's pictures: a leg pose or a row of SArmFrames, and which of its frames.
struct SPersonFrame
{
	int32	iPose;
	int32	iFrame;
};


//How far a slot's pictures reach from its joint, which is the feet's place, the hips or the middle of the skull.
struct SSlotReach
{
	int32	iLeft;
	int32	iUp;
	int32	iRight;
	int32	iDown;
};


//Legs and arms that mean something together.  The arms are a row of gasArmFrames.
struct SPosePair
{
	const char*	szName;
	ELegPose	eLegs;
	const char*	szArms;
};


extern const SPosePair	gasPosePairs[FP_Max];
extern const SArmFrames	gasArmFrames[];
extern const int32		giArmFrames;			//Rows of those.
extern const SSlotReach	gasSlotReaches[WS_Max];


int32			NumSlotFrames(EWardrobeSlot eSlot);
int32			FindArmFrames(const char* szArms);		//A row of gasArmFrames.
SPersonFrame	GetArmFrame(int32 iFrame);
SPersonFrame	GetLegFrame(int32 iFrame);
bool			MakePeopleSheets(int iArguments, char** aszArguments);	//Every part of a person in every pose, or only the styles named, and PeopleTables.h and .cpp.
bool			WritePeopleTables(void);
void			MakeStyleName(CChars* pszDest, const char* szName);	//What a style's called in its slot's enum: "courier's box" is CouriersBox.  Initialises it.
bool			MakePeopleThings(int iArguments, char** aszArguments);	//What's carried and what lies about, as it's been painted.
bool			MakeThingGuides(void);									//What they're painted over.


#endif // __PEOPLE_SHEETS_H__

