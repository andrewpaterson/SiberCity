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
#ifndef __WALKER_RIDING_H__
#define __WALKER_RIDING_H__
#include "BaseLib/ArrayTemplate.h"
#include "ProceduralLib/BehaviourPlace.h"


class CFileReader;
class CFileWriter;
class CCityWalkers;
struct SCityWalker;
struct SRoomSpot;
struct SRideTaken;


//Whoever goes by bus or by train: waiting for one, getting on and off, and being taken along by it.
class CWalkerRiding
{
protected:
	CCityWalkers*				mpcWalkers;	//Whose it is.  It has this.
	CArrayTemplate<SRideTaken>	masTaken;	//The same: whoever got on a bus or a train.

public:
	void						Init(CCityWalkers* pcWalkers);
	void						Kill(void);
	bool						Write(CFileWriter* pcFile);
	bool						Read(CFileReader* pcFile);		//Once it's made.

	uint8						CountParty(SCityWalker* psWalker);
	void						Start(SCityWalker* psWalker);
	void						Ride(SCityWalker* psWalker);
	bool						IsRiding(uint16 uiWho);
	bool						IsRidingWith(uint16 uiWho, uint16 uiOther);
	bool						Doze(uint16 uiWho);
	void						Wake(uint16 uiWho);
	void						GetOffNext(uint16 uiWho);
	bool						IsWaitingUp(uint16 uiWho);
	void						GoUp(uint16 uiWho, uint16 uiPlatform, SPlace sFoot);
	bool						ComeIn(uint16 uiWho, uint16 uiPlatform, uint16 uiTrain);
	void						LeaveCity(uint16 uiWho, uint16 uiPlatform, SPlace sFoot);
	bool						HasLeftCity(uint16 uiWho);
	void						ComeDown(uint16 uiWho);
	bool						IsOnDuty(uint16 uiWho);
	int32						Skip(SCityWalker* psWalker, int32 iTicks);
	void						TakeWheel(uint16 uiWho, uint16 uiBus, SPlace sAt);
	void						PassStop(uint16 uiWho, SPlace sAt);
	uint16						GetWheel(uint16 uiWho);
	void						Forget(void);
	void						SetNoRides(uint16 uiWho, bool bNoRides);
	CArrayTemplate<SRideTaken>*	GetTaken(void);
	bool						IsOnRide(SCityWalker* psWalker);
	bool						IsOnPlatform(SCityWalker* psWalker);
	bool						IsAtStop(uint16 uiWho);
	SRoomSpot*					FindSeatOf(uint16 uiWho);
	bool						IsAtPlatform(uint16 uiWho);

protected:
	void						AddTaken(SCityWalker* psWalker);
	void						TakeTurn(SCityWalker* psWalker, uint16 uiCall, SPlace sFoot);
	void						TakeSeat(SCityWalker* psWalker, uint16 uiStop);
	void						WalkInstead(SCityWalker* psWalker);
	void						WaitFor(SCityWalker* psWalker);
	bool						ClimbToStop(SCityWalker* psWalker);
	void						GetOn(SCityWalker* psWalker);
	SCityWalker*				StartAtPlatform(uint16 uiWho, uint16 uiPlatform, SPlace sFoot);
	void						WakePastStop(SCityWalker* psWalker, uint16 uiCall);
	void						Leave(SCityWalker* psWalker);
	void						GoDown(SCityWalker* psWalker);
};


#endif // __WALKER_RIDING_H__

