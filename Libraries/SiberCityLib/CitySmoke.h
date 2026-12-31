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
#ifndef __CITY_SMOKE_H__
#define __CITY_SMOKE_H__
#include "SmokePainter.h"


//The steam and smoke of a city over an area of it.  It's drawn after whatever else goes over the area, and behind what's nearer.
class CCitySmoke : public CAreaOver
{
protected:
	CAreaOver*		mpcUnder;		//What's drawn before it.  Not held, and may be NULL.
	CSmokePlumes	mcPlumes;
	CSmokePainter	mcPainter;

public:
	void			Init(CSmokeSources* pcSources);
	void			Kill(void);

	void			Find(CCityArea* pcArea, CCityAir* pcAir, int64 iMilliseconds, CAreaOver* pcUnder, CLiveFlames* pcFlames = NULL);
	void			DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	CSmokePlumes*	GetPlumes(void);
};


#endif // __CITY_SMOKE_H__
