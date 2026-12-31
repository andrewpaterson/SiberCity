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
#ifndef __FOUNDING_WORK_H__
#define __FOUNDING_WORK_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CCityBehaviour;
class CCityFounding;
class CPeoplePlan;


//Somewhere that still wants people: a lot that isn't gone into, or places of one kind in one firm.
struct SCityWork
{
	uint16	uiLot;
	uint16	uiArea;		//BEHAVIOUR_NONE for a lot.
	uint8	uiKind;		//Of work, or WORK_KIND_NONE.
	uint32	uiSpot;		//The last of its spots that's taken, or HOME_SPOTS_NONE.
	uint8	uiShift;	//How many shifts of that one are, 0 for all of them.
	uint16	uiPlaces;	//That are left,
	uint16	uiFilled;	//and that aren't.
	uint16	uiLast;		//The last post there that somebody got, or BEHAVIOUR_NONE.
};


//Somebody who could work and has nowhere to.
struct SJobless
{
	uint16		uiWho;
	SInt32Vec2	sHome;	//The street by their door.
};


//How far it is to everyone's work from everyone's home, in game cells.
struct SWorkWays
{
	CArrayTemplate<uint16>	auiHome;	//By person: the row that they live at,
	CArrayTemplate<uint16>	auiWork;	//and the column that they work at.
	CArrayTemplate<uint16>	auiMost;	//How far a ride can be for their work's hours,
	CArrayTemplate<uint16>	auiFar;		//By row, then by column, on foot,
	CArrayTemplate<uint16>	auiRide;	//and by bus or train while they run.
	size					uiAcross;

	void	Init(size uiWhos);
	void	Kill(void);

	int32	Get(uint16 uiWho, uint16 uiWorks);
	int32	GetSquared(uint16 uiWho, uint16 uiWorks);
};


//Two posts at one place of work, whose people know each other.
struct SWorkmates
{
	uint16	uiPost;
	uint16	uiBefore;
};


//Where children go: the rooms of one storey of a school, or a whole one that isn't gone into.
struct SCitySchool
{
	uint16	uiLot;
	uint16	uiArea;		//BEHAVIOUR_NONE for a lot.
	uint32	uiDesk;		//The spot of the next that nobody has, HOME_SPOTS_NONE when there are no more.
};


//The work that a city begins with.  Everybody who looks for some gets what's near and pays about what they're worth, what's left is filled by
//whoever's nearest, and then they change places until nobody has much further to go than they need to.
class CFoundingWork
{
protected:
	CCityFounding*			mpcFounding;	//Whose it is.  It has this.
	CCityBehaviour*			mpcPeople;
	SInt32Vec2				msRidesFrom;	//The front door that maiRides are from: most who look for work leave by the same one as whoever did before.
	CArrayTemplate<int32>	maiRides;		//How long it takes from there to each workplace by bus or train (GetRideTicks).

public:
	void		Init(CCityFounding* pcFounding);
	void		Kill(void);

	void		AddPosts(CPeoplePlan* pcPlan);
	void		FindJobless(CArrayTemplate<SJobless>* pasFree);
	size		FindNearestFree(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sDoor, int32 iRideMost);
	SInt32Vec2	GetDoorOf(uint16 uiLot);

protected:
	void		FindWorkplaces(CArrayTemplate<SCityWork>* pasWork);
	void		FindSchools(CArrayTemplate<SCitySchool>* pasSchools);
	bool		IsGoneInto(size uiLot);
	bool		IsShortOfStaff(SCityWork* psWork);
	bool		IsPoliceWork(SCityWork* psWork);
	bool		IsPrisonWork(SCityWork* psWork);
	bool		IsRareWork(SCityWork* psWork);
	bool		IsStallWork(SCityWork* psWork);
	int32		GetRideMostIn(SCityWork* psWork);

	bool		AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SWorkmates>* pasWorkmates, uint8 uiHomeKind);
	uint16		AddPostIn(SCityWork* psWork, uint16 uiWage);
	void		FindRides(SInt32Vec2 sHome, CArrayTemplate<SCityWork>* pasWork);
	void		AddSchool(uint16 uiWho, CArrayTemplate<SCitySchool>* pasSchools);
	void		AddWorkmates(CArrayTemplate<SWorkmates>* pasWorkmates);
	void		AddVacancies(CArrayTemplate<SCityWork>* pasWork);

	void		FillShops(CArrayTemplate<SCityWork>* pasWork);
	void		FillShop(SCityWork* psWork, CArrayTemplate<SJobless>* pasFree);
	void		FillNightWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers);
	void		FillHardWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost);
	bool		FillPlace(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers);
	bool		FillByAnother(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost);
	size		FindNearestSeeker(CArrayTemplate<SJobless>* pasSeekers, SInt32Vec2 sWork, int32 iRideMost);
	void		FindDayWorkers(SCityWork* psWork, int32 iRideMost, CArrayTemplate<uint16>* pauiDest);

	void		ShareOutWork(void);
	void		MeasureWays(SWorkWays* psDest, CArrayTemplate<uint16>* pauiWorkers);
	uint16		AddCellOnce(CArrayTemplate<SInt32Vec2>* pasCells, SInt32Vec2 sCell);
	uint16		FindSwap(uint16 uiWho, CArrayTemplate<uint16>* pauiWorkers, SWorkWays* psWays, size uiFirst, size uiEvery);
	void		SwapPosts(uint16 uiWho, uint16 uiOther);
};


#endif // __FOUNDING_WORK_H__

