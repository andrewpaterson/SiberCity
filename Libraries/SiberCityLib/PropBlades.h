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
#ifndef __PROP_BLADES_H__
#define __PROP_BLADES_H__
#include "Blades.h"
#include "PropPictures.h"


#define PROP_BLADES_FOLDER	"Blades"	//In it a sheet's file is called what its prop's is in Props.


//The blades that grow on the banks of grass.  "PaintCity props finish" makes their sheets, with those of the turns that a prop's own sheet has side by side.  A bank with no sheet
//has no blades but those that are painted on it.
//
//There's a list for each of the props' pictures, with its blades' feet from the picture's upper left.
class CPropBlades : public CBlades
{
public:
	void	Init(CPropPictures* pcPictures, const char* szDirectory);

protected:
	void	AddThing(CPropPictures* pcPictures, size uiThing);
	void	AddPicture(CPropPictures* pcPictures, size uiPicture, CColourPicture* pcSheet, int32 iTurn);
};


#endif // __PROP_BLADES_H__

