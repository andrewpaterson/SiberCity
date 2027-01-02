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
#ifndef __DOOR_TURNS_H__
#define __DOOR_TURNS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"


class CFileReader;
class CFileWriter;


#define DOOR_OUT_TICKS		36		//While people keep coming out of a door they do so for as long as this,
#define DOOR_IN_TICKS		60		//and then those who wait outside it go in for as long as this.
#define DOOR_CLEAR_TICKS	8		//Between one's turn and the other's, for whoever's in the doorway.
#define DOOR_FORGOTTEN		100		//Ticks after the last came out.


struct SDoorTurn
{
	uint32	uiDoor;
	int32	iFirst;			//The tick that they began to come out on,
	int32	iUntil;			//and when the last of them is clear.
};

DATA_OF_FIXED_WIDTH(SDoorTurn, 12);


//The doors, of lifts and of whatever's ridden, that people are getting out of, so that those who'd get in stand aside first.
class CDoorTurns
{
protected:
	CArrayTemplate<SDoorTurn>	masDoors;

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		LetOut(uint32 uiDoor, int32 iTick, int32 iTicks);
	void		Open(uint32 uiDoor, int32 iTick, int32 iTicks);
	bool		IsLettingOut(uint32 uiDoor, int32 iTick);
	bool		IsLettingIn(uint32 uiDoor, int32 iTick);

protected:
	SDoorTurn*	Find(uint32 uiDoor, int32 iTick);
	int32		GetTurn(uint32 uiDoor, int32 iTick);
};


#endif // __DOOR_TURNS_H__

