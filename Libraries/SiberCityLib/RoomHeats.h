/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ROOM_HEATS_H__
#define __ROOM_HEATS_H__
#include "CityHomes.h"
#include "RoomAir.h"


class CFileReader;
class CFileWriter;


#define HEAT_SOURCE_NONE	UINT32_MAX


//How hot and smoky a kind of thing is.
struct SHeatKind
{
	uint16	uiProp;
	bool	bManned;		//Only while somebody's at it.
	float32	fHeat;			//Degrees of a game cell's air in a minute,
	float32	fSmoke;			//and how much smoke, as an SAirCell's.
};


//One of them, in a room.
struct SHeatSource
{
	const SHeatKind*	psKind;		//Not held.
	uint32	uiCell;			//Of the air.
	uint16	uiX;
	uint16	uiY;
	uint16	uiLevel;		//Its prop's, over the ground.
	uint16	uiProp;
	uint32	uiSpot;			//Where whoever uses it stands, or HOME_SPOTS_NONE.
	bool	bOn;
};


//Everything in a city's rooms that heats them, or that only somebody who's at it lights.
class CRoomHeats
{
protected:
	CArrayTemplate<SHeatSource>	masSources;		//Row by row, as the city's game cells are.

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CCityHomes* pcHomes, CRoomAir* pcAir);

	size			NumSources(void) const;
	SHeatSource*	Get(size uiSource);
	uint32			Find(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel);
	void			Pass(CRoomAir* pcAir, size uiFrom, size uiEnd);		//What those of them give off in a minute.

protected:
	void			AddAt(CCityGrid* pcGrid, CCityRooms* pcRooms, CRoomAir* pcAir, int32 x, int32 y);
	void			FindSpots(CCityHomes* pcHomes, CRoomAir* pcAir);
};


const SHeatKind*	GetHeatKind(uint16 uiProp);


#endif // __ROOM_HEATS_H__

