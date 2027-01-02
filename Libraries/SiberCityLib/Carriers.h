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
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Chars.h"
#include "BaseLib/Int32Vec3.h"
#include "PersonWear.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;


#define CARRIER_PLACE_NONE	0xff
#define CARRIER_DOOR_STAGES	2		//How far open its doors are drawn beside shut: half, and wide.

//How far over their feet the hips of whoever sits are, and their shoulders, as people are painted.  A seat's cushion and the top of its back are there.
#define SEATED_HIPS			(WALK_UNITS * 22 / 10)
#define SEATED_SHOULDERS	(WALK_UNITS * 44 / 10)


//Somewhere in a carrier for one person, from its middle on the road, in WALK_UNITS.
struct SCarrierPlace
{
	int16	iAlong;		//Towards its front,
	int16	iAcross;	//and towards its right.
	int16	iHigh;		//Their feet.
	uint8	uiTurn;		//ECitySide, as if it pointed north.
	uint8	uiPose;		//EPersonPose.
	bool	bDriver;	//Nobody who's carried is ever there.
};


//Anything that people ride in.  It's drawn as its inside, then whoever's in it from the farthest to the nearest, but for what's behind something of
//its inside, then its outside, whose windows are holes.  <vehicle> inside.png is the first of those, <vehicle> inside near.png says how near each
//pixel of that is, and <vehicle>.png is the last.  PaintCity puts a seat in the inside wherever somebody sits here, so another kind needs its
//pictures and a row of the table, and nothing else.  What isn't walked in has no holes in <vehicle>.png: they're cut wherever there's any of its
//inside.
struct SCarrier
{
	uint8					uiKind;		//EVehicleKind.
	const SCarrierPlace*	asPlaces;	//The seats come before where people stand.
	uint8					uiPlaces;
	int16					iDoor;		//How far along it the door is that people get in by,
	int16					iSide;		//how far across it its side is there,
	int16					iFloor;		//and how high they walk in it.
	bool					bWalkedIn;	//If not, there are only seats, and they get in and out by the doors beside them (CVehicleDoors).
	bool					bOpen;		//It has no inside, doors or glass: they sit on it, seen whole but for what of it is nearer than they are, which <vehicle> near.png says.
};


//One length of something that people are in now, a bus's only one or one of a train's TRAIN_PARTS, and where it is.
struct SCarrierPart
{
	const SCarrier*	psCarrier;
	SInt32Vec3		sPlace;
	uint8			uiHeading;
	uint8			uiColour;
	uint8			uiDoors;	//How far they're open: 0 for shut, or up to CARRIER_DOOR_STAGES.
	bool			bOutsider;	//If nobody from the city's at its wheel, somebody else is.  Otherwise nobody is then.
};


//Which place of what somebody's in.
struct SCarried
{
	uint16	uiVehicle;	//As the CCityRides number them, with the COwnedVehicles after those, or CITY_NONE,
	uint8	uiPart;		//of its lengths,
	uint8	uiPlace;	//and of that one's SCarrier's.
	int32	iSince;		//The behaviour's tick that they got in on, and walk to it from.  Long ago for whoever was in it already.
};

DATA_OF_FIXED_WIDTH(SCarried, 8);


//Which place everyone who's riding has.  They keep it until they get out.  It's only for how they're drawn: the
//CCityRides let no more on than there are places for.
class CCarried
{
protected:
	CArrayTemplate<SCarried>	masCarried;		//By person.
	CArrayTemplate<uint16>		mauiWho;		//Those who are.

public:
	void		Init(void);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Make(size uiPeople);
	void		Find(CCityBehaviour* pcPeople);

	size		NumCarried(void) const;
	uint16		GetWho(size ui);
	SCarried*	Get(uint16 uiWho);
	uint16		FindDriver(const SCarrier* psCarrier, uint16 uiVehicle, int32 iPart);

protected:
	void		GiveDrivers(const SCarrier* psCarrier, SCarried* psDest);
	bool		FindFree(CCityBehaviour* pcPeople, uint16 uiVehicle, uint16 uiWho, bool bGettingOn, SCarried* psDest);
	uint8		FindFreeIn(const SCarrier* psCarrier, uint16 uiVehicle, int32 iPart, uint32 uiFirst);
};


const SCarrier*	GetCarrier(uint8 uiKind);
int32			GetCarrierHolds(uint8 uiKind);
int32			GetVehicleSeats(uint8 uiKind);
int32			GetTrainHolds(void);
int32			NumCarrierParts(CCityBehaviour* pcPeople, uint16 uiVehicle);
bool			GetCarrierPart(CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, SCarrierPart* psDest);
uint8			GetCarrierDoors(int32 iStood, int32 iStands);
bool			GetCarrierWalk(const SCarrier* psCarrier, uint8 uiPlace, int32 iTicks, SCarrierPlace* psDest, uint32* puiWalked);
SInt32Vec3		GetCarrierPlace(const SCarrierPlace* psPlace, SInt32Vec3 sVehicle, uint8 uiHeading);
uint8			GetHeadingSide(uint8 uiHeading);
uint8			GetCarrierFacing(const SCarrierPlace* psPlace, uint8 uiHeading);
int8			GetCarrierTwist(uint8 uiHeading);

uint16			GetVehicleOf(CCityBehaviour* pcPeople, uint16 uiWho);
uint16			GetOwnedNumber(CCityBehaviour* pcPeople, uint16 uiOwned);
uint16			GetOwnedOf(CCityBehaviour* pcPeople, uint16 uiVehicle);

//Whoever's at the wheel of what nobody in the city drives: a person who doesn't live in it, the same one whenever that vehicle's seen.
void			MakeOutsiderWear(SPersonWear* psDest, uint32 uiSeed, uint16 uiVehicle);
void			AppendOutsiderName(CChars* pszDest, uint32 uiSeed, uint16 uiVehicle);


#endif // __CARRIERS_H__
