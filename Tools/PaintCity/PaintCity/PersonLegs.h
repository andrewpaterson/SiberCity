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
#ifndef __PERSON_LEGS_H__
#define __PERSON_LEGS_H__
#include "PersonCutout.h"


//Trousers from behind, once they've been cut out: each of these is done once only.
void	MendTrousers(const CPaintings* pcPaintings, EPaintedPerson ePerson, SPersonPoses* psPoses);		//Those that were painted as more jacket put back to the trousers' colours, and a belt where the jacket ends.
void	MendSeam(CPixels* pcPixels, EFigurePose ePose, int32 iStep);		//The executive's amber seam, the same as in front: down the sleeves and the outside of the trousers.  iStep is 0 for a pose.


#endif // __PERSON_LEGS_H__

