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
#include "City.h"
#include "CityRailway.h"
#include "SavedItems.h"
#include "ServiceHours.h"
#include "CityUnits.h"


#define TRAIN_SPEED			210		//A tick: 15 m a second.
#define TRAIN_QUICKEN		2
#define TRAIN_BRAKE			2
#define TRAIN_WAITS			160		//Ticks at a station.
#define TRAIN_AWAY_LEAST	100		//Ticks from when it has left the city until it comes in again.
#define TRAIN_AWAY_MOST		700
#define TRAIN_APART			(8 * TRAFFIC_CELL)
#define TRAIN_NO_LIMIT		0x100000	//Further than a train could go before it's to stop.
#define TRAIN_RAIL_Z		2		//Fine cells from the bottom of the level the rails are in to their tops.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::Init(void)
{
	mpcCity = NULL;
	mpsLine = NULL;
	mcRandom.Init(0);
	masTrains.Init();
	masStops[0].Init();
	masStops[1].Init();
	miLength = 0;
	miMinute = 12 * 60;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::Kill(void)
{
	masStops[1].Kill();
	masStops[0].Kill();
	masTrains.Kill();
	mcRandom.Kill();
	mpsLine = NULL;
	mpcCity = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The city outlives it.  The trains are spread along the line, or wait outside the city at night.
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::Make(CCity* pcCity, int32 iMinute)
{
	SCityTrain*	psTrain;
	size		ui;
	int32		i;

	Kill();
	Init();
	mpcCity = pcCity;
	miMinute = iMinute;
	mcRandom.Kill();
	mcRandom.Init(pcCity->GetSeed() ^ 0x5241494c);
	for (ui = 0; ui < pcCity->GetLayout()->GetLines()->NumElements(); ui++)
	{
		if (pcCity->GetLayout()->GetLines()->Get(ui)->eKind == LK_Railway)
		{
			mpsLine = pcCity->GetLayout()->GetLines()->Get(ui);
		}
	}
	if (mpsLine == NULL)
	{
		return;
	}

	miLength = GetLength(&mpsLine->cRect, mpsLine->bAlongX) * TRAFFIC_CELL;
	AddStops();
	for (i = 0; i < 2 * TRAINS_EACH_WAY; i++)
	{
		psTrain = masTrains.Add();
		memset(psTrain, 0, sizeof(SCityTrain));
		psTrain->uiSide = (uint8)(GetSideOn(mpsLine->bAlongX, i % 2 != 0));
		psTrain->bRunning = MayComeIn((size)i);
		psTrain->iWait = psTrain->bRunning ? 0 : TRAIN_AWAY_LEAST;
		psTrain->iAlong = miLength * (i / 2 + 1) / TRAINS_EACH_WAY - mcRandom.Next(0, miLength / 4);
		for (; (psTrain->uiStation < masStops[0].NumElements()) && (masStops[GetWay(psTrain)].Get(psTrain->uiStation)->iAlong < psTrain->iAlong); psTrain->uiStation++)
		{
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same, after ReadChance.  Its trains aren't taken from the saved city yet and begin afresh, but chance goes on from where it was.
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::GoOn(CCity* pcCity, int32 iMinute)
{
	CRandom	cRandom;

	cRandom = mcRandom;
	Make(pcCity, iMinute);
	mcRandom = cRandom;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRailway::WriteChance(CFileWriter* pcFile) { return mcRandom.Write(pcFile); }
bool CCityRailway::ReadChance(CFileReader* pcFile) { return mcRandom.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Where each train is.  They're read in place of those that it was made with.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRailway::Write(CFileWriter* pcFile) { return mcRandom.Write(pcFile) && pcFile->WriteInt32(miMinute) && WriteItems(pcFile, &masTrains); }
bool CCityRailway::Read(CFileReader* pcFile) { return mcRandom.Read(pcFile) && pcFile->ReadInt32(&miMinute) && ReadAllItems(pcFile, &masTrains); }


//////////////////////////////////////////////////////////////////////////
//
// A train stands with its middle at the platform's.
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::AddStops(void)
{
	SLayoutStation*	psStation;
	STrainStop*		psStop;
	size			ui;
	size			uiAt;
	int32			iWay;
	int32			iMiddle;
	int32			iStop;

	for (ui = 0; ui < mpcCity->GetLayout()->GetStations()->NumElements(); ui++)
	{
		psStation = mpcCity->GetLayout()->GetStations()->Get(ui);
		iMiddle = (GetStart(&psStation->cRect, mpsLine->bAlongX) + GetEnd(&psStation->cRect, mpsLine->bAlongX)) * TRAFFIC_CELL / 2;
		for (iWay = 0; iWay < 2; iWay++)
		{
			iStop = ((iWay == 0) ? iMiddle : miLength - iMiddle) + TRAIN_LENGTH / 2;
			for (uiAt = 0; (uiAt < masStops[iWay].NumElements()) && (masStops[iWay].Get(uiAt)->iAlong < iStop); uiAt++)
			{
			}
			psStop = masStops[iWay].InsertAt(uiAt);
			psStop->uiStation = (uint16)ui;
			psStop->iAlong = iStop;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityRailway::NumTrains(void) const { return masTrains.NumElements(); }
SCityTrain* CCityRailway::GetTrain(size uiTrain) { return masTrains.Get(uiTrain); }
size CCityRailway::NumStations(void) const { return masStops[0].NumElements(); }
uint16 CCityRailway::GetStation(int32 iWay, size uiStation) { return masStops[iWay].Get(uiStation)->uiStation; }
int32 CCityRailway::GetWay(SCityTrain* psTrain) { return IsSeenSide(psTrain->uiSide) ? 0 : 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's standing at a station, with its doors open.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRailway::IsStopped(size uiTrain)
{
	SCityTrain*	psTrain;

	psTrain = masTrains.Get(uiTrain);
	return psTrain->bRunning && (psTrain->iWait > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its front has just got to the edge of the city.  It's so for one tick.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRailway::IsComingIn(size uiTrain) { return masTrains.Get(uiTrain)->bRunning && (masTrains.Get(uiTrain)->iAlong == 0); }


//////////////////////////////////////////////////////////////////////////
//
// For how many ticks it has.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRailway::GetStood(size uiTrain) { return IsStopped(uiTrain) ? (TRAIN_WAITS - masTrains.Get(uiTrain)->iWait) : 0; }


//////////////////////////////////////////////////////////////////////////
//
// The train that's standing at the station that's so many along from where that way's trains come in: as many as there are if
// none is.
//
//////////////////////////////////////////////////////////////////////////
size CCityRailway::FindStopped(int32 iWay, uint16 uiStation)
{
	size	ui;

	for (ui = 0; (ui < masTrains.NumElements()) && ((GetWay(masTrains.Get(ui)) != iWay) || (masTrains.Get(ui)->uiStation != uiStation) || !IsStopped(ui)); ui++)
	{
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it can go before it's to stop: at the next station, or behind the
// one ahead.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRailway::GetRoom(size uiTrain)
{
	SCityTrain*	psTrain;
	SCityTrain*	psOther;
	size		ui;
	int32		iRoom;

	psTrain = masTrains.Get(uiTrain);
	iRoom = TRAIN_NO_LIMIT;
	if ((psTrain->uiStation < masStops[0].NumElements()) && !psTrain->bCalled)
	{
		iRoom = Lesser(iRoom, masStops[GetWay(psTrain)].Get(psTrain->uiStation)->iAlong - psTrain->iAlong);
	}
	for (ui = 0; ui < masTrains.NumElements(); ui++)
	{
		psOther = masTrains.Get(ui);
		if ((ui != uiTrain) && psOther->bRunning && (psOther->uiSide == psTrain->uiSide) && (psOther->iAlong > psTrain->iAlong))
		{
			iRoom = Lesser(iRoom, psOther->iAlong - TRAIN_LENGTH - TRAIN_APART - psTrain->iAlong);
		}
	}
	return Greater(iRoom, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::SetMinute(int32 iMinute) { miMinute = iMinute; }
bool CCityRailway::MayComeIn(size uiTrain) { return (int32)(uiTrain / 2) < GetTrainsWanted(miMinute); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::Run(size uiTrain)
{
	SCityTrain*	psTrain;
	int32		iRoom;

	psTrain = masTrains.Get(uiTrain);
	if (psTrain->iWait > 0)
	{
		psTrain->iWait--;
		if (!psTrain->bRunning && (psTrain->iWait == 0))
		{
			psTrain->iAlong = 0;
			psTrain->bRunning = MayComeIn(uiTrain) && (GetRoom(uiTrain) > 0);
			psTrain->iWait = psTrain->bRunning ? 0 : TRAIN_AWAY_LEAST;
			psTrain->iSpeed = TRAIN_SPEED;
			psTrain->uiStation = 0;
			psTrain->bCalled = false;
		}
		return;
	}

	iRoom = GetRoom(uiTrain);
	psTrain->iSpeed = Lesser(Lesser(psTrain->iSpeed + TRAIN_QUICKEN, TRAIN_SPEED), Lesser(GetSquareRoot(2 * TRAIN_BRAKE * iRoom), iRoom));
	psTrain->iAlong += psTrain->iSpeed;
	if (psTrain->uiStation < masStops[0].NumElements())
	{
		if (!psTrain->bCalled && (masStops[GetWay(psTrain)].Get(psTrain->uiStation)->iAlong == psTrain->iAlong))
		{
			psTrain->bCalled = true;
			psTrain->iSpeed = 0;
			psTrain->iWait = TRAIN_WAITS;
		}
		else if (psTrain->bCalled)
		{
			psTrain->uiStation++;
			psTrain->bCalled = false;
		}
	}
	if (psTrain->iAlong >= miLength + TRAIN_LENGTH)
	{
		psTrain->bRunning = false;
		psTrain->iWait = mcRandom.Next(TRAIN_AWAY_LEAST, TRAIN_AWAY_MOST);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRailway::Tick(void)
{
	size	ui;

	for (ui = 0; ui < masTrains.NumElements(); ui++)
	{
		Run(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It doesn't once a train's front has gone by, until its end is as far on as the next one has to keep from it: so none ever comes to one that
// doesn't let it by.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRailway::IsClear(SInt32Vec2 sCell)
{
	SCityTrain*	psTrain;
	uint8		uiSide;
	int32		iAcross;
	int32		iAlong;
	size		ui;

	if (mpsLine == NULL)
	{
		return true;
	}
	iAcross = (mpsLine->bAlongX ? sCell.y : sCell.x) * 2 + 1;
	iAlong = ((mpsLine->bAlongX ? sCell.x : sCell.y) * 2 + 1) * TRAFFIC_CELL / 2;
	uiSide = (uint8)(mpsLine->bAlongX ? CS_East : CS_North);
	if (iAcross > GetStart(&mpsLine->cRect, !mpsLine->bAlongX) + GetEnd(&mpsLine->cRect, !mpsLine->bAlongX))
	{
		uiSide = (uint8)GetOppositeSide((ECitySide)uiSide);
	}
	iAlong = IsSeenSide(uiSide) ? iAlong : miLength - iAlong;
	for (ui = 0; ui < masTrains.NumElements(); ui++)
	{
		psTrain = masTrains.Get(ui);
		if (psTrain->bRunning && (psTrain->uiSide == uiSide) && (psTrain->iAlong > iAlong) && (psTrain->iAlong - TRAIN_LENGTH - TRAIN_APART < iAlong))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the middle of one of its TRAIN_PARTS is, on top of the rails, and which way it points.  False if none of that part is in the city.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRailway::GetPart(size uiTrain, int32 iPart, SInt32Vec3* psPlace, uint8* puiHeading)
{
	SCityTrain*	psTrain;
	SInt32Vec2	sStep;
	int32		iAlong;
	int32		iMiddle;

	psTrain = masTrains.Get(uiTrain);
	iAlong = psTrain->iAlong - iPart * TRAIN_PART - TRAIN_PART / 2;
	if (!psTrain->bRunning || (iAlong <= -TRAIN_PART / 2) || (iAlong >= miLength + TRAIN_PART / 2))
	{
		return false;
	}

	//The left of the two tracks, each two game cells wide.
	sStep = GetSideStep((ECitySide)psTrain->uiSide);
	iMiddle = (GetStart(&mpsLine->cRect, !mpsLine->bAlongX) + GetEnd(&mpsLine->cRect, !mpsLine->bAlongX)) * TRAFFIC_CELL / 2;
	iAlong = (GetWay(psTrain) == 0) ? iAlong : miLength - iAlong;
	psPlace->x = mpsLine->bAlongX ? iAlong : iMiddle + sStep.y * TRAFFIC_CELL;
	psPlace->y = mpsLine->bAlongX ? iMiddle - sStep.x * TRAFFIC_CELL : iAlong;
	psPlace->z = (GetLineHeight(LK_Railway) + TRAIN_RAIL_Z) * WALK_UNITS;
	*puiHeading = (uint8)(psTrain->uiSide * VEHICLE_HEADINGS_A_SIDE);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's to be drawn of one of its TRAIN_PARTS: EVehicleKind.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetTrainKind(int32 iPart)
{
	switch (iPart % TRAIN_CAR)
	{
	case 0:				return (uint8)((iPart == 0) ? VK_TrainFront : VK_TrainStart);
	case TRAIN_CAR - 1:	return (uint8)((iPart == TRAIN_PARTS - 1) ? VK_TrainBack : VK_TrainEnd);
	default:			return VK_TrainMiddle;
	}
}

