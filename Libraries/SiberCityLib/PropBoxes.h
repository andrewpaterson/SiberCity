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
#ifndef __PROP_BOXES_H__
#define __PROP_BOXES_H__
#include "Props.h"


//Of one kind, from its low corner up to but not its high one, in a prop's own game cell and from the ground's top.
struct SPropBox
{
	uint16			uiProp;
	uint8			auiLow[3];
	uint8			auiHigh[3];
	uint16			uiKind;
};


//Something that stands on iWide by iDeep game cells, with a prop for each: row by row from its north west one, turned north.
struct SBoxedThing
{
	uint16			uiProp;		//The first.
	int32			iWide;
	int32			iDeep;
	const char*		szName;
	bool			bSided = false;		//It has a picture for each turn, though its cells are the same in some: its front isn't its back.
	uint16			uiShape = PR_Max;	//The thing whose boxes it has too, or PR_Max for its own.
};


bool				IsBoxed(uint16 uiProp);
const SBoxedThing*	GetBoxedThing(uint16 uiProp);
bool				IsSided(uint16 uiProp);
void				GetBoxedName(char* szDest, size uiSize, uint16 uiProp);
void				MakeBoxedProp(uint16 uiProp, SFinePattern* pasLevels);
SInt32Vec2			GetThingSize(uint16 uiProp, uint8 uiTurn);
uint16				GetThingPart(uint16 uiProp, uint8 uiTurn, int32 x, int32 y);


#endif // __PROP_BOXES_H__

