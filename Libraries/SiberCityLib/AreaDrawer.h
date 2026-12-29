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
#ifndef __AREA_DRAWER_H__
#define __AREA_DRAWER_H__
#include "BaseLib/ArrayTemplatePtr.h"
#include "AreaDepths.h"
#include "AreaGlow.h"
#include "CityThreads.h"
#include "RunPicture.h"


//One picture that an area's drawn from.
struct SAreaItem
{
	CRunPicture*	pcPicture;
	SInt32Vec2		sPlace;		//Its upper left on the area.
	int32			iDepth;		//Of the corner its depths are from.
};


//Draws an area from a list of pictures, the farthest first so that the nearer ones cover them: their colours, how near
//they are and the signs' light on them.  All of it's drawn each time, in bands of rows that are shared out among threads.
//The threads only read what's made before they begin, so every picture is made when it's added.
class CAreaDrawer
{
protected:
	CPictureStore*					mpcStore;
	CAreaDepths*					mpcDepths;
	CAreaGlow*						mpcGlow;
	CCityThreads*					mpcThreads;		//May be NULL.
	bool							mbBlueFirst;	//The order of the area's colours.
	CArrayTemplatePtr<CRunPicture>	mapcPictures;	//By the store's pictures, NULL until one is first added.
	CArrayTemplatePtr<CRunPicture>	mapcPieces;		//PROP_PIECES for each split of the store's props, the same.
	CArrayTemplate<SAreaItem>		masItems;
	uint32*							mpuiColours;	//Of the image that's being drawn on.

public:
	void			Init(CPictureStore* pcStore, CAreaDepths* pcDepths, CAreaGlow* pcGlow, CCityThreads* pcThreads, bool bBlueFirst);
	void			Kill(void);

	void			Clear(void);
	void			Add(size uiPicture, SInt32Vec2 sPlace, int32 iDepth);
	void			AddPiece(size uiPicture, size uiSplit, int32 iPiece, SInt32Vec2 sPlace, int32 iDepth);
	size			NumItems(void) const;

	void			Draw(uint32* puiColours);
	void			DrawBand(int32 iBand);

protected:
	CRunPicture*	GetPicture(size uiPicture);
	CRunPicture*	GetPiece(size uiPicture, size uiSplit, int32 iPiece);
	void			AddItem(CRunPicture* pcPicture, SInt32Vec2 sPlace, int32 iDepth);
};


#endif // __AREA_DRAWER_H__
