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
#ifndef __TURF_PAINTS_H__
#define __TURF_PAINTS_H__
#include "DrawnModels.h"
#include "PlantPictures.h"
#include "Sheet.h"


enum ETurf
{
	TF_Short,
	TF_Tufted,
	TF_Dry,
	TF_Earth,
};


//Grass or bare earth that PixelLab painted a sheet of, in PLANTS_FOLDER.  Only its blades and stones are taken from it: how light and
//what colour the ground is comes from what they're laid on, so that one slab meets another.
class CTurf
{
protected:
	SFloat64Vec3*	masBlades;
	int32			miWidth;
	int32			miHeight;
	float64			mfShown;

public:
	bool			Init(ETurf eTurf);		//False if its sheet can't be read, and it says so.
	void			Kill(void);

	SPaint			Lay(const SPaint& sColour, int32 x, int32 y) const;		//The sheet is laid over and over.

protected:
	SFloat64Vec3	GetBlade(CSheet* pcSheet, int32 iLeft, int32 iTop, int32 x, int32 y);
	float64			Limit(float64 f) const;
};


//On a bank of grass, in all its views. Does nothing to anything else. With pcBlades, which is empty, only the ground is laid, and the blades go on that as CPropBlades reads them.
bool	LayPropTurf(SDrawnModel* psDrawn, CSheet* pcBlades);


#endif // __TURF_PAINTS_H__

