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
#ifndef __LAYOUT_DIVIDER_H__
#define __LAYOUT_DIVIDER_H__
#include "BaseLib/StdRandom.h"
#include "CityLayout.h"


//What whoever divides a block into alleys and lots needs, whichever sort of block it is.
//
//It's all worked out along the block and across it, and turned to the way the block lies when it's put on the layout.
class CLayoutDivider
{
protected:
	CCityLayout*	mpcLayout;
	CRandom*		mpcRandom;
	uint16			muiBlock;		//The one that's being divided,
	CInt32Rect		mcBlock;
	bool			mbAlongX;		//and which way it lies.

public:
	void	Init(CCityLayout* pcLayout, CRandom* pcRandom);
	void	Kill(void);

protected:
	void	Start(uint16 uiBlock, bool bAlongX);
	void	StartLongways(uint16 uiBlock);
	bool	HasLowRoad(void);
	bool	HasHighRoad(void);
	void	Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2);
	void	AddAlley(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bArcade);
	uint16	AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse);
};


#endif // __LAYOUT_DIVIDER_H__

