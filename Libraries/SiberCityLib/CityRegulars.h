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
#ifndef __CITY_REGULARS_H__
#define __CITY_REGULARS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Define.h"


class CFileReader;
class CFileWriter;


#define REGULAR_DAYS	3		//That two have ridden together on when they get to know each other.


//Two who don't know each other, but have ridden on the same bus or taken the same train.
struct SRodeTogether
{
	uint16	uiWho;		//The lower of the two.
	uint16	uiOther;
	uint16	uiDay;		//When they last did,
	uint16	uiDays;		//and on how many days they have.
};


//Who has seen whom on the way, until they know each other or haven't for some days.
class CCityRegulars
{
protected:
	CArrayTemplate<SRodeTogether>	masPairs;
	uint16							muiTidied;	//The day that the old ones were last forgotten.

public:
	void	Init(void);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);

	bool	Meet(uint16 uiWho, uint16 uiOther, uint16 uiDay);
	size	NumPairs(void) const;

protected:
	void	ForgetOld(uint16 uiDay);
};


#endif // __CITY_REGULARS_H__

