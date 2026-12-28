/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TREE_BARKS_H__
#define __TREE_BARKS_H__
#include "TreeKinds.h"


SSolidShade			BlendShades(const SSolidShade* psFrom, const SSolidShade* psTo, float32 fShare);
Ptr<CSolidTexture>	MakeTreeBark(const STreeKind* psKind, float32 fGrey);	//fGrey is how far it has gone to a dead tree's colour.
Ptr<CSolidTexture>	MakeTreeFlowerCentre(const STreeKind* psKind);	//The cherry's, for a species without flowers of its own.


#endif // __TREE_BARKS_H__
