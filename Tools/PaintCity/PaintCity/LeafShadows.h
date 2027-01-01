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
#ifndef __LEAF_SHADOWS_H__
#define __LEAF_SHADOWS_H__
#include "PlantPixels.h"


//The dark lines under a few of a plant's clumps of leaves, as trees have: wherever light leaves hang over dark ones the most.
CPointSet		FindUndersides(const CPlantPixels& cPlant);
CPlantPixels	HangOver(const CPlantPixels& cPlant, const CPointSet& cLines, const SPlantShades& sShades);		//What's over a line is lighter, and what's under it in shadow.
CPixels			InkPlant(const CPixels& cColoured, const CPointSet& cLines);		//With a dark edge all round it, and those lines.


#endif // __LEAF_SHADOWS_H__

