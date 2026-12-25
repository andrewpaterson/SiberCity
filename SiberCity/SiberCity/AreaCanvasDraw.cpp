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
#include "SiberCityLib/CityLayout.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "AreaCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
// sBackground is what's round the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaCanvasDraw::Init(ARGB32 sBackground)
{
	PreInit();

	CImageCanvasDraw::Init(NULL);
	SetBacking(OTMalloc<CClearCanvasDraw>(sBackground));

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaCanvasDraw::Class(void)
{
	CImageCanvasDraw::Class();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAreaCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	SInt32Vec2	sSpace;
	SInt32Vec2	sSize;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	if (!mpBacking->Draw(pCanvas))
	{
		return false;
	}
	if (mpCel.IsNull())
	{
		return true;
	}
	sSpace = pCanvas->GetActualSize();
	sSize = GetDrawnSize(GetDesiredSize(), sSpace);
	return pCanvas->DrawCel((sSpace.x - sSize.x) / 2, (sSpace.y - sSize.y) / 2, sSize.x, sSize.y, mpCel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CAreaCanvasDraw::GetDrawnSize(SInt32Vec2 sArea, SInt32Vec2 sSpace)
{
	SInt32Vec2	sSize;
	int32		iTimes;

	iTimes = Lesser(sSpace.x / sArea.x, sSpace.y / sArea.y);
	if (iTimes >= 1)
	{
		sSize.Init(sArea.x * iTimes, sArea.y * iTimes);
	}
	else if (sSpace.x * sArea.y < sSpace.y * sArea.x)
	{
		sSize.Init(sSpace.x, sSpace.x * sArea.y / sArea.x);
	}
	else
	{
		sSize.Init(sSpace.y * sArea.x / sArea.y, sSpace.y);
	}
	return sSize;
}

