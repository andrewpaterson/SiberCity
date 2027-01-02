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
#include "AreaScene.h"
#include "City.h"
#include "CitySimulation.h"
#include "PictureStore.h"


#define SCENE_STEP		(1000 / SIMULATION_TICKS_IN_SECOND)		//Milliseconds that signs and screens change after.


//////////////////////////////////////////////////////////////////////////
//
// The pictures are read from szPictures.  All of it outlives this.
//
//////////////////////////////////////////////////////////////////////////
void CAreaScene::Init(CCity* pcCity, CCityBehaviour* pcPeople, CPictureStore* pcStore, const char* szPictures, bool bAirThread)
{
	mpcGrid = pcCity->GetGrid();
	mcMovers.Init(mpcGrid, pcStore, szPictures);
	mcChanges.Init(mpcGrid, pcStore, pcCity->GetRooms());
	mcDoors.Init(pcStore);
	mcFans.Init(pcStore);
	mcSways.Init(mpcGrid, pcStore, szPictures);
	mcMarks.Init(mpcGrid, szPictures);
	mcPanes.Init(pcStore, pcCity->GetRooms());
	mcAir.Init(mpcGrid, bAirThread);
	mcSmokeSources.Init(mpcGrid);
	mcSmokeSources.AddRooms(pcPeople);
	mcSmoke.Init(&mcSmokeSources);
	mcDepths.Init();
	mbArrows = false;
	mbLines = false;
	mbWay = false;
	SetWay(false, BEHAVIOUR_NONE, BEHAVIOUR_NONE, BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaScene::Kill(void)
{
	if (mbWay)
	{
		mcWay.Kill();
		mbWay = false;
	}
	if (mbLines)
	{
		mcLines.Kill();
		mbLines = false;
	}
	if (mbArrows)
	{
		mcArrows.Kill();
		mbArrows = false;
	}
	mcDepths.Kill();
	mcSmoke.Kill();
	mcSmokeSources.Kill();
	mcAir.Kill();
	mcPanes.Kill();
	mcMarks.Kill();
	mcSways.Kill();
	mcFans.Kill();
	mcDoors.Kill();
	mcChanges.Kill();
	mcMovers.Kill();
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What there is of it in the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaScene::Find(Ptr<CCityArea> pArea, CCity* pcCity, CCityThreads* pcThreads)
{
	mcChanges.Find(pArea);
	mcDoors.Find(pArea);
	mcFans.Find(pArea, pcCity->GetFans());
	mcSways.Find(pArea, pcThreads);
	mcPanes.Find(pArea, pcThreads);
	if (mbLines)
	{
		mcLines.Forget();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What moves is found where it is now.
//
//////////////////////////////////////////////////////////////////////////
void CAreaScene::FindMovers(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int64 iMilliseconds)
{
	int32	iStep;

	iStep = (int32)(iMilliseconds / SCENE_STEP);
	mcChanges.Choose(pArea, pcSimulation, iStep);
	mcDoors.Choose(pArea, pcSimulation, pcSimulation->GetTicks());
	mcAir.SetWeather(GetWindOfDay(pcSimulation->GetBehaviour()->GetSeed(), pcSimulation->GetBehaviour()->GetDay(), pcSimulation->GetBehaviour()->GetMinuteOfDay()));
	mcAir.MoveTo(iMilliseconds, pArea->GetMiddle(), pcSimulation->GetTraffic());
	mcMovers.Find(pArea, pcSimulation, iStep, &mcAir, iMilliseconds);
}


//////////////////////////////////////////////////////////////////////////
//
// What moves has been found, and is so much of the way (fPart) to where it was.
//
//////////////////////////////////////////////////////////////////////////
void CAreaScene::Draw(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int64 iMilliseconds, float32 fPart, bool bWind, bool bCells, bool bDepths)
{
	CCityBehaviour*	pcPeople;
	CAreaOver*		pcOver;
	int32			iStep;

	iStep = (int32)(iMilliseconds / SCENE_STEP);
	pcPeople = pcSimulation->GetBehaviour();
	mcChanges.Choose(pArea, pcSimulation, iStep);
	mcDoors.Choose(pArea, pcSimulation, pcSimulation->GetTicks());
	mcFans.Choose(pArea, pcPeople->GetFans(), pcPeople->GetTicks());
	pArea->GetGlow()->SetLamps(pcPeople->IsDark());
	mcAir.SetWeather(GetWindOfDay(pcPeople->GetSeed(), pcPeople->GetDay(), pcPeople->GetMinuteOfDay()));
	mcAir.MoveTo(iMilliseconds, pArea->GetMiddle(), pcSimulation->GetTraffic());
	mcSways.Choose(pArea, &mcAir, iMilliseconds, pcSimulation->GetThreads());
	pArea->GetGrass()->Lean(&mcAir, iMilliseconds, pcSimulation->GetThreads());
	mcMovers.Blend(pArea, fPart);
	mcMarks.Find(pArea, pcSimulation, &mcMovers);
	mcPanes.Choose(pcSimulation, iStep, &mcMarks, &mcMarks);
	mcSmoke.Find(&pArea, &mcAir, iMilliseconds, &mcPanes, mcMovers.GetProps()->GetFlames());
	pcOver = &mcSmoke;
	if (bDepths)
	{
		mcDepths.Find(&pArea, pcOver);
		pcOver = &mcDepths;
	}
	if (bCells)
	{
		if (!mbLines)
		{
			mcLines.Init(mpcGrid, pcSimulation->GetWays());
			mbLines = true;
		}
		mcLines.Find(&pArea, pcOver);
		pcOver = &mcLines;
	}
	if (bWind && !pArea->IsUnderGround())
	{
		if (!mbArrows)
		{
			mcArrows.Init(mpcGrid, &mcAir);
			mbArrows = true;
		}
		mcArrows.Find(&pArea, iMilliseconds, pcOver);
		pcOver = &mcArrows;
	}
	if (mbShowWay)
	{
		if (!mbWay)
		{
			mcWay.Init(pcSimulation);
			mbWay = true;
		}
		mcWay.SetWhose(muiWayWho, muiWayVehicle, (muiWayTraffic < pcSimulation->GetTraffic()->NumVehicles()) ? muiWayTraffic : (uint16)BEHAVIOUR_NONE);
		mcWay.Find(&pArea, pcOver);
		pcOver = &mcWay;
	}
	pArea->Draw(pcOver);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaScene::SetWay(bool bShow, uint16 uiWho, uint16 uiVehicle, uint16 uiTraffic)
{
	mbShowWay = bShow;
	muiWayWho = uiWho;
	muiWayVehicle = uiVehicle;
	muiWayTraffic = uiTraffic;
}
CWayPoints* CAreaScene::GetWay(void) { return (mbShowWay && mbWay) ? mcWay.GetPoints() : NULL; }
CAreaMovers* CAreaScene::GetMovers(void) { return &mcMovers; }

