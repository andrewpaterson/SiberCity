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
#ifndef __CITY_ROOM_AIR_H__
#define __CITY_ROOM_AIR_H__
#include "ProceduralLib/BehaviourStepper.h"
#include "BaseLib/ArrayTemplate.h"
#include "CityFans.h"
#include "RoomAir.h"
#include "RoomHeats.h"
#include "WindowsNow.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;
class CObjectReader;
class CObjectWriter;


#define AIR_TOO_SMOKY	0.15f	//Smoke in a room from which somebody does something about it.


//How the air in a room is to whoever's there.
enum EAirNeed
{
	AN_None,
	AN_Hot,
	AN_Smoky,
	AN_Good,		//Nothing that's open or on is needed any more.
};


//Somebody who's on their way to a window or a fan.
struct SAirErrand
{
	uint16	uiWho;
	uint16	uiRoom;
	uint32	uiWhich;		//Of the city's fans, or of its windows.
	uint32	uiSince;		//The minute that they were sent, or that they couldn't get to it.
	bool	bFan;
	bool	bOn;			//Or open.
	bool	bFailed;		//They couldn't.
	uint8	uiPad;
};


//How hot and smoky it is where people are: the windows that are open, the fans that are on, what heats the rooms, and whoever's on their way to
//do something about it.
class CCityRoomAir
{
protected:
	CCityBehaviour*				mpcPeople;	//Whose rooms they are.  It has this.
	CWindowsNow					mcWindows;
	CFansNow					mcFans;
	CRoomAir					mcAir;
	CRoomHeats					mcHeats;
	CArrayTemplate<SAirErrand>	masErrands;

public:
	void			Init(CCityBehaviour* pcPeople);
	void			Kill(void);
	bool			WriteNow(CFileWriter* pcFile);
	bool			ReadNow(CFileReader* pcFile);		//Once it's made.
	bool			Write(CObjectWriter* pcFile);
	bool			Read(CObjectReader* pcFile);
	void			Make(void);
	void			Settle(void);

	void			NextMinute(void);
	void			Tick(void);

	CWindowsNow*	GetWindows(void);
	CFansNow*		GetFans(void);
	CRoomAir*		GetAir(void);
	CRoomHeats*		GetHeats(void);

	void			OpenWindow(uint32 uiWindow, bool bOpen);
	void			SwitchFan(uint32 uiFan, bool bOn);
	bool			IsHeatOn(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel);
	uint16			GetWelder(uint16 uiX, uint16 uiY, uint16 uiLevel);
	uint16			GetWelderNear(uint16 uiX, uint16 uiY, uint16 uiLevel);

	size			NumErrands(void) const;
	SAirErrand*		FindErrand(uint16 uiWho);
	SInt32Vec2		GetAirCell(SAirErrand* psErrand);
	int32			GetAirSide(SAirErrand* psErrand);
	void			FindWant(uint16 uiWho, SWant* psWant);
	bool			FindByAir(uint16 uiWho, SStepAt* psAt);
	bool			SeeToAir(uint16 uiWho);

protected:
	void			HeatRooms(int32 iPart);
	uint16			GetWhoIsAt(SHeatSource* psSource);
	uint16			GetWhoWelds(SHeatSource* psBench);
	void			SwitchFans(int32 iPart);
	bool			WouldRun(uint32 uiFan);
	bool			IsCoolerWanted(SCityFan* psFan, bool bOn);
	void			AddWindowAir(uint32 uiWindow, bool bOpen);
	void			AddFanAir(uint32 uiFan, bool bOn);

	SAirErrand*		FindErrandIn(uint16 uiRoom);
	EAirNeed		GetAirNeed(uint16 uiRoom);
	bool			FindToAir(uint16 uiRoom, bool bOn, bool bSmoky, uint32 uiLeast, SAirErrand* psErrand);
	bool			FindLeftOn(uint16 uiWho, SAirErrand* psErrand);
	bool			MaySeeToAir(uint16 uiWho);
	void			SendToAir(void);
};


#endif // __CITY_ROOM_AIR_H__

