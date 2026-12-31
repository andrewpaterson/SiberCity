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
#include "AreaMover.h"
#include "Carriers.h"
#include "CityAir.h"
#include "CityArea.h"
#include "CityFires.h"
#include "MoverPlaces.h"
#include "SeenMovers.h"
#include "PeopleMovers.h"
#include "VehicleMovers.h"
#include "WorkMovers.h"
#include "PropMovers.h"


//A vehicle whose lamps may light the road, and stands in the way of others'.
struct SMoverLamps
{
	SInt32Vec3	sPlace;
	SInt32Vec3	sBack;
	uint8		uiHeading;
	uint8		uiKind;
	bool		bLit;
};


//What moves in a city, its people, its vehicles, flames and radar dishes that turn, drawn over a picture of an area of it, behind whatever is in front of them.
//They're found first (Find), and then each of the area's threads draws what of them is in its rows.
//
//The city goes on in ticks, and it's drawn more often than that: Find is for each tick, and Blend for each time that it's drawn between that and the next.
//
//Its parts find what there is, people (CPeopleMovers), vehicles (CVehicleMovers), lifts and outsiders at work (CWorkMovers) and what moves on the area's own
//props (CPropMovers), and this puts them in order.  What's to be drawn of them is its CSeenMovers, which knows what's at a point of the area too.
class CAreaMovers : public CAreaOver
{
protected:
	CPictureStore*					mpcStore;
	CCityGrid*						mpcGrid;
	CMoverPlaces					mcPlaces;
	SInt32Vec2						msNorth;		//Where the city's north corner was on the area when they were found.
	SInt32Vec2						msFound;		//How big the area was then,
	int32							miLevels;		//and how many levels it showed, or -1 before any are found.
	SInt32Vec2						msMoved;		//How far it has moved since.
	CArrayTemplate<SAreaMover>		masFound;		//By iDepth, where they are at the tick.
	CArrayTemplate<SAreaMover>		masMoved;		//The same, those of them that are on the area where they're drawn.
	CArrayTemplate<SMoverLamps>		masLamps;
	CArrayTemplate<SAreaMover>		masParts;		//Of what's ridden in, one after another: its inside, whoever's in it from the farthest, and its outside.
	CArrayTemplate<uint8>			mauiPut;		//Which of masMoved are in it already, or about to be.
	CSeenMovers						mcSeen;
	CPeopleMovers					mcPeople;
	CVehicleMovers					mcVehicles;
	CWorkMovers						mcWorks;
	CPropMovers						mcProps;

public:
	void			Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szDirectory);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir = NULL, int64 iMilliseconds = 0);
	bool			IsFoundFor(Ptr<CCityArea> pArea);				//The area shows the same levels as when they were found, and hasn't moved farther than what was found past its edges.
	void			Blend(Ptr<CCityArea> pArea, float32 fPart);		//So much of the way from the tick before to the last one.  The area may have been moved since.
	bool			GetBlended(uint16 uiWho, float32 fPart, SInt32Vec3* psDest);	//Where somebody's drawn then, or false if they weren't found.

	void			DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;
	size			NumWrong(void);

	bool			IsNear(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	bool			IsBelowTop(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);
	int32			GetLevelsAt(Ptr<CCityArea> pArea, SInt32Vec3 sPlace);

	void			AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho = BEHAVIOUR_NONE);
	void			AddLamps(uint32 uiMover, SInt32Vec3 sPlace, uint8 uiHeading, uint8 uiKind, bool bLit);

	size			NumParts(void);
	SAreaMover*		GetPart(size uiPart);
	void			AddPart(SAreaMover* psPart);
	void			PutPart(SAreaMover* psPart, size uiFirst);
	void			AddWithParts(Ptr<CCityArea> pArea, SAreaMover* psMover);

	CCityGrid*		GetGrid(void);
	CPictureStore*	GetStore(void);
	CSeenMovers*	GetSeen(void);
	CPeopleMovers*	GetPeople(void);
	CVehicleMovers*	GetVehicles(void);
	CWorkMovers*	GetWorks(void);
	CPropMovers*	GetProps(void);

protected:
	SInt32Vec2	GetCellAt(SInt32Vec3 sPlace);
	bool		IsOn(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sShift, int32 iPast);
	void		Shift(SAreaMover* psMover, SInt32Vec3 sBy, SInt32Vec2 sShift);

	bool		IsBehind(SAreaMover* psMover, SAreaMover* psOther);
	bool		IsAnyBehind(SAreaMover* psMover, SAreaMover* psOther);
	void		PutInOrder(size uiMoved, float32 fPart);

	void		LightRoads(Ptr<CCityArea> pArea, float32 fPart);
};


#endif // __AREA_MOVERS_H__

