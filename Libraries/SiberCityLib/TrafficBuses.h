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
#ifndef __TRAFFIC_BUSES_H__
#define __TRAFFIC_BUSES_H__
#include "BaseLib/Int32Vec2.h"
#include "BusRounds.h"


class CFileReader;
class CFileWriter;
class CCityTraffic;
class CTrafficNetwork;
struct SBusCall;
struct SCityVehicle;


//Whether a bus takes people.
enum EBusService
{
	SV_Running,
	SV_LastRun,		//It only sets down whoever's in it.
	SV_Empty,		//It goes by every stop, but one that it may be on its way to.
	SV_In,			//It's put away, and isn't in the city.
};


//The buses among a city's traffic.  They go up and down their lines and stand at every stop, all of them until somebody says which are in
//(StoreAll).
class CTrafficBuses
{
protected:
	CCityTraffic*		mpcTraffic;	//Whose it is.  It has this.
	CTrafficNetwork*	mpcNetwork;
	CBusRounds			mcRounds;

public:
	void		Init(CCityTraffic* pcTraffic);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	CBusRounds*	GetRounds(void);
	void		Make(size uiMost);
	void		ComeBack(SCityVehicle* psBus);
	SBusCall*	GetNextCall(SCityVehicle* psVehicle);
	void		PassCalls(SCityVehicle* psBus);
	void		StoreAll(void);
	uint16		FindStored(uint16 uiLine);
	bool		BringOut(uint16 uiBus, uint16 uiLine, uint16 uiLane, int32 iAlong);
	void		BringIn(uint16 uiBus, uint16 uiLine);
	bool		CanStore(uint16 uiBus);
	void		Store(uint16 uiBus);
	int32		GetFarAlong(uint16 uiLine, uint16 uiCall);
	int32		GetLineLength(uint16 uiLine);
	uint16		FindAt(uint16 uiLine, uint16 uiCall);
	void		Hold(uint16 uiBus);
	int32		GetAsideToCall(SCityVehicle* psBus, SBusCall* psCall);
	void		ComeToKerb(SCityVehicle* psBus, int32 iAside);
	void		ArriveAtStop(SCityVehicle* psBus);
	void		StandAtStop(SCityVehicle* psBus);

protected:
	bool		IsPassedBy(SCityVehicle* psBus);
};


#endif // __TRAFFIC_BUSES_H__

