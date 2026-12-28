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
#ifndef __CARRIERS_H__
#define __CARRIERS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "BaseLib/Int32Vec3.h"
#include "PeopleTables.h"
#include "PersonWear.h"


class CCityBehaviour;


#define CARRIER_PLACE_NONE	0xff


//Somewhere in a carrier for one person, from its middle on the road, in WALK_UNITS.
struct SCarrierPlace
{
	int16	iAlong;		//Towards its front,
	int16	iAcross;	//and towards its right.
	int16	iHigh;		//Their hips, or their feet if they stand.
	uint8	uiTurn;		//ECitySide, as if it pointed north.
	uint8	uiPose;		//EPersonPose.
	bool	bDriver;	//Nobody who's carried is ever there.
};


//Anything that people ride in.  It's drawn as its inside, then whoever's in it from the farthest to the nearest, then its outside, whose
//windows are holes.  <vehicle> inside.png is the first of those and <vehicle>.png the last, and PaintCity puts a seat in the inside
//wherever somebody sits here.  So another kind needs its pictures and a row of the table, and nothing else.
struct SCarrier
{
	uint8					uiKind;		//EVehicleKind.
	const SCarrierPlace*	asPlaces;
	uint8					uiPlaces;
};


//Which place of what somebody's in.
struct SCarried
{
	uint16	uiVehicle;	//The traffic's, or CITY_NONE,
	uint8	uiPlace;	//and of its SCarrier's.
};


//Which place everyone who's riding has.  They keep it until they get out.  It's only for how they're drawn: how many there's room for
//is the CCityRides' to say, and whoever there's no place for isn't seen.
class CCarried
{
protected:
	CArrayTemplate<SCarried>	masCarried;		//By person.
	CArrayTemplate<uint16>		mauiWho;		//Those who are.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(size uiPeople);
	void		Find(CCityBehaviour* pcPeople);

	size		NumCarried(void) const;
	uint16		GetWho(size ui);
	SCarried*	Get(uint16 uiWho);

protected:
	uint8		FindFree(const SCarrier* psCarrier, uint16 uiVehicle, uint16 uiWho);
};


const SCarrier*	GetCarrier(uint8 uiKind);
SInt32Vec3		GetCarrierPlace(const SCarrierPlace* psPlace, SInt32Vec3 sVehicle, uint8 uiHeading);
uint8			GetCarrierFacing(const SCarrierPlace* psPlace, uint8 uiHeading);

uint16			GetVehicleOf(CCityBehaviour* pcPeople, uint16 uiWho);

//Whoever's at the wheel of what nobody in the city drives: a person who doesn't live in it, the same one whenever that vehicle's seen.
void			MakeOutsiderWear(SPersonWear* psDest, uint32 uiSeed, uint16 uiVehicle);
void			AppendOutsiderName(CChars* pszDest, uint32 uiSeed, uint16 uiVehicle);


#endif // __CARRIERS_H__
