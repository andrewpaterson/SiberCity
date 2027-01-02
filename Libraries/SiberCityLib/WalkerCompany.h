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
#ifndef __WALKER_COMPANY_H__
#define __WALKER_COMPANY_H__
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CCityWalkers;
struct SCityWalker;


#define BESIDE_MOST			3	//Who walk with somebody: two by two.


//Whoever walks beside somebody.
class CWalkerCompany
{
protected:
	CCityWalkers*			mpcWalkers;		//Whose it is.  It has this.
	CArrayTemplate<uint16>	mauiAtSides;	//Those of them who are beside somebody, and maybe some who were until this tick.

public:
	void		Init(CCityWalkers* pcWalkers);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		WaitForOther(uint16 uiWho, uint16 uiWith);
	bool		WalkBeside(uint16 uiWho, uint16 uiWith);
	int32		CountBeside(uint16 uiWith);
	bool		IsBeside(uint16 uiWho);
	void		SetPaceMost(uint16 uiWho, uint8 uiPaceMost);
	void		LeaveSide(uint16 uiWho);
	void		Pass(void);
	size		NumAtSides(void) const;
	uint16		GetAtSide(size ui);

protected:
	SInt32Vec2	GetAside(SCityWalker* psWith);
	SInt32Vec2	GetBeside(SCityWalker* psWith);
	SInt32Vec2	GetPlaceOf(SCityWalker* psWalker, SCityWalker* psWith);
	uint8		FindFreePlace(uint16 uiWith);
	void		SetPaces(void);
	void		KeepBeside(uint16 uiWho);
	void		KeepBehind(uint16 uiWho);
};


#endif // __WALKER_COMPANY_H__

