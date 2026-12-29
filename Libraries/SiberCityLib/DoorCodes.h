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
#ifndef __DOOR_CODES_H__
#define __DOOR_CODES_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityPeopleFormat.h"


class CCityRooms;
class CIndoorWays;


#define DOOR_CODES		9999	//They're from 1 to this.
#define DOOR_NO_LOCK	0
#define DOOR_STRONG		0x8000	//Added to that of a door that's been made stronger.


//The code that opens each home, firm and shop of a city, which are units here and numbered as its SCityHomes are, and who's been
//told one.  Those who live or work there aren't among them: they know it anyway.
class CDoorCodes
{
protected:
	CArrayTemplate<uint16>		mauiCodes;	//By unit, DOOR_NO_LOCK for one that has none, and with DOOR_STRONG.
	CArrayTemplate<SToldCode>	masTold;
	CArrayTemplate<uint16>		mauiOuter;	//By unit, which other one it's got to through, or CITY_NONE.  It isn't saved.

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		Make(CCityRooms* pcRooms, uint32 uiSeed);
	void		FindOuter(CCityRooms* pcRooms, CIndoorWays* pcWays);

	size		NumUnits(void) const;
	bool		HasLock(uint16 uiUnit) const;
	uint16		GetCode(uint16 uiUnit) const;
	uint16		GetOuter(uint16 uiUnit) const;
	void		Change(uint16 uiUnit);
	bool		IsStrong(uint16 uiUnit) const;
	void		Strengthen(uint16 uiUnit);

	void		Tell(uint16 uiWho, uint16 uiUnit);
	void		Forget(uint16 uiWho);
	bool		IsTold(uint16 uiWho, uint16 uiUnit);
	size		NumTold(void) const;
	SToldCode*	GetTold(size uiTold);
};


#endif // __DOOR_CODES_H__

