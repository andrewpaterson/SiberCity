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
#ifndef __CITY_BEHAVIOUR_H__
#define __CITY_BEHAVIOUR_H__
#include "ProceduralLib/BehaviourStepper.h"
#include "ProceduralLib/PersonWorld.h"
#include "BaseLib/Chars.h"
#include "CityHomes.h"
#include "CityWalkers.h"
#include "PeoplePlan.h"
#include "PersonThings.h"
#include "PersonWear.h"


//What the people of a city live among.  All of it outlives them.
struct SCityParts
{
	CCityMaker*		pcCity;
	CFootPaths*		pcPaths;
	CIndoorWays*	pcWays;
	CCityHomes*		pcHomes;
	CCityTraffic*	pcTraffic;		//May be NULL.
};


//The two things in a home that hold what's the household's.  Either may be ITEM_NONE.
struct SHomeHolders
{
	uint32	uiLarder;
	uint32	uiBin;
};


//Someone as they're to be drawn.
struct SPersonShown
{
	SPersonWear*	psWear;
	SInt32Vec3		sPlace;		//In WALK_UNITS: their feet, or what's under their hips if they sit, or their middle if they lie.
	EPersonPose		ePose;
	uint32			uiWalked;	//For the frames of a walk.
	int32			iStorey;
	uint8			uiFacing;	//ECitySide.
	EPersonThing	eCarried;	//What they've in their hands.  A baby is one of these itself (TH_BabyLying), and nothing else of it counts.
	bool			bBaby;
};


//Something that lies about.
struct SItemShown
{
	SInt32Vec3		sPlace;		//In WALK_UNITS.
	EPersonThing	eThing;
	int32			iStorey;
};


//A place of work that still wants people.
struct SCityWork
{
	uint16	uiLot;
	uint16	uiPlaces;
	uint16	uiLast;		//The last who got one there, or BEHAVIOUR_NONE.
};


//Everyone who lives in a city, and all they do: the last of behaviour's layers (ProceduralLib), whose places are the
//city's lots, rooms and streets, and whose offers are made by what stands in its homes.
//
//Everybody's needs, ties, money and tasks are brought up to date once a minute.  Those who go from one building to
//another walk there (CCityWalkers), and so does anyone who's near what's being watched, indoors too; the rest are
//somewhere else after as long as it would take.
class CCityBehaviour : public CPersonWorld
{
CONSTRUCTABLE(CCityBehaviour);
DESTRUCTABLE(CCityBehaviour);
protected:
	SCityParts						msParts;
	CCityWalkers					mcWalkers;
	CArrayTemplate<SPersonWear>		masLooks;		//By who they are.
	CArrayTemplate<uint32>			mauiBeds;		//The spot each sleeps at, the same.
	CArrayTemplate<SHomeHolders>	masHolders;		//By dwelling.
	CArrayTemplate<uint16>			mauiArrived;
	CArrayTemplate<SItemShown>		masLying;		//Where it's watched.
	Ptr<CBehaviourStepper>			mpStepper;
	bool							mbRunningUp;	//Time's going by before anyone's watching: nobody's walk is worked out.

public:
	void				Init(const SCityParts* psParts, CPeoplePlan* pcPlan, uint16 uiMinute);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;
	void				SetParts(const SCityParts* psParts);
	const SCityParts*	GetParts(void);

	void				Tick(void);
	void				SetShown(SInt32Vec2 sMiddle, int32 iFar);
	bool				GetShown(uint16 uiWho, SPersonShown* psDest);
	bool				IsHeld(uint16 uiBaby);
	size				NumLyingShown(void);
	SItemShown*			GetLyingShown(size ui);
	CCityWalkers*		GetWalkers(void);
	SPersonWear*		GetLook(uint16 uiWho);
	uint32				GetBed(uint16 uiWho);

	void				TakeTurn(uint16 uiWho) override;
	void				TakeSeenTurn(uint16 uiWho) override;
	uint16				GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo) override;
	SPlace				GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll) override;
	bool				FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt) override;
	bool				IsHome(uint16 uiWho) override;
	void				LookAround(uint16 uiWho, CChooser* pcChooser) override;
	uint16				GetPrice(uint32 uiOffer) override;
	bool				IsServed(uint16 uiWho) override;
	bool				DressFor(uint16 uiWho, uint8 uiDress) override;
	void				Settle(uint16 uiHousehold) override;

	size				NumOut(void);
	size				NumAtPosts(void);
	size				NumAsleep(void);
	void				AppendName(CChars* pszDest, uint16 uiWho);
	void				Describe(CChars* pszDest, uint16 uiWho);

protected:
	void				AddDwellings(void);
	void				AddPeople(CPeoplePlan* pcPlan);
	void				AddTies(CPeoplePlan* pcPlan);
	void				AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason);
	void				AddPosts(CPeoplePlan* pcPlan);
	void				AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, uint8 uiHomeKind);
	uint16				FindNearestLot(CArrayTemplate<uint16>* pauiLots, SInt32Vec2 sCell);
	SInt32Vec2			GetHomeCell(uint16 uiWho);
	void				AddBelongings(CPeoplePlan* pcPlan);
	void				ShareBeds(uint16 uiHousehold);
	void				Begin(uint16 uiMinute);
	void				PutWhereTheyAre(uint16 uiWho);
	void				PassTime(uint16 uiMinutes);
	void				StartWalks(void);

	void				Follow(uint16 uiWho);
	bool				IsGoing(uint16 uiWho);
	bool				FindSeat(uint16 uiWho, SStepAt* psAt);
	void				UseSpot(uint16 uiArea, uint8 uiAt, SStepAt* psAt);
	uint32				FindSpotOf(uint16 uiWho);
	SHomeArea*			GetHomeArea(uint16 uiWho);
	uint16				GetTended(uint16 uiWho);
	void				FindLying(void);
	SPlace				GetOutside(uint16 uiWho);
};


EPersonPose		GetPoseOf(uint8 uiPose);
EPersonThing	GetThingOf(uint8 uiKind, uint8 uiState);


#endif // __CITY_BEHAVIOUR_H__

