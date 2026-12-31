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
#ifndef __GROUND_BLADES_H__
#define __GROUND_BLADES_H__
#include "Blades.h"
#include "GroundSlabs.h"


#define BLADES_NAME			" blades"	//After its slab's, a sheet's file is called this.
#define BLADES_WIDTH		(SLAB_WIDTH + 2 * BLADES_BESIDE)
#define BLADES_HEIGHT		(SLAB_HEIGHT + BLADES_ABOVE)


//The blades that grow on the slabs of grass.  "PaintCity grounds grass" makes their sheets.  A slab with no sheet has no blades but those that are painted on it.
//
//There's a list for each of CGroundSlabs' parts, with its blades' feet from the upper left of its game cell's ground.
class CGroundBlades : public CBlades
{
public:
	void	Init(const char* szDirectory);

protected:
	void	AddSlab(CColourPicture* pcSheet, bool bMirrored);
	void	AddPart(CArrayTemplate<SGroundBlade>* pasSlab, int32 iPart);
};


#endif // __GROUND_BLADES_H__

