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
#ifndef __CANDLE_FLAMES_H__
#define __CANDLE_FLAMES_H__
#include "PictureStore.h"


#define CANDLE_ASIDE	5		//How far past the edges of a prop's picture its candles' flames may go,
#define CANDLE_OVER		5		//and over the top of it.


//Where a painted flame is on a prop's picture.
struct SCandle
{
	SInt32Vec2	sTop;		//The left of its highest row.
	int32		iWidth;		//That row's.
	int32		iRows;
	int32		iDepth;		//How near it is, as the store's depths of the picture have it.
};


//A prop's candles, from one side.
struct SCandleProp
{
	size					uiPicture;
	int32					iMiddle;	//How near the middle one is.
	CArrayTemplate<SCandle>	asCandles;
};


//The flames on one prop now.
struct SCandlePicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;		//From the prop's iMiddle, as a mover's are.
};


//Small flames over those that are painted on candles, each in its own time.  They lean in a wind and never go out.  What one looks
//like only goes by when it is, so nothing's kept of them.
class CCandleFlames
{
protected:
	CPictureStore*					mpcStore;
	CArrayTemplate<SCandleProp*>	mapsProps;		//Those that have been seen.
	CArrayTemplate<SCandlePicture*>	mapsPictures;
	size							muiDrawn;		//How many of them have been, since Restart.

public:
	void			Init(CPictureStore* pcStore);
	void			Kill(void);

	void			Restart(void);
	SCandleProp*	Find(size uiPicture);
	SCandlePicture*	Draw(SCandleProp* psProp, uint32 uiOwn, int32 iTick, float32 fWind);		//In pixels a second to the right.
	SCandlePicture*	GetPicture(SInt32Vec2 sSize);		//A clear one, for something else that's as small, until the next Restart.

protected:
	void			LookAt(SCandleProp* psProp);
	void			AddCandle(SCandleProp* psProp, CColourPicture* pcColours, CDepthPicture* pcDepths, CArrayTemplate<uint8>* pauiSeen, SInt32Vec2 sTop);
	void			AddTop(SCandleProp* psProp, CColourPicture* pcColours, CDepthPicture* pcDepths, int32 iLeft, int32 iRight, CInt32Rect* pcBox);
	void			DrawFlame(SCandlePicture* psPicture, SCandle* psCandle, int32 iMiddle, uint32 uiOwn, int32 iTick, float32 fWind);
};


bool	HasCandles(uint16 uiProp);
bool	IsCandleColour(ARGB32 sColour);


#endif // __CANDLE_FLAMES_H__

