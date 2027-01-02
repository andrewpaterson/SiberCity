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
#ifndef __WALKER_MEETINGS_H__
#define __WALKER_MEETINGS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "CityUnits.h"
#include "WalkerDetour.h"


class CFileReader;
class CFileWriter;
class CCityWalkers;
struct SCityWalker;
struct SIndoorStep;
struct SWayRoom;


//Somewhere that someone can let another by.
struct SRefuge
{
	bool	bHere;			//They've only to move over.
	uint16	uiRoom;			//The place of their way that it's beside,
	int16	iLane;			//how far to the left of it,
	int32	iFar;			//and how many places back that is.
};


//Two who can't get by each other.
struct SBlocked
{
	uint16	uiWho;
	uint16	uiOther;
};

DATA_OF_FIXED_WIDTH(SBlocked, 4);


//Someone who isn't going anywhere, but stands where others walk.
struct SStander
{
	uint16		uiWho;
	uint16		uiSpare;
	SInt32Vec3	sPlace;
};

DATA_OF_FIXED_WIDTH(SStander, 16);


//How those who are walking and are seen get by each other: who goes to which side, who gives way and where to, and who can't get by at all.
class CWalkerMeetings
{
protected:
	CCityWalkers*				mpcWalkers;	//Whose it is.  It has this.
	CArrayTemplate<SBlocked>	masBlocked;	//Since the last tick.
	CArrayTemplate<SIndoorStep>	masRound;	//A way round somebody.
	CArrayTemplate<SStander>	masStanders;
	CWalkerDetour				mcDetour;

public:
	void		Init(CCityWalkers* pcWalkers);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		AddPassed(SCityWalker* psWalker);
	void		LookAhead(void);
	void		WalkAmong(SCityWalker* psWalker);
	bool		IsBehindBlocked(uint16 uiWho);
	void		Block(uint16 uiWho, uint16 uiOther);
	void		GiveWay(uint16 uiWho, uint16 uiTo);
	int32		GetFarBack(uint16 uiWho, uint16 uiTo);
	void		SetBlockedFor(uint16 uiWho, uint16 uiOther, int32 iTicks);
	bool		IsHeldUp(uint16 uiWho);
	uint8		FindLook(uint16 uiWho);
	bool		IsOnStair(uint16 uiWho);
	int32		GetStoreyShown(uint16 uiWho);
	bool		GoRound(uint16 uiWho, uint16 uiBy, bool bSoon = false);
	void		Forget(void);
	void		AddStander(uint16 uiWho, SInt32Vec3 sPlace);
	void		ClearStanders(void);
	size		NumBlocked(void) const;
	SBlocked*	GetBlocked(size uiBlocked);

protected:
	SInt32Vec2	Glide(SCityWalker* psWalker, int32 iPace);
	void		StandInQueue(SCityWalker* psWalker);
	void		PassOnStair(SCityWalker* psWalker);
	bool		LookRound(SCityWalker* psWalker, bool bStuck);
	int32		GetStepsFar(SInt32Vec2 sAt, CArrayTemplate<SIndoorStep>* pasSteps, size uiFrom);
	bool		IsRoundClear(SCityWalker* psWalker);
	SInt32Vec2	ComeOver(SInt32Vec2 sAside, int32 iPace);
	void		LimitStep(SCityWalker* psWalker, SInt32Vec3 sWas);
	void		StandBefore(SCityWalker* psWalker, uint16 uiOther);
	bool		FindRefuge(SCityWalker* psWalker, SCityWalker* psOther, SRefuge* psDest);
	bool		FindRefugeBeside(SInt32Vec3 sAt, SInt32Vec2 sLeft, SWayRoom* psRoom, SCityWalker* psOther, int16* piLane);
	bool		TakeRefuge(SCityWalker* psWalker, SCityWalker* psOther);
	bool		IsRefuge(SInt32Vec3 sPlace, SCityWalker* psOther);
	void		Meet(SCityWalker* psWalker);
	void		GoBack(SCityWalker* psWalker);
	void		StandAside(SCityWalker* psWalker);
	void		EndAside(SCityWalker* psWalker);
};


#endif // __WALKER_MEETINGS_H__

