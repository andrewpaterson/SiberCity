/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __WIND_LITTER_H__
#define __WIND_LITTER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/StdRandom.h"
#include "CityArea.h"
#include "ColourPicture.h"


class CAreaMovers;
class CCityAir;
class CCitySimulation;


#define LITTER_FRAMES	4		//Each way up that one's seen, as it rolls over.


//What's blown about in the streets.
enum ELitterKind
{
	LIT_Newspaper,
	LIT_Flyer,
	LIT_Wrapper,
	LIT_Cup,
	LIT_Shopper,		//A thin plastic bag.
	LIT_Garbage,		//A full one, that got away from its pile.
	LIT_Max,
};


//One of them.
struct SLitterScrap
{
	float32	fX;			//Where its middle is, in fine cells,
	float32	fY;
	float32	fZ;			//and what it's on or over.
	float32	fAcross;	//Fine cells a second, along x,
	float32	fAlong;		//along y,
	float32	fUp;		//and up.
	float32	fRolled;	//How far it has gone.
	uint8	uiKind;
};


//Small litter and loose garbage bags near what's looked at, blown by the street's wind and by what drives past.  They stay in the streets and on the pavements,
//and lie against whatever's in their way: a kerb, a fence, a wall.  They're only to be seen: nobody else in the city knows of them, and they aren't saved.
class CWindLitter
{
protected:
	CAreaMovers*					mpcMovers;		//Whose it is.  It has this.
	CArrayTemplate<SLitterScrap>	masScraps;
	CColourPicture					maacPictures[LIT_Max][LITTER_FRAMES];
	CRandom							mcRandom;
	int64							miMilliseconds;	//When they were last moved.  Negative before they have been.

public:
	void			Init(CAreaMovers* pcMovers);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CCityAir* pcAir, int64 iMilliseconds);

	size			NumScraps(void);
	SLitterScrap*	Get(size uiScrap);
	bool			CanBeAt(CCitySimulation* pcSimulation, float32 fX, float32 fY, float32 fZ);
	int32			GetUntidiness(CCitySimulation* pcSimulation, SInt32Vec2 sCell);	//Percent.

protected:
	void			MakePictures(void);
	float32			GetChance(void);		//From 0 up to 1.
	int32			GetMost(Ptr<CCityArea> pArea);
	bool			Drop(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation);
	void			ForgetFar(Ptr<CCityArea> pArea);
	void			Blow(SLitterScrap* psScrap, CCitySimulation* pcSimulation, CCityAir* pcAir, int64 iMilliseconds, float32 fSeconds);
	float32			GetFloor(CCitySimulation* pcSimulation, float32 fX, float32 fY);
	void			Add(Ptr<CCityArea> pArea, SLitterScrap* psScrap, SInt32Vec3 sBefore);
};


#endif // __WIND_LITTER_H__

