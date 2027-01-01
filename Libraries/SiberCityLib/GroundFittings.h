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


//A bank before it's put.
struct SGroundBank
{
	uint8	uiSide;		//ECitySide that its model's north is to.
	uint8	uiShape;	//Up one side, round a corner, up two sides or a hole's filling.
	uint8	uiRise;		//In fine cells.
	bool	bBank;		//There's one.
	bool	bHardTop;	//Nothing that it goes up to is earth or grass.
	bool	bPaved;		//It's to be concrete, as the ground at both its ends is.
};


//Puts what COpenGround planned on a city's ground once it has its heights: banks, trees and what parks have, and what runs along the edges
//of lots.  What lies about, puddles and broken glass and the like, goes where there's still nothing when all else is there.
class CGroundFittings
{
protected:
	CCityLayout*		mpcLayout;
	CBuildingBuilder*	mpcBuildings;
	CBuildingPlan*		mpcPlan;
	COpenGround*		mpcOpen;
	CCityGrid*			mpcGrid;
	CPropPlacer			mcPlacer;
	CCityTrees*			mpcTrees;
	CArrayTemplate<SGroundBank>	masBanks;	//By game cell, while they're being put.
	CArrayTemplate<uint8>		mauiBarriers;	//By game cell, while gates are being put: what's along its sides.
	size						muiGates;		//Those put,
	size						muiGateSteps;	//and how many of them got steps of their own.

public:
	void		Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, COpenGround* pcOpen, CCityGrid* pcGrid, CCityTrees* pcTrees);
	void		Kill(void);

	void		PutBanks(void);
	void		PutThings(void);
	size		PutGates(size* puiSteps);
	void		PutEdges(void);
	void		PutLying(void);
	void		PutStallSigns(void);

protected:
	bool		FindBank(int32 x, int32 y, SGroundBank* psDest);
	SGroundBank*	GetBank(int32 x, int32 y);
	void		PaveBanks(SInt32Vec2 sFrom);
	bool		HasFence(int32 x, int32 y, ECitySide eSide);
	void		PutBank(int32 x, int32 y);
	int32		GetRise(int32 x, int32 y, int32 iX, int32 iY);
	EBankFace	GetBankFace(int32 x, int32 y);
	bool		IsByLine(int32 x, int32 y);
	void		PutOpenThing(int32 x, int32 y);
	uint16		GetTree(int32 x, int32 y);
	uint16		GetShrub(int32 x, int32 y);
	uint16		GetSquareTree(int32 x, int32 y);
	uint16		GetHedge(int32 x, int32 y);
	void		PutGateFor(SInt32Vec2 sFoot);
	bool		CanStepInYard(SInt32Vec2 sFrom, SInt32Vec2 sTo, ECitySide eSide);
	bool		PutGate(SInt32Vec2 sCell, ECitySide eSide);
	bool		PutStepsUp(SInt32Vec2 sCell, ECitySide eUp, int32 iUp);
	int32		GetFeetHeight(SInt32Vec2 sFine);
	bool		IsClearGround(int32 x, int32 y);
	bool		IsGateNear(SInt32Vec2 sCell);
	bool		IsForAnybody(int32 x, int32 y);
	bool		IsWater(int32 x, int32 y);
	bool		HasBarrierBetween(SInt32Vec2 sCell, ECitySide eSide);
	bool		HasBarrier(int32 x, int32 y, ECitySide eSide);
	void		PutEdgesOf(int32 x, int32 y);
	uint16		GetEdgeCorner(uint16 uiEdge);
	bool		HasUserAt(int32 x, int32 y, ECitySide eSide);
	uint16		GetEdgeAt(int32 x, int32 y, ECitySide eSide);
	bool		HasStepsUp(SInt32Vec2 sCell, ECitySide eUp);
	bool		HasEdgeBeyond(SInt32Vec2 sCell, ECitySide eSide);
	bool		HasBank(int32 x, int32 y);
	uint16		GetDropRail(int32 x, int32 y, ECitySide eSide);
	void		PutFootBridges(void);
	void		PutDealerYards(void);
	void		PutCarParkSigns(void);
	bool		PutFootBridge(size uiLot);
	uint16		GetEdgeProp(EOpenEdge eEdge, int32 x, int32 y);
	void		PutLyingThing(int32 x, int32 y);
	bool		PutDitch(int32 x, int32 y, SLayoutLot* psLot);
	bool		Put(int32 x, int32 y, uint16 uiProp, uint8 uiTurn);
	bool		IsBare(int32 x, int32 y);
	bool		IsYardFree(SInt32Vec2 sCell);
};


uint16	GetStreetTree(uint16 uiProp, EPlantHealth eHealth);


#endif // __GROUND_FITTINGS_H__

