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
#include <math.h>
#include "StandardLib/Objects.h"
#include "AreaMover.h"
#include "AreaMovers.h"
#include "CityUnits.h"


//////////////////////////////////////////////////////////////////////////
//
// The painted people are in szDirectory, which may be NULL.  The vehicles
// are put together from the store's pictures of parked ones.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szDirectory)
{
	mpcStore = pcStore;
	mpcGrid = pcGrid;
	mcPlaces.Init();
	msNorth.Init(0, 0);
	msFound.Init(0, 0);
	miLevels = -1;
	msMoved.Init(0, 0);
	masFound.Init();
	masMoved.Init();
	masLamps.Init();
	masParts.Init();
	mauiPut.Init();
	mcSeen.Init();
	mcPeople.Init(this, szDirectory);
	mcVehicles.Init(this, szDirectory);
	mcWorks.Init(this);
	mcProps.Init(this, szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Kill(void)
{
	mcProps.Kill();
	mcWorks.Kill();
	mcVehicles.Kill();
	mcPeople.Kill();
	mcSeen.Kill();
	mauiPut.Kill();
	masParts.Kill();
	masLamps.Kill();
	masMoved.Kill();
	masFound.Kill();
	mcPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far on the screen it is from a place to one that's sBy from it.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetScreenShift(SInt32Vec3 sPlace, SInt32Vec3 sBy)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	sFrom = GetWalkScreenPlace(sPlace);
	sTo = GetWalkScreenPlace(SInt32Vec3(sPlace.x + sBy.x, sPlace.y + sBy.y, sPlace.z + sBy.z));
	return SInt32Vec2(sTo.x - sFrom.x, sTo.y - sFrom.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How far from where it is something's drawn, fPart of the way there from where it was.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec3 GetPartBack(SInt32Vec3 sBack, float32 fPart)
{
	fPart = 1.0f - fPart;
	return SInt32Vec3((int32)floorf((float32)sBack.x * fPart + 0.5f), (int32)floorf((float32)sBack.y * fPart + 0.5f), (int32)floorf((float32)sBack.z * fPart + 0.5f));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place may be in the area, without working out where.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsNear(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sMiddle;
	int32		iFar;

	sMiddle = pArea->GetMiddle();
	iFar = pArea->GetReach() * PATTERN_SIZE * WALK_UNITS;
	return (abs(sPlace.x - sMiddle.x * PATTERN_SIZE * WALK_UNITS) <= iFar) && (abs(sPlace.y - sMiddle.y * PATTERN_SIZE * WALK_UNITS) <= iFar);
}


//////////////////////////////////////////////////////////////////////////
//
// How many levels the area shows of the column a place is in.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaMovers::GetLevelsAt(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetCellAt(sPlace);
	return pArea->GetLevelsAt(sCell.x, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what a place is on is one of the levels the area shows: a railway's bed or a raised road may not be.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsBelowTop(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetCellAt(sPlace);
	if (pArea->IsUnderGround() && (sPlace.z >= mpcGrid->GetGroundHeight(sCell.x, sCell.y) * WALK_UNITS))
	{
		return false;	//Deep water's shown up to its banks, but not what floats on it.
	}
	return sPlace.z <= (mpcGrid->GetGroundHeight(sCell.x, sCell.y) + pArea->GetLevelsAt(sCell.x, sCell.y) * PATTERN_SIZE) * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell a place is in, or the nearest if it's past the city's edge.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CAreaMovers::GetCellAt(SInt32Vec3 sPlace)
{
	SInt32Vec2	sCell;

	sCell.x = Greater(0, Lesser(sPlace.x / (PATTERN_SIZE * WALK_UNITS), mpcGrid->GetWidth() - 1));
	sCell.y = Greater(0, Lesser(sPlace.y / (PATTERN_SIZE * WALK_UNITS), mpcGrid->GetDepth() - 1));
	return sCell;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps it, by how near its middle is, if any of it is on the area, or not far past its edges, where it is now or where it was.  Nothing
// that's over the ground is there when the area's under it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddMover(Ptr<CCityArea> pArea, SAreaMover* psMover, uint16 uiWho)
{
	size	uiPlace;

	psMover->uiWho = uiWho;
	if (psMover->uiMover != MOVER_NOBODY)
	{
		mcPlaces.Keep(psMover->uiMover, psMover->sPlace);
		psMover->sBack = mcPlaces.GetBack(psMover->uiMover, psMover->sPlace);
	}
	if (pArea->IsUnderGround() && !IsBelowTop(pArea, psMover->sPlace))
	{
		return;
	}
	if (IsOn(pArea, psMover, SInt32Vec2(0, 0), MOVER_PAST) || IsOn(pArea, psMover, GetScreenShift(psMover->sPlace, psMover->sBack), MOVER_PAST))
	{
		for (uiPlace = masFound.NumElements(); (uiPlace > 0) && (masFound.Get(uiPlace - 1)->iDepth > psMover->iDepth); uiPlace--)
		{
		}
		masFound.InsertAt(psMover, uiPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of its picture would be on the area, or iPast pixels past its edges, so many pixels from where it is.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsOn(Ptr<CCityArea> pArea, SAreaMover* psMover, SInt32Vec2 sShift, int32 iPast)
{
	return (psMover->sCorner.x + sShift.x + psMover->pcPicture->GetWidth() > -iPast) && (psMover->sCorner.x + sShift.x < pArea->GetWidth() + iPast) &&
		(psMover->sCorner.y + sShift.y + psMover->pcPicture->GetHeight() > -iPast) && (psMover->sCorner.y + sShift.y < pArea->GetHeight() + iPast);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of one's picture is over the other's and the other is in
// front.  For two that aren't long it's by how near their middles are.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsBehind(SAreaMover* psMover, SAreaMover* psOther)
{
	if ((psMover->sCorner.x >= psOther->sCorner.x + psOther->pcPicture->GetWidth()) || (psOther->sCorner.x >= psMover->sCorner.x + psMover->pcPicture->GetWidth()) ||
		(psMover->sCorner.y >= psOther->sCorner.y + psOther->pcPicture->GetHeight()) || (psOther->sCorner.y >= psMover->sCorner.y + psMover->pcPicture->GetHeight()))
	{
		return false;
	}
	if (!psMover->bLong && !psOther->bLong)
	{
		return psMover->iDepth < psOther->iDepth;
	}
	return CompareMoverBoxes(&psMover->sBox, &psOther->sBox) < 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything that goes with one is behind anything that goes with the other: whoever's on a scooter is seen over the top of it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsAnyBehind(SAreaMover* psMover, SAreaMover* psOther)
{
	SAreaMover*	psPart;
	SAreaMover*	psOtherPart;
	size		uiParts;
	size		uiOthers;
	size		uiPart;
	size		uiOther;

	uiParts = (psMover->uiParts == 0) ? 1 : psMover->uiParts;
	uiOthers = (psOther->uiParts == 0) ? 1 : psOther->uiParts;
	for (uiPart = 0; uiPart < uiParts; uiPart++)
	{
		psPart = (psMover->uiParts == 0) ? psMover : masParts.Get(psMover->uiFirst + uiPart);
		for (uiOther = 0; uiOther < uiOthers; uiOther++)
		{
			psOtherPart = (psOther->uiParts == 0) ? psOther : masParts.Get(psOther->uiFirst + uiOther);
			if (IsBehind(psPart, psOtherPart))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One of them is drawn next, after all that are behind it and
// haven't been.  If several are each behind the next all the way round,
// there's no right order, and whichever was come to first is on top.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::PutInOrder(size uiMoved, float32 fPart)
{
	SAreaMover*	psMover;
	SInt32Vec3	sBy;
	SInt32Vec2	sShift;
	size		ui;

	*mauiPut.Get(uiMoved) = 1;
	for (ui = 0; ui < masMoved.NumElements(); ui++)
	{
		if ((*mauiPut.Get(ui) == 0) && IsAnyBehind(masMoved.Get(ui), masMoved.Get(uiMoved)))
		{
			PutInOrder(ui, fPart);
		}
	}
	psMover = masMoved.Get(uiMoved);
	if (psMover->uiParts == 0)
	{
		mcSeen.Add(psMover);
		return;
	}
	sBy = GetPartBack(psMover->sBack, fPart);
	sShift = GetScreenShift(psMover->sPlace, sBy);
	sShift.Init(sShift.x + msMoved.x, sShift.y + msMoved.y);
	for (ui = 0; ui < psMover->uiParts; ui++)
	{
		Shift(mcSeen.Add(masParts.Get(psMover->uiFirst + ui)), sBy, sShift);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's sBy from where it was found, which is so many pixels on the area.  Whatever it's in goes with it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Shift(SAreaMover* psMover, SInt32Vec3 sBy, SInt32Vec2 sShift)
{
	if (psMover->bHangs)
	{
		psMover->sCorner.Init(psMover->sCorner.x + msMoved.x, psMover->sCorner.y + msMoved.y);
		psMover->iRows += sShift.y - msMoved.y;
		return;
	}
	psMover->sCorner.Init(psMover->sCorner.x + sShift.x, psMover->sCorner.y + sShift.y);
	psMover->sWithin.Init(psMover->sWithin.x + sShift.x, psMover->sWithin.y + sShift.y);
	psMover->iDepth += sBy.x + sBy.y;
	psMover->iSeats += sBy.x + sBy.y;
	psMover->iGlass += sBy.x + sBy.y;
	psMover->sBox.sPlace.Init(psMover->sBox.sPlace.x + sBy.x, psMover->sBox.sPlace.y + sBy.y, psMover->sBox.sPlace.z + sBy.z);
}


//////////////////////////////////////////////////////////////////////////
//
// A vehicle that's near the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddLamps(uint32 uiMover, SInt32Vec3 sPlace, uint8 uiHeading, uint8 uiKind, bool bLit)
{
	SMoverLamps	sLamps;

	sLamps.sPlace = sPlace;
	sLamps.sBack = mcPlaces.GetBack(uiMover, sPlace);
	sLamps.uiHeading = uiHeading;
	sLamps.uiKind = uiKind;
	sLamps.bLit = bLit;
	masLamps.Add(&sLamps);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::LightRoads(Ptr<CCityArea> pArea, float32 fPart)
{
	CHeadlights*	pcHeadlights;
	SMoverLamps*	psLamps;
	SInt32Vec3		sBy;
	size			ui;

	pcHeadlights = pArea->GetGlow()->GetHeadlights();
	pcHeadlights->Clear();
	for (ui = 0; !pArea->IsUnderGround() && (ui < masLamps.NumElements()); ui++)
	{
		psLamps = masLamps.Get(ui);
		sBy = GetPartBack(psLamps->sBack, fPart);
		pcHeadlights->Add(SInt32Vec3(psLamps->sPlace.x + sBy.x, psLamps->sPlace.y + sBy.y, psLamps->sPlace.z + sBy.z), psLamps->uiHeading, psLamps->uiKind, psLamps->bLit);
	}
	pcHeadlights->Find(mpcGrid, pArea->GetPlace(0, 0, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// How many times one was drawn before another that's behind it, the last
// time they were.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::NumWrong(void)
{
	size	uiWrong;
	size	uiFirst;
	size	ui;

	uiWrong = 0;
	for (uiFirst = 0; uiFirst < mcSeen.Num(); uiFirst++)
	{
		for (ui = uiFirst + 1; ui < mcSeen.Num(); ui++)
		{
			uiWrong += IsBehind(mcSeen.Get(ui), mcSeen.Get(uiFirst)) ? 1 : 0;
		}
	}
	return uiWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever and whatever is in the area now, to be drawn with it from the next time.  iTick is what flames, dishes and beacons go by.
// pcAir is as it is at iMilliseconds of the same clock, and blows the flames' smoke.  It may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick, CCityAir* pcAir, int64 iMilliseconds)
{
	mcPlaces.Begin(pcSimulation->GetTicks());
	msNorth = pArea->GetPlace(0, 0, 0);
	msFound.Init(pArea->GetWidth(), pArea->GetHeight());
	miLevels = pArea->GetLevels();
	masFound.ReInit();
	masLamps.ReInit();
	masParts.ReInit();
	mcPeople.Find(pArea, pcSimulation, iTick);
	mcVehicles.FindVehicles(pArea, pcSimulation, iTick);
	mcVehicles.FindParked(pArea, pcSimulation, iTick);
	mcVehicles.FindOpenDoors(pArea, pcSimulation->GetBehaviour()->GetVehicles(), pcSimulation->GetBehaviour()->GetDrives()->GetDoors());
	mcVehicles.FindTrains(pArea, pcSimulation, iTick);
	mcWorks.FindLifts(pArea, pcSimulation);
	mcWorks.FindOutsiders(pArea, pcSimulation);
	mcProps.FindFlames(pArea, pcSimulation, iTick, pcAir, iMilliseconds);
	mcProps.FindTurning(pArea, iTick);
	mcProps.FindSeats(pArea, pcSimulation->GetBehaviour());
	mcProps.FindFilled(pArea, pcSimulation->GetBehaviour());
	mcProps.GetLitter()->Find(pArea, pcSimulation, pcAir, iMilliseconds);
	Blend(pArea, 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::IsFoundFor(Ptr<CCityArea> pArea)
{
	SInt32Vec2	sNorth;

	sNorth = pArea->GetPlace(0, 0, 0);
	return (miLevels == pArea->GetLevels()) && (msFound.x == pArea->GetWidth()) && (msFound.y == pArea->GetHeight()) &&
		(abs(sNorth.x - msNorth.x) <= MOVER_PAST) && (abs(sNorth.y - msNorth.y) <= MOVER_PAST);
}


//////////////////////////////////////////////////////////////////////////
//
// What moves is where it was a tick ago at 0, and where it is at 1.  Its picture is of the last tick all the way, and so is whatever stands still.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::Blend(Ptr<CCityArea> pArea, float32 fPart)
{
	SAreaMover	sMover;
	SInt32Vec3	sBy;
	SInt32Vec2	sNorth;
	SInt32Vec2	sShift;
	size		ui;

	sNorth = pArea->GetPlace(0, 0, 0);
	msMoved.Init(sNorth.x - msNorth.x, sNorth.y - msNorth.y);
	masMoved.ReInit();
	mcSeen.Clear();
	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		sMover = *masFound.Get(ui);
		sBy = GetPartBack(sMover.sBack, fPart);
		sShift = GetScreenShift(sMover.sPlace, sBy);
		sShift.Init(sShift.x + msMoved.x, sShift.y + msMoved.y);
		if (IsOn(pArea, &sMover, sShift, 0))
		{
			Shift(&sMover, sBy, sShift);
			masMoved.Add(&sMover);
		}
	}
	LightRoads(pArea, fPart);
	mauiPut.ReInit();
	mauiPut.AddNum(masMoved.NumElements());
	mauiPut.Zero();
	for (ui = 0; ui < masMoved.NumElements(); ui++)
	{
		if (*mauiPut.Get(ui) == 0)
		{
			PutInOrder(ui, fPart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's riding goes with what they're in.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaMovers::GetBlended(uint16 uiWho, float32 fPart, SInt32Vec3* psDest)
{
	SAreaMover*	psMover;
	SInt32Vec3	sPlace;
	SInt32Vec3	sBy;
	bool		bThem;
	size		ui;
	size		uiPart;

	for (ui = 0; ui < masFound.NumElements(); ui++)
	{
		psMover = masFound.Get(ui);
		bThem = (psMover->uiWho == uiWho);
		sPlace = psMover->sPlace;
		for (uiPart = 0; !bThem && (uiPart < psMover->uiParts); uiPart++)
		{
			bThem = (masParts.Get(psMover->uiFirst + uiPart)->uiWho == uiWho);
			sPlace = masParts.Get(psMover->uiFirst + uiPart)->sPlace;
		}
		if (bThem)
		{
			sBy = GetPartBack(psMover->sBack, fPart);
			psDest->Init(sPlace.x + sBy.x, sPlace.y + sBy.y, sPlace.z + sBy.z);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Of what's drawn in one place, one after another.
//
//////////////////////////////////////////////////////////////////////////
size CAreaMovers::NumParts(void) { return masParts.NumElements(); }
SAreaMover* CAreaMovers::GetPart(size uiPart) { return masParts.Get(uiPart); }
void CAreaMovers::AddPart(SAreaMover* psPart) { masParts.Add(psPart); }


//////////////////////////////////////////////////////////////////////////
//
// Among those from uiFirst on, by how near it is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::PutPart(SAreaMover* psPart, size uiFirst)
{
	size	uiPlace;

	for (uiPlace = masParts.NumElements(); (uiPlace > uiFirst) && (masParts.Get(uiPlace - 1)->iDepth > psPart->iDepth); uiPlace--)
	{
	}
	masParts.InsertAt(psPart, uiPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Every part from its uiFirst on is its.
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::AddWithParts(Ptr<CCityArea> pArea, SAreaMover* psMover)
{
	psMover->uiParts = (uint16)(masParts.NumElements() - psMover->uiFirst);
	AddMover(pArea, psMover);
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityGrid* CAreaMovers::GetGrid(void) { return mpcGrid; }
CPictureStore* CAreaMovers::GetStore(void) { return mpcStore; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaMovers::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) { mcSeen.DrawRows(psRows, pcGlow); }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CSeenMovers* CAreaMovers::GetSeen(void) { return &mcSeen; }
CPeopleMovers* CAreaMovers::GetPeople(void) { return &mcPeople; }
CVehicleMovers* CAreaMovers::GetVehicles(void) { return &mcVehicles; }
CWorkMovers* CAreaMovers::GetWorks(void) { return &mcWorks; }
CPropMovers* CAreaMovers::GetProps(void) { return &mcProps; }


