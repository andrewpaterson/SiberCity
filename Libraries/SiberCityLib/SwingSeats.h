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
#ifndef __SWING_SEATS_H__
#define __SWING_SEATS_H__
#include "BaseLib/Int32Vec3.h"
#include "ColourPicture.h"
#include "CityFormat.h"
#include "Playthings.h"
#include "TurningPictures.h"


#define SWING_WAYS		(SWING_FAR * 2 + 1)		//Places that a seat's drawn at, from the farthest back to the farthest forward.


//One seat of a playground's swings, and how far out it is now.
struct SSwingSeat
{
	SInt32Vec3	sRest;		//Under it when it hangs still, in WALK_UNITS.
	SInt32Vec3	sPlace;		//Under it now.
	int32		iOut;		//Quarters of a fine cell forward of that, or back.
	int32		iDepth;		//How near it is: always less than whoever's on it.
};


//The seats of swings with their chains, which go with whoever's on them: swings.png in the folder Turning.  The swings' own picture is only the frame
//that they hang from.  Each is drawn where it is when it hangs still, and so its chains' tops never move.
class CSwingSeats
{
protected:
	CColourPicture	maacSeats[PATTERN_TURNS][SWING_WAYS];
	bool			mbLoaded;

public:
	void				Init(const char* szDirectory);
	void				Kill(void);

	CColourPicture*		Get(uint8 uiTurn, int32 iOut);
};


bool		IsSwings(uint16 uiProp);								//Either of their two parts.
bool		IsSeatOnPart(uint8 uiPlace, uint16 uiProp);
SInt32Vec3	GetSwingsHome(SInt32Vec2 sCell, int32 iHeight, uint16 uiProp, uint8 uiTurn);
SSwingSeat	GetSwingSeat(SInt32Vec3 sHome, uint8 uiTurn, uint8 uiPlace, const SInt32Vec3* asPlayers, size uiPlayers);


#endif // __SWING_SEATS_H__

