/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __CAR_WRECKS_H__
#define __CAR_WRECKS_H__
#include "DrawnModels.h"


//How far up a wreck's body is from where it was on its wheels, in fine cells.
#define WRECK_ON_BLOCKS		1.6
#define WRECK_BURNT			-0.5


void	AddWreckRoom(CModel* pcModel, float64 fUp);		//The fine cells of its body, with nothing to see.
bool	LayWreck(SDrawnModel* psDrawn);					//A real car's picture without its wheels, over what there is of its model.  False if it isn't a wreck.


#endif // __CAR_WRECKS_H__
