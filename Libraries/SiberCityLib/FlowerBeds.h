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


//Makes a layer of the flowers in a bed, which nod the more the higher up they are.  The bed is a thing of its own.
class CBedFlowerCutter : public CPlantCard
{
public:
	void	Cut(CSwayView* pcDest, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome);

protected:
	bool	IsIn(int32 x, int32 y, int32 iPart) override;
	float32	GetHigh(int32 x, int32 y);
	void	SetCorners(SSwayLayer* psLayer);
};


#endif // __FLOWER_BEDS_H__

