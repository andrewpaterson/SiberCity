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
#ifndef __PIXEL_PICTURE_H__
#define __PIXEL_PICTURE_H__
#include "BaseLib/ArrayTemplate.h"
#include "SupportLib/Int32Rect.h"
#include "CityNumbers.h"


//A picture whose pixels are of any kind of number, one value of it, CLEAR, being a pixel with nothing in it.
template<class M, uint32 CLEAR>
class CPixelPicture
{
protected:
	CArrayTemplate<M>	maPixels;
	int32				miWidth;
	int32				miHeight;

public:
	void	Init(void);
	void	Init(int32 iWidth, int32 iHeight);
	void	Kill(void);

	int32	GetWidth(void) const;
	int32	GetHeight(void) const;
	M		Get(int32 x, int32 y);
	void	Set(int32 x, int32 y, M tPixel);
	M*		GetRow(int32 y);
	void	Fill(M tPixel);
	void	Recolour(M tPixel);
	void	Copy(CPixelPicture<M, CLEAR>* pcSource);
	void	Draw(CPixelPicture<M, CLEAR>* pcSource, int32 iLeft, int32 iTop);
	void	Draw(CPixelPicture<M, CLEAR>* pcSource, CInt32Rect* pcBox, int32 iLeft, int32 iTop);
	size	NumDrawn(void);
	bool	FindDrawn(CInt32Rect* pcDest, CInt32Rect* pcBox);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Init(void)
{
	maPixels.Init();
	miWidth = 0;
	miHeight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// All clear.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Init(int32 iWidth, int32 iHeight)
{
	maPixels.Init();
	maPixels.AddNum((size)iWidth * iHeight);
	miWidth = iWidth;
	miHeight = iHeight;
	Fill(CLEAR);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Kill(void)
{
	maPixels.Kill();
	miWidth = 0;
	miHeight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
int32 CPixelPicture<M, CLEAR>::GetWidth(void) const { return miWidth; }
template<class M, uint32 CLEAR>
int32 CPixelPicture<M, CLEAR>::GetHeight(void) const { return miHeight; }
template<class M, uint32 CLEAR>
M* CPixelPicture<M, CLEAR>::GetRow(int32 y) { return maPixels.Get((size)y * miWidth); }


//////////////////////////////////////////////////////////////////////////
//
// Clear outside the picture.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
M CPixelPicture<M, CLEAR>::Get(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= miWidth) || (y >= miHeight))
	{
		return CLEAR;
	}
	return *maPixels.Get((size)y * miWidth + x);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Set(int32 x, int32 y, M tPixel)
{
	if ((x >= 0) && (y >= 0) && (x < miWidth) && (y < miHeight))
	{
		*maPixels.Get((size)y * miWidth + x) = tPixel;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Fill(M tPixel)
{
	M*		ptPixels;
	size	ui;

	ptPixels = maPixels.GetData();
	for (ui = 0; ui < maPixels.NumElements(); ui++)
	{
		ptPixels[ui] = tPixel;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel but the clear ones.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Recolour(M tPixel)
{
	M*		ptPixels;
	size	ui;

	ptPixels = maPixels.GetData();
	for (ui = 0; ui < maPixels.NumElements(); ui++)
	{
		if (ptPixels[ui] != CLEAR)
		{
			ptPixels[ui] = tPixel;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This one becomes the same as another.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Copy(CPixelPicture<M, CLEAR>* pcSource)
{
	Kill();
	Init(pcSource->miWidth, pcSource->miHeight);
	memcpy(maPixels.GetData(), pcSource->maPixels.GetData(), maPixels.ByteSize());
}


//////////////////////////////////////////////////////////////////////////
//
// Another picture over this one, its clear pixels leaving what's there.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Draw(CPixelPicture<M, CLEAR>* pcSource, int32 iLeft, int32 iTop)
{
	CInt32Rect	cBox;

	cBox.Init(pcSource->miWidth, pcSource->miHeight);
	Draw(pcSource, &cBox, iLeft, iTop);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of what's in a box of it, that's all inside it.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
void CPixelPicture<M, CLEAR>::Draw(CPixelPicture<M, CLEAR>* pcSource, CInt32Rect* pcBox, int32 iLeft, int32 iTop)
{
	M*		ptSource;
	M*		ptDest;
	int32	iFrom;
	int32	iTo;
	int32	x;
	int32	y;

	iFrom = Greater(0, -iLeft);
	iTo = Lesser(pcBox->GetWidth(), miWidth - iLeft);
	for (y = Greater(0, -iTop); y < Lesser(pcBox->GetHeight(), miHeight - iTop); y++)
	{
		ptSource = pcSource->GetRow(pcBox->GetTop() + y) + pcBox->GetLeft();
		ptDest = GetRow(y + iTop);
		for (x = iFrom; x < iTo; x++)
		{
			if (ptSource[x] != CLEAR)
			{
				ptDest[x + iLeft] = ptSource[x];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of its pixels aren't clear.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
size CPixelPicture<M, CLEAR>::NumDrawn(void)
{
	M*		ptPixels;
	size	uiDrawn;
	size	ui;

	ptPixels = maPixels.GetData();
	uiDrawn = 0;
	for (ui = 0; ui < maPixels.NumElements(); ui++)
	{
		uiDrawn += (ptPixels[ui] != CLEAR) ? 1 : 0;
	}
	return uiDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// The least box that has every pixel in pcBox that isn't clear.  False, and
// an empty one, if they all are.
//
//////////////////////////////////////////////////////////////////////////
template<class M, uint32 CLEAR>
bool CPixelPicture<M, CLEAR>::FindDrawn(CInt32Rect* pcDest, CInt32Rect* pcBox)
{
	int32	x;
	int32	y;
	bool	bAny;

	//Inside out, so that the first pixel sets all of it.
	pcDest->Init(pcBox->GetRight(), pcBox->GetBottom(), pcBox->GetLeft(), pcBox->GetTop());
	bAny = false;
	for (y = pcBox->GetTop(); y < pcBox->GetBottom(); y++)
	{
		for (x = pcBox->GetLeft(); x < pcBox->GetRight(); x++)
		{
			if (Get(x, y) != CLEAR)
			{
				pcDest->GrowToContain(x, y);
				bAny = true;
			}
		}
	}
	if (!bAny)
	{
		pcDest->Init();
	}
	return bAny;
}


#endif // __PIXEL_PICTURE_H__

