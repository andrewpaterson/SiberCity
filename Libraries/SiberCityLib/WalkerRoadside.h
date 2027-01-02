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
#ifndef __WALKER_ROADSIDE_H__
#define __WALKER_ROADSIDE_H__
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CCityWalkers;
struct SBlocked;
struct SCityWalker;


//Whoever is at the kerb or in the road: waiting to cross, cutting across where there's no crossing, and walking along the edge past a crowd.
class CWalkerRoadside
{
protected:
	CCityWalkers*				mpcWalkers;		//Whose it is.  It has this.
	CArrayTemplate<SBlocked>	masShoves;		//The same: whoever came up out of the road, and whom they pushed.
	CArrayTemplate<SInt32Vec2>	masByCrossing;	//A way without cutting across.

public:
	void		Init(CCityWalkers* pcWalkers);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		SetRoadFrom(uint16 uiWho, uint8 uiRoadFrom);
	void		SetCutsFrom(uint16 uiWho, uint8 uiCutsFrom);
	uint8		GetRoadside(uint16 uiWho);
	bool		IsRunning(uint16 uiWho);
	bool		IsUrgent(SCityWalker* psWalker);
	bool		DoesRun(SCityWalker* psWalker);
	bool		IsInRoad(uint16 uiWho);
	size		NumShoves(void) const;
	SBlocked*	GetShove(size uiShove);
	bool		IsOnRed(SCityWalker* psWalker);
	bool		IsOffKerb(SCityWalker* psWalker);
	void		LookAtRoad(SCityWalker* psWalker);
	void		End(SCityWalker* psWalker);
	void		ComeUp(SCityWalker* psWalker);
	void		Stumble(SCityWalker* psWalker);
	void		SetDown(SCityWalker* psWalker);
	bool		Confront(uint16 uiWho, uint16 uiOther);
	bool		IsAtCut(SCityWalker* psWalker);
	EWayKerb	GetKerb(SCityWalker* psWalker);
	void		CutAcross(SCityWalker* psWalker);
	void		GoByCrossing(SCityWalker* psWalker);
	void		Forget(void);
	bool		MustWait(SCityWalker* psWalker);
	bool		RunsOver(SCityWalker* psWalker);
	bool		WaitAtKerb(SCityWalker* psWalker);
	bool		IsAtKerb(SCityWalker* psWalker);
	bool		IsBeforeVehicle(SCityWalker* psWalker);
	bool		IsBehindStanding(SCityWalker* psWalker);
	bool		CanDash(SCityWalker* psWalker, int32 iAfter);
	bool		IsHeldInMiddle(SCityWalker* psWalker, int32 iPace);
	bool		IsNearKerb(SCityWalker* psWalker);
	bool		IsWaitingToJaywalk(SCityWalker* psWalker);
	void		FindKerbs(SCityWalker* psWalker, SInt32Vec2* psFrom, SInt32Vec2* psTo);

protected:
	bool		IsLetAcross(SCityWalker* psWalker);
	bool		Jaywalks(SCityWalker* psWalker);
	int16		GetRoadBeside(SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iSide);
	int16		FindRoad(SCityWalker* psWalker, size uiRoom);
	void		LearnRoadAhead(SCityWalker* psWalker);
	bool		IsRoadAhead(SCityWalker* psWalker, int32 iPlaces);
	bool		CanWalkInRoad(SCityWalker* psWalker);
	bool		WouldStepOff(SCityWalker* psWalker);
	void		Shove(SCityWalker* psWalker, uint16 uiOther);
	EWayKerb	FindKerb(SCityWalker* psWalker);
	int32		FindCut(CArrayTemplate<SInt32Vec2>* pasWay, size uiFrom, ECitySide eSide, size* puiTo);
};


#endif // __WALKER_ROADSIDE_H__

