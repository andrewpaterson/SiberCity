/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PAINTED_GARMENTS_H__
#define __PAINTED_GARMENTS_H__
#include "Wardrobe.h"


//What balls that are worn over the clothes are strung along, with WORN_BONE.
enum EWornBone
{
	WB_Pad, WB_LowPad, WB_Spike, WB_Scarf, WB_Belt, WB_Buckle, WB_Chain, WB_Gauntlet, WB_Band, WB_Glove, WB_Wrist, WB_Screen, WB_Battery, WB_Set, WB_Lamp, WB_Dial, WB_Lead,
	WB_Strap, WB_Ring, WB_Collar, WB_BoxSide, WB_Box, WB_Vent, WB_Hose, WB_Bag, WB_Pocket, WB_Valve, WB_Seam, WB_Knee, WB_Greave, WB_Toe,

	WB_Max,
};


//One that only the painted people wear or, if there's none that's called that, one that anybody does.  NULL if it's neither.
const SGarment*	FindPaintedGarment(EWardrobeSlot eSlot, const char* szName);


//Boxes, plates and lamps, over what's on the trunk and the arms, and over what's on the legs.  uiWorn is WN_...
void	MakeWorn(CFigure* pcFigure, const SWearer* psWearer, uint32 uiWorn);
void	MakeWornLow(CFigure* pcFigure, const SWearer* psWearer, uint32 uiWorn);


#endif // __PAINTED_GARMENTS_H__

