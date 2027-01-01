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
#ifndef __ROOM_SPOTS_H__
#define __ROOM_SPOTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityPlaces.h"
#include "FootPaths.h"
#include "IndoorWays.h"


//How someone uses a thing.
enum ESpotUse
{
	SU_Stand,		//In front of it.
	SU_Sit,			//On it, their back to its back.
	SU_Lie,			//On it, their head at its back.
	SU_In,			//Standing in it.
	SU_Floor,		//There's no thing: it's somewhere on a room's floor.
	SU_Behind,		//On its far side: a counter's, for whoever serves.
};


//Places that no step of a task asks for: who has each is settled when a city's people are.
enum ECityAt
{
	CPA_SchoolDesk = PAT_Own,
	CPA_NurseryCot,
	CPA_PrisonBunk,
	CPA_Airing,		//Beside the window or the fan that they're to see to.  A step does ask for this one.
	CPA_TicketBooth,
	CPA_Balcony,	//Out on one of their own, where those who go outside to smoke go if they have one.
};


//What a kind of thing is for.
struct SSpotKind
{
	uint16		uiProp;
	ESpotUse	eUse;
	uint16		uiTask;		//What's done there that answers a need, or BEHAVIOUR_NONE,
	uint8		uiNeed;		//the need, and how much of it's met.
	uint8		uiAmount;
	uint8		uiAt;		//Or the place that a step of some task asks for, an EPersonAt, or AT_Here.
	uint8		uiPlaces;	//How many can use it at once, side by side or one over the other.
	uint8		uiApart;	//How far, in quarters of a fine cell, each is from the middle of two side by side.
	uint8		uiOut;		//How far they are from its back when on it, the same, or 0 for its middle.
	uint8		uiHigh;		//And over the floor,
	uint8		uiUpper;	//and the second if it's over the first, or 0.
};


//Somewhere something's done.
struct SRoomSpot
{
	SPlace		sPlace;			//Where someone stands at it, or gets onto it from.
	SInt32Vec3	sBody;			//Where they are once they're on it, in WALK_UNITS: under their hips, or their middle if they lie.
	uint32		uiOffer;		//ITEM_NONE if it makes none.
	uint16		uiRoom;			//The city's.
	uint16		uiProp;
	uint16		uiTask;			//Of the offer it's to make, or BEHAVIOUR_NONE.
	uint8		uiNeed;
	uint8		uiAmount;
	uint8		uiAt;			//EPersonAt, or AT_Here.
	uint8		uiUse;			//ESpotUse.
	uint8		uiFacing;		//ECitySide that they look to when they stand at it,
	uint8		uiBodyFacing;	//and when they're on it.  Someone who lies has their feet that way.
	uint8		uiPlace;		//Which of its thing's places.
	uint8		uiRole;			//Whose it is, as SOffer has it.
	bool		bAtTable;		//A seat that has a table before it, or a counter that's sat at.
};


#define ROOM_FLOOR_SPOTS	4


bool HoldsGoods(uint16 uiProp);
int32 GetWaterOver(uint16 uiProp);
bool IsEatenAt(uint16 uiProp);


//What can be done in a room, and where: worked out from what stands in it.
class CRoomSpots
{
protected:
	CCityGrid*		mpcGrid;
	CCityRooms*		mpcRooms;
	CIndoorWays*	mpcWays;
	CRoomFloor		mcFloor;
	uint16			muiRoom;

public:
	void		Init(CCityGrid* pcGrid, CCityRooms* pcRooms, CIndoorWays* pcWays);
	void		Kill(void);

	void		Find(CArrayTemplate<SRoomSpot>* pasDest, uint16 uiRoom);

protected:
	bool		ReachRoom(void);
	void		AddThing(CArrayTemplate<SRoomSpot>* pasDest, SCityProp* psProp, SInt32Vec3 sCorner);
	bool		IsTableBefore(SCityProp* psProp, SInt32Vec3 sCorner);
	bool		IsStepClear(SInt32Vec3 sBody, SInt32Vec3 sCorner, SInt32Vec2 sSize, SInt32Vec2 sStand);
	void		FindStepOff(SInt32Vec3 sBody, SInt32Vec3 sCorner, SInt32Vec2 sSize, uint8 uiTurn, SInt32Vec2* psStand);
	void		AddKind(CArrayTemplate<SRoomSpot>* pasDest, SCityProp* psProp, SInt32Vec3 sCorner, const SSpotKind* psKind);
	void		AddBalconies(CArrayTemplate<SRoomSpot>* pasDest, int32 x, int32 y, int32 iStorey);
	void		AddFloorSpot(CArrayTemplate<SRoomSpot>* pasDest, SRoomSpot* psSpot, SInt32Vec2 sStand, int32 iPlace, int32 iTurn);
	void		AddFloor(CArrayTemplate<SRoomSpot>* pasDest, SCityRoom* psRoom);
};


void				InitSpot(SRoomSpot* psSpot, uint16 uiRoom, uint16 uiProp, ESpotUse eUse);
void				SetSpotNeed(SRoomSpot* psSpot, uint16 uiTask, uint8 uiNeed, uint8 uiAmount);
bool				IsTelevision(uint16 uiProp);
bool				IsLarder(uint16 uiProp);
bool				IsWorkedFromBehind(uint16 uiProp);
bool				IsWorkedAt(uint16 uiProp);
bool				IsUsed(uint16 uiProp);
bool				IsLainOn(uint16 uiProp);
SInt32Vec3			GetOnThing(SInt32Vec3 sCorner, SInt32Vec2 sSize, uint8 uiTurn, int32 iAlong, int32 iOut, int32 iHigh);


#endif // __ROOM_SPOTS_H__

