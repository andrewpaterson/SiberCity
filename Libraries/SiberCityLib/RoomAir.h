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
#ifndef __ROOM_AIR_H__
#define __ROOM_AIR_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec3.h"
#include "ProceduralLib/BehaviourWorld.h"


class CCityRooms;
struct SAirWayMade;
class CObjectReader;
class CObjectWriter;


#define AIR_SQUARE			4			//Game cells a side, as the wind's are.
#define AIR_NONE			UINT32_MAX
#define PERSON_HEAT			0.12f		//What somebody gives off in a minute, in degrees of a game cell's air.
#define AIR_OUTSIDE_DEGREES	24.0f		//Until SetOutside says what it is.
#define AIR_PARTS			TICKS_IN_MINUTE	//In which all of it is worked out once.


//Some of a room: what of it is in one of those squares.
struct SAirCell
{
	uint16	uiRoom;
	uint16	uiSquareX;
	uint16	uiSquareY;
	uint16	uiCells;		//Game cells of it.
	uint32	uiFirstWay;
	uint32	uiWays;
	float32	fOutside;		//How much heat goes through its outside walls, for each degree, and
	float32	fDraught;		//how much air goes through its shut windows and its doors to the street.
};


//How it is in one.
struct SAirNow
{
	float32	fHot;			//Degrees over what it is outside,
	float32	fSmoke;			//and how much of a pixel that's seen through a cell of it is smoke, or more.
	float32	fOpen;			//How much air goes out by open windows and by fans in walls,
	float32	fBlown;			//and how much more of it goes everywhere, where a fan stirs it.
};


//Between a cell and one that it's next to.  Each has one of its own.
struct SAirWay
{
	uint32	uiTo;
	float32	fIn;			//How much air comes in from there in a minute, in game cells of a storey,
	float32	fOut;			//and how much goes.  More goes up a stair than comes down.
	float32	fLeaks;			//Heat, that goes through what's solid.
};


//How hot and how smoky the city's rooms are.
//
//Every room is cut into the wind's squares, and a small one is a single cell.  Air goes between them where people can walk, and more of it goes out by a
//window that's open.  Heat goes a little through walls and floors as well.  All of the city is worked out once a minute of its own, an AIR_PARTS-th at each
//tick, from how all of it was the minute before.  So it's the same whoever looks.
//
//How hot a room is is kept as so much more than it is outside.  As it gets warmer or cooler outside the rooms stay as they were, and then follow as their heat
//goes through the walls.
class CRoomAir
{
protected:
	CCityRooms*					mpcRooms;		//Not held.
	CArrayTemplate<SAirCell>	masCells;		//A room's are together.
	CArrayTemplate<SAirWay>		masWays;
	CArrayTemplate<uint32>		mauiFirst;		//By room, and one more.
	CArrayTemplate<SAirNow>		masNow;			//By cell, as all that follow are.
	CArrayTemplate<SAirNow>		masNext;		//What's being worked out.
	CArrayTemplate<float32>		mafHeats;		//What's been put in since the last minute, in degrees of a game cell,
	CArrayTemplate<float32>		mafSmokes;
	CArrayTemplate<float32>		mafCools;		//and how much of it goes by coolers, of what it's over COOLED_DEGREES.
	CArrayTemplate<float32>		mafSaved;		//How hot and how smoky each was, only between Read and Make.
	float32						mfOutside;		//Degrees.
	int32						miPart;

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityRooms* pcRooms);
	bool		Write(CObjectWriter* pcFile);
	bool		Read(CObjectReader* pcFile);

	bool		Tick(void);			//Whether that was the last part.

	size		NumCells(void) const;
	SAirCell*	GetCell(size uiCell);
	SAirWay*	GetWay(size uiWay);
	uint32		Find(uint16 uiRoom, int32 x, int32 y);
	uint32		GetFirst(uint16 uiRoom);
	uint32		NumIn(uint16 uiRoom);

	float32		GetDegrees(uint32 uiCell);
	float32		GetSmoke(uint32 uiCell);
	float32		GetRoomDegrees(uint16 uiRoom);
	float32		GetRoomSmoke(uint16 uiRoom);
	float32		GetOutside(void);
	void		SetOutside(float32 fDegrees);			//Only between one minute's working out and the next's.
	void		SetAllDegrees(float32 fDegrees);
	void		SetDegrees(uint32 uiCell, float32 fDegrees);
	void		SetSmoke(uint32 uiCell, float32 fSmoke);

	void		AddHeat(uint32 uiCell, float32 fDegrees);
	void		AddSmoke(uint32 uiCell, float32 fSmoke);
	void		AddCool(uint32 uiCell, float32 fCool);
	void		Open(uint32 uiCell, float32 fMore);		//Or less.
	void		OpenDoor(uint32 uiCell);				//One to the street, that's there for good.
	void		Blow(uint32 uiCell, float32 fMore);		//Air goes in and out of it by so much more of what it would.

protected:
	void		MakeCells(void);
	void		MakeWays(void);
	void		AddWay(CArrayTemplate<SAirWayMade>* pasMade, uint32 uiFrom, uint32 uiTo, float32 fIn, float32 fOut, float32 fLeaks);
	void		AddWaysOf(CArrayTemplate<SAirWayMade>* pasMade, SInt32Vec3 sPlace);
	void		Work(size uiFrom, size uiEnd);
};


#endif // __ROOM_AIR_H__

