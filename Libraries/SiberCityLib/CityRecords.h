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
#ifndef __CITY_RECORDS_H__
#define __CITY_RECORDS_H__
#include "BuildingBuilder.h"
#include "CityFormat.h"
#include "GroundMaker.h"
#include "RoadGraph.h"


//How many of the game cells of its floors a use has for each person who lives there, and who works there.  0: nobody.
struct SLotPeople
{
	int32	iCellsEachJob;
};


//What a simulation of the city starts from, as the file has it: a record of each lot, which lots are in each region, and
//the layers.  The generator fills in what follows from the buildings; the rest is 0, for the simulation to write.
class CCityRecords
{
protected:
	SInt32Vec2				msLayerSize;
	size					muiLayerBytes;
	CArrayTemplate<SCityLot>	masLots;		//By the layout's numbers.
	CArrayTemplate<uint16>	mauiRegionLots;		//Where each region's lots start in the next, and one more: where they end.
	CArrayTemplate<uint16>	mauiLotNumbers;
	CArrayTemplate<uint8>	mauiLayers;			//Each a whole number of sectors.
	CArrayTemplate<SCityLine>		masLines;		//By the layout's numbers, as the stations are.
	CArrayTemplate<SCityStation>	masStations;

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CGroundMaker* pcGround, CRoadGraph* pcRoads);

	size		NumLots(void) const;
	SCityLot*	GetLot(size uiLot);
	uint16		FindLot(int32 x, int32 y);
	uint8		GetLayer(uint8 uiLayer, int32 x, int32 y);
	void		SetLayer(uint8 uiLayer, int32 x, int32 y, uint8 uiValue);
	void		AddToLayer(uint8 uiLayer, int32 x, int32 y, int32 iBy);

	CArrayTemplate<SCityLot>*	GetLots(void);
	CArrayTemplate<uint16>*		GetRegionLots(void);
	CArrayTemplate<uint16>*		GetLotNumbers(void);
	CArrayTemplate<uint8>*		GetLayers(void);
	CArrayTemplate<SCityLine>*		GetLines(void);
	CArrayTemplate<SCityStation>*	GetStations(void);

protected:
	size		FindLayerByte(uint8 uiLayer, int32 x, int32 y);
	void		MakeServices(void);
	void		MakeLot(size uiLot, CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CGroundMaker* pcGround, CRoadGraph* pcRoads);
	void		MakeRegionLots(CCityLayout* pcLayout);
	void		MakeLines(CCityLayout* pcLayout);
	void		MakePeopleLayers(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings);
};


extern const SLotPeople	gasLotPeople[];


#endif // __CITY_RECORDS_H__

