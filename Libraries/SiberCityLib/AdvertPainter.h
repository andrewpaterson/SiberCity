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
#ifndef __ADVERT_PAINTER_H__
#define __ADVERT_PAINTER_H__
#include "NeonDesigns.h"
#include "PanePainter.h"


#define NO_ADVERT	-1


//Where an advert's stuck on a window.
struct SAdvertPlace
{
	SPaneBox	sBox;		//Its film.  It goes over the bars, which are outside it.
	int32		iDesign;	//The first of the designs that fit it, in the order that adverts have them,
	int32		iDesigns;	//and how many do.
};


//Paints the advert that's on the inside of a big window: a neon sign's words or picture printed on coloured cellophane, that the room shows through.
class CAdvertPainter
{
protected:
	ARGB32*			mpasDest;		//A storey, GLASS_WIDTH by GLASS_HEIGHT.
	const SPaneBox*	mpsBox;
	STubes			msFirst;
	STubes			msSecond;
	ARGB32			msFilm;
	ARGB32			msFirstInk;
	ARGB32			msSecondInk;
	uint32			muiChance;
	int32			miTorn;			//How far along its top it's come away from a corner, or 0.
	bool			mbTornLeft;

public:
	void		Paint(ARGB32* pasDest, EGlazing eGlazing, int32 iAdvert, int32 iLight);

protected:
	void		SetInks(const SNeonColour* psColour, bool bFaded, int32 iLight);
	ARGB32		GetPrinted(float64 u, float64 v, float64 fLine);
	int32		GetFromTear(int32 x, int32 y);
};


int32	GetAdvert(EGlazing eGlazing, uint32 uiKind);
int32	GetNumAdverts(EGlazing eGlazing);


#endif // __ADVERT_PAINTER_H__

