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
#ifndef __PLANT_PICTURES_H__
#define __PLANT_PICTURES_H__
#include "DrawnModels.h"


//Trees and bushes, painted by PixelLab from words and not over their models: each has its own outline, and is only where its model
//is and about as large.  "<name>.png" has its turns side by side, in as much room as each other and clear round them.
#define PLANTS_FOLDER	"scripts/propmodels/plants/"
#define PLANT_PARTS		4
#define HEDGE_MIDDLE	80		//The row of a hedge's file that its game cell's middle is on, on the ground.  It's in the middle across.


SPaint	GetDusk(const SPaint& sPaint);		//How light it is in the city.
bool	IsInTreePit(CModel* pcModel);
bool	LayPlant(SDrawnModel* psDrawn);		//Its picture instead of its model in its views.  False if it's not in PLANTS_FOLDER.  A tree's layers are written too.


#endif // __PLANT_PICTURES_H__

