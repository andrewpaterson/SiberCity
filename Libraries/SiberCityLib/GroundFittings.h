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
#ifndef __GROUND_FITTINGS_H__
#define __GROUND_FITTINGS_H__
#include "CityTrees.h"
#include "OpenGround.h"
#include "PropPlacer.h"


//What a bank's made of, in the order its props are.
enum EBankFace
{
	BF_Grass,
	BF_Dry,
	BF_Rubble,
	BF_Concrete,

	BF_Max,
};


//Puts what COpenGround planned on a city's ground once it has its heights: banks, trees and what parks have, and what runs along the edges
//of lots.  What lies about, puddles and broken glass and the like, goes where there's still nothing when all else is there.
class CGroundFittings
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	COpenGround*		mpcOpen;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;
	CCityTrees*			mpcTrees;

public:
	void		Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, COpenGround* pcOpen, CCityGrid* pcGrid, CCityTrees* pcTrees);
	void		Kill(void);

	void		PutBanks(void);
	void		PutThings(void);
	void		PutEdges(void);
	void		PutLying(void);

protected:
	void		PutBank(int32 x, int32 y);
	int32		GetRise(int32 x, int32 y, int32 iX, int32 iY);
	EBankFace	GetBankFace(int32 x, int32 y);
	bool		IsByLine(int32 x, int32 y);
	void		PutOpenThing(int32 x, int32 y);
	uint16		GetTree(int32 x, int32 y);
	void		PutEdge(int32 x, int32 y, ECitySide eSide);
	void		PutFootBridges(void);
	void		PutDealerYards(void);
	bool		PutFootBridge(int32 x, int32 y, bool bAlongX);
	uint16		GetEdgeProp(EOpenEdge eEdge, int32 x, int32 y);
	void		PutLyingThing(int32 x, int32 y);
	bool		PutTrack(int32 x, int32 y, SLayoutLot* psLot);
	bool		Put(int32 x, int32 y, uint16 uiProp, uint8 uiTurn);
	bool		IsBare(int32 x, int32 y);
	bool		IsYardFree(SInt32Vec2 sCell);
};


uint16	GetStreetTree(uint16 uiProp, EPlantHealth eHealth);


#endif // __GROUND_FITTINGS_H__

