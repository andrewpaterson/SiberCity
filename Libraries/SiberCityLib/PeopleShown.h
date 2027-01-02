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
#ifndef __PEOPLE_SHOWN_H__
#define __PEOPLE_SHOWN_H__
#include "Carriers.h"
#include "CityWalkers.h"
#include "PersonThings.h"
#include "PersonWear.h"
#include "SeatSteps.h"
#include "WorkMovements.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;
struct SFall;
struct SHurt;
struct SRoomSpot;


//Someone as they're to be drawn.
struct SPersonShown
{
	SPersonWear*	psWear;
	SInt32Vec3		sPlace;		//In WALK_UNITS: their feet, or what's under their hips if they sit, or their middle if they lie.
	EPersonPose		ePose;
	uint32			uiWalked;	//For the frames of a walk.
	int32			iStorey;
	bool			bRaised;	//On the way to or from a train: whether they're seen goes by how high they are, not by a storey.
	uint8			uiFacing;	//ECitySide,
	int8			iTwist;		//and how much further round to the right they are, of VEHICLE_HEADINGS: 0 unless they're walking, or ride in what's going round a corner.
	EPersonThing	eCarried;	//What they've in their hands.  A baby is one of these itself (TH_BabyLying), and nothing else of it counts.
	bool			bBaby;
	bool			bInside;	//In a sleeping pod or a toilet in the street, where nobody outside it sees them.
	bool			bOn;		//On a seat or a bed, or in what they use, and not on the floor,
	uint16			uiOn;		//and then the prop that they sit or lie on.  PR_Max if they stand in it, or it's in a vehicle.
	int32			iWater;		//How high the water that they're in is over sPlace, in WALK_UNITS: nothing under it is seen.  0 if they aren't in any.
	uint16			uiAboard;	//Which bus, train or car they're seen riding in, as the CCityRides number them, or CITY_NONE.
	uint16			uiLiftCar;	//Which of the CLiftCars they're in, where they're only seen with it, or LIFT_CAR_NONE.
	bool			bFires;		//What they've in their hands flashes just now.
	uint8			uiSmoke;	//EPersonSmoke.
	bool			bHeld;		//A young child whose hand is held,
	SInt32Vec3		sHeldFrom;	//and where whoever holds it is from them.
};


//Something that lies about.
struct SItemShown
{
	SInt32Vec3		sPlace;		//In WALK_UNITS.
	EPersonThing	eThing;
	int32			iStorey;
};


//A prop that isn't the city's own: a stretcher on wheels that somebody pushes, somebody under a sheet, blood on the ground.
struct SPropShown
{
	uint16			uiProp;
	SInt32Vec3		sPlace;		//In WALK_UNITS, its middle on the floor.
	int32			iStorey;
	uint8			uiFacing;	//ECitySide, the way it's pushed, or the way that somebody's feet are.
};


//How everyone in a city is to be drawn, and what lies about near what's watched.  It changes nothing of what they do: what
//small things they get up to while they wait and which way they look are only how they're drawn.
class CPeopleShown
{
protected:
	CCityBehaviour*				mpcPeople;
	CCityWalkers*				mpcWalkers;
	CSeatSteps					mcSeatSteps;
	CCarried					mcCarried;
	CArrayTemplate<SItemShown>	masLying;
	CArrayTemplate<SPropShown>	masFallen;

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Make(CCityBehaviour* pcPeople);

	bool		GetShown(uint16 uiWho, SPersonShown* psDest);
	bool						IsSteppingOver(uint16 uiWho, SInt32Vec3* psPlace);
	bool		FindShown(uint16 uiWho, SPersonShown* psDest);

	bool		IsFlashing(uint16 uiWho);

	void		FindLying(void);
	size		NumLying(void);
	SItemShown*	GetLying(size ui);

	void		FindFallen(void);
	size		NumFallen(void);
	SPropShown*	GetFallen(size ui);
	bool		FindBag(uint16 uiWho, const SPersonShown* psShown, SPropShown* psDest);
	bool		FindBall(uint16 uiWho, SItemShown* psDest);
	void		FindSwinging(CArrayTemplate<SInt32Vec3>* pasDest);
	bool		IsInTank(uint16 uiWho, SRoomSpot** ppsSpot);

	void		FindCarried(void);
	CCarried*	GetCarried(void);

	bool		FindStretcher(uint16 uiPusher, SPropShown* psDest);
	bool		FindTrolley(uint16 uiWho, SPersonShown* psPerson, SPropShown* psDest);

	bool		IsLeaner(uint16 uiWho);
	bool		IsSmokingNow(uint16 uiWho, uint32 uiStood);

protected:
	bool		FindUnarmed(uint16 uiWho, SPersonShown* psDest);
	void		ShowArmed(uint16 uiWho, SPersonShown* psDest);
	bool		FindOnGround(SPlace sPlace, uint16 uiProp, SPropShown* psDest);
	void		AddFallen(SHurt* psHurt);
	void		AddBlood(SPlace sPlace, uint8 uiBy);
	bool		IsIdle(uint16 uiWho, const STaskStep* psStep, uint8 uiPose);
	bool		IsHandHeld(uint16 uiWho, SInt32Vec3* psFrom);
	uint8		GetArguingPose(uint16 uiWho);
	void		FindTroubleSide(uint16 uiWho, uint8* puiFacing);
	void		FaceThem(uint16 uiWho, uint8* puiFacing);
	bool		ShowAboard(uint16 uiWho, SPersonShown* psDest);
	bool		ShowInLift(uint16 uiWho, SPersonShown* psDest);
	bool		ShowTalk(uint16 uiWho, uint8* puiPose, SPersonShown* psDest);
	void		ShowSmoke(uint16 uiWho, uint8* puiPose, SPersonShown* psDest);
	void		ShowHabit(uint16 uiWho, uint32 uiStood, uint8 uiLook, uint8* puiPose, SPersonShown* psDest);
	void		ShowStopped(uint16 uiWho, uint8* puiPose, SPersonShown* psDest);
	void		ShowStanding(uint16 uiWho, const STaskStep* psStep, bool bAtSpot, uint8* puiPose, SPersonShown* psDest);
	bool		ShowFighter(uint16 uiWho, SPersonShown* psDest);
	bool		IsPushing(uint16 uiWho);
	bool		ShowOnStretcher(uint16 uiPusher, SPersonShown* psDest);
	void		ShowSquare(uint16 uiWho, SPersonShown* psDest);
	void		ShowWalking(uint16 uiWho, uint8 uiPose, SPersonShown* psDest);
	void		ShowMeal(uint16 uiWho, SPersonShown* psDest);
	EWorkMovement	GetMovementAtPlay(uint16 uiWho, const STaskStep* psStep);
	bool		ShowWork(uint16 uiWho, const STaskStep* psStep, SPersonShown* psDest);
	SRoomSpot*	FindPlayedOn(uint16 uiWho);
	void		ShowPlay(uint16 uiWho, SPersonShown* psDest);
	void		ShowOnSpot(uint16 uiWho, SRoomSpot* psSpot, uint8 uiPose, SPersonShown* psDest);
	bool		IsThrown(SFall* psFall);
	int32		GetThrown(uint16 uiWho);
	void		ShowThrown(SFall* psFall, SPersonShown* psDest);
	bool		ShowFallen(uint16 uiWho, SPersonShown* psDest);
	void		ShowOnFloor(uint16 uiWho, const STaskStep* psStep, SRoomSpot* psSpot, uint8 uiPose, SPersonShown* psDest);
};


EPersonPose		GetPoseOf(uint8 uiPose);
EPersonThing	GetThingOf(uint8 uiKind, uint8 uiState);
EPersonPose		GetArmedPose(EPersonThing eWeapon, EPersonPose ePose);		//Whoever'd be in ePose, with that in their hands: the same one if they'd have put it away for that.


#endif // __PEOPLE_SHOWN_H__

