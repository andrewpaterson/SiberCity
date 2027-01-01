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
#ifndef __STANDING_PLANT_H__
#define __STANDING_PLANT_H__
#include "Model.h"


//A plant that TreeBuilder drew, in a prop's model: its picture stands upright at its foot, always facing whoever's looking, so that what's in front of it there hides
//it and it hides what's behind it.  It has no fine cells.
class CStandingPlant : public CSolid
{
protected:
	SFloat64Vec3			msFoot;
	float64					mfNear;
	CArrayTemplate<SPaint>	masPaints;		//Its picture's, or nothing if there's none.

public:
			CStandingPlant(const SFloat64Vec3& sFoot, float64 fNear);	//fNear is how much nearer than its foot it is, along x + y, for what hangs over a pot's edge.
			~CStandingPlant() override;
	bool	Load(const char* szPlant, bool bLit);							//One of GrownPlants.h's.  False if there's no picture of it, and it says so.
	bool	Cast(SSolidSeen* psSeen, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


void	AddStandingPlant(CSolids* pcParts, const char* szPlant, const SFloat64Vec3& sFoot, float64 fNear, bool bLit = false);		//What's lit is never painted over or dimmed.
void	AddPot(CSolids* pcParts, const SFloat64Vec3& sFoot, float64 fRadius, float64 fHigh, const SPaint& sColour, uint16 uiKind);	//With earth in it, whose top's as high as the pot.


#endif // __STANDING_PLANT_H__

