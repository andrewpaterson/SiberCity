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
#ifndef __TRAFFIC_NETWORK_H__
#define __TRAFFIC_NETWORK_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/Int32Vec2.h"
#include "CitySides.h"
#include "CityFormat.h"


class CFileReader;
class CFileWriter;
class CCity;
struct SLayoutLine;
struct SLayoutLot;


#define TRAFFIC_LANES				2		//Each way, at most.
#define TRAFFIC_CROSSING_VEHICLES	8		//In a junction at once, at most.


//What a lane is part of.
enum ETrafficRoad
{
	TR_Street,		//An arterial or a street.
	TR_Motorway,
	TR_SlipUp,		//From a junction to the motorway.
	TR_SlipDown,
};


//One lane from a junction, or the city's edge, to the next, along x or y.  Vehicles are on it in a line, by their
//middles.  The motorway's go right across the city, and a slip road's is beside the outer one for as long as it's level
//with it: there a vehicle moves over from one to the other.
struct STrafficLane
{
	uint16		uiFrom;			//Junctions.  CITY_NONE: it comes in from outside the city, or goes out of it.
	uint16		uiTo;
	uint8		uiSide;			//ECitySide: the way it goes.
	uint8		uiKind;			//ECityGround.
	uint8		uiLane;			//0 is by the kerb.
	uint8		uiRoad;			//ETrafficRoad.
	int32		iLength;
	SInt32Vec2	sStart;
	uint16		uiBeside;		//The other lane that goes the same way there, or CITY_NONE.
	uint16		uiJoins;		//A slip road's: the motorway's lane it's beside, and how far along that its own start is.
	int32		iJoinsAt;
	uint16		uiFirst;		//The vehicle furthest along it, and the last to come onto it.  CITY_NONE if there are none.
	uint16		uiLast;
	int32		iLetIn;			//How far along it somebody waits to come into it from the side, and has for so long that they're let in.  INT32_MAX for nobody.
};

DATA_OF_FIXED_WIDTH(STrafficLane, 36);


//Where roads meet: the square both cover, with the places people cross at its sides.
struct STrafficJunction
{
	SInt32Vec2	sMiddle;
	SInt32Vec2	sHalf;									//From its middle to its sides.
	bool		bLights;
	bool		bSlip;									//It's a slip road's, with no more of a crossing road than that.
	uint16		uiPad;
	int32		iLightsAt;								//How far ahead of the others' its lights are, in ticks.
	int32		iMain;									//Ticks that the larger road's light is green for.
	bool		bMainAlongX;							//Its larger road is, whose light is green for longer.
	uint8		uiBuses;								//Whether buses are coming to it by that road, 1, and by the other, 2,
	uint8		uiComing;								//and whether anything is.
	uint8		uiUrgent;								//The same of those that have been called and have their lights on,
	uint8		uiUrgentNear;							//and of those of them that are nearly there.
	bool		bAsked;									//Somebody's waiting to go over one of its crossings, since its lights last let people.
	uint16		uiPadHeld;
	int32		iHeld;									//How long a light has stayed green for one.
	uint16		aauiIn[CS_Max][TRAFFIC_LANES];			//The lanes on each side of it that come in, and that go out.
	uint16		aauiOut[CS_Max][TRAFFIC_LANES];
	uint16		auiVehicles[TRAFFIC_CROSSING_VEHICLES];	//Those let in, until their backs are out of it.
	int32		iVehicles;
	int32		aaiPeople[CS_Max][2];					//How many people are on the crossing at each side, or have still to go
														//over it: where vehicles come in, and where they go out.
	int32		aiWaited[CS_Max];						//How long a vehicle has waited to go over it.
};

DATA_OF_FIXED_WIDTH(STrafficJunction, 140);


//A city's roads as they're driven: its lanes, the junctions between them and where people cross.  It's the same from when it's made, but for who's
//first and last in each lane, and who's in each junction or on its crossings.
class CTrafficNetwork
{
protected:
	CCity*								mpcCity;
	CArrayTemplate<STrafficLane>		masLanes;
	CArrayTemplate<STrafficJunction>	masJunctions;
	CArrayTemplate<uint16>				mauiCrossings;	//By game cell: which junction's, and which of its sides, or CITY_NONE.
	CArrayTemplate<uint16>				mauiNodes;		//Each road graph node's junction, or CITY_NONE.

public:
	void				Init(void);
	void				Kill(void);
	bool				Write(CFileWriter* pcFile);
	bool				Read(CFileReader* pcFile);		//Once it's made.

	bool				IsOnCrossing(SInt32Vec2 sCell);
	size				NumLanes(void) const;
	STrafficLane*		GetLane(size uiLane);
	size				NumJunctions(void) const;
	STrafficJunction*	GetJunction(size uiJunction);
	uint16				GetCrossing(SInt32Vec2 sCell);
	uint8				GetRoadBit(STrafficJunction* psJunction, STrafficLane* psLane);
	SInt32Vec2			GetLanePlace(uint16 uiLane, int32 iAlong);
	int32				GetWayLength(uint16 uiFrom, uint16 uiTo);
	SInt32Vec2			GetWayPlace(uint16 uiFrom, uint16 uiTo, int32 iAlong, int32 iLength, SInt32Vec2* psHeading);
	bool				IsInTheWay(uint16 uiFrom, uint16 uiTo, uint16 uiOtherFrom, uint16 uiOtherTo);
	int32				GetLaneSpeed(STrafficLane* psLane);
	SInt32Vec2			GetLaneCell(uint16 uiLane, int32 iAlong);
	void				Make(CCity* pcCity);

protected:
	uint16				GetDrivableEdge(size uiNode, ECitySide eSide);
	void				AddJunctions(void);
	STrafficJunction*	AddJunction(SInt32Vec2 sMiddle, SInt32Vec2 sHalf);
	STrafficLane*		AddLane(ECitySide eSide, uint8 uiKind, int32 iLane, ETrafficRoad eRoad);
	void				AddLanes(size uiNode, ECitySide eSide);
	void				AddMotorway(SLayoutLine* psLine);
	void				AddSlip(SLayoutLine* psLine, SLayoutLot* psLot, size uiFirstLane);
	uint16				AddSlipJunction(SLayoutLine* psLine, SLayoutLot* psLot);
	void				SplitLanes(uint16 uiJunction, bool bAlongX);
	void				MarkCrossings(size uiJunction);
	void				FindBeside(void);
};


#endif // __TRAFFIC_NETWORK_H__

