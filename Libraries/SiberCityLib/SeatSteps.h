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
#ifndef __SEAT_STEPS_H__
#define __SEAT_STEPS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec3.h"


class CFileReader;
class CFileWriter;


#define SEAT_STEP_PACE		24		//WALK_UNITS a tick,
#define SEAT_STEP_CATCH		64		//or as many as this once they're on their way, so that somebody who runs doesn't get ahead of where they're drawn,
#define SEAT_STEP_FAR		1024	//and no seat's further than this from where it's got into.
#define SEAT_STEP_SHUFFLE	256		//Those who stop beside the place that they stand at step over to it as well, if it's as near as this.
#define SEAT_STEP_FORGOTTEN	8		//Ticks since they were last drawn: nobody saw where they were.


struct SSeatStep
{
	SInt32Vec3	sPlace;		//Where they were drawn last,
	int32		iTick;		//and when.  -1 if they never were.
	int32		iStorey;
	uint32		uiWalked;
	uint8		uiFacing;
	bool		bOn;		//They were on a seat or a bed, or in something.
	bool		bOver;		//They're between it and the floor.
	uint8		uiSpare;
};

DATA_OF_FIXED_WIDTH(SSeatStep, 28);


//Has people go over to a seat or a bed from the floor before it, and back, where they'd be drawn on it from one tick to the next.
//So do those who stop walking a little aside of where they're to stand.
//It's only how they're drawn: as far as anything else goes they're on it already.
class CSeatSteps
{
protected:
	CArrayTemplate<SSeatStep>	masSteps;		//By person.

public:
	void	Init(void);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.

	void	Make(size uiPeople);

	bool	IsOver(uint16 uiWho, int32 iTick, SInt32Vec3* psPlace);
	bool	Move(uint16 uiWho, int32 iTick, int32 iStorey, bool bOn, bool bWalks, SInt32Vec3* psPlace, uint8* puiFacing, uint32* puiWalked);
};


#endif // __SEAT_STEPS_H__

