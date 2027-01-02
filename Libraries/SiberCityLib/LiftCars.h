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
#ifndef __LIFT_CARS_H__
#define __LIFT_CARS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "CityRooms.h"
#include "CityUnits.h"


class CFileReader;
class CFileWriter;


#define LIFT_CAR_HOLDS		9		//As many as there are gasLiftPlaces.
#define LIFT_STOREY_TICKS	4		//That one takes to go by a storey,
#define LIFT_GLASS_TICKS	12		//and that a glass one does, for it to be seen on its way.
#define LIFT_GOODS_TICKS	9		//A goods lift's,
#define LIFT_GOODS_OPEN		24		//and how long it stands open for whatever's to be put in it.
#define LIFT_OPEN_TICKS		10		//Until its doors are open, as long as CAreaDoors takes to slide them,
#define LIFT_SHUT_TICKS		11		//and until they're shut again.
#define LIFT_QUIET_TICKS	5		//It goes on once nobody's got in or out for so long,
#define LIFT_HELD_MOST		60		//or for so long if there's somebody who can't get to it.
#define LIFT_IDLE_MOST		400		//Ticks until one that nobody's called is forgotten,
#define LIFT_HOME_AFTER		200		//and until it goes back to where it waits.
#define LIFT_STOREYS_MOST	32		//Higher ones aren't seen to move: there's a bit for each storey.
#define LIFT_STOREY_HIGH	(LEVELS_IN_STOREY * PATTERN_SIZE * WALK_UNITS)
#define LIFT_CAR_NONE		0xffff
#define LIFT_PLACE_NONE		0xff


enum ELiftCarState
{
	LC_Shut,		//At a storey, or between two if its iGone isn't 0.
	LC_Open,
	LC_Closing,
};


//One of a lift's cars.
struct SLiftCar
{
	uint16	uiCore;			//Whose lift it's one of, or CITY_NONE.
	uint8	uiState;		//ELiftCarState.
	int8	iWay;			//1 up, -1 down, or 0 if it's going nowhere yet.
	int16	iStorey;		//The one that it's at, or left last,
	int16	iGone;			//and how many ticks ago it did.
	int16	iTicks;			//Of its uiState.
	int16	iQuiet;			//Since somebody last got in or out.
	int16	iHome;			//The storey that it waits at while nobody wants it.
	bool	bComing;		//Somebody has been on their way to its doors since the last tick.
	bool	bGlass;			//It's seen wherever it is, so it's never forgotten.
	uint16	uiPlaces;		//A bit for each that's taken,
	uint16	uiPlacesNow;	//and for each that has been since the last tick.
	uint32	uiTo;			//A bit for each storey that somebody in it goes to,
	uint32	uiToNow;		//and the same since the last tick.
	int32	iUsed;			//The tick that somebody last was in it or called it.
	bool	bGoods;
	uint8	auiSpare[3];

	void	Init(uint16 uiCoreOf, SRoomCore* psCore, int32 iStoreyAt, int32 iTick);
	int32	GetStoreyTicks(void) const;
	int32	GetHeight(void) const;	//Of its floor over the ground storey's, in WALK_UNITS.
};

DATA_OF_FIXED_WIDTH(SLiftCar, 36);


//The storeys of a lift that people wait on.
struct SLiftCalls
{
	uint16	uiCore;
	uint16	uiSpare;
	uint32	uiUp;			//A bit for each where somebody wants to go up,
	uint32	uiDown;			//or down.

	void	Init(uint16 uiCoreOf);
};

DATA_OF_FIXED_WIDTH(SLiftCalls, 12);


//Somebody's place in one of them.
enum ELiftRide
{
	LR_None,
	LR_Coming,		//It's kept for them while they walk to its doors.
	LR_GettingIn,
	LR_In,
	LR_GettingOut,
};


struct SLiftRide
{
	uint8	uiState;		//ELiftRide.
	uint8	uiPlace;		//Of gasLiftPlaces.
	uint16	uiCar;
	uint16	uiTicks;		//Of their uiState.
};

DATA_OF_FIXED_WIDTH(SLiftRide, 6);


//The cars of the lifts that are being watched.  Each goes on the way it's going while anybody in it, or waiting, wants to go further
//that way, and stops for whoever goes that way too, until it's full.  A lift that nobody's watching has none, and only takes as long as it
//would.  A high building's has several cars, which take turns at its doors.
//
//Nobody's taken out of one: whoever's in it, or calls it, says so again each tick, and those who don't any more aren't there.
class CLiftCars
{
protected:
	CArrayTemplate<SLiftCar>	masCars;
	CArrayTemplate<SLiftCalls>	masCalls;	//Since the last tick.

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Call(uint16 uiCore, SRoomCore* psCore, int32 iStorey, int32 iTo, int32 iTick);
	uint16		FindOpen(uint16 uiCore, int32 iStorey, int32 iTo, uint8 uiPeople);
	uint8		TakePlace(uint16 uiCar, int32 iTo);
	void		Hold(uint16 uiCar, uint8 uiPlace, int32 iTo, uint8 uiState);
	bool		CanGetOut(uint16 uiCar, int32 iTo);
	bool		CanStillGetIn(uint16 uiCar, uint16 uiCore, int32 iStorey);
	void		Tick(int32 iTick);

	size		NumCars(void) const;
	SLiftCar*	GetCar(size uiCar);
	SLiftCar*	FindCar(uint16 uiCore);

protected:
	SLiftCalls*	FindCalls(uint16 uiCore);
	SLiftCar*	GetUnusedCar(void);
	void		AddCars(uint16 uiCore, SRoomCore* psCore, int32 iTick);
	bool		IsOpenAt(uint16 uiCore, int32 iStorey);
	bool		IsFirstTo(SLiftCar* psCar, int32 iStorey);
	uint32		GetWanted(SLiftCar* psCar);
	bool		StopsHere(SLiftCar* psCar);
	void		Choose(SLiftCar* psCar);
	void		Move(SLiftCar* psCar, int32 iTick);
	void		Stand(SLiftCar* psCar);
};


int32		GetNumLiftCars(SRoomCore* psCore);
int32		GetLiftHome(SRoomCore* psCore, int32 iCar);
SInt32Vec2	GetLiftPlace(SRoomCore* psCore, uint8 uiPlace);


#endif // __LIFT_CARS_H__

