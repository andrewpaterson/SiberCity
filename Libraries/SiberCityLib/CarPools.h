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
#ifndef __CAR_POOLS_H__
#define __CAR_POOLS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec2.h"
#include "ProceduralLib/BehaviourPlace.h"


class CFileReader;
class CFileWriter;


#define POOL_MOST		3		//Whom somebody drives beside themselves.


class CCityBehaviour;
struct SWant;


//Somebody who works with others that live near them.
struct SCarPool
{
	uint16	uiDriver;		//Who drives them, or BEHAVIOUR_NONE.
	uint16	uiNext;			//Of those who drives them has, or the first of whoever they drive.
	uint8	uiWith;			//How many they drive.
	uint8	uiSpare;
};

DATA_OF_FIXED_WIDTH(SCarPool, 6);


//Those with no car who go to work, and home again, with somebody who has one: they live near each other, work in the same building and have the same
//hours.  Whoever drives goes sooner for it and waits, and the rest go out to the car when they see that it's taken.  Who goes with whom is found
//anew every night.
class CCarPools
{
protected:
	CCityBehaviour*				mpcPeople;	//It has this.
	CArrayTemplate<SCarPool>	masPools;	//By who they are.
	uint32						muiMade;	//The day that they're for, or UINT32_MAX.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.
	void	Pass(void);

	uint16	GetDriverOf(uint16 uiWho);
	uint16	GetFirstWith(uint16 uiDriver);
	uint16	GetNextWith(uint16 uiWho);
	int32	NumWith(uint16 uiDriver);

	uint16	GetCarFor(uint16 uiWho);
	bool	IsSameWay(uint16 uiWho, uint16 uiOther);
	bool	IsExpected(uint16 uiWho);
	bool	IsForOthers(uint16 uiDriver, uint16 uiVehicle);
	bool	IsComing(uint16 uiVehicle, uint16 uiDriver);
	void	FindWant(uint16 uiWho, SWant* psWant);

protected:
	void	MakePools(void);
	bool	MayBeWith(uint16 uiWho, bool bDrives);
	bool	DoesDrive(uint16 uiDriver);
	uint16	FindDriverIn(uint16 uiHousehold);
	bool	IsSameShift(uint16 uiWho, uint16 uiOther);
	bool	IsStillWith(uint16 uiWho);
	uint16	GetCarOf(uint16 uiDriver);
	bool	IsByCar(uint16 uiWho, uint16 uiVehicle);
	bool	IsToWork(uint16 uiDriver);
	bool	IsCarBy(uint16 uiDriver, SInt32Vec2 sCell, int32 iFar);
	uint16	GetCalledTo(uint16 uiWho);
	bool	IsToTakeHome(uint16 uiDriver);
	void	PassCar(uint16 uiVehicle, uint16 uiDriver);
};


#endif // __CAR_POOLS_H__

