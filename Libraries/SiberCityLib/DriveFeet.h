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
#ifndef __DRIVE_FEET_H__
#define __DRIVE_FEET_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"


class CDriveGround;
class CDriveWays;


//How a vehicle that stands in a place is walked to.
struct SDriveFoot
{
	SInt32Vec2	sCell;			//The game cell of the pavement that it's walked to from,
	int32		iTurns;			//and how many turns there are from there, with the one at its door.
};


//How whoever drives gets from the pavement to where a vehicle stands, and back: along the way that it's driven by, or straight to it at a kerb.
class CDriveFeet
{
protected:
	CDriveWays*					mpcWays;	//Whose it is.  It has this.
	CDriveGround*				mpcGround;
	CArrayTemplate<SDriveFoot>	masFeet;	//By place.

public:
	void		Init(CDriveWays* pcWays);
	void		Kill(void);

	void		Make(void);

	SDriveFoot*	Get(uint16 uiPlace);
	SInt32Vec3	GetTurn(uint16 uiPlace, int32 iTurn);
	SInt32Vec3	GetVehicleAt(uint16 uiPlace);

	bool		IsWalkShort(uint16 uiPlace, SInt32Vec2 sTo);
	int32		GetWalk(uint16 uiPlace, SInt32Vec2 sTo, int32 iMost);
	int32		GetTrouble(uint16 uiFrom, uint16 uiTo, SInt32Vec2 sFrom, SInt32Vec2 sTo);

protected:
	bool		FindFootAtKerb(uint16 uiPlace, SDriveFoot* psDest);
	bool		FindFootOfWay(uint16 uiPlace, SDriveFoot* psDest);
};


#endif // __DRIVE_FEET_H__

