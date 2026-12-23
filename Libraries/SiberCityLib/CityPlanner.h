/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CITY_PLANNER_H__
#define __CITY_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "CityLayout.h"


//The limits the planner keeps to, in game cells but where it says.  InitCityLimits gives them their usual values.
struct SCityLimits
{
	int32	iSuperblockMin;		//The arterials cut the city into superblocks this long and deep: 250 to 400 m.
	int32	iSuperblockMax;
	int32	iBlockMin;			//The streets cut those into blocks: 60 to 120 m.
	int32	iBlockMax;
	int32	iAlleyDepth;		//A block at least this deep has an alley through it.
	int32	iRowDepth;			//A strip of a block deeper than this is two rows of lots back to back.
	int32	iCorePercent;		//How much of the blocks' ground each kind of district is given.  Housing has the rest.
	int32	iCommercePercent;
	int32	iFactoryPercent;
	int32	iStoreysMax;
};


//How long a lot may be along its road, by its district.
struct SLotLengths
{
	int32	iMin;
	int32	iMax;
};


struct SLotUseKind
{
	int32	iStoreysMin;				//At the city's edge.
	int32	iStoreysMax;				//At its middle.
	int32	aiWeight[CD_Max];			//How often a lot of each district is used so, against the others.
	int32	iAtLeast;					//The city has this many, whatever chance gives.
};


//Lays out a city on a CCityLayout from a seed: the same seed, size and limits give the same city.
//
//Plan does it in the order a city is cut up:
//	arterials	Right across, cutting the square into superblocks.
//	streets		Each superblock is split in two again and again, at a random place within the limits, until what's left
//				is a block.  A split is put where its ends are clearest of the streets opposite, so roads meet in line
//				or well apart wherever the blocks' limits leave room for it.
//	alleys		Through the deeper blocks, and those on the city's edge, whose back row would have no road.
//	districts	Grown block by block from the middle (the core), an edge (the factories) and round the core and along the
//				arterials (commerce).  Housing is what's left.
//	lots		Each side of a block or its alley, divided along the road by the district's lengths.
//	uses		Each lot's use, by its district, and its storeys, falling from the middle outwards.
class CCityPlanner
{
protected:
	CCityLayout*				mpcLayout;
	SCityLimits					msLimits;
	CRandom						mcRandom;
	CArrayTemplate<CInt32Rect>	macSuperblocks;

public:
	void	Init(CCityLayout* pcLayout, uint32 uiSeed);
	void	Init(CCityLayout* pcLayout, uint32 uiSeed, SCityLimits* psLimits);
	void	Kill(void);

	void	Plan(void);

protected:
	void	PlanArterials(void);
	void	PlanStreets(void);
	void	PlanAlleys(void);
	void	PlanDistricts(void);
	void	PlanLots(void);
	void	PlanUses(void);

	void	CutAxis(int32 iLength, CArrayTemplate<SInt32Vec2>* pasPieces);
	void	SplitSuperblock(CInt32Rect* pcRect);
	int32	FindSplit(CInt32Rect* pcRect, bool bAlongX);
	bool	CanCut(int32 iLength, int32 iShort) const;
	int32	GetClearance(int32 x, int32 y, int32 iStepX, int32 iStepY);
	void	AddBlock(CInt32Rect* pcRect);
	bool	RoadRunsBeside(CInt32Rect* pcRect, ECityGround eKind);

	int32	PickBlock(int32 x, int32 y, bool bEdge);
	bool	AreNeighbours(size uiFirst, size uiSecond);
	void	GrowDistrict(ECityDistrict eDistrict, CArrayTemplate<size>* pauiSeeds, int64 iCells, int32 iArterialCost, int32 iOtherCost);
	void	LabelDistricts(void);

	void	DivideStrip(CInt32Rect* pcRect, uint16 uiBlock, bool bAlongX);
	void	DivideRow(CInt32Rect* pcRect, uint16 uiBlock, bool bAlongX);

	ELotUse	PickUse(ECityDistrict eDistrict);
	void	SetStoreys(SLayoutLot* psLot);
	void	AddMissingUses(void);
};


void	InitCityLimits(SCityLimits* psLimits);


extern const SLotLengths	gasLotLengths[];
extern const SLotUseKind	gasLotUseKinds[];


#endif // __CITY_PLANNER_H__

