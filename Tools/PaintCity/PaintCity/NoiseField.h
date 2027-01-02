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
#ifndef __NOISE_FIELD_H__
#define __NOISE_FIELD_H__
#include "BaseLib/PrimitiveTypes.h"


#define NOISE_PLACES		34		//The most along a field either way.


//Smooth noise over a slab, 0 to 1, from places so many game cells apart.
class CNoiseField
{
protected:
	float64	mafPlaces[NOISE_PLACES][NOISE_PLACES];
	float64	mfApart;

public:
	void	Init(uint32 uiSeed, float64 fApart);

	float64	Get(float64 x, float64 y) const;
};


#endif // __NOISE_FIELD_H__

