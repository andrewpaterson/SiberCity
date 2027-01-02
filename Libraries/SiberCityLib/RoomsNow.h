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
#ifndef __ROOMS_NOW_H__
#define __ROOMS_NOW_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;


#define BLINDS_DOWN		16		//How far down a blind goes, and the ticks that it takes.


//A room's windows'.
struct SRoomBlinds
{
	bool	bDown;		//They are, or on their way.
	uint8	auiSpare[3];
	uint32	uiMoved;	//The tick that they began to at.
};

DATA_OF_FIXED_WIDTH(SRoomBlinds, 8);


//Who's in each of the city's rooms, as it was at the minute, and what can be seen of that from outside: its lights and its blinds.
class CRoomsNow
{
protected:
	CCityBehaviour*				mpcPeople;		//Who they are.  It has this.
	CArrayTemplate<uint8>		mauiUp;			//How many are awake in each,
	CArrayTemplate<uint8>		mauiPrivate;	//how many wouldn't be seen in it,
	CArrayTemplate<uint8>		mauiWorking;	//and how many are at work.
	CArrayTemplate<uint32>		mauiCustomers;	//The tick that somebody was last at a counter in each.
	CArrayTemplate<SRoomBlinds>	masBlinds;
	CArrayTemplate<uint16>		mauiRoomOf;		//By person, the room that they were up in, or CITY_NONE.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.
	void	Make(size uiRooms);

	void	Count(uint32 uiMoved);
	void	PassCustomers(void);
	size	NumRooms(void) const;
	uint8	NumUp(size uiRoom);
	bool	IsWorkedIn(size uiRoom);
	uint16	GetRoomOf(uint16 uiWho);
	bool	IsLit(uint16 uiRoom);
	bool	HasCustomers(uint16 uiRoom);
	int32	GetBlinds(uint16 uiRoom);

protected:
	void	MoveBlinds(uint32 uiMoved);
};


#endif // __ROOMS_NOW_H__

