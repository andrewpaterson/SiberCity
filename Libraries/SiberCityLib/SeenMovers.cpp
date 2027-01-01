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
#include "StandardLib/Objects.h"
#include "AreaMover.h"
#include "CityBehaviour.h"
#include "PeoplePictures.h"
#include "SeenMovers.h"
#include "CityUnits.h"


#define FLAT_DEPTH		(2 * DEPTH_UNITS)	//The same for what's all as near as the place that it's drawn at: a plume, a dish.
#define MARKED_COLOUR	GetColour(0xf0d890)	//Pale yellow, as the street's lamps are.
#define FOLLOWED_COLOUR	GetColour(0x60d8e8)	//Cyan.
#define MARKED_NEAR		3					//How many pixels from someone still points at them.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::Init(void)
{
	masSeen.Init();
	muiMarked = BEHAVIOUR_NONE;
	muiFollowed = BEHAVIOUR_NONE;
	muiMarkedDriver = BEHAVIOUR_NONE;
	mbOutlined = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::Kill(void)
{
	masSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many people, vehicles and flames were in the area when they were last found,
// those behind something too.
//
//////////////////////////////////////////////////////////////////////////
size CSeenMovers::Num(void) const { return masSeen.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether its picture has anything at one of its pixels.  Whoever's riding is only seen through the holes in what they're in, and not
// where a seat or a pole is nearer than they are.
//
//////////////////////////////////////////////////////////////////////////
bool CSeenMovers::IsDrawnAt(SAreaMover* psMover, int32 x, int32 y)
{
	SInt32Vec2	sWithin;

	if (psMover->pcPicture->Get(x, y) == COLOUR_CLEAR)
	{
		return false;
	}
	if (psMover->pcWithin == NULL)
	{
		return true;
	}
	sWithin.Init(psMover->sCorner.x + x - psMover->sWithin.x, psMover->sCorner.y + y - psMover->sWithin.y);
	if (psMover->bAround && (psMover->pcWithin->Get(sWithin.x, sWithin.y) == COLOUR_CLEAR))
	{
		return true;
	}
	return (psMover->pcWithin->Get(sWithin.x, sWithin.y) != COLOUR_CLEAR) &&
		((psMover->pcSeats == NULL) || (psMover->iDepth + psMover->pcDepths->Get(x, y) >= psMover->iSeats + psMover->pcSeats->Get(sWithin.x, sWithin.y)));
}


//////////////////////////////////////////////////////////////////////////
//
// How near one of its pixels is.
//
//////////////////////////////////////////////////////////////////////////
int32 CSeenMovers::GetDepthAt(SAreaMover* psMover, int32 x, int32 y)
{
	if (psMover->pcGlass != NULL)
	{
		return psMover->iGlass + psMover->pcGlass->Get(psMover->sCorner.x + x - psMover->sWithin.x, psMover->sCorner.y + y - psMover->sWithin.y) - MOVER_DEPTH_MIDDLE + MOVER_DEPTH;
	}
	return psMover->iDepth + ((psMover->pcDepths != NULL) ? psMover->pcDepths->Get(x, y) - MOVER_DEPTH_MIDDLE + MOVER_DEPTH : FLAT_DEPTH);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's drawn at a pixel of the area, with nothing of the city in front of it.
//
//////////////////////////////////////////////////////////////////////////
bool CSeenMovers::IsSeenAt(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sPoint)
{
	int32	x;
	int32	y;

	x = sPoint.x - psMover->sCorner.x;
	y = sPoint.y - psMover->sCorner.y;
	return (sPoint.x >= 0) && (sPoint.y >= 0) && (sPoint.x < pArea->GetWidth()) && (sPoint.y < pArea->GetHeight()) &&
		IsDrawnAt(psMover, x, y) && (pArea->GetDepths()->GetStill(sPoint.x, sPoint.y) <= GetDepthAt(psMover, x, y));
}


//////////////////////////////////////////////////////////////////////////
//
// Whom to outline from the next time they're drawn, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::SetMarked(uint16 uiWho)
{
	muiMarked = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::SetFollowed(uint16 uiWho)
{
	muiFollowed = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// The outsider who's outlined, as whoever's marked is: which vehicle they drive, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::SetMarkedDriver(uint16 uiVehicle)
{
	muiMarkedDriver = uiVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever's marked or followed is outlined at all.  They're still marked or followed.
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::SetOutlined(bool bOutlined) { mbOutlined = bOutlined; }


//////////////////////////////////////////////////////////////////////////
//
// Whether some of a vehicle that was drawn after one is over it at a pixel of the area.
//
//////////////////////////////////////////////////////////////////////////
bool CSeenMovers::IsCovered(Ptr<CCityArea> pArea, size uiSeen, SInt32Vec2 sPoint)
{
	SAreaMover*	psMover;
	size		ui;

	for (ui = uiSeen + 1; ui < masSeen.NumElements(); ui++)
	{
		psMover = masSeen.Get(ui);
		if (psMover->bLong && (psMover->uiWho == BEHAVIOUR_NONE) && (psMover->uiDriver == BEHAVIOUR_NONE) && IsSeenAt(pArea, psMover, sPoint))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of masSeen is the nearest person, or outsider, who was drawn at a pixel of the area or a few pixels from it.  As many as there
// are if nobody was.
//
//////////////////////////////////////////////////////////////////////////
size CSeenMovers::FindSomebodyAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	SAreaMover*	psMover;
	SInt32Vec2	sNear;
	size		ui;
	int32		iFar;

	for (iFar = 0; iFar <= MARKED_NEAR; iFar++)
	{
		for (ui = masSeen.NumElements(); ui > 0; ui--)
		{
			psMover = masSeen.Get(ui - 1);
			if (((psMover->uiWho == BEHAVIOUR_NONE) && (psMover->uiDriver == BEHAVIOUR_NONE)) || psMover->bMark)
			{
				continue;
			}
			for (sNear.y = sPoint.y - iFar; sNear.y <= sPoint.y + iFar; sNear.y++)
			{
				for (sNear.x = sPoint.x - iFar; sNear.x <= sPoint.x + iFar; sNear.x++)
				{
					if (IsSeenAt(pArea, psMover, sNear) && !IsCovered(pArea, ui - 1, sNear))
					{
						return ui - 1;
					}
				}
			}
		}
	}
	return masSeen.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Who was drawn at a pixel of the area the last time, or a few pixels from it: the nearest of them.  Whoever drives is at any of their vehicle that
// nobody's nearer at, as few of them can be seen in it.  BEHAVIOUR_NONE if nobody was, or it's an outsider.
//
//////////////////////////////////////////////////////////////////////////
uint16 CSeenMovers::FindWhoAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	uiSeen;

	uiSeen = FindSomebodyAt(pArea, sPoint);
	if (uiSeen < masSeen.NumElements())
	{
		return masSeen.Get(uiSeen)->uiWho;
	}
	uiSeen = FindDrivenAt(pArea, sPoint);
	return (uiSeen < masSeen.NumElements()) ? masSeen.Get(uiSeen)->uiAtWheel : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for an outsider: which vehicle they drive.
//
//////////////////////////////////////////////////////////////////////////
uint16 CSeenMovers::FindDriverAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	uiSeen;

	uiSeen = FindSomebodyAt(pArea, sPoint);
	if (uiSeen < masSeen.NumElements())
	{
		return masSeen.Get(uiSeen)->uiDriver;
	}
	uiSeen = FindDrivenAt(pArea, sPoint);
	return (uiSeen < masSeen.NumElements()) ? masSeen.Get(uiSeen)->uiDriven : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of masSeen is a vehicle with somebody at its wheel that's seen at a pixel, or as many as there are.
//
//////////////////////////////////////////////////////////////////////////
size CSeenMovers::FindDrivenAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	ui;

	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		if (((masSeen.Get(ui)->uiDriven != BEHAVIOUR_NONE) || (masSeen.Get(ui)->uiAtWheel != BEHAVIOUR_NONE)) && IsSeenAt(pArea, masSeen.Get(ui), sPoint) && !IsCovered(pArea, ui, sPoint))
		{
			return ui;
		}
	}
	return masSeen.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Whose vehicle was drawn at a pixel of the area the last time: the nearest, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CSeenMovers::FindVehicleAt(Ptr<CCityArea> pArea, SInt32Vec2 sPoint)
{
	size	ui;

	for (ui = masSeen.NumElements(); ui > 0; ui--)
	{
		if ((masSeen.Get(ui - 1)->uiVehicle != BEHAVIOUR_NONE) && IsSeenAt(pArea, masSeen.Get(ui - 1), sPoint))
		{
			return masSeen.Get(ui - 1)->uiVehicle;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What someone's outlined in, or COLOUR_CLEAR.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CSeenMovers::GetMark(SAreaMover* psMover)
{
	if (!mbOutlined)
	{
		return COLOUR_CLEAR;
	}
	if (((psMover->uiWho != BEHAVIOUR_NONE) && (psMover->uiWho == muiMarked)) || ((psMover->uiDriver != BEHAVIOUR_NONE) && (psMover->uiDriver == muiMarkedDriver)))
	{
		return MARKED_COLOUR;
	}
	return ((psMover->uiWho != BEHAVIOUR_NONE) && (psMover->uiWho == muiFollowed)) ? FOLLOWED_COLOUR : COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
// What of it's in those rows and isn't behind something, lit where it is.  The outline of whoever's marked or followed is
// seen through everything.
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::DrawMover(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		x;
	int32		y;

	sFrom.Init(Greater(0, -psMover->sCorner.x), Greater(0, psRows->iTop - psMover->sCorner.y));
	sTo.Init(Lesser(psMover->pcPicture->GetWidth(), psRows->iWidth - psMover->sCorner.x), Lesser(psMover->pcPicture->GetHeight(), psRows->iEnd - psMover->sCorner.y));
	if (psMover->iRows > 0)
	{
		sTo.y = Lesser(sTo.y, psMover->iRows);
	}
	if ((psMover->pcWithin != NULL) && !psMover->bAround)
	{
		sFrom.x = Greater(sFrom.x, psMover->sWithin.x - psMover->sCorner.x);
		sFrom.y = Greater(sFrom.y, psMover->sWithin.y - psMover->sCorner.y);
		sTo.x = Lesser(sTo.x, psMover->sWithin.x + psMover->pcWithin->GetWidth() - psMover->sCorner.x);
		sTo.y = Lesser(sTo.y, psMover->sWithin.y + psMover->pcWithin->GetHeight() - psMover->sCorner.y);
	}
	for (y = sFrom.y; y < sTo.y; y++)
	{
		for (x = sFrom.x; x < sTo.x; x += GLOW_PIXELS)
		{
			DrawPixels(psRows, pcGlow, psMover, x, y, Lesser(GLOW_PIXELS, sTo.x - x));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So many of a row of its picture's.  How near they are is kept apart, as whatever's drawn after it is in front of it whichever's depth is more.
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::DrawPixels(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaMover* psMover, int32 x, int32 y, int32 iPixels)
{
	ARGB32		asColours[GLOW_PIXELS];
	int32		aiDepths[GLOW_PIXELS];		//Of those that are lit, and -1.
	uint32*		puiColour;
	int32*		piDepth;
	int32*		piMoved;
	ARGB32		sMark;
	bool		bMark;
	bool		bLit;
	int32		iDepth;
	int32		i;

	sMark = GetMark(psMover);
	puiColour = psRows->puiColours + (size)(psMover->sCorner.y + y) * psRows->iWidth + (psMover->sCorner.x + x);
	piDepth = psRows->piDepths + (size)(psMover->sCorner.y + y) * psRows->iWidth + (psMover->sCorner.x + x);
	piMoved = psRows->piMoved + (size)(psMover->sCorner.y + y) * psRows->iWidth + (psMover->sCorner.x + x);
	bLit = false;
	for (i = 0; i < iPixels; i++)
	{
		asColours[i] = psMover->pcPicture->Get(x + i, y);
		aiDepths[i] = -1;
		if (asColours[i] == COLOUR_CLEAR)
		{
			continue;
		}
		bMark = (sMark != COLOUR_CLEAR) && (asColours[i] == PERSON_OUTLINE_COLOUR);
		iDepth = GetDepthAt(psMover, x + i, y);
		if ((!bMark && (psMover->bMark || (piDepth[i] > iDepth))) || !IsDrawnAt(psMover, x + i, y))
		{
			asColours[i] = COLOUR_CLEAR;
		}
		else if (bMark)
		{
			asColours[i] = sMark;
			piMoved[i] = Greater(iDepth, Greater(piDepth[i], piMoved[i]));
		}
		else if (Get8BitAlphaColour(asColours[i]) == 255)
		{
			aiDepths[i] = iDepth;
			piMoved[i] = iDepth;
			bLit = true;
		}
	}
	if (bLit)
	{
		pcGlow->LightPixels(asColours, aiDepths, psMover->sCorner.x + x, psMover->sCorner.y + y, iPixels);
	}
	for (i = 0; i < iPixels; i++)
	{
		if (asColours[i] != COLOUR_CLEAR)
		{
			puiColour[i] = MixColour(GetOrderedColour(asColours[i], psRows->bBlueFirst), puiColour[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of them that were found, on those rows, and then how near they are is what those pixels' depths are.
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	ui;

	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		DrawMover(psRows, pcGlow, masSeen.Get(ui));
	}
	psRows->Settle();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSeenMovers::Clear(void)
{
	masSeen.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// In front of all that's there already.  Where it's kept, until the next is added.
//
//////////////////////////////////////////////////////////////////////////
SAreaMover* CSeenMovers::Add(SAreaMover* psMover)
{
	masSeen.Add(psMover);
	return masSeen.Get(masSeen.NumElements() - 1);
}
SAreaMover* CSeenMovers::Get(size uiSeen) { return masSeen.Get(uiSeen); }

