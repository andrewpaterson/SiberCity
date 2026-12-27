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
#ifndef __TREE_MODELS_H__
#define __TREE_MODELS_H__
#include "Models.h"


//How a tree's doing.  Its stages are the same one losing its leaves, so that a dying oak is still an oak.
enum ETreeStage
{
	TS_Lush,
	TS_Well,
	TS_Thin,
	TS_Dying,
	TS_Dead,

	TS_NumStages
};


const char*	GetTreeStageName(int32 iStage);
void		AddTree(CSolids* pcParts, const char* szKind, int32 iStage, int32 iSeed = 1);	//It's on 2 by 2 game cells.


#endif // __TREE_MODELS_H__

