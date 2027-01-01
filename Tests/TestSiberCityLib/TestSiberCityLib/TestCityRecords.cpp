/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SiberCityLib/CityMaker.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// An arterial right across, a street that crosses it, and an alley that
// ends at both the arterial and another street.
//
//////////////////////////////////////////////////////////////////////////
void TestRoadGraphSmall(void)
{
	CCityLayout		cLayout;
	CRoadGraph		cGraph;
	CInt32Rect		cRect;
	SCityNode*		psNode;
	SCityEdge*		psEdge;
	uint16			uiEdge;
	uint16			uiAlong;

	cLayout.Init(64, 64);
	cRect.Init(0, 16, 64, 30);
	cLayout.AddRoad(CG_Arterial, true, &cRect);
	cRect.Init(20, 0, 26, 64);
	cLayout.AddRoad(CG_Street, false, &cRect);
	cRect.Init(26, 40, 64, 46);
	cLayout.AddRoad(CG_Street, true, &cRect);
	cRect.Init(40, 30, 42, 40);
	cLayout.AddRoad(CG_Alley, false, &cRect);

	cGraph.Init();
	AssertTrue(cGraph.Make(&cLayout));
	AssertSize(9, cGraph.NumNodes());	//Four junctions and five ways out.
	AssertSize(9, cGraph.NumEdges());

	//The arterial's: the way out in the west, the street, the alley, the way out in the east.
	psEdge = cGraph.GetEdge(0);
	AssertInt(23, psEdge->uiLength);
	AssertInt(CG_Arterial, psEdge->uiKind);
	AssertInt(CS_East, psEdge->uiSide);
	psNode = cGraph.GetNode(psEdge->uiFrom);
	AssertInt(0, psNode->uiX);
	AssertInt(CITY_NODE_WAY_OUT, psNode->uiFlags);
	AssertInt(CITY_NONE, psNode->auiEdges[CS_West]);
	psNode = cGraph.GetNode(psEdge->uiTo);
	AssertInt(23, psNode->uiX);
	AssertInt(23, psNode->uiY);
	AssertInt(0, psNode->uiFlags);
	AssertInt((1 << CG_Arterial) | (1 << CG_Street), psNode->uiKinds);
	AssertInt(0, psNode->auiEdges[CS_West]);
	AssertInt(1, psNode->auiEdges[CS_East]);
	AssertTrue((psNode->auiEdges[CS_North] != CITY_NONE) && (psNode->auiEdges[CS_South] != CITY_NONE));

	//The alley goes from the middle of the one road to the middle of the other.
	psNode = cGraph.GetNode(cGraph.GetEdge(1)->uiTo);
	AssertInt(41, psNode->uiX);
	AssertInt(CITY_NONE, psNode->auiEdges[CS_North]);
	psEdge = cGraph.GetEdge(psNode->auiEdges[CS_South]);
	AssertInt(CG_Alley, psEdge->uiKind);
	AssertInt(20, psEdge->uiLength);
	AssertInt(43, cGraph.GetNode(psEdge->uiTo)->uiY);

	uiEdge = cGraph.FindEdge(33, 17, &uiAlong);
	AssertInt(1, uiEdge);
	AssertInt(10, uiAlong);
	AssertInt(CITY_NONE, cGraph.FindEdge(33, 33, &uiAlong));

	cGraph.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every node can be got to from every other, and an edge is between the
// two nodes that have it.
//
//////////////////////////////////////////////////////////////////////////
void TestRoadGraphOfCity(CCity* pcCity)
{
	CArrayTemplate<uint16>	auiFound;
	CArrayTemplate<uint8>	auiSeen;
	SCityNode*				psNode;
	SCityEdge*				psEdge;
	size					ui;
	size					uiWrong;
	uint16					uiNext;
	int32					iSide;

	auiFound.Init();
	auiSeen.Init();
	for (ui = 0; ui < pcCity->GetRoads()->NumNodes(); ui++)
	{
		*auiSeen.Add() = 0;
	}
	*auiFound.Add() = 0;
	*auiSeen.Get(0) = 1;
	uiWrong = 0;
	for (ui = 0; ui < auiFound.NumElements(); ui++)
	{
		psNode = pcCity->GetRoads()->GetNode(*auiFound.Get(ui));
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			if (psNode->auiEdges[iSide] == CITY_NONE)
			{
				continue;
			}
			psEdge = pcCity->GetRoads()->GetEdge(psNode->auiEdges[iSide]);
			uiWrong += ((iSide == psEdge->uiSide) ? psEdge->uiFrom : psEdge->uiTo) != *auiFound.Get(ui);
			uiNext = (iSide == psEdge->uiSide) ? psEdge->uiTo : psEdge->uiFrom;
			uiWrong += (pcCity->GetRoads()->GetNode(uiNext)->auiEdges[(iSide + 2) & 3] != psNode->auiEdges[iSide]) ? 1 : 0;
			uiWrong += (psEdge->uiLength == 0) ? 1 : 0;
			if (*auiSeen.Get(uiNext) == 0)
			{
				*auiSeen.Get(uiNext) = 1;
				auiFound.Add(&uiNext);
			}
		}
	}
	AssertSize(0, uiWrong);
	AssertSize(pcCity->GetRoads()->NumNodes(), auiFound.NumElements());
	auiSeen.Kill();
	auiFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityLots(CCity* pcCity)
{
	SCityLot*	psLot;
	SCityEdge*	psEdge;
	SCityNode*	psFrom;
	size		ui;
	size		uiWrong;
	int32		iHomes;
	int32		iJobs;
	int32		iLayerHomes;
	int32		iLayerJobs;
	int32		iAway;
	int32		iCell;
	bool		bLevel;
	int32		x;
	int32		y;

	AssertSize(pcCity->GetLayout()->GetLots()->NumElements(), pcCity->GetRecords()->NumLots());
	uiWrong = 0;
	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			uiWrong += (pcCity->GetRecords()->FindLot(x, y) != pcCity->GetLayout()->GetCell(x, y)->uiLot) ? 1 : 0;
		}
	}
	AssertSize(0, uiWrong);

	//The door is on the road the lot says, as far along it.
	iHomes = 0;
	iJobs = 0;
	for (ui = 0; ui < pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = pcCity->GetRecords()->GetLot(ui);
		iHomes += psLot->uiHomes;
		iJobs += psLot->uiJobs;
		uiWrong += ((psLot->uiUse == LU_Apartments) && (psLot->uiHomes == 0)) ? 1 : 0;
		uiWrong += ((psLot->uiHomes > 0) && (psLot->uiUse != LU_Apartments) && (psLot->uiUse != LU_Hotel) && (psLot->uiUse != LU_Shops) && (psLot->uiUse != LU_Offices) && (psLot->uiUse != LU_Vacant) && (psLot->uiUse != LU_Stack) && (psLot->uiUse != LU_Undercroft)) ? 1 : 0;

		//A bank's terraces are lower or higher than the rest of it.
		bLevel = false;
		for (iCell = 0; !bLevel && (iCell < psLot->uiWidth * psLot->uiDepth); iCell++)
		{
			bLevel = pcCity->GetGrid()->GetGroundHeight(psLot->uiX + iCell % psLot->uiWidth, psLot->uiY + iCell / psLot->uiWidth) == psLot->uiHeight;
		}
		uiWrong += bLevel ? 0 : 1;
		if (psLot->uiEdge == CITY_NONE)
		{
			uiWrong += ((psLot->uiUse == LU_Yard) || (IsLineUse((ELotUse)psLot->uiUse) && (psLot->uiUse != LU_Arch))) ? 0 : 1;	//One behind the buildings has no road beside it.
			continue;
		}
		psEdge = pcCity->GetRoads()->GetEdge(psLot->uiEdge);
		psFrom = pcCity->GetRoads()->GetNode(psEdge->uiFrom);
		iAway = (psEdge->uiSide == CS_East) ? psLot->uiDoorY - psFrom->uiY : psLot->uiDoorX - psFrom->uiX;
		uiWrong += (((iAway < 0) ? -iAway : iAway) <= gasRoadKinds[psEdge->uiKind].iWidth / 2) ? 0 : 1;
	}
	AssertSize(0, uiWrong);
	AssertTrue((iHomes > 1000) && (iJobs > 1000));

	//The layers have the same people, but for what is lost in rounding each cell down.
	iLayerHomes = 0;
	iLayerJobs = 0;
	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y += LAYER_CELLS)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x += LAYER_CELLS)
		{
			iLayerHomes += pcCity->GetRecords()->GetLayer(CITY_LAYER_POPULATION, x, y);
			iLayerJobs += pcCity->GetRecords()->GetLayer(CITY_LAYER_JOBS, x, y);
			uiWrong += pcCity->GetRecords()->GetLayer(CITY_LAYER_CRIME, x, y);
		}
	}
	AssertSize(0, uiWrong);
	AssertTrue((iLayerHomes <= iHomes + iHomes / 50) && (iLayerHomes > iHomes * 9 / 10));
	AssertTrue((iLayerJobs <= iJobs + iJobs / 50) && (iLayerJobs > iJobs * 9 / 10));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityRecords(void)
{
	CCity		cCity;

	BeginTests();

	TestRoadGraphSmall();

	cCity.Init();
	MakeCity(&cCity, 7);
	TestRoadGraphOfCity(&cCity);
	TestCityLots(&cCity);
	cCity.Kill();

	TestStatistics();
}

