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
#ifndef __CITY_VISITORS_H__
#define __CITY_VISITORS_H__
#include "BaseLib/ArrayTemplate.h"


class CCityBehaviour;
class CCityRides;
class CFileReader;
class CFileWriter;


//Where somebody who lives elsewhere is.
enum EVisit
{
	VS_Away,
	VS_Coming,		//On a train, or on their way down from the platform, or driving.
	VS_Here,
	VS_Leaving,		//Until the train that they're on is out of the city, or their car.
};


struct SCityVisitor
{
	uint16	uiWho;
	uint16	uiVisited;	//The day that they last came.
	uint16	uiFrom;		//The minutes of the day that they come at,
	uint16	uiUntil;	//and that they set out for home at.
	uint16	uiOutside;	//Where their car is while they're away, or BEHAVIOUR_NONE if they come by train.
	uint8	uiVisit;	//EVisit.
	uint8	uiPresents;	//How many more they'd still buy to take home,
	uint8	uiShopsAt;	//and the quarter of an hour of the day that they next look for one at.
	bool	bByCar;		//They're to have a car.
};


//Those who come into the city by train or by car for the day.  They're people like any other, with needs and with money to spend, but have no
//home and no work here, and while they're away nothing happens to them.  They come in on a train that's seen, and leave on one, with the presents
//that they've bought.  Or they drive in by a road, park near a shop, and drive out again from wherever their car is by then.
//
//Whoever's given a home here is a visitor no longer, wherever they are at the time.
class CCityVisitors
{
protected:
	CCityBehaviour*					mpcPeople;
	CCityRides*						mpcRides;		//NULL if nothing's ridden.
	CArrayTemplate<SCityVisitor>	masVisitors;	//In the order of who they are.

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);

	void			Make(CCityBehaviour* pcPeople, CCityRides* pcRides);
	void			Add(uint16 uiWho, bool bByCar);
	void			AddCars(void);
	void			Begin(void);
	void			GoOn(void);
	void			Tick(void);

	size			NumVisitors(void) const;
	SCityVisitor*	GetVisitor(size uiVisitor);
	SCityVisitor*	Find(uint16 uiWho);
	bool			IsOut(uint16 uiWho);
	size			NumHere(void);
	bool			IsTimeToShop(SCityVisitor* psVisitor);
	uint8			ChoosePresent(SCityVisitor* psVisitor);
	bool			HasCarHere(uint16 uiWho);
	bool			FindCarHome(uint16 uiWho, SPlace* psDest);

protected:
	int32			GetToSpend(uint16 uiWho);
	void			CarryPresents(uint16 uiWho);
	void			TakePresentsHome(uint16 uiWho);
	bool			IsVisiting(SCityVisitor* psVisitor);
	uint16			FindPlatform(SCityVisitor* psVisitor);
	SPlace			GetAway(uint16 uiPlatform);
	void			Arrive(SCityVisitor* psVisitor);
	uint16			GetCar(SCityVisitor* psVisitor);
	bool			HasCarOutside(SCityVisitor* psVisitor);
	bool			FindShop(SInt32Vec2 sNear, SInt32Vec2* psDest);
	bool			FindParking(SCityVisitor* psVisitor, SInt32Vec2* psShop, uint16* puiTo);
	void			SetBase(SCityVisitor* psVisitor, SInt32Vec2 sCell);
	bool			BeginByCar(SCityVisitor* psVisitor);
	void			DriveIn(SCityVisitor* psVisitor);
	void			GetThere(SCityVisitor* psVisitor);
	bool			DriveHome(SCityVisitor* psVisitor);
	void			ComeIn(SCityVisitor* psVisitor);
	void			GoAway(SCityVisitor* psVisitor);
	void			GoHome(SCityVisitor* psVisitor);
	void			SetMoney(uint16 uiWho, int32 iMoney);
};


#endif // __CITY_VISITORS_H__

