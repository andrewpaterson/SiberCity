/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __CLIFF_PATTERNS_H__
#define __CLIFF_PATTERNS_H__
#include "BaseLib/Chars.h"
#include "FinePattern.h"


#define CLIFF_HEIGHTS		3		//In levels.  What's higher is the highest with more of its middle.

#define CANAL_SURFACE		2		//Fine cells up the level that the top of the canal's water is in, and
#define CANAL_DEEP			12		//how many of water there are under that, down to its bed.
#define CANAL_UNDER			2		//Levels under that one: the rest of its water, and the concrete that it's on.


//What's seen where the ground drops from one game cell to the next.
enum ECliffKind
{
	CK_Wall,		//Built, to hold up a road or a building.
	CK_Rock,		//Cut, under a lot that's open ground.
	CK_Canal,		//Beside its water.

	CK_Max,
};


//Its name is that of its painted sheet, on which each height is as many levels one on another.
extern const char*	gaszCliffNames[CK_Max];


void	MakeBridgePattern(SFinePattern* psDest, bool bBeams);
void	MakeCanalPattern(SFinePattern* psDest, int32 iUnder);
void	MakeCanalFootPattern(SFinePattern* psDest);
void	MakeCliffPattern(SFinePattern* psDest, ECliffKind eKind, int32 iLevels, int32 iFromTop);


#endif // __CLIFF_PATTERNS_H__

