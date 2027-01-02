/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CITY_RAILWAY_H__
#define __CITY_RAILWAY_H__
#include "CityTraffic.h"
#include "CityUnits.h"


#define TRAIN_CAR		4				//Parts, each two game cells long.
#define TRAIN_PARTS		(3 * TRAIN_CAR)
#define TRAIN_PART		(2 * TRAFFIC_CELL)
#define TRAIN_LENGTH	(TRAIN_PARTS * TRAIN_PART)
#define TRAINS_EACH_WAY	2


struct SCityTrain
{
	uint8		uiSide;		//ECitySide: the way it goes.
	bool		bRunning;	//It's in the city, or as far outside as it's long.
	bool		bCalled;	//At the station that's next: it has stopped there and goes on.
	uint8		uiPad;
	uint16		uiStation;	//The next one, in the order it comes to them, or as many as there are.
	uint16		uiPadAlong;
	int32		iAlong;		//How far its front is along the line, from where it comes in.
	int32		iSpeed;		//A tick.
	int32		iWait;		//Ticks until it leaves the station, or comes in again.
};

DATA_OF_FIXED_WIDTH(SCityTrain, 20);


//Where a train stops.
struct STrainStop
{
	uint16		uiStation;	//The city's.
	int32		iAlong;		//Where its front is then, from where it comes in.
};


//The trains on a city's railway: two each way, on the left, that stop at every station, leave the city and later come in
//again by the other end.  One keeps well behind any that's ahead of it.  None comes in at night, and fewer do early in the morning.
//
//It only reads the city, and the same city always has the same trains.
class CCityRailway
{
protected:
	CCity*							mpcCity;
	SLayoutLine*					mpsLine;		//NULL if the city has no railway, and then no trains.
	CRandom							mcRandom;
	CArrayTemplate<SCityTrain>		masTrains;
	CArrayTemplate<STrainStop>		masStops[2];	//In the order they're come to from each end.
	int32							miLength;
	int32							miMinute;		//Of the day.

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCity* pcCity, int32 iMinute = 12 * 60);
	void		GoOn(CCity* pcCity, int32 iMinute);
	bool		WriteChance(CFileWriter* pcFile);
	bool		ReadChance(CFileReader* pcFile);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.
	void		SetMinute(int32 iMinute);
	void		Tick(void);

	size		NumTrains(void) const;
	SCityTrain*	GetTrain(size uiTrain);
	bool		IsStopped(size uiTrain);
	bool		IsComingIn(size uiTrain);
	int32		GetWay(SCityTrain* psTrain);
	size		NumStations(void) const;
	uint16		GetStation(int32 iWay, size uiStation);
	size		FindStopped(int32 iWay, uint16 uiStation);
	bool		GetPart(size uiTrain, int32 iPart, SInt32Vec3* psPlace, uint8* puiHeading);
	int32		GetStood(size uiTrain);
	bool		IsClear(SInt32Vec2 sCell);			//Whether a signal there, at the side of the track it's for, lets a train by.

protected:
	void		AddStops(void);
	int32		GetRoom(size uiTrain);
	void		Run(size uiTrain);
	bool		MayComeIn(size uiTrain);
};


uint8 GetTrainKind(int32 iPart);


#endif // __CITY_RAILWAY_H__

