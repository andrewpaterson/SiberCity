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
#ifndef __ROOM_PARTS_H__
#define __ROOM_PARTS_H__
#include "FinePattern.h"


#define ROOM_CUT_Z		(FLOOR_SURFACE_Z + 3)	//The lowest fine cells of a wall that are cut off: what's under them is left.


//How a game cell of a room is drawn, when its picture isn't drawn whole.
enum ERoomPart
{
	RP_Front,		//Its walls on the sides nearest whoever's looking, which go over what stands in it.
	RP_Cut,			//All of it with those, and its inside walls, cut off low, as it is where nothing over it is shown.  Its doors aren't.
	RP_CutFront,
	RP_Far,			//Only its outside walls on the far sides, and its doors there: what's shown of the level over one that's looked down into,
	RP_Flight,		//with the rest of its flight of stairs, if it has some of one,
	RP_Landing,		//and the flight's last step, that's in the storey over it.
	RP_NearDoors,	//Only its doors on the sides nearest whoever's looking, with their frames, which go over what stands under them.
	RP_Dry,			//What's in some water without the water.

	RP_Max,
};


bool	HasOutsideWall(const SFinePattern* psPattern, ECitySide eSide);
bool	IsFarPart(ERoomPart ePart);
bool	HasRoomPart(const SFinePattern* psPattern, ERoomPart ePart);
void	MakeRoomPart(SFinePattern* psDest, const SFinePattern* psPattern, ERoomPart ePart);


#endif // __ROOM_PARTS_H__

