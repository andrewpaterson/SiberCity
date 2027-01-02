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
#ifndef __NEON_MODELS_H__
#define __NEON_MODELS_H__
#include "Models.h"


void	AddNeonSign(CSolids* pcParts, const char* szDesign, const SPaint& sColour, const SPaint& sOther, bool bLit);
void	AddCarSigns(CModels* pcModels);		//A car dealer's, and that of one who sells old ones.
void	AddShopNeon(CModels* pcModels);		//A supermarket's trolley and a toy shop's robot.
void	AddLawSign(CModels* pcModels);		//The star over a police station's door.
void	AddStandingNeon(CModels* pcModels);	//Signs that aren't on a building's wall.


#endif // __NEON_MODELS_H__

