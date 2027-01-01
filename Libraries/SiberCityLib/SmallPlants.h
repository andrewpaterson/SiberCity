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
#ifndef __SMALL_PLANTS_H__
#define __SMALL_PLANTS_H__
#include "PlantCard.h"
#include "PlantHalves.h"


#define PLANT_LONG		46		//Pixels: as high as a person.  What's longer has a lower and an upper part.


//Which layer something that's painted is in.
enum EPlantPart
{
	PLP_Plant,		//All of it, or its left half.
	PLP_Right,
	PLP_Stake,
};


//A prop that's all one small plant, which the wind bends from its foot, or a pile of rubbish bags, which it only rustles.
struct SSmallPlant
{
	uint16		uiProp;
	ESwayHold	eHold;			//SWH_Plant, SWH_Bags, or SWH_Sapling, which has a stake that it's tied to.
	bool		bScattered;		//It's stalks that come up all over its game cell, and not out of one place.
	bool		bHalves;		//It's cut down its middle, between its stems, and each half bends by itself.
	bool		bBare;			//It has no leaves for the wind to catch, so it goes half as far.
};


//Makes a layer of what's painted of a small plant's own picture, or one of each half of it, and says how much of each of its springs' movement is seen where
//on it.
//
//One that's long has a second spring, which is a layer with no picture (SWH_PlantPart).  What's between the two moves by some of both, so nothing
//comes apart.
//
//A sapling's stake is a layer that's still, and the sapling is as still up to the stake's top, over the tie between them.
class CPlantCutter : public CPlantCard
{
protected:
	CPlantHalves			mcHalves;
	CArrayTemplate<bool>	mabStake;		//The picture's pixels that are.
	int32					miStakeTop;		//Its row, or the plant's foot.
	ESwayHold				meHold;
	bool					mbScattered;
	bool					mbHalves;
	bool					mbLong;

public:
	void	Cut(CSwayView* pcDest, const SSmallPlant* psPlant, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome);

protected:
	bool	IsIn(int32 x, int32 y, int32 iPart) override;
	bool	IsStake(int32 x, int32 y);
	void	FindStake(void);
	void	AddLayers(CSwayView* pcDest, EPlantPart ePart);
	int32	FindBend(void);
	void	SetCorners(SSwayLayer* psLayer);
};


size				NumSmallPlants(void);
const SSmallPlant*	GetSmallPlant(size uiPlant);


#endif // __SMALL_PLANTS_H__

