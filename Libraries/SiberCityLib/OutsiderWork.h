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
#ifndef __OUTSIDER_WORK_H__
#define __OUTSIDER_WORK_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec3.h"


class CCityGrid;


#define OUTSIDER_WORK_FIRST	0xe000	//Whoever's at one is numbered from here, after everything that the CCityRides and the COwnedVehicles number.


enum EOutsiderWork
{
	OJ_Cradle,		//Washing windows, down a high wall and up again on ropes.
	OJ_Crane,		//At the levers of a crane on a quay.
	OJ_Barge,		//In the wheelhouse of one that's moored.

	OJ_Max,
};


//Somewhere up in the air or on the water, that nobody who lives in the city can get to.
struct SOutsiderWork
{
	SInt32Vec3	sPlace;		//Its prop's north west and lowest corner, in WALK_UNITS.  A cradle's when it's as high as it goes.
	uint8		uiKind;		//EOutsiderWork.
	uint8		uiTurn;		//Its prop's.
	uint16		uiDown;		//How many storeys a cradle can go down from there, with nothing in its way.
};


//What people from outside the city do in it, and when.  Who's at work, and how far down a cradle is, are only worked out from the time, so
//there's nothing to pass a tick of or to save.  The days are a CCityBehaviour's, whose weekend it is.
class COutsiderWork
{
protected:
	CArrayTemplate<SOutsiderWork>	masWork;

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityGrid* pcGrid);

	size			NumWork(void) const;
	SOutsiderWork*	Get(size uiWork);
	bool			IsAtWork(size uiWork, int32 iDay, int32 iMinute);
	int32			GetDown(size uiWork, int32 iDay, int32 iMinute, int32 iTick, bool* pbMoving);

protected:
	uint16			FindDown(CCityGrid* pcGrid, SInt32Vec3 sFine, uint16 uiProp, uint8 uiTurn);
};


const char*	GetOutsiderWorkName(uint8 uiKind);


#endif // __OUTSIDER_WORK_H__

