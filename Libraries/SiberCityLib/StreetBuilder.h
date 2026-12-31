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
#ifndef __STREET_BUILDER_H__
#define __STREET_BUILDER_H__
#include "BusLines.h"
#include "CityGrid.h"
#include "CityLayout.h"


#define PAVEMENT_MOST	6	//Game cells from a kerb to the lots by it.


#define ROAD_SURFACE_Z		0	//The fine cell a road's surface is.
#define PAVEMENT_SURFACE_Z	1	//A pavement's, a kerb's height above it, and that of every floor.


enum EStreetLine
{
	SL_None,
	SL_Centre,		//Half of a double yellow line, along the side given.
	SL_Dashes,		//Between lanes, along the side given.
	SL_Crossing,	//Stripes, along the side given.

	SL_Max,
};


//The manhole and the drain are in the ground's pattern, and the rest are props.
enum EStreetThing
{
	ST_None,
	ST_Manhole,
	ST_Drain,
	ST_Lamp,
	ST_TrafficLight,
	ST_Bin,
	ST_Hydrant,
	ST_Meter,
	ST_Terminal,
	ST_Bench,
	ST_Rubbish,
	ST_SteamVent,

	ST_Max,
};


//All that a road's cell is made from, so cells with the same features are the same patterns.  A mask has a bit for each
//ECitySide, or each corner in the order of the SLOPE_ flags.
struct SStreetFeatures
{
	uint8	uiGround;		//ECityGround.
	uint8	uiLine;			//EStreetLine.
	uint8	uiLineSide;
	uint8	uiKerbs;		//The sides a kerb is between: a pavement has it, a carriageway a gutter beside it where it isn't dropped.
	uint8	uiDropped;		//The kerbs that come down to the road.
	uint8	uiCrossings;	//The kerbs people cross at.
	uint8	uiCorners;		//The corners only a corner of the carriageway touches.
	uint8	uiThing;		//EStreetThing.
	uint8	uiThingSide;
	uint8	uiDrive;		//Not 0 for a pavement that vehicles are driven over.
	uint8	auiPad[2];
};


//Lays the layout's roads on the grid as fine cells: pavements with kerbs, gutters, lanes and their lines, crossings,
//and as props the lamps and what else stands there.  The lots are left as bare ground.
//
//A road's surface is fine cell 0 and a pavement's 1, so a kerb is the one cell step between them.  An alley is level
//with the pavement, which comes down to the road before it by a dropped kerb.
class CStreetBuilder
{
protected:
	CCityLayout*									mpcLayout;
	CCityGrid*										mpcGrid;
	CBusLines*										mpcBuses;	//NULL until there are any.
	CHashMapTemplate<SStreetFeatures, STurnedPattern>	mcMade;

public:
	void			Init(CCityLayout* pcLayout, CCityGrid* pcGrid);
	void			Kill(void);

	void			Build(void);
	void			GetFeatures(int32 x, int32 y, SStreetFeatures* psDest);
	void			Park(CBusLines* pcBuses);
	void			OpenKerbs(void);
	int32			GetPavementDepth(int32 x, int32 y, ECitySide eKerb);
	ECityDistrict	GetDistrictBehind(int32 x, int32 y, ECitySide eKerb);
	bool			IsParking(int32 x, int32 y, ECitySide eKerb);
	SLayoutLot*		GetLotBehind(int32 x, int32 y, ECitySide eSide);
	uint8			GetParkedKind(int32 x, int32 y, ECitySide eKerb);

protected:
	void			GetCarriagewayFeatures(int32 x, int32 y, SStreetFeatures* psDest);
	void			GetAlleyFeatures(int32 x, int32 y, SStreetFeatures* psDest);
	void			GetPavementFeatures(int32 x, int32 y, SStreetFeatures* psDest);
	void			PutOnPavement(int32 x, int32 y, ECitySide eKerb, SStreetFeatures* psDest);
	bool			IsRoadway(int32 x, int32 y);
	bool			IsDropped(int32 x, int32 y, ECitySide eKerb);
	bool			IsWayInBehind(int32 x, int32 y, ECitySide eKerb);
	bool			IsAlleyBehind(int32 x, int32 y, ECitySide eKerb);
	bool			IsDrive(int32 x, int32 y);
	void			OpenKerb(SInt32Vec2 sNose, ECitySide eFront);
	STurnedPattern	GetMade(SStreetFeatures* psFeatures);
};


void	MakeStreetPattern(SStreetFeatures* psFeatures, SFinePattern* psPattern);
bool	GetStreetProp(SStreetFeatures* psFeatures, uint16* puiProp, uint8* puiTurn);
bool	IsWayIn(CCityGrid* pcGrid, SInt32Vec2 sCell, ECitySide eKerb);


#endif // __STREET_BUILDER_H__

