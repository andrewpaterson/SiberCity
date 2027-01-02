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
#ifndef __CITY_SHOTS_H__
#define __CITY_SHOTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec3.h"
#include "CityPeopleFormat.h"


class CCityBehaviour;
class CFileReader;
class CFileWriter;


//The shots that are fired in the city: how far they reach, the marks they leave on walls and glass until those are mended, and who has only
//just fired.
class CCityShots
{
protected:
	CCityBehaviour*				mpcPeople;	//Whoever shoots and is shot at.  It has this.
	CArrayTemplate<SShotMark>	masMarks;	//The oldest first.
	CArrayTemplate<SShotFired>	masFired;	//The same, of the last second.

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	bool		WriteNow(CFileWriter* pcFile);
	bool		ReadNow(CFileReader* pcFile);		//Once it's made.
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		NextMinute(void);
	void		Tick(void);

	int32		GetFar(uint16 uiWho, uint16 uiAt);
	bool		IsClear(uint16 uiWho, uint16 uiAt);

	void		LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots);
	void		AddMark(SShotMark* psMark);
	size		NumMarks(void) const;
	SShotMark*	GetMark(size ui);

	void		Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon);
	size		NumFired(void) const;
	SShotFired*	GetFired(size ui);
	SShotFired*	FindBy(uint16 uiWho);

protected:
	SInt32Vec3	GetChest(uint16 uiWho);
	bool		FollowShot(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iFirst, int32 iMost, SInt32Vec3* psHit);
};


#endif // __CITY_SHOTS_H__

