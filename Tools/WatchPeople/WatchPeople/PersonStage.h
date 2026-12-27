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
#ifndef __PERSON_STAGE_H__
#define __PERSON_STAGE_H__
#include "SiberCityLib/CityBehaviour.h"
#include "StageActs.h"


//The number of someone's in it, for what differs from one to the next.
struct SStagePerson
{
	uint32		uiPerson;
	EPersonAge	eAge;
	bool		bWoman;
	EPersonDress	eDress;
	int32		iPace;		//WALK_UNITS a tick, when they walk.
	bool		bGiven;		//They've sGiven on, and not what their number has for eDress.
	SPersonWear	sGiven;
};


//What somebody's on, or is going to be: how high it is and how far it goes each way from its middle, in WALK_UNITS.
struct SStageSeat
{
	SInt32Vec3	sPlace;		//What's under them.
	SInt32Vec2	sHalf;
	int32		iHigh;		//Its top, which is where they are if they lie on it.
	uint8		uiFacing;
	uint8		uiLegs;		//CPO_Sitting or CPO_Lying.
};


//Somebody who does one thing over and over on an empty floor, a tick at a time and as the city has it done: at its paces, by
//its tasks' steps, with its habits and its way of getting onto a seat.  Only how long things take is changed: whatever
//takes minutes is over in seconds, and wherever they go is a few game cells off.
class CPersonStage
{
protected:
	SStagePerson	msPerson;
	SPersonWear		msWear;
	EPersonDress	meDressed;		//What they've on at this moment.
	SStageAct		msAct;
	CSeatSteps		mcSeatSteps;
	SPersonShown	msShown;
	uint32			muiTick;
	uint8			muiSide;		//Which way they begin.
	uint8			muiFacing;
	SInt32Vec3		msPlace;		//Where they are on the floor, whether or not they're on something by it.
	uint32			muiWalked;
	EPersonThing	meCarried;
	SStageSeat		msSeat;
	bool			mbSeat;			//There is one.
	bool			mbOn;
	size			muiStep;		//Of a task, or STAGE_RESTS between one time through it and the next.
	int32			miInto;			//Ticks since that began,
	int32			miTicks;		//and how many it takes.

public:
	void				Init(void);
	void				Kill(void);

	void				SetAct(size uiAct);
	void				SetPerson(const SStagePerson* psPerson);
	void				SetSide(uint8 uiSide);
	SStagePerson*		GetPerson(void);
	SStageAct*			GetAct(void);
	uint8				GetSide(void);
	EPersonDress		GetDressed(void);

	void				Restart(void);
	void				Tick(void);
	void				TickBack(void);
	uint32				GetTick(void);
	SPersonShown*		GetShown(void);
	SStageSeat*			GetSeat(void);
	void				AppendStep(CChars* pszDest);

protected:
	void				Dress(EPersonDress eDress);
	int32				GetPace(uint8 uiPose);
	void				Go(int32 iFar);
	const STaskStep*	GetStep(void);
	void				BeginStep(void);
	void				EndStep(void);
	void				NextStep(void);
	void				PlaceSeat(size uiStep, int32 iAhead);
	EPersonThing		GetCarriedAfter(const STaskStep* psStep);
	void				Show(void);
	void				ShowStep(uint8* puiPose);
	void				ShowWaiting(uint8* puiPose);
	void				ShowHabit(uint8* puiPose);
	void				ShowSmoke(uint8* puiPose);
};


bool	IsGoing(const STaskStep* psStep);


#endif // __PERSON_STAGE_H__

