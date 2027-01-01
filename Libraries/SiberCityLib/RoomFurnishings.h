/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ROOM_FURNISHINGS_H__
#define __ROOM_FURNISHINGS_H__
#include "CityFormat.h"


//How a thing is put in a room.
enum EFurnishing
{
	FU_Wall,		//Its back to a wall.  If there are to be more than one they're FU_Line, but for what's best spread about.
	FU_Corner,		//The same, and in a corner if there's one free.
	FU_Beside,		//The same, and next to the last thing that was put, as a cooker is to a sink.
	FU_Opposite,	//The same, facing the last thing: a television and a sofa.
	FU_Middle,		//Out in the room, all of it that's more than a game cell too.
	FU_Before,		//In front of the last thing, with room to get by.
	FU_Seat,		//Up against the last thing, facing it: at each side of a table, or the front of a desk.
	FU_Across,		//The same, on the far side of a desk from its own seat.
	FU_Manned,		//A counter a little out from a wall, with a seat or room to stand behind it.
	FU_Rows,		//In rows across the room, uiMost of 100 of the places there are.
	FU_DeskRows,	//The same, with a seat to each.
	FU_Ahead,		//Its back to the wall that those sat in the rows look to.
	FU_Line,		//Its back to a wall, in a line with the others like it: evenly spaced, with a gap now and then.
	FU_AtBed,		//Its back to a wall and next to a bed, one to each.
	FU_ByDoor,		//Its back to a wall, as near the door as there's room.
	FU_Spread,		//Out in the room, sharing it with the others like it.
	FU_Queue,		//Before a counter that's FU_Manned, where people wait their turn at it.
	FU_Screen,		//Along the side of a bed.
	FU_AtConveyor,	//Over one from behind it, facing it, where nobody has to get to it.
	FU_Bays,		//Side by side opposite the way that vehicles come in, with a clear lane to them.
	FU_ByBay,		//Its back to a wall, near one of those,
	FU_AtBay,		//or out in the room, beside one.
	FU_AtKitchen,	//Out in the room along a kitchen's sink, cooker and fridge, with a walkway between.
};


//One of the things there may be in a kind of room.
struct SFurnishing
{
	uint8			uiRoom;		//ERoomKind.
	uint32			uiHomes;	//A bit for each EHomeKind that has it, or 0 for them all.
	uint16			uiProp;
	EFurnishing		eHow;
	uint8			uiChance;	//Of 100.
	uint8			uiLeast;	//Not in a room of fewer game cells than this.
	uint8			uiMost;		//How many there are at most.  For FU_Rows and FU_DeskRows, how many of 100 of the places in the rows have one.
	uint8			uiEach;		//If not 0, there's one for every this many game cells, up to uiMost.
};


size				NumFurnishings(void);
const SFurnishing*	GetFurnishing(size ui);
bool				IsFurnishingOf(const SFurnishing* psKind, uint8 uiRoom, uint8 uiHome);


#endif // __ROOM_FURNISHINGS_H__

