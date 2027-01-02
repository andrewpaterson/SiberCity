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
#ifndef __GROUNDS_H__
#define __GROUNDS_H__


#define SLAB_WIDE	240		//A slab of ground: three game cells either way.
#define SLAB_HIGH	120


//What "PaintCity grounds" does: Pictures/Grounds, and the cliffs' and the canal's walls in Pictures/Facades.
bool	RunGroundCommand(int iArguments, char** aszArguments);

bool	DrawGrass(int iArguments, char** aszArguments);
bool	DrawWater(int iArguments, char** aszArguments);
bool	DrawCanalBed(int iArguments, char** aszArguments);


#endif // __GROUNDS_H__

