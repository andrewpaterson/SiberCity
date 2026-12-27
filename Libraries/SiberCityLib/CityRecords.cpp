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
#include <string.h>
#include "CityRecords.h"
#include "TableRows.h"
#include "LineBuilder.h"


//A game cell is 3 square metres.  Where people live is for the rooms to say.
const SLotPeople	gasLotPeople[] =
{
	{0},		//Vacant.
	{0},		//Park.
	{0},		//Car park.
	{6},		//Offices.
	{20},	//Data hall.
	{40},	//Hotel.
	{12},	//Shops.
	{0},		//Apartments.
	{20},	//School.
	{12},	//Clinic.
	{10},	//Police.
	{14},	//Factory.
	{40},	//Warehouse.
	{30},	//Power station.
	{0},		//Yard.
	{0},		//Canal.
	{6},		//Railway arch.
	{0},		//Under the motorway.
	{0},		//Slip road.
};
static_assert(NUM_ROWS(gasLotPeople) == LU_Max, "A row for each use.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::Init(void)
{
	msLayerSize.Init(0, 0);
	masLots.Init();
	mauiRegionLots.Init();
	mauiLotNumbers.Init();
	mauiLayers.Init();
	masLines.Init();
	masStations.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::Kill(void)
{
	masStations.Kill();
	masLines.Kill();
	mauiLayers.Kill();
	mauiLotNumbers.Kill();
	mauiRegionLots.Kill();
	masLots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::Make(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CGroundMaker* pcGround, CRoadGraph* pcRoads)
{
	size	ui;

	for (ui = 0; ui < pcLayout->GetLots()->NumElements(); ui++)
	{
		masLots.Add();
		MakeLot(ui, pcLayout, pcBuildings, pcGround, pcRoads);
	}
	MakeRegionLots(pcLayout);
	MakeLines(pcLayout);

	msLayerSize.Init(pcLayout->GetWidth() >> LAYER_SHIFT, pcLayout->GetDepth() >> LAYER_SHIFT);
	mauiLayers.AddNum((size)CITY_LAYERS * GetLayerSectors((uint16)pcLayout->GetWidth(), (uint16)pcLayout->GetDepth()) * CITY_SECTOR_BYTES);
	memset(mauiLayers.GetData(), 0, mauiLayers.NumElements());
	MakePeopleLayers(pcLayout, pcBuildings);
	MakeServices();
}


//////////////////////////////////////////////////////////////////////////
//
// Every building has power, water and data, and so has the ground under it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::MakeServices(void)
{
	SCityLot*	psLot;
	size		ui;
	int32		x;
	int32		y;

	for (ui = 0; ui < masLots.NumElements(); ui++)
	{
		psLot = masLots.Get(ui);
		if (psLot->uiStoreys == 0)
		{
			continue;
		}
		psLot->uiServices = CITY_SERVICE_POWER | CITY_SERVICE_WATER | CITY_SERVICE_DATA;
		for (y = psLot->uiY; y < psLot->uiY + psLot->uiDepth; y++)
		{
			for (x = psLot->uiX; x < psLot->uiX + psLot->uiWidth; x++)
			{
				SetLayer(CITY_LAYER_POWER, x, y, 255);
				SetLayer(CITY_LAYER_WATER, x, y, 255);
				SetLayer(CITY_LAYER_DATA, x, y, 255);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The canal, the railway and the motorway, and where the trains stop.
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::MakeLines(CCityLayout* pcLayout)
{
	SLayoutLine*	psLine;
	SLayoutStation*	psStation;
	SCityLine*		psDest;
	SCityStation*	psDestStation;
	size			ui;

	for (ui = 0; ui < pcLayout->GetLines()->NumElements(); ui++)
	{
		psLine = pcLayout->GetLines()->Get(ui);
		psDest = masLines.Add();
		memset(psDest, 0, sizeof(SCityLine));
		psDest->uiX = (uint16)psLine->cRect.GetLeft();
		psDest->uiY = (uint16)psLine->cRect.GetTop();
		psDest->uiWidth = (uint16)psLine->cRect.GetWidth();
		psDest->uiDepth = (uint16)psLine->cRect.GetHeight();
		psDest->uiKind = (uint8)psLine->eKind;
		psDest->uiAlongX = psLine->bAlongX ? 1 : 0;
		psDest->uiHeight = (uint8)(GROUND_LOWEST + gasLineKinds[psLine->eKind].iHeight);
	}
	for (ui = 0; ui < pcLayout->GetStations()->NumElements(); ui++)
	{
		psStation = pcLayout->GetStations()->Get(ui);
		psDestStation = masStations.Add();
		memset(psDestStation, 0, sizeof(SCityStation));
		psDestStation->uiX = (uint16)psStation->cRect.GetLeft();
		psDestStation->uiY = (uint16)psStation->cRect.GetTop();
		psDestStation->uiWidth = (uint8)psStation->cRect.GetWidth();
		psDestStation->uiDepth = (uint8)psStation->cRect.GetHeight();
		psDestStation->uiLine = psStation->uiLine;
		psDestStation->uiHeight = (uint8)(GROUND_LOWEST + gasLineKinds[LK_Railway].iHeight + PLATFORM_Z);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::MakeLot(size uiLot, CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CGroundMaker* pcGround, CRoadGraph* pcRoads)
{
	const SLotPeople*	psPeople;
	SLayoutLot*			psLot;
	SCityLot*			psDest;
	SInt32Vec2			sStep;
	int32				iFloor;
	int32				x;
	int32				y;

	psLot = pcLayout->GetLots()->Get(uiLot);
	psDest = masLots.Get(uiLot);
	memset(psDest, 0, sizeof(SCityLot));
	psDest->uiX = (uint16)psLot->cRect.GetLeft();
	psDest->uiY = (uint16)psLot->cRect.GetTop();
	psDest->uiWidth = (uint8)psLot->cRect.GetWidth();
	psDest->uiDepth = (uint8)psLot->cRect.GetHeight();
	psDest->uiUse = (uint8)psLot->eUse;
	psDest->uiStoreys = (uint8)psLot->iStoreys;
	psDest->uiFront = (uint8)psLot->eFront;
	psDest->uiHeight = pcGround->GetLotHeight(uiLot);
	psDest->uiDistrict = psLot->uiDistrict;

	//The pavement in front of the door.
	sStep = GetSideStep(psLot->eFront);
	x = psLot->cRect.GetLeft() + ((sStep.x == 0) ? psLot->cRect.GetWidth() / 2 : ((sStep.x > 0) ? psLot->cRect.GetWidth() : -1));
	y = psLot->cRect.GetTop() + ((sStep.y == 0) ? psLot->cRect.GetHeight() / 2 : ((sStep.y > 0) ? psLot->cRect.GetHeight() : -1));
	psDest->uiDoorX = (uint16)x;
	psDest->uiDoorY = (uint16)y;
	psDest->uiEdge = pcRoads->FindEdge(x, y, &psDest->uiAlong);

	iFloor = 0;
	for (y = psLot->cRect.GetTop(); y < psLot->cRect.GetBottom(); y++)
	{
		for (x = psLot->cRect.GetLeft(); x < psLot->cRect.GetRight(); x++)
		{
			iFloor += pcBuildings->GetFloors(x, y);
		}
	}
	psPeople = &gasLotPeople[psLot->eUse];
	psDest->uiHomes = (uint16)pcBuildings->GetRooms()->CountPeople(uiLot);
	psDest->uiJobs = (uint16)((psPeople->iCellsEachJob > 0) ? iFloor / psPeople->iCellsEachJob : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A lot is in the list of every region that any of it is in, so the one a
// place is on is found from its region's.
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::MakeRegionLots(CCityLayout* pcLayout)
{
	CInt32Rect*	pcRect;
	uint16		uiNumber;
	size		ui;
	int32		iX;
	int32		iY;

	for (iY = 0; iY < pcLayout->GetDepth(); iY += REGION_SIZE)
	{
		for (iX = 0; iX < pcLayout->GetWidth(); iX += REGION_SIZE)
		{
			uiNumber = (uint16)mauiLotNumbers.NumElements();
			mauiRegionLots.Add(&uiNumber);
			for (ui = 0; ui < pcLayout->GetLots()->NumElements(); ui++)
			{
				pcRect = &pcLayout->GetLots()->Get(ui)->cRect;
				if ((pcRect->GetLeft() < iX + REGION_SIZE) && (pcRect->GetRight() > iX) && (pcRect->GetTop() < iY + REGION_SIZE) && (pcRect->GetBottom() > iY))
				{
					uiNumber = (uint16)ui;
					mauiLotNumbers.Add(&uiNumber);
				}
			}
		}
	}
	uiNumber = (uint16)mauiLotNumbers.NumElements();
	mauiRegionLots.Add(&uiNumber);
}


//////////////////////////////////////////////////////////////////////////
//
// How many live and work in each cell of the layers, if every home and job
// is taken.
//
//////////////////////////////////////////////////////////////////////////
void CCityRecords::MakePeopleLayers(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings)
{
	const SLotPeople*	psPeople;
	CCityRooms*			pcRooms;
	SCityRoom*			psRoom;
	uint8*				puiCell;
	uint16				uiLot;
	size				uiLayerBytes;
	size				uiHome;
	int32				iJobs;		//In 256ths.
	int32				iX;
	int32				iY;
	int32				x;
	int32				y;

	uiLayerBytes = (size)GetLayerSectors((uint16)pcLayout->GetWidth(), (uint16)pcLayout->GetDepth()) * CITY_SECTOR_BYTES;
	for (iY = 0; iY < msLayerSize.y; iY++)
	{
		for (iX = 0; iX < msLayerSize.x; iX++)
		{
			iJobs = 0;
			for (y = iY << LAYER_SHIFT; y < (iY + 1) << LAYER_SHIFT; y++)
			{
				for (x = iX << LAYER_SHIFT; x < (iX + 1) << LAYER_SHIFT; x++)
				{
					uiLot = pcLayout->GetCell(x, y)->uiLot;
					if (uiLot != CITY_NONE)
					{
						psPeople = &gasLotPeople[pcLayout->GetLots()->Get(uiLot)->eUse];
						iJobs += (psPeople->iCellsEachJob > 0) ? pcBuildings->GetFloors(x, y) * 256 / psPeople->iCellsEachJob : 0;
					}
				}
			}
			*mauiLayers.Get(CITY_LAYER_JOBS * uiLayerBytes + iY * msLayerSize.x + iX) = (uint8)Lesser(iJobs >> 8, 255);
		}
	}

	//A home's are all where its first room is.
	pcRooms = pcBuildings->GetRooms();
	for (uiHome = 0; uiHome < pcRooms->NumHomes(); uiHome++)
	{
		psRoom = pcRooms->GetRoom(pcRooms->GetHome(uiHome)->uiFirstRoom);
		puiCell = mauiLayers.Get(CITY_LAYER_POPULATION * uiLayerBytes + (psRoom->uiY >> LAYER_SHIFT) * msLayerSize.x + (psRoom->uiX >> LAYER_SHIFT));
		*puiCell = (uint8)Lesser(*puiCell + (IsHomeKind(pcRooms->GetHome(uiHome)->uiKind) ? pcRooms->GetHome(uiHome)->uiBeds : 0), 255);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCityRecords::NumLots(void) const { return masLots.NumElements(); }
SCityLot* CCityRecords::GetLot(size uiLot) { return masLots.Get(uiLot); }
CArrayTemplate<SCityLot>* CCityRecords::GetLots(void) { return &masLots; }
CArrayTemplate<uint16>* CCityRecords::GetRegionLots(void) { return &mauiRegionLots; }
CArrayTemplate<uint16>* CCityRecords::GetLotNumbers(void) { return &mauiLotNumbers; }
CArrayTemplate<uint8>* CCityRecords::GetLayers(void) { return &mauiLayers; }
CArrayTemplate<SCityLine>* CCityRecords::GetLines(void) { return &masLines; }
CArrayTemplate<SCityStation>* CCityRecords::GetStations(void) { return &masStations; }


//////////////////////////////////////////////////////////////////////////
//
// The lot a game cell inside the city is on, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRecords::FindLot(int32 x, int32 y)
{
	size	uiRegion;

	uiRegion = (size)(y >> REGION_SHIFT) * ((msLayerSize.x << LAYER_SHIFT) >> REGION_SHIFT) + (x >> REGION_SHIFT);
	return FindCityLot(masLots.GetData(), mauiRegionLots.Get(uiRegion), mauiLotNumbers.GetData(), (uint16)x, (uint16)y);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the layer's byte for a game cell's square is.
//
//////////////////////////////////////////////////////////////////////////
size CCityRecords::FindLayerByte(uint8 uiLayer, int32 x, int32 y)
{
	size	uiLayerBytes;

	uiLayerBytes = (size)GetLayerSectors((uint16)(msLayerSize.x << LAYER_SHIFT), (uint16)(msLayerSize.y << LAYER_SHIFT)) * CITY_SECTOR_BYTES;
	return uiLayer * uiLayerBytes + (size)(y >> LAYER_SHIFT) * msLayerSize.x + (x >> LAYER_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
// The layer's value for a game cell.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityRecords::GetLayer(uint8 uiLayer, int32 x, int32 y) { return *mauiLayers.Get(FindLayerByte(uiLayer, x, y)); }
void CCityRecords::SetLayer(uint8 uiLayer, int32 x, int32 y, uint8 uiValue) { *mauiLayers.Get(FindLayerByte(uiLayer, x, y)) = uiValue; }

