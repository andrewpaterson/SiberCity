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
#ifndef __AREA_MOVERS_H__
#define __AREA_MOVERS_H__
#include "Carriers.h"
#include "CityAir.h"
#include "CandleFlames.h"
#include "CityArea.h"
#include "CityFires.h"
#include "LiftPictures.h"
#include "MoverOrder.h"
#include "LiveFlames.h"
#include "PeoplePictures.h"
#include "PersonPreview.h"
#include "TurningPictures.h"
#include "VehiclePictures.h"
#include "WorkPictures.h"


//Someone, a vehicle or a plume in the area, as it's to be drawn.
struct SAreaMover
{
	CColourPicture*	pcPicture;
	CDepthPicture*	pcDepths;	//Someone's or a vehicle's.  NULL for what's all as near as the place that it's drawn at.
	SInt32Vec2		sCorner;	//Where the picture's upper left is on the area.
	int32			iDepth;		//As CAreaDepths'.
	SMoverBox		sBox;		//The room it takes, which says what else that moves is behind it.
	bool			bLong;		//It's longer than it's wide, and its iDepth isn't enough to say.
	uint16			uiWho;		//BEHAVIOUR_NONE for whatever's no person,
	uint16			uiVehicle;	//and for whatever isn't somebody's vehicle, which this is the COwnedVehicles' number of.
	uint16			uiDriver;	//An outsider: which vehicle they drive, as the CCityRides number them, or which of the COutsiderWork they're at, from
								//OUTSIDER_WORK_FIRST.  BEHAVIOUR_NONE for anything else.
	uint16			uiDriven;	//A vehicle that an outsider drives, seen or not: which it is.  BEHAVIOUR_NONE for anything else.
	uint16			uiAtWheel;	//A vehicle that somebody who lives in the city drives, with people in it: who does.  BEHAVIOUR_NONE for anything else.
	CColourPicture*	pcWithin;	//If they're riding, what's seen of the inside of what they're in: they're only drawn there.  NULL for anything else.
	SInt32Vec2		sWithin;	//Where that's upper left is on the area.
	CDepthPicture*	pcSeats;	//How near what's seen of that inside is, from iSeats: none of them is drawn that's further than it.  NULL if it isn't known.
	int32			iSeats;
	bool			bAround;	//They sit on it, and are drawn all round it too.
	CDepthPicture*	pcGlass;	//How near that is, from iGlass, if it's a window of what's in the area's own picture.  NULL if it isn't.
	int32			iGlass;
	bool			bMark;		//Only the outline of whoever's marked, over what they ride in,
	int32			iRows;		//and only so many rows of it.  0 for all of them.
	uint16			uiGlassLift;	//Whoever's in a glass lift: its core.  CITY_NONE for anything else.
	uint16			uiParts;	//If it's ridden in, how many are drawn in its place, itself among them,
	size			uiFirst;	//and which of masParts is the first.

	void	Init(void);
};


//What moves in a city, its people, its vehicles, flames and radar dishes that turn, drawn over a picture of an
//area of it, behind whatever is in front of them.  They're found first (Find), and then each of the area's threads draws
//what of them is in its rows.  One person can be marked, and is outlined brightly, even through whatever's in front of them.
class CAreaMovers : public CAreaOver
{
protected:
	CPeoplePictures					mcPeople;
	CVehiclePictures				mcVehicles;
	CLiveFlames						mcFlames;
	CCandleFlames					mcCandles;
	CTurningPictures				mcTurning;
	CPersonPreview					mcPreview;
	CLiftPictures					mcLifts;
	CWorkPictures					mcWork;
	CPictureStore*					mpcStore;
	CCityGrid*						mpcGrid;
	bool							mbFlames;
	CArrayTemplate<SAreaMover>		masFound;		//By iDepth.
	CArrayTemplate<SAreaMover>		masSeen;		//The same, as they're drawn: each after whatever it's in front of.
	CArrayTemplate<SAreaMover>		masParts;		//Of what's ridden in, one after another: its inside, whoever's in it from the farthest, and its outside.
	CArrayTemplate<SAreaMover>		masRiders;		//Whoever's in a glass lift, until it's found.
	CArrayTemplate<uint8>			mauiPut;		//Which of those found are in it already, or about to be.
	uint16							muiMarked;		//Who's outlined, or BEHAVIOUR_NONE,
	uint16							muiFollowed;	//and who's outlined in another colour, if it's somebody else.
	uint16							muiMarkedDriver;	//As SAreaMover's uiDriver.

public:
	void	Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szDirectory);
	void	Kill(void);

	void	SetFlames(bool bFlames);

	void	Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir = NULL, int64 iMilliseconds = 0);
	CLiveFlames*	GetFlames(void);
	void	DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;
	size	NumSeen(void) const;
	size	NumWrong(void);

	void	SetMarked(uint16 uiWho);
	void	SetFollowed(uint16 uiWho);
	void	SetMarkedDriver(uint16 uiVehicle);
	uint16	FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	uint16	FindDriverAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	uint16	FindVehicleAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	void	DrawPreview(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho, ARGB32 sBackground);

protected:
	void	FindPeople(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);
	bool	IsPersonSeen(Ptr<CCityArea> pArea, SPersonShown* psPerson);
	SPersonPicture*	DrawPerson(SPersonShown* psShown, int32 iTick);
	int32	GetPersonNearer(SPersonShown* psPerson);
	void	MakePerson(Ptr<CCityArea> pArea, SAreaMover* psDest, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer);
	void	AddProp(Ptr<CCityArea> pArea, SPropShown* psShown);
	void	AddPerson(Ptr<CCityArea> pArea, SPersonPicture* psPicture, SInt32Vec3 sPlace, int32 iNearer, uint16 uiWho);
	void	MakeVehicle(Ptr<CCityArea> pArea, SAreaMover* psDest, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading);
	void	AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading, uint16 uiVehicle, uint16 uiDriven = BEHAVIOUR_NONE, int32 iOver = 0);
	bool	AddCarrier(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, int32 iTick);
	void	AddCarriedIn(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, SAreaMover* psOutside, int32 iTick);
	void	AddCarried(SAreaMover* psCarrier, SAreaMover* psCarried);
	void	FindVehicles(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);
	void	FindParked(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);
	void	FindOpenDoors(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles, CVehicleDoors* pcDoors);
	void	FindTrains(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick);
	int32	GetBehindGlass(Ptr<CCityArea> pArea, CIndoorWays* pcWays, SPersonShown* psShown);
	void	FindGlassLifts(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	void	MakeLiftPart(Ptr<CCityArea> pArea, SAreaMover* psDest, SRoomCore* psCore, ELiftPicture ePicture, int32 iHigh);
	void	AddGlassLift(Ptr<CCityArea> pArea, SRoomCore* psCore, uint16 uiCore, SLiftCar* psCar, int32 iHigh);
	void	FindOutsiders(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	void	MakeOutsider(Ptr<CCityArea> pArea, SAreaMover* psDest, CCityBehaviour* pcPeople, size uiWork, EPersonPose ePose, SInt32Vec3 sPlace);
	void	AddInCab(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, size uiWork);
	void	MakeCradlePart(Ptr<CCityArea> pArea, SAreaMover* psDest, SOutsiderWork* psWork, EWorkPicture ePicture, SInt32Vec3 sPlace);
	void	AddCradle(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, size uiWork);
	void	FindFlames(Ptr<CCityArea> pArea, int32 iTick, CCityAir* pcAir, int64 iMilliseconds);
	SFloat32Vec2	GetWindAt(SAreaPicture* psShown, int32 iHigh, CCityAir* pcAir, int64 iMilliseconds);
	void	AddCandles(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind);
	void	AddFlame(Ptr<CCityArea> pArea, SAreaPicture* psShown, SPropPicture* psProp, const SPropFire* psFire, uint32 uiOwn, int32 iTick, SFloat32Vec2 sWind);
	void	FindTurning(Ptr<CCityArea> pArea, int32 iTick);
	void	FindFilled(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople);
	bool	IsTankFull(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, SInt32Vec2 sCorner, int32 iDepth, uint8 uiTurn);
	SInt32Vec3	GetPlaceAt(Ptr<CCityArea> pArea, SInt32Vec2 sFoot, int32 iDepth);
	void	AddOnProp(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sFoot);
	void	AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho = BEHAVIOUR_NONE);
	bool	IsBehind(SAreaMover* psMover, SAreaMover* psOther);
	void	PutInOrder(size uiFound);
	ARGB32	GetMark(SAreaMover* psMover);
	void	DrawMover(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover);
	void	DrawPixels(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover, int32 x, int32 y, int32 iPixels);
	bool	IsDrawnAt(SAreaMover* psMover, int32 x, int32 y);
	int32	GetDepthAt(SAreaMover* psMover, int32 x, int32 y);
	bool	IsSeenAt(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sPoint);
	bool	IsCovered(Ptr<CCityArea> pArea, size uiSeen, SInt32Vec2 sPoint);
	size	FindSomebodyAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	size	FindDrivenAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint);
	bool	IsNear(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	bool	IsPersonOn(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	SInt32Vec2	GetCellAt(SInt32Vec3 sPlace);
	int32	GetLevelsAt(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	bool	IsBelowTop(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
};


SInt32Vec2	GetMoverPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);


#endif // __AREA_MOVERS_H__

