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
#include "PropOrder.h"
#include "PropPictures.h"


//////////////////////////////////////////////////////////////////////////
//
// The table outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CPropOrder::Init(CPropTable* pcProps)
{
	mpcProps = pcProps;
	masDepths.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropOrder::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masDepths.NumElements(); ui++)
	{
		masDepths.Get(ui)->cDepths.Kill();
	}
	masDepths.Kill();
	mpcProps = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a prop's corner is in its level's game cell, and its turn.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetPropFine(const SCityProp* psProp) { return SInt32Vec3(psProp->uiPlace & PROP_PLACE_MASK, (psProp->uiPlace >> PROP_PLACE_Y_SHIFT) & PROP_PLACE_MASK, psProp->uiHeight & PROP_HEIGHT_MASK); }
uint8 GetPropTurn(const SCityProp* psProp) { return (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's to be drawn before the other.  False both ways round if it doesn't matter.
//
//////////////////////////////////////////////////////////////////////////
bool CPropOrder::IsBehind(const SCityProp* psProp, const SCityProp* psOther)
{
	bool	bBehind;
	bool	bInFront;

	if (IsFlat(psProp->uiProp) != IsFlat(psOther->uiProp))
	{
		return IsFlat(psProp->uiProp);	//What's on a floor is under whatever stands on it.
	}
	bBehind = IsBoxBehind(psProp, psOther);
	bInFront = IsBoxBehind(psOther, psProp);
	if (bBehind || bInFront)
	{
		return !bInFront;	//If it's both then they're beside one another, and neither's over the other.
	}
	return CountNearer(psOther, psProp) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all of its box is on the far side of the other's, or under it.
//
//////////////////////////////////////////////////////////////////////////
bool CPropOrder::IsBoxBehind(const SCityProp* psProp, const SCityProp* psOther)
{
	const SPropShape*	psShape;
	SInt32Vec3			sFine;
	SInt32Vec3			sOther;
	SInt32Vec2			sSize;

	psShape = mpcProps->Get(psProp->uiProp);
	sSize = psShape->asSizes[GetPropTurn(psProp)];
	sFine = GetPropFine(psProp);
	sOther = GetPropFine(psOther);
	return (sFine.x + sSize.x <= sOther.x) || (sFine.y + sSize.y <= sOther.y) || (sFine.z + psShape->iHeight <= sOther.z);
}


//////////////////////////////////////////////////////////////////////////
//
// Drawn the first time that it's wanted.
//
//////////////////////////////////////////////////////////////////////////
size CPropOrder::FindDepths(uint16 uiProp, uint8 uiTurn)
{
	SPropDepths*	psDepths;
	CColourPicture	cGuide;
	size			ui;

	for (ui = 0; ui < masDepths.NumElements(); ui++)
	{
		psDepths = masDepths.Get(ui);
		if ((psDepths->uiProp == uiProp) && (psDepths->uiTurn == uiTurn))
		{
			return ui;
		}
	}
	psDepths = masDepths.Add();
	psDepths->uiProp = uiProp;
	psDepths->uiTurn = uiTurn;
	psDepths->cDepths.Init();
	cGuide.Init();
	DrawPropGuide(&cGuide, &psDepths->sCorner, mpcProps->Get(uiProp), uiTurn, &psDepths->cDepths);
	cGuide.Kill();
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the pixels that both are on, how many more have it nearer than have the other nearer, by a fine cell or more.
//
//////////////////////////////////////////////////////////////////////////
int32 CPropOrder::CountNearer(const SCityProp* psProp, const SCityProp* psOther)
{
	SPropDepths*	psDepths;
	SPropDepths*	psOthers;
	SInt32Vec3		sFine;
	SInt32Vec3		sOther;
	SInt32Vec2		sPlace;		//Its upper left from the other's.
	SInt32Vec2		sTheirs;
	size			uiDepths;
	size			uiOthers;
	int32			iNearer;
	int32			iDepth;
	int32			x;
	int32			y;

	uiDepths = FindDepths(psProp->uiProp, GetPropTurn(psProp));
	uiOthers = FindDepths(psOther->uiProp, GetPropTurn(psOther));
	psDepths = masDepths.Get(uiDepths);		//Once both are there, as they move when there are more.
	psOthers = masDepths.Get(uiOthers);
	sFine = GetPropFine(psProp);
	sOther = GetPropFine(psOther);
	sPlace = GetFineScreenPlace(sFine);
	sTheirs = GetFineScreenPlace(sOther);
	sPlace.Init(sPlace.x + psDepths->sCorner.x - sTheirs.x - psOthers->sCorner.x, sPlace.y + psDepths->sCorner.y - sTheirs.y - psOthers->sCorner.y);
	iNearer = 0;
	for (y = Greater(0, -sPlace.y); y < Lesser(psDepths->cDepths.GetHeight(), psOthers->cDepths.GetHeight() - sPlace.y); y++)
	{
		for (x = Greater(0, -sPlace.x); x < Lesser(psDepths->cDepths.GetWidth(), psOthers->cDepths.GetWidth() - sPlace.x); x++)
		{
			if ((psDepths->cDepths.Get(x, y) != 0) && (psOthers->cDepths.Get(sPlace.x + x, sPlace.y + y) != 0))
			{
				iDepth = psDepths->cDepths.Get(x, y) - psOthers->cDepths.Get(sPlace.x + x, sPlace.y + y) + (sFine.x + sFine.y - sOther.x - sOther.y) * DEPTH_UNITS;
				iNearer += (iDepth >= DEPTH_UNITS) ? 1 : ((iDepth <= -DEPTH_UNITS) ? -1 : 0);
			}
		}
	}
	return iNearer;
}


//////////////////////////////////////////////////////////////////////////
//
// The first that nothing left is behind, each time, so that they're only moved if they have to be.  If each of those left has
// another behind it, as three round a corner can, the first of them goes next.
//
//////////////////////////////////////////////////////////////////////////
void CPropOrder::Sort(SCityProp* pasProps, size uiProps)
{
	SCityProp	sNext;
	size		uiFirst;
	size		uiNext;
	size		uiOther;
	size		ui;

	for (uiFirst = 0; uiFirst + 1 < uiProps; uiFirst++)
	{
		uiNext = uiFirst;
		for (ui = uiFirst; ui < uiProps; ui++)
		{
			for (uiOther = uiFirst; (uiOther < uiProps) && ((uiOther == ui) || !IsBehind(&pasProps[uiOther], &pasProps[ui])); uiOther++);
			if (uiOther == uiProps)
			{
				uiNext = ui;
				break;
			}
		}
		sNext = pasProps[uiNext];
		for (ui = uiNext; ui > uiFirst; ui--)
		{
			pasProps[ui] = pasProps[ui - 1];
		}
		pasProps[uiFirst] = sNext;
	}
}

