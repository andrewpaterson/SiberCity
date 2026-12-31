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
#ifndef __FLOWER_BEDS_H__
#define __FLOWER_BEDS_H__
#include "PlantCard.h"
#include "Props.h"


//Which layer something that's painted is in.
enum EBedPart
{
	BDP_Bed,		//The kerb and the earth.
	BDP_Flowers,
};


//Makes two layers of a flower bed: its kerb and its earth, which are still, and its flowers, which nod the more the higher up they are.
//
//They're told apart by where they are and their colours.  What the flowers hide of the kerb is as it is on the opposite side, which nothing hides, and what they
//hide of the earth is any of what's seen of it.
class CFlowerBedCutter : public CPlantCard
{
protected:
	SFloat32Vec2			msHalf;			//How far the kerb's outside is from the bed's middle, in fine cells.
	CArrayTemplate<ARGB32>	masEarth;

public:
	void	Cut(CSwayView* pcDest, const SPropShape* psShape, uint8 uiTurn, SPropPicture* psPicture, CDepthPicture* pcDepths);

protected:
	SFloat32Vec2	GetOnTop(int32 x, int32 y);
	SInt32Vec2		GetSeen(SFloat32Vec2 sOnTop);
	bool			IsOnTop(SFloat32Vec2 sOnTop, float32 fInside);
	bool			IsIn(int32 x, int32 y, int32 iPart) override;
	ARGB32			GetPart(int32 x, int32 y, int32 iPart, int32* piDepth) override;
	void			FindEarth(void);
	float32			GetHigh(int32 x, int32 y);
	void			SetCorners(SSwayLayer* psLayer);
};


#endif // __FLOWER_BEDS_H__

