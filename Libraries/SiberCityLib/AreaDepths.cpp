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
#include <string.h>
#include "AreaDepths.h"


//////////////////////////////////////////////////////////////////////////
//
// The store outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Init(CPictureStore* pcStore, int32 iWidth, int32 iHeight)
{
	mpcStore = pcStore;
	miWidth = iWidth;
	miHeight = iHeight;
	macPictures.Init();
	maiDepths.Init();
	maiDepths.AddNum((size)iWidth * iHeight);
	maiOthers.Init();
	maiOthers.AddNum((size)iWidth * iHeight);
	ClearRows(0, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Kill(void)
{
	size	ui;

	maiOthers.Kill();
	maiDepths.Kill();
	for (ui = 0; ui < macPictures.NumElements(); ui++)
	{
		macPictures.Get(ui)->Kill();
	}
	macPictures.Kill();
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's in those from iTop up to iEnd.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::ClearRows(int32 iTop, int32 iEnd)
{
	memset(GetRow(iTop), 0xff, (size)(iEnd - iTop) * miWidth * sizeof(int32));
	memset(GetOtherRow(iTop), 0xff, (size)(iEnd - iTop) * miWidth * sizeof(int32));
}


//////////////////////////////////////////////////////////////////////////
//
// Room for that many.  Threads may make different ones at the same time once there is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaDepths::Reach(size uiPictures)
{
	while (macPictures.NumElements() < uiPictures)
	{
		macPictures.Add()->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A picture's own, drawn the first time.
//
//////////////////////////////////////////////////////////////////////////
CDepthPicture* CAreaDepths::MakePicture(size uiPicture)
{
	uiPicture = mpcStore->GetShape(uiPicture);
	Reach(uiPicture + 1);
	if (macPictures.Get(uiPicture)->GetWidth() == 0)
	{
		mpcStore->DrawDepths(macPictures.Get(uiPicture), uiPicture);
	}
	return macPictures.Get(uiPicture);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDepths::GetWidth(void) const { return miWidth; }
int32 CAreaDepths::GetHeight(void) const { return miHeight; }
int32 CAreaDepths::Get(int32 x, int32 y) { return *maiDepths.Get((size)y * miWidth + x); }
int32* CAreaDepths::GetRow(int32 y) { return maiDepths.GetData() + (size)y * miWidth; }
int32* CAreaDepths::GetOtherRow(int32 y) { return maiOthers.GetData() + (size)y * miWidth; }


//////////////////////////////////////////////////////////////////////////
//
// How near what stays in its place is, whatever goes about in front of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaDepths::GetStill(int32 x, int32 y)
{
	int32	iOther;

	iOther = *maiOthers.Get((size)y * miWidth + x);
	return (iOther >= 0) ? iOther : Get(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, or NULL if it hasn't been wanted yet.
//
//////////////////////////////////////////////////////////////////////////
CDepthPicture* CAreaDepths::GetPicture(size uiPicture)
{
	uiPicture = mpcStore->GetShape(uiPicture);
	return ((uiPicture < macPictures.NumElements()) && (macPictures.Get(uiPicture)->GetWidth() != 0)) ? macPictures.Get(uiPicture) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel of a picture that was drawn there is what's seen, and not something that stays in its place in front
// of it.  None of one that never was is.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaDepths::IsSeen(size uiPicture, int32 iLeft, int32 iTop, int32 iDepth, int32 x, int32 y)
{
	CDepthPicture*	pcPicture;
	uint16			uiDepth;

	pcPicture = GetPicture(uiPicture);
	if ((pcPicture == NULL) || (iLeft + x < 0) || (iTop + y < 0) || (iLeft + x >= miWidth) || (iTop + y >= miHeight))
	{
		return false;
	}
	uiDepth = pcPicture->Get(x, y);
	return (uiDepth != 0) && (GetStill(iLeft + x, iTop + y) == iDepth + uiDepth - 1);
}

