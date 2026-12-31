/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "CitySmoke.h"


//////////////////////////////////////////////////////////////////////////
//
// The sources outlive it, and are all there already.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::Init(CSmokeSources* pcSources)
{
	mpcUnder = NULL;
	mcPlumes.Init(pcSources);
	mcPainter.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::Kill(void)
{
	mcPainter.Kill();
	mcPlumes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where all of it is at that moment over the area as it is now.  The air's moved to that moment first.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::Find(CCityArea* pcArea, CCityAir* pcAir, int64 iMilliseconds, CAreaOver* pcUnder, CLiveFlames* pcFlames)
{
	mpcUnder = pcUnder;
	mcPlumes.Find(pcArea, pcAir, iMilliseconds);
	mcPainter.Find(pcArea, &mcPlumes, pcFlames);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	mcPainter.DrawRows(psRows);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSmokePlumes* CCitySmoke::GetPlumes(void) { return &mcPlumes; }
