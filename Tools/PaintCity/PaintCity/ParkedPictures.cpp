/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "ParkedPictures.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Init(void)
{
	mcProps.Init();
	mcPictures.Init(&mcProps, "Pictures");
	mcVehicles.Init(&mcProps, &mcPictures, "Pictures", false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Kill(void)
{
	mcVehicles.Kill();
	mcPictures.Kill();
	mcProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a box of the sheet, with its middle where it is in all of them.
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Draw(CSheet* pcDest, int32 x, int32 y, uint8 uiKind, uint8 uiColour, int32 iHeading)
{
	SVehiclePicture*	psPicture;

	psPicture = mcVehicles.Get(uiKind, uiColour, (uint8)iHeading);
	pcDest->Draw(&psPicture->cColours, x + VEHICLE_BOX_X + psPicture->sCorner.x, y + VEHICLE_BOX_Y + psPicture->sCorner.y);
}
