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
#include "SmokePlumes.h"


#define SMOKE_REACH			36		//Game cells past the area's that a plume may come from and still be seen.
#define ROOM_SMOKE_REACH	4			//The same for what's in a room.
#define SMOKE_ASKS			200		//Milliseconds until a puff asks the air again, but
#define SMOKE_YOUNG			400		//until it's this old
#define SMOKE_YOUNG_ASKS	50		//it asks as often as this.
#define SMOKE_LOOKS			4		//How many places on its way until then are looked at for buildings.
#define SMOKE_LEANS			0.75f	//How far a strong wind puts the top of a flame aside, in metres,
#define SMOKE_LEAN_WIND		2.4f	//about how strong is strong, in metres a second,
#define SMOKE_LEAN_UP		0.3f	//and how much higher than in still air its smoke begins for each metre.
#define SMOKE_NOW			250		//Milliseconds ago that still have the street's air.  Before that there's only the wind.
#define SMOKE_LOST			1000	//Since it was last found, after which it's all worked out again.
#define SMOKE_BEFORE		60000	//Milliseconds before the clock's 0 that puffs are numbered from.
#define SMOKE_RISES_FOR		0.9f	//Seconds that it goes on rising for as it did when it left.
#define SMOKE_CURLS			0.45f	//Metres a second that puffs go each its own way by,
#define SMOKE_CURLS_MORE	0.5f	//and what's added to that in each second until then.
#define SMOKE_SLOW			2.5f	//Seconds that the quickest of the sources' slow surges takes, and
#define SMOKE_SLOW_MORE		4.5f	//what's added for the slowest.
#define SMOKE_QUICK			0.9f	//The same for the quick ones on top of them.
#define SMOKE_QUICK_MORE	0.9f
#define SMOKE_LEAST_THICK	0.05f
#define SMOKE_UNDER_CEILING	0.25f	//Metres below what's overhead that a puff stays.
#define SMOKE_NO_CEILING	10000.0f

#define ROOM_SMOKE_CEILING	(2 * PATTERN_SIZE - 2)	//Fine cells over a room's floor that smoke stays under.
#define ROOM_EXIT_NEAR		0.35f					//Metres from a way out that it's as good as out.
#define ROOM_WINDOW_DRAWS	0.55f					//Metres a second that it goes to an open window by,
#define ROOM_FAN_DRAWS		1.2f					//and to a fan that's on.
#define ROOM_DRAWS_FROM		0.9f					//Seconds until it goes as fast as that.
#define ROOM_SPREADS		0.18f					//Metres a second that it spreads below a ceiling by.
#define ROOM_SMOKE_ASKS		100						//Milliseconds until a puff asks again.


//////////////////////////////////////////////////////////////////////////
//
// It has all of its sources already, and outlives this.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::Init(CSmokeSources* pcSources)
{
	SSmokeNow*	psNow;
	size		ui;

	mpcSources = pcSources;
	mpcGrid = pcSources->GetGrid();
	masPlumes.Init();
	masNow.Init();
	masNow.Resize(pcSources->NumSources());
	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		psNow = masNow.Get(ui);
		psNow->fSmoke = (ui < pcSources->NumInStreet()) ? 1.0f : 0.0f;
		psNow->iOff = INT64_MIN;
		psNow->iOn = -1;
	}
	miShown = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::Kill(void)
{
	masNow.Kill();
	masPlumes.Kill();
	mpcGrid = NULL;
	mpcSources = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where all of them are at that moment over the area as it is now.  The air's moved to that moment first.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::Find(CCityArea* pcArea, CCityAir* pcAir, int64 iMilliseconds)
{
	size	ui;
	int32	iReach;

	if ((miShown < 0) || (iMilliseconds < miShown) || (iMilliseconds - miShown > SMOKE_LOST))
	{
		masPlumes.ReInit();
	}
	miShown = iMilliseconds;
	for (ui = 0; ui < masPlumes.NumElements(); ui++)
	{
		masPlumes.Get(ui)->bWanted = false;
	}
	iReach = (pcArea->GetWidth() / CELL_HALF_WIDTH + pcArea->GetHeight() / CELL_HALF_HEIGHT) / 4;
	for (ui = 0; ui < mpcSources->NumInStreet(); ui++)
	{
		if (IsShown(pcArea, mpcSources->GetSource(ui), iReach + SMOKE_REACH))
		{
			WantPlume(ui)->bWanted = true;
		}
	}
	WantRooms(pcArea, iReach + ROOM_SMOKE_REACH, iMilliseconds);
	for (ui = masPlumes.NumElements(); ui > 0; ui--)
	{
		if (!masPlumes.Get(ui - 1)->bWanted)
		{
			masPlumes.RemoveAt(ui - 1, false);
		}
	}
	for (ui = 0; ui < masPlumes.NumElements(); ui++)
	{
		MovePlume(masPlumes.Get(ui), pcAir, iMilliseconds);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what it comes out of isn't cut off, and it's near enough for some of its smoke to be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CSmokePlumes::IsShown(CCityArea* pcArea, SSmokeSource* psSource, int32 iReach)
{
	SInt32Vec2	sMiddle;

	sMiddle = pcArea->GetMiddle();
	return (abs(psSource->uiX - sMiddle.x) <= iReach) && (abs(psSource->uiY - sMiddle.y) <= iReach) &&
		(psSource->uiLevel < mpcGrid->GetGroundLevel(psSource->uiX, psSource->uiY) + pcArea->GetLevelsAt(psSource->uiX, psSource->uiY));
}


//////////////////////////////////////////////////////////////////////////
//
// The plumes of those near enough to be seen that smoke, or did until so lately that some of it's left.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::WantRooms(CCityArea* pcArea, int32 iReach, int64 iMilliseconds)
{
	SSmokeSource*	psSource;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sBlocks;
	SSmokeNow*		psNow;
	uint32			ui;
	int32			x;
	int32			y;

	sMiddle = pcArea->GetMiddle();
	sBlocks = mpcSources->GetBlocks();
	for (y = Greater(sMiddle.y - iReach, 0) / SMOKE_BLOCK; y <= Lesser((sMiddle.y + iReach) / SMOKE_BLOCK, sBlocks.y - 1); y++)
	{
		for (x = Greater(sMiddle.x - iReach, 0) / SMOKE_BLOCK; x <= Lesser((sMiddle.x + iReach) / SMOKE_BLOCK, sBlocks.x - 1); x++)
		{
			for (ui = mpcSources->GetFirstIn(x, y); ui != SMOKE_SOURCE_NONE; ui = psSource->uiNext)
			{
				psSource = mpcSources->GetSource(ui);
				if (IsShown(pcArea, psSource, iReach))
				{
					SetNow(ui, iMilliseconds);
					psNow = masNow.Get(ui);
					if ((psNow->iOn >= 0) && (iMilliseconds - psNow->iOn <= GetSmokeKind(psSource->uiKind)->iLife))
					{
						WantPlume(ui)->bWanted = true;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen to begin smoking has no smoke from before that, and what stops still has what had left it.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::SetNow(size uiSource, int64 iNow)
{
	SSmokeNow*	psNow;

	psNow = masNow.Get(uiSource);
	psNow->fSmoke = mpcSources->GetNow(mpcSources->GetSource(uiSource));
	if ((psNow->iOff > iNow) || (psNow->iOn > iNow))
	{
		psNow->iOff = INT64_MIN;
		psNow->iOn = -1;
	}
	if (psNow->fSmoke > 0.0f)
	{
		psNow->iOn = iNow;
	}
	else
	{
		psNow->iOff = iNow;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The plume of a source, which has no puffs yet if there wasn't one.
//
//////////////////////////////////////////////////////////////////////////
SSmokePlume* CSmokePlumes::WantPlume(size uiSource)
{
	SSmokePlume*	psPlume;
	size			ui;

	for (ui = 0; ui < masPlumes.NumElements(); ui++)
	{
		if (masPlumes.Get(ui)->uiSource == uiSource)
		{
			return masPlumes.Get(ui);
		}
	}
	psPlume = masPlumes.Add();
	psPlume->uiSource = uiSource;
	psPlume->iNewest = -1;
	return psPlume;
}


//////////////////////////////////////////////////////////////////////////
//
// Those puffs that have left by then are begun, and all that there are go on to that moment.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::MovePlume(SSmokePlume* psPlume, CCityAir* pcAir, int64 iMilliseconds)
{
	SSmokeSource*		psSource;
	const SSmokeKind*	psKind;
	SSmokePuff*			psPuff;
	int64				iBefore;
	int64				iNewest;
	int64				iBorn;
	int64				i;

	psSource = mpcSources->GetSource(psPlume->uiSource);
	psKind = GetSmokeKind(psSource->uiKind);
	iBefore = SMOKE_BEFORE - (int64)(psSource->uiOwn % (uint32)psKind->iEvery);
	iNewest = (iMilliseconds + iBefore) / psKind->iEvery;
	for (i = iNewest - psKind->iLife / psKind->iEvery + 1; i <= iNewest; i++)
	{
		iBorn = i * psKind->iEvery - iBefore;
		psPuff = &psPlume->asPuffs[i % SMOKE_PUFFS];
		if (i > psPlume->iNewest)
		{
			BeginPuff(psPuff, psSource, masNow.Get(psPlume->uiSource), i, iBorn);
		}
		MovePuff(psPuff, psSource, pcAir, iBorn, (int32)(iMilliseconds - iBorn), iMilliseconds);
	}
	psPlume->iNewest = iNewest;
}


//////////////////////////////////////////////////////////////////////////
//
// Its source surges slowly, and quickly on top of that, each in its own time, and no two puffs are the same.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::BeginPuff(SSmokePuff* psPuff, SSmokeSource* psSource, const SSmokeNow* psNow, int64 iNumber, int64 iBorn)
{
	SFloat32Vec3	sFrom;
	float32			fUneven;
	float32			fSurge;
	float64			fSlow;
	float64			fQuick;

	psPuff->uiOwn = MixNumber(psSource->uiOwn + (uint32)iNumber);
	sFrom = psSource->sSpread.GetAt(psPuff->uiOwn);
	psPuff->sPlace.Init(psSource->sPlace.x + sFrom.x, psSource->sPlace.y + sFrom.y, psSource->sPlace.z + sFrom.z);
	psPuff->sSpeed.Init(0.0f, 0.0f, 0.0f);
	psPuff->iAge = 0;
	psPuff->iAsks = 0;

	fUneven = GetSmokeKind(psSource->uiKind)->fUneven;
	fSlow = iBorn * 0.001 / (SMOKE_SLOW + SMOKE_SLOW_MORE * GetSmokePart(psSource->uiOwn, 5)) + GetSmokePart(psSource->uiOwn, 6);
	fQuick = iBorn * 0.001 / (SMOKE_QUICK + SMOKE_QUICK_MORE * GetSmokePart(psSource->uiOwn, 7)) + GetSmokePart(psSource->uiOwn, 8);
	fSurge = (float32)(0.32 * sin(fSlow * 2.0 * 3.14159265) + 0.18 * sin(fQuick * 2.0 * 3.14159265));
	psPuff->fSize = (0.8f + ((psPuff->uiOwn >> 16) & 63) / 150.0f) * (1.0f + fUneven * (0.8f * fSurge + 0.5f * (GetSmokePart(psPuff->uiOwn, 1) - 0.5f)));
	psPuff->fThick = fmaxf(SMOKE_LEAST_THICK, 1.0f + fUneven * (1.5f * fSurge + 0.6f * (GetSmokePart(psPuff->uiOwn, 2) - 0.5f)));
	psPuff->fThick *= (iBorn > psNow->iOff) ? psNow->fSmoke : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Between two of its questions it goes straight on.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::MovePuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iBorn, int32 iAge, int64 iNow)
{
	float32		fSeconds;
	int32		iTo;

	while (psPuff->iAge < iAge)
	{
		if (psPuff->iAge >= psPuff->iAsks)
		{
			if (psPuff->iAge == 0)
			{
				LeanPuff(psPuff, psSource, pcAir, iBorn, iNow);
			}
			AskAir(psPuff, psSource, pcAir, iBorn + psPuff->iAge, iNow);
		}
		iTo = Lesser(iAge, psPuff->iAsks);
		fSeconds = (iTo - psPuff->iAge) * 0.001f;
		psPuff->sPlace.x += psPuff->sSpeed.x * fSeconds;
		psPuff->sPlace.y += psPuff->sSpeed.y * fSeconds;
		psPuff->sPlace.z += psPuff->sSpeed.z * fSeconds;
		psPuff->iAge = iTo;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What comes out of a flame begins where the wind has put the top of it.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::LeanPuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow)
{
	SFloat32Vec2	sAir;
	SInt32Vec3		sFine;
	float32			fStrong;
	float32			fLean;

	if ((GetSmokeKind(psSource->uiKind)->fInFlame <= 0.0f) || (psSource->uiRoom != CITY_NONE))
	{
		return;
	}
	sFine.Init((int32)(psPuff->sPlace.x / FINE_CELL_METRES), (int32)(psPuff->sPlace.y / FINE_CELL_METRES), (int32)(psPuff->sPlace.z / FINE_CELL_METRES));
	sAir = (iNow - iAt <= SMOKE_NOW) ? pcAir->GetAir(sFine, iNow) : pcAir->GetWind(sFine, iAt);
	fStrong = sqrtf(sAir.x * sAir.x + sAir.y * sAir.y);
	if (fStrong > 0.01f)
	{
		fLean = SMOKE_LEANS * tanhf(fStrong / SMOKE_LEAN_WIND) / fStrong;
		psPuff->sPlace.x += sAir.x * fLean;
		psPuff->sPlace.y += sAir.y * fLean;
		psPuff->sPlace.z += fStrong * fLean * SMOKE_LEAN_UP;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How it goes until it asks again.  What would go into a building goes up its wall, and what comes up under one, or under a
// bridge, goes along below it.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::AskAir(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow)
{
	const SSmokeKind*	psKind;
	SFloat32Vec3		sNext;
	SFloat32Vec2		sAir;
	SInt32Vec3			sFine;
	float32				fAge;
	float32				fCurls;
	float32				fSeconds;
	float32				fCeiling;
	int32				i;

	if ((psSource->uiRoom != CITY_NONE) && (psSource->uiExit == RE_None))
	{
		AskRoom(psPuff, psSource);
		return;
	}
	psKind = GetSmokeKind(psSource->uiKind);
	sFine.Init((int32)(psPuff->sPlace.x / FINE_CELL_METRES), (int32)(psPuff->sPlace.y / FINE_CELL_METRES), (int32)(psPuff->sPlace.z / FINE_CELL_METRES));
	sAir = (iNow - iAt <= SMOKE_NOW) ? pcAir->GetAir(sFine, iNow) : pcAir->GetWind(sFine, iAt);
	fAge = psPuff->iAge * 0.001f;
	fCurls = fminf(fAge * SMOKE_CURLS_MORE, SMOKE_CURLS);
	psPuff->sSpeed.x = sAir.x + fCurls * sinf((psPuff->uiOwn & 0xff) * (2.0f * 3.14159f / 256.0f) + fAge * 2.1f);
	psPuff->sSpeed.y = sAir.y + fCurls * sinf(((psPuff->uiOwn >> 8) & 0xff) * (2.0f * 3.14159f / 256.0f) + fAge * 1.7f);
	psPuff->sSpeed.z = (psKind->fDrifts + (psKind->fRises - psKind->fDrifts) * expf(-fAge / SMOKE_RISES_FOR)) * psSource->fRises;
	psPuff->iAsks = psPuff->iAge + ((psPuff->iAge < SMOKE_YOUNG) ? SMOKE_YOUNG_ASKS : SMOKE_ASKS);

	fSeconds = (psPuff->iAsks - psPuff->iAge) * 0.001f;
	fCeiling = GetCeiling(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) - SMOKE_UNDER_CEILING;
	if (psPuff->sPlace.z < fCeiling + SMOKE_UNDER_CEILING)
	{
		//One that the wind has brought in right under it stays where it is.
		psPuff->sSpeed.z = fminf(psPuff->sSpeed.z, fmaxf(0.0f, (fCeiling - psPuff->sPlace.z) / fSeconds));
	}
	for (i = 1; i <= SMOKE_LOOKS; i++)
	{
		sNext.Init(psPuff->sPlace.x + psPuff->sSpeed.x * fSeconds * i / SMOKE_LOOKS, psPuff->sPlace.y + psPuff->sSpeed.y * fSeconds * i / SMOKE_LOOKS, psPuff->sPlace.z);
		if (IsInBuilding(pcAir, sNext))
		{
			psPuff->sSpeed.x = 0.0f;
			psPuff->sSpeed.y = 0.0f;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How high the bottom of what's over the ground there is, in metres, if a building or a bridge is.
//
//////////////////////////////////////////////////////////////////////////
float32 CSmokePlumes::GetCeiling(int32 x, int32 y)
{
	int32	iLevels;
	int32	iLevel;

	if (!mpcGrid->IsInside(x, y))
	{
		return SMOKE_NO_CEILING;
	}
	iLevels = mpcGrid->GetLevels(x, y);
	for (iLevel = mpcGrid->GetGroundLevel(x, y) + 1; iLevel < iLevels; iLevel++)
	{
		if (mpcGrid->GetPattern(x, y, iLevel).uiPattern != PATTERN_AIR)
		{
			return (mpcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE) * FINE_CELL_METRES;
		}
	}
	return SMOKE_NO_CEILING;
}


//////////////////////////////////////////////////////////////////////////
//
// In the street that's only what's over it.
//
//////////////////////////////////////////////////////////////////////////
bool CSmokePlumes::IsInBuilding(CCityAir* pcAir, SFloat32Vec3 sPlace)
{
	int32	x;
	int32	y;

	x = (int32)floorf(sPlace.x / CELL_METRES);
	y = (int32)floorf(sPlace.y / CELL_METRES);
	return mpcGrid->IsInside(x, y) && (sPlace.z < (mpcGrid->GetBase(x, y) + mpcGrid->GetLevels(x, y) * PATTERN_SIZE) * FINE_CELL_METRES) &&
		(!pcAir->GetCityWind()->IsStreet(x, y) || (sPlace.z >= GetCeiling(x, y)));
}


//////////////////////////////////////////////////////////////////////////
//
// AskAir, for what's in a room.  It never goes through a wall.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePlumes::AskRoom(SSmokePuff* psPuff, SSmokeSource* psSource)
{
	const SSmokeKind*	psKind;
	CCityRooms*			pcRooms;
	SFloat32Vec3		sExit;
	SFloat32Vec3		sPart;		//Of the opening, that it goes to.
	SSmokeSpread		sSpread;
	ERoomExit			eExit;
	float32				fAge;
	float32				fTurn;
	float32				fFar;
	float32				fDraws;
	float32				fSeconds;
	float32				fCeiling;
	int32				iStorey;
	int32				x;
	int32				y;

	psKind = GetSmokeKind(psSource->uiKind);
	fAge = psPuff->iAge * 0.001f;
	fSeconds = ROOM_SMOKE_ASKS * 0.001f;
	psPuff->iAsks = psPuff->iAge + ROOM_SMOKE_ASKS;
	fTurn = (psPuff->uiOwn & 0xff) * (2.0f * 3.14159f / 256.0f) + fAge * 1.3f;
	psPuff->sSpeed.x = fminf(fAge, 1.0f) * ROOM_SPREADS * sinf(fTurn);
	psPuff->sSpeed.y = fminf(fAge, 1.0f) * ROOM_SPREADS * cosf(fTurn);
	psPuff->sSpeed.z = (psKind->fDrifts + (psKind->fRises - psKind->fDrifts) * expf(-fAge)) * psSource->fRises;

	eExit = mpcSources->FindExit(psSource->uiRoom, psPuff->sPlace, &sExit, &sSpread);
	if (eExit != RE_None)
	{
		sPart = sSpread.GetAt(psPuff->uiOwn);
		sExit.x += sPart.x - psPuff->sPlace.x;
		sExit.y += sPart.y - psPuff->sPlace.y;
		sExit.z += sPart.z - psPuff->sPlace.z;
		fFar = sqrtf(sExit.x * sExit.x + sExit.y * sExit.y + sExit.z * sExit.z);
		if (fFar < ROOM_EXIT_NEAR)
		{
			psPuff->fThick = 0.0f;
			psPuff->sSpeed.Init(0.0f, 0.0f, 0.0f);
			return;
		}
		fDraws = fminf(fAge / ROOM_DRAWS_FROM, 1.0f);
		psPuff->sSpeed.z *= 1.0f - fDraws * 0.6f;
		fDraws *= ((eExit == RE_Fan) ? ROOM_FAN_DRAWS : ROOM_WINDOW_DRAWS) / fFar;
		psPuff->sSpeed.x += sExit.x * fDraws;
		psPuff->sSpeed.y += sExit.y * fDraws;
		psPuff->sSpeed.z += sExit.z * fDraws;
	}

	pcRooms = mpcSources->GetRooms();
	iStorey = pcRooms->GetRoom(psSource->uiRoom)->uiStorey;
	fCeiling = (mpcGrid->GetStoreyHeight(psSource->uiX, psSource->uiY, iStorey) + ROOM_SMOKE_CEILING) * FINE_CELL_METRES;
	psPuff->sSpeed.z = fminf(psPuff->sSpeed.z, (fCeiling - psPuff->sPlace.z) / fSeconds);

	x = (int32)floorf((psPuff->sPlace.x + psPuff->sSpeed.x * fSeconds) / CELL_METRES);
	y = (int32)floorf((psPuff->sPlace.y + psPuff->sSpeed.y * fSeconds) / CELL_METRES);
	if ((pcRooms->GetCell(x, y, iStorey) == NULL) || (pcRooms->GetCell(x, y, iStorey)->uiRoom != psSource->uiRoom))
	{
		psPuff->sSpeed.x = 0.0f;
		psPuff->sSpeed.y = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSmokePlumes::NumPlumes(void) const { return masPlumes.NumElements(); }
SSmokePlume* CSmokePlumes::GetPlume(size uiPlume) { return masPlumes.Get(uiPlume); }
SSmokeSource* CSmokePlumes::GetSourceOf(SSmokePlume* psPlume) { return mpcSources->GetSource(psPlume->uiSource); }


//////////////////////////////////////////////////////////////////////////
//
// NULL as well if the plume has only just come to be, and has none yet.
//
//////////////////////////////////////////////////////////////////////////
SSmokePuff* CSmokePlumes::GetPuff(SSmokePlume* psPlume, int32 iOlder)
{
	const SSmokeKind*	psKind;

	psKind = GetSmokeKind(GetSourceOf(psPlume)->uiKind);
	return ((iOlder < psKind->iLife / psKind->iEvery) && (iOlder <= psPlume->iNewest)) ? &psPlume->asPuffs[(psPlume->iNewest - iOlder) % SMOKE_PUFFS] : NULL;
}
