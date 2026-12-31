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
#ifndef __SMOKE_PLUMES_H__
#define __SMOKE_PLUMES_H__
#include "CityAir.h"
#include "CityArea.h"
#include "SmokeSources.h"


//What there is of a source as one view has seen it.
struct SSmokeNow
{
	float32			fSmoke;		//How much of it there is now, from 0 to 1.
	int64			iOff;		//When it was last seen to have none, or INT64_MIN.
	int64			iOn;		//The same for some, or -1.
};


struct SSmokePuff
{
	SFloat32Vec3	sPlace;
	SFloat32Vec3	sSpeed;		//Metres a second, from when it last asked the air.
	int32			iAge;		//Milliseconds.
	int32			iAsks;		//At what age it asks again.
	float32			fSize;		//Of its source's, and
	float32			fThick;		//the same.
	uint32			uiOwn;
};


//All of the puffs from one source, by their numbers and round again.
struct SSmokePlume
{
	size		uiSource;
	int64		iNewest;		//Its number.
	bool		bWanted;
	SSmokePuff	asPuffs[SMOKE_PUFFS];
};


//The plumes that may be seen in one view of a city.
//
//Smoke has no cells.  A puff is a point that rises, widens and goes with the air where it is, so that it goes from the street's fine
//air into the city's coarse wind by itself.  Only the plumes that may be seen are kept.  One that comes to be is worked out from
//what the wind was, as if it had been there all along.
//
//In a room there's no wind.  Smoke goes up to the ceiling and along that to the nearest way out that there is, and what's in the air of
//a room comes out into the street there.
class CSmokePlumes
{
protected:
	CSmokeSources*					mpcSources;		//Not held.
	CCityGrid*						mpcGrid;		//Theirs.
	CArrayTemplate<SSmokePlume>		masPlumes;
	CArrayTemplate<SSmokeNow>		masNow;			//For each of the sources.  Always the same for the street's.
	int64							miShown;		//When Find was last asked, or -1.

public:
	void			Init(CSmokeSources* pcSources);
	void			Kill(void);

	void			Find(CCityArea* pcArea, CCityAir* pcAir, int64 iMilliseconds);
	size			NumPlumes(void) const;
	SSmokePlume*	GetPlume(size uiPlume);
	SSmokeSource*	GetSourceOf(SSmokePlume* psPlume);
	SSmokePuff*		GetPuff(SSmokePlume* psPlume, int32 iOlder);	//How many are newer than it.  NULL if it's gone.

protected:
	bool			IsShown(CCityArea* pcArea, SSmokeSource* psSource, int32 iReach);
	void			WantRooms(CCityArea* pcArea, int32 iReach, int64 iMilliseconds);
	void			SetNow(size uiSource, int64 iNow);
	SSmokePlume*	WantPlume(size uiSource);
	void			MovePlume(SSmokePlume* psPlume, CCityAir* pcAir, int64 iMilliseconds);
	void			BeginPuff(SSmokePuff* psPuff, SSmokeSource* psSource, const SSmokeNow* psNow, int64 iNumber, int64 iBorn);
	void			MovePuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iBorn, int32 iAge, int64 iNow);
	void			LeanPuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow);
	void			AskAir(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow);
	void			AskRoom(SSmokePuff* psPuff, SSmokeSource* psSource);
	float32			GetCeiling(int32 x, int32 y);
	bool			IsInBuilding(CCityAir* pcAir, SFloat32Vec3 sPlace);
};


#endif // __SMOKE_PLUMES_H__
