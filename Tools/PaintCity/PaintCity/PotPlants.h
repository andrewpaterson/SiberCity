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
#ifndef __POT_PLANTS_H__
#define __POT_PLANTS_H__
#include "PlantDrawings.h"
#include "PlantPixels.h"


#define POT_WIDE		80		//A turn of a picture, with the plant's foot in the middle of it,
#define POT_HIGH		100
#define POT_FOOT		76		//on this row.


//Makes the pictures of the small plants that stand in a prop's model, in a pot or tied to a stake, from TreeBuilder's drawings of them.  A picture has its four
//turns side by side.
void	AddPotDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings, const SGrownPot* psPot, const char* szBuilder, const char* szWork);
bool	MakePot(const SGrownPot* psPot, const char* szWork);		//False if it couldn't be, and it says why.
void	GetPotFile(CChars* pszDest, const char* szPlant);			//Initialises it.
bool	MakeBalcony(void);											//Puts them on the picture of the balcony that has nothing on it.


#endif // __POT_PLANTS_H__

