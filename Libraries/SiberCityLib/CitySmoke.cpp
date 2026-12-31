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
#include <math.h>
#include <string.h>
#include "AreaChanges.h"
#include "CityFires.h"
#include "CityNumbers.h"
#include "CitySmoke.h"
#include "PropPictures.h"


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
#define SMOKE_ROOFS_ONE_IN	3		//How many of the vents on roofs steam.
#define SMOKE_UNDER_CEILING	0.25f	//Metres below what's overhead that a puff stays.
#define SMOKE_NO_CEILING	10000.0f

#define SMOKE_CLOSE			0.55f	//Of how wide a puff is, that it's to the next or there's some put between them.
#define SMOKE_MOST_BETWEEN	6
#define SMOKE_FLAT			0.85f	//How high one is for its width.
#define SMOKE_FULL			700.0f	//What a kind's thickness is times, in the middle of a puff.
#define SMOKE_DEPTH			(2 * DEPTH_UNITS)

#define SMOKE_FLAME_LOW		5.0f	//Cells from the bottom of a flame's air that its smoke isn't all there in,
#define SMOKE_FLAME_SIDE	8.0f	//from its sides,
#define SMOKE_FLAME_HIGH	13.0f	//and from its top.

#define SMOKE_STEAM_TONE	170
#define SMOKE_BLACK			GetColour(0x0b0a0d)
#define SMOKE_STEAM			GetColour(0x9eb2b0)
#define SMOKE_WHITE			GetColour(0xdee2e4)


static const SSmokeKind	gasSmokeKinds[SO_Max] =
{
	{4500,	80,		0.16f,	0.24f,	1.7f,	0.5f,	0.55f,	0.8f,	0.0f,	0.3f,	1.6f,	1.0f,	SMOKE_STEAM_TONE,	0,	0.0f},
	{9600,	100,	0.22f,	0.22f,	2.2f,	0.6f,	0.8f,	0.8f,	0.0f,	1.0f,	1.0f,	0.0f,	SMOKE_TONES - 1,	0,	0.0f},
	{7000,	100,	0.36f,	0.2f,	1.2f,	0.5f,	1.7f,	2.1f,	0.35f,	0.6f,	1.3f,	0.6f,	84,	24,	1.0f},
	{7500,	90,		0.3f,	0.2f,	1.8f,	0.65f,	3.0f,	2.0f,	0.35f,	0.6f,	1.3f,	0.7f,	4,	36,	1.9f},
	{3200,	100,	0.14f,	0.1f,	1.1f,	0.35f,	0.9f,	1.5f,	0.35f,	0.8f,	1.2f,	0.6f,	100,	24,	0.25f},
	{2400,	120,	0.09f,	0.1f,	0.9f,	0.3f,	0.5f,	1.3f,	0.0f,	0.7f,	1.1f,	0.9f,	150,	18,	0.0f},
	{3600,	50,		0.15f,	0.13f,	0.6f,	0.5f,	0.7f,	1.3f,	0.0f,	0.8f,	1.2f,	0.7f,	118,	24,	0.0f},
};

static const int32	gaiSmokeFrom[] = {70, 190, 380, 640};	//How thick it is from where it's next as thick as this,
static const uint32	gauiSmokeThick[] = {45, 90, 135, 178};	//of 256.

#define SMOKE_THICKNESSES	((int32)(sizeof(gaiSmokeFrom) / sizeof(gaiSmokeFrom[0])))


const SSmokeKind* GetSmokeKind(uint8 uiKind) { return &gasSmokeKinds[uiKind]; }
float32 GetSmokePart(uint32 uiOwn, uint32 uiWhich) { return (MixNumber(uiOwn + uiWhich * 0x9e3779b9) & 0xffff) / 65535.0f; }	//From 0 to 1, and always the same.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::Init(CCityGrid* pcGrid, bool bBlack)
{
	int32	x;
	int32	y;

	mpcGrid = pcGrid;
	mpcUnder = NULL;
	mpcPeople = NULL;
	mbBlack = bBlack;
	masSources.Init();
	mauiFirst.Init();
	masPlumes.Init();
	masDiscs.Init();
	masFlames.Init();
	maiThick.Init();
	maiTone.Init();
	memset(mauiColours, 0, sizeof(mauiColours));
	miShown = -1;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			FindSources(x, y);
		}
	}
	muiStreet = masSources.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::Kill(void)
{
	maiTone.Kill();
	maiThick.Kill();
	masFlames.Kill();
	masDiscs.Kill();
	masPlumes.Kill();
	mauiFirst.Kill();
	masSources.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The street's vents, some of the roofs', and the uppermost piece of each chimney.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::FindSources(int32 x, int32 y)
{
	SSmokeSource		sSource;
	SCityProp*			psProps;
	const SPropShape*	psShape;
	SInt32Vec3			sPlace;
	SInt32Vec3			sTop;
	size				uiProps;
	size				ui;
	size				uiOver;
	ESmokeKind			eKind;
	bool				bUnder;

	uiProps = mpcGrid->GetProps(x, y, &psProps);
	for (ui = 0; ui < uiProps; ui++)
	{
		sSource.uiOwn = GetOwnNumber((uint16)x, (uint16)y, psProps[ui].uiLevel);
		eKind = FindKind(x, y, &psProps[ui], sSource.uiOwn);
		if (eKind == SO_Max)
		{
			continue;
		}
		psShape = mpcGrid->GetPropTable()->Get(psProps[ui].uiProp);
		sPlace = mpcGrid->GetPropPlace(x, y, &psProps[ui]);
		sTop = GetTop(psShape, psProps[ui].uiPlace >> PROP_TURN_SHIFT);
		bUnder = false;
		for (uiOver = 0; (eKind == SO_White) && (uiOver < uiProps); uiOver++)
		{
			bUnder |= (psProps[uiOver].uiProp == PR_Chimney) && (mpcGrid->GetPropPlace(x, y, &psProps[uiOver]).z >= sPlace.z + psShape->iHeight);
		}
		if (!bUnder)
		{
			sSource.sPlace.Init((sPlace.x + sTop.x) * FINE_CELL_METRES, (sPlace.y + sTop.y) * FINE_CELL_METRES, (sPlace.z + sTop.z) * FINE_CELL_METRES);
			sSource.sPlace.z += gasSmokeKinds[eKind].fOver;
			sSource.sSpread.Init();
			sSource.uiX = (uint16)x;
			sSource.uiY = (uint16)y;
			sSource.uiLevel = psProps[ui].uiLevel;
			sSource.uiKind = (uint8)eKind;
			sSource.uiPad = 0;
			sSource.uiFire = GetFireNumber(mpcGrid, x, y, &psProps[ui]);
			sSource.uiRoom = CITY_NONE;
			sSource.uiExit = RE_None;
			sSource.uiWhich = 0;
			sSource.fNow = 1.0f;
			sSource.iOff = INT64_MIN;
			sSource.iOn = -1;
			sSource.uiNext = SMOKE_SOURCE_NONE;
			SetSourceApart(&sSource);
			masSources.Add(&sSource);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// SO_Max if nothing comes out of it.
//
//////////////////////////////////////////////////////////////////////////
ESmokeKind CCitySmoke::FindKind(int32 x, int32 y, const SCityProp* psProp, uint32 uiOwn)
{
	switch (psProp->uiProp)
	{
	case PR_SteamVent:
		return SO_Steam;

	case PR_RoofVent:
		return (uiOwn % SMOKE_ROOFS_ONE_IN == 0) ? SO_Steam : SO_Max;

	case PR_Chimney:
		return SO_White;

	case PR_OilDrum:
		switch (GetFire(mpcGrid, x, y, psProp))
		{
		case CF_Wood:
			return SO_Wood;

		case CF_Oil:
			return mbBlack ? SO_Oil : SO_Wood;

		default:
			return SO_Max;
		}

	default:
		return SO_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's its own of how it steams or smokes.  Each part of that goes its own way, so that a small one may be tall, and a large one
// thin.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::SetSourceApart(SSmokeSource* psSource)
{
	const SSmokeKind*	psKind;
	float32				fLarge;

	psKind = &gasSmokeKinds[psSource->uiKind];
	fLarge = GetSmokePart(psSource->uiOwn, 1);
	fLarge = fLarge * fLarge * fLarge;
	psSource->fSize = psKind->fSmallest + (psKind->fLargest - psKind->fSmallest) * fLarge;
	psSource->fRises = 1.0f + psKind->fUneven * (0.6f * GetSmokePart(psSource->uiOwn, 2) - 0.45f + 0.3f * fLarge);
	psSource->fThick = 1.0f + psKind->fUneven * (0.7f * GetSmokePart(psSource->uiOwn, 3) - 0.35f);
	psSource->fLasts = 1.0f - psKind->fUneven * 0.6f * (1.0f - fLarge) * GetSmokePart(psSource->uiOwn, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Where all of it is at that moment over the area as it is now.  The air's moved to that moment first.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::Find(CCityArea* pcArea, CCityAir* pcAir, int64 iMilliseconds, CAreaOver* pcUnder, CLiveFlames* pcFlames)
{
	SSmokeSource*		psSource;
	const SSmokeKind*	psKind;
	SSmokeFlame			sFlame;
	SInt32Vec2			sNorth;
	size				uiPixels;
	size				ui;
	int32				iReach;

	mpcUnder = pcUnder;
	uiPixels = (size)pcArea->GetWidth() * pcArea->GetHeight();
	if (maiThick.NumElements() != uiPixels)
	{
		maiThick.Resize(uiPixels);
		maiTone.Resize(uiPixels);
		maiThick.Zero();
		maiTone.Zero();
	}
	if ((miShown < 0) || (iMilliseconds < miShown) || (iMilliseconds - miShown > SMOKE_LOST))
	{
		masPlumes.ReInit();
	}
	miShown = iMilliseconds;
	MakeColours(pcArea->GetDrawer()->IsBlueFirst());

	for (ui = 0; ui < masPlumes.NumElements(); ui++)
	{
		masPlumes.Get(ui)->bWanted = false;
	}
	iReach = (pcArea->GetWidth() / CELL_HALF_WIDTH + pcArea->GetHeight() / CELL_HALF_HEIGHT) / 4 + SMOKE_REACH;
	for (ui = 0; ui < muiStreet; ui++)
	{
		if (IsShown(pcArea, masSources.Get(ui), iReach))
		{
			WantPlume(ui)->bWanted = true;
		}
	}
	if (mpcPeople != NULL)
	{
		WantRooms(pcArea, iReach - SMOKE_REACH + ROOM_SMOKE_REACH, iMilliseconds);
	}
	for (ui = masPlumes.NumElements(); ui > 0; ui--)
	{
		if (!masPlumes.Get(ui - 1)->bWanted)
		{
			masPlumes.RemoveAt(ui - 1, false);
		}
	}

	sNorth = pcArea->GetPlace(0, 0, 0);
	masDiscs.ReInit();
	masFlames.ReInit();
	for (ui = 0; ui < masPlumes.NumElements(); ui++)
	{
		MovePlume(masPlumes.Get(ui), pcAir, iMilliseconds);
		psSource = masSources.Get(masPlumes.Get(ui)->uiSource);
		psKind = &gasSmokeKinds[psSource->uiKind];
		sFlame.psSeen = ((psKind->fInFlame > 0.0f) && (pcFlames != NULL)) ? pcFlames->FindSeen(psSource->uiFire) : NULL;
		if (sFlame.psSeen != NULL)
		{
			sFlame.fThick = psKind->fInFlame;
			sFlame.iTone = psKind->iTone + psKind->iTonesApart / 2;
			masFlames.Add(&sFlame);
		}
		AddDiscs(masPlumes.Get(ui), sNorth, sFlame.psSeen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what it comes out of isn't cut off, and it's near enough for some of its smoke to be seen.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySmoke::IsShown(CCityArea* pcArea, SSmokeSource* psSource, int32 iReach)
{
	SInt32Vec2	sMiddle;

	sMiddle = pcArea->GetMiddle();
	return (abs(psSource->uiX - sMiddle.x) <= iReach) && (abs(psSource->uiY - sMiddle.y) <= iReach) &&
		(psSource->uiLevel < mpcGrid->GetGroundLevel(psSource->uiX, psSource->uiY) + pcArea->GetLevelsAt(psSource->uiX, psSource->uiY));
}


//////////////////////////////////////////////////////////////////////////
//
// The plume of a source, which has no puffs yet if there wasn't one.
//
//////////////////////////////////////////////////////////////////////////
SSmokePlume* CCitySmoke::WantPlume(size uiSource)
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
void CCitySmoke::MovePlume(SSmokePlume* psPlume, CCityAir* pcAir, int64 iMilliseconds)
{
	SSmokeSource*		psSource;
	const SSmokeKind*	psKind;
	SSmokePuff*			psPuff;
	int64				iBefore;
	int64				iNewest;
	int64				iBorn;
	int64				i;

	psSource = masSources.Get(psPlume->uiSource);
	psKind = &gasSmokeKinds[psSource->uiKind];
	iBefore = SMOKE_BEFORE - (int64)(psSource->uiOwn % (uint32)psKind->iEvery);
	iNewest = (iMilliseconds + iBefore) / psKind->iEvery;
	for (i = iNewest - psKind->iLife / psKind->iEvery + 1; i <= iNewest; i++)
	{
		iBorn = i * psKind->iEvery - iBefore;
		psPuff = &psPlume->asPuffs[i % SMOKE_PUFFS];
		if (i > psPlume->iNewest)
		{
			BeginPuff(psPuff, psSource, i, iBorn);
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
void CCitySmoke::BeginPuff(SSmokePuff* psPuff, SSmokeSource* psSource, int64 iNumber, int64 iBorn)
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

	fUneven = gasSmokeKinds[psSource->uiKind].fUneven;
	fSlow = iBorn * 0.001 / (SMOKE_SLOW + SMOKE_SLOW_MORE * GetSmokePart(psSource->uiOwn, 5)) + GetSmokePart(psSource->uiOwn, 6);
	fQuick = iBorn * 0.001 / (SMOKE_QUICK + SMOKE_QUICK_MORE * GetSmokePart(psSource->uiOwn, 7)) + GetSmokePart(psSource->uiOwn, 8);
	fSurge = (float32)(0.32 * sin(fSlow * 2.0 * 3.14159265) + 0.18 * sin(fQuick * 2.0 * 3.14159265));
	psPuff->fSize = (0.8f + ((psPuff->uiOwn >> 16) & 63) / 150.0f) * (1.0f + fUneven * (0.8f * fSurge + 0.5f * (GetSmokePart(psPuff->uiOwn, 1) - 0.5f)));
	psPuff->fThick = fmaxf(SMOKE_LEAST_THICK, 1.0f + fUneven * (1.5f * fSurge + 0.6f * (GetSmokePart(psPuff->uiOwn, 2) - 0.5f)));
	psPuff->fThick *= (iBorn > psSource->iOff) ? psSource->fNow : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Between two of its questions it goes straight on.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::MovePuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iBorn, int32 iAge, int64 iNow)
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
void CCitySmoke::LeanPuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow)
{
	SFloat32Vec2	sAir;
	SInt32Vec3		sFine;
	float32			fStrong;
	float32			fLean;

	if ((gasSmokeKinds[psSource->uiKind].fInFlame <= 0.0f) || (psSource->uiRoom != CITY_NONE))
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
void CCitySmoke::AskAir(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow)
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
	psKind = &gasSmokeKinds[psSource->uiKind];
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
	if (psPuff->sPlace.z <= fCeiling)
	{
		psPuff->sSpeed.z = fminf(psPuff->sSpeed.z, (fCeiling - psPuff->sPlace.z) / fSeconds);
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
float32 CCitySmoke::GetCeiling(int32 x, int32 y)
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
bool CCitySmoke::IsInBuilding(CCityAir* pcAir, SFloat32Vec3 sPlace)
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
// How much of the smoke at a place in a flame's air is that air's own: the rest is puffs'.  From 0 at its edges to 1 well inside them.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetFlamePart(float32 x, float32 y)
{
	float32	fAside;
	float32	fUp;

	fAside = fminf(x, FLAME_FIELD_WIDTH - x) / SMOKE_FLAME_SIDE;
	fUp = fminf(y / SMOKE_FLAME_LOW, (FLAME_FIELD_HEIGHT - y) / SMOKE_FLAME_HIGH);
	fAside = fminf(fmaxf(fAside, 0.0f), 1.0f);
	fUp = fminf(fmaxf(fUp, 0.0f), 1.0f);
	return fAside * fAside * (3.0f - 2.0f * fAside) * fUp * fUp * (3.0f - 2.0f * fUp);
}


//////////////////////////////////////////////////////////////////////////
//
// Its puffs, and some between those that are far from each other, or a strong wind would make beads of them.  Those that leave anywhere in an opening aren't
// in a line.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddDiscs(SSmokePlume* psPlume, SInt32Vec2 sNorth, SFlameSeen* psFlame)
{
	SSmokeSource*		psSource;
	const SSmokeKind*	psKind;
	SSmokePuff*			psPuff;
	SFloat32Vec3		sNext;
	SFloat32Vec3		sPlace;
	float32				fNextAge;
	float32				fNextSize;
	float32				fNextThick;
	float32				fAge;
	float32				fFar;
	float32				fWide;
	float32				fPart;
	float32				fEach;
	int32				iOlder;
	int32				iParts;
	int32				iTone;
	int32				i;

	psSource = masSources.Get(psPlume->uiSource);
	psKind = &gasSmokeKinds[psSource->uiKind];
	sNext = psSource->sPlace;
	fNextAge = 0.0f;
	fNextSize = 1.0f;
	fNextThick = 1.0f;
	for (iOlder = 0; (psPuff = GetPuff(psPlume, iOlder)) != NULL; iOlder++)
	{
		fAge = psPuff->iAge * 0.001f;
		fWide = (psKind->fNarrow + psKind->fWidens * fAge) * psSource->fSize * psPuff->fSize;
		fNextSize = (iOlder == 0) ? psPuff->fSize : fNextSize;
		fNextThick = (iOlder == 0) ? psPuff->fThick : fNextThick;
		fFar = sqrtf((sNext.x - psPuff->sPlace.x) * (sNext.x - psPuff->sPlace.x) + (sNext.y - psPuff->sPlace.y) * (sNext.y - psPuff->sPlace.y) + (sNext.z - psPuff->sPlace.z) * (sNext.z - psPuff->sPlace.z));
		iParts = (psSource->uiExit != RE_None) ? 1 : Greater(1, Lesser(SMOKE_MOST_BETWEEN, (int32)ceilf(fFar / (fWide * SMOKE_CLOSE))));
		iTone = psKind->iTone + (int32)(psKind->iTonesApart * GetSmokePart(psPuff->uiOwn, 3));
		fEach = (iParts > 1) ? 1.25f / iParts + 0.25f : 1.0f;
		for (i = 0; i < iParts; i++)
		{
			fPart = (float32)i / iParts;
			sPlace.Init(psPuff->sPlace.x + (sNext.x - psPuff->sPlace.x) * fPart, psPuff->sPlace.y + (sNext.y - psPuff->sPlace.y) * fPart, psPuff->sPlace.z + (sNext.z - psPuff->sPlace.z) * fPart);
			AddDisc(psSource, sPlace, fAge + (fNextAge - fAge) * fPart, psPuff->fSize + (fNextSize - psPuff->fSize) * fPart, fEach * (psPuff->fThick + (fNextThick - psPuff->fThick) * fPart), iTone, sNorth, psFlame);
		}
		sNext = psPuff->sPlace;
		fNextAge = fAge;
		fNextSize = psPuff->fSize;
		fNextThick = psPuff->fThick;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// fSize and fThick are of its source's.  psFlame is what it comes out of, if that has smoke of its own, and NULL otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddDisc(SSmokeSource* psSource, SFloat32Vec3 sPlace, float32 fAge, float32 fSize, float32 fThick, int32 iTone, SInt32Vec2 sNorth, SFlameSeen* psFlame)
{
	const SSmokeKind*	psKind;
	SSmokeDisc			sDisc;
	float32				fWide;
	float32				fFine;		//Fine cells in a metre.
	float32				fLife;

	psKind = &gasSmokeKinds[psSource->uiKind];
	fFine = 1.0f / FINE_CELL_METRES;
	fLife = psKind->iLife * 0.001f * psSource->fLasts;
	if ((fAge >= fLife) || (fThick <= 0.0f))
	{
		return;
	}
	fWide = psKind->fNarrow + psKind->fWidens * fAge;
	sDisc.x = sNorth.x + (sPlace.x - sPlace.y) * fFine * CELL_HALF_WIDTH / PATTERN_SIZE;
	sDisc.y = sNorth.y + (sPlace.x + sPlace.y) * fFine * CELL_HALF_HEIGHT / PATTERN_SIZE - sPlace.z * fFine * FINE_HEIGHT;
	sDisc.fWide = fWide * psSource->fSize * fSize * fFine * CELL_HALF_WIDTH / PATTERN_SIZE * 1.1f;
	sDisc.fThick = fThick * psSource->fThick * psKind->fThick * SMOKE_FULL * powf(psKind->fNarrow / fWide, psKind->fThins) * fminf(1.0f, (fLife - fAge) / (fLife * 0.5f));
	sDisc.iDepth = (int32)((sPlace.x + sPlace.y) * fFine * DEPTH_UNITS) + SMOKE_DEPTH;
	sDisc.iTone = iTone;
	if (psFlame != NULL)
	{
		sDisc.fThick *= 1.0f - GetFlamePart(sDisc.x - psFlame->sCorner.x, psFlame->sCorner.y + FLAME_FIELD_HEIGHT - sDisc.y);
		if (sDisc.fThick < 1.0f)
		{
			return;
		}
	}
	masDiscs.Add(&sDisc);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::MakeColours(bool bBlueFirst)
{
	ARGB32	sFrom;
	ARGB32	sTo;
	int32	iFrom;
	int32	iAcross;
	int32	i;

	for (i = 0; i < SMOKE_TONES; i++)
	{
		sFrom = (i < SMOKE_STEAM_TONE) ? SMOKE_BLACK : SMOKE_STEAM;
		sTo = (i < SMOKE_STEAM_TONE) ? SMOKE_STEAM : SMOKE_WHITE;
		iFrom = (i < SMOKE_STEAM_TONE) ? 0 : SMOKE_STEAM_TONE;
		iAcross = (i < SMOKE_STEAM_TONE) ? SMOKE_STEAM_TONE : SMOKE_TONES - 1 - SMOKE_STEAM_TONE;
		mauiColours[i] = GetOrderedColour(MixColour((sTo & 0xffffff) | ((uint32)((i - iFrom) * 255 / iAcross) << 24), sFrom), bBlueFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	SSmokeDisc*		psDisc;
	size			ui;
	int32			iTop;
	int32			iEnd;
	int32			iFirst;		//Of the rows that have any,
	int32			iPast;		//and past the last.
	int32			y;

	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	iFirst = psRows->iEnd;
	iPast = psRows->iTop;
	for (ui = 0; ui < masDiscs.NumElements(); ui++)
	{
		psDisc = masDiscs.Get(ui);
		if ((psDisc->x + psDisc->fWide < 0.0f) || (psDisc->x - psDisc->fWide >= psRows->iWidth))
		{
			continue;
		}
		iTop = Greater(psRows->iTop, (int32)ceilf(psDisc->y - psDisc->fWide * SMOKE_FLAT));
		iEnd = Lesser(psRows->iEnd, (int32)floorf(psDisc->y + psDisc->fWide * SMOKE_FLAT) + 1);
		if (iTop < iEnd)
		{
			AddUp(psRows, psDisc, iTop, iEnd);
			iFirst = Lesser(iFirst, iTop);
			iPast = Greater(iPast, iEnd);
		}
	}
	for (ui = 0; ui < masFlames.NumElements(); ui++)
	{
		iTop = Greater(psRows->iTop, masFlames.Get(ui)->psSeen->sCorner.y);
		iEnd = Lesser(psRows->iEnd, masFlames.Get(ui)->psSeen->sCorner.y + FLAME_FIELD_HEIGHT);
		if (iTop < iEnd)
		{
			AddFlame(psRows, masFlames.Get(ui), iTop, iEnd);
			iFirst = Lesser(iFirst, iTop);
			iPast = Greater(iPast, iEnd);
		}
	}
	for (y = iFirst; y < iPast; y++)
	{
		MixRow(psRows, y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those rows of it, thickest in its middle, where nothing's nearer.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddUp(const SAreaRows* psRows, SSmokeDisc* psDisc, int32 iTop, int32 iEnd)
{
	const int32*	piDepth;
	int32*			piThick;
	int32*			piTone;
	float32			fDown;
	float32			fRoom;
	float32			fHalf;
	float32			fEach;
	int32			iFrom;
	int32			iTo;
	int32			iAdd;
	int32			x;
	int32			y;

	fEach = 1.0f / (psDisc->fWide * psDisc->fWide);
	for (y = iTop; y < iEnd; y++)
	{
		fDown = (y - psDisc->y) / (psDisc->fWide * SMOKE_FLAT);
		fRoom = 1.0f - fDown * fDown;
		if (fRoom <= 0.0f)
		{
			continue;
		}
		fHalf = sqrtf(fRoom) * psDisc->fWide;
		iFrom = Greater(0, (int32)ceilf(psDisc->x - fHalf));
		iTo = Lesser(psRows->iWidth, (int32)floorf(psDisc->x + fHalf) + 1);
		piDepth = psRows->piDepths + (size)y * psRows->iWidth;
		piThick = maiThick.GetData() + (size)y * psRows->iWidth;
		piTone = maiTone.GetData() + (size)y * psRows->iWidth;
		for (x = iFrom; x < iTo; x++)
		{
			iAdd = (int32)(psDisc->fThick * (fRoom - (x - psDisc->x) * (x - psDisc->x) * fEach));
			iAdd = (piDepth[x] <= psDisc->iDepth) ? iAdd : 0;
			piThick[x] += iAdd;
			piTone[x] += iAdd * psDisc->iTone;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those rows of what's in a flame's air.  It's round the flame, and never over it.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddFlame(const SAreaRows* psRows, SSmokeFlame* psFlame, int32 iTop, int32 iEnd)
{
	SLiveFlame*		psLive;
	const int32*	piDepth;
	int32*			piThick;
	int32*			piTone;
	SInt32Vec2		sCorner;
	SInt32Vec2		sPicture;
	int32			iAdd;
	int32			iUp;
	int32			x;
	int32			y;

	psLive = psFlame->psSeen->psFlame;
	sCorner = psFlame->psSeen->sCorner;
	sPicture = psFlame->psSeen->sPicture;
	for (y = iTop; y < iEnd; y++)
	{
		iUp = FLAME_FIELD_HEIGHT - 1 - (y - sCorner.y);
		piDepth = psRows->piDepths + (size)y * psRows->iWidth;
		piThick = maiThick.GetData() + (size)y * psRows->iWidth;
		piTone = maiTone.GetData() + (size)y * psRows->iWidth;
		for (x = Greater(0, sCorner.x); x < Lesser(psRows->iWidth, sCorner.x + FLAME_FIELD_WIDTH); x++)
		{
			if ((piDepth[x] <= psFlame->psSeen->iDepth + SMOKE_DEPTH) && (psLive->cPicture.Get(x - sPicture.x, y - sPicture.y) == COLOUR_CLEAR))
			{
				iAdd = (int32)(psFlame->fThick * psLive->cField.GetSmoke(x - sCorner.x, iUp) * GetFlamePart(x - sCorner.x + 0.5f, iUp + 0.5f));
				piThick[x] += iAdd;
				piTone[x] += iAdd * psFlame->iTone;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was added up in a row, over what's there.  None of it's left for the next time.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::MixRow(const SAreaRows* psRows, int32 y)
{
	uint32*		puiColour;
	int32*		piThick;
	int32*		piTone;
	uint32		uiOver;
	uint32		uiUnder;
	uint32		uiThick;
	uint32		uiThin;
	int32		iThick;
	int32		x;

	puiColour = psRows->puiColours + (size)y * psRows->iWidth;
	piThick = maiThick.GetData() + (size)y * psRows->iWidth;
	piTone = maiTone.GetData() + (size)y * psRows->iWidth;
	for (x = 0; x < psRows->iWidth; x++)
	{
		if (piThick[x] >= gaiSmokeFrom[0])
		{
			for (iThick = SMOKE_THICKNESSES - 1; piThick[x] < gaiSmokeFrom[iThick]; iThick--);
			uiThick = gauiSmokeThick[iThick];
			uiThin = 256 - uiThick;
			uiOver = mauiColours[piTone[x] / piThick[x]];
			uiUnder = puiColour[x];
			puiColour[x] = 0xff000000 | ((((uiUnder & 0xff00ff) * uiThin + (uiOver & 0xff00ff) * uiThick) >> 8) & 0xff00ff) | ((((uiUnder & 0xff00) * uiThin + (uiOver & 0xff00) * uiThick) >> 8) & 0xff00);
		}
		piThick[x] = 0;
		piTone[x] = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCitySmoke::NumSources(void) const { return masSources.NumElements(); }
SSmokeSource* CCitySmoke::GetSource(size uiSource) { return masSources.Get(uiSource); }
size CCitySmoke::NumPlumes(void) const { return masPlumes.NumElements(); }
SSmokePlume* CCitySmoke::GetPlume(size uiPlume) { return masPlumes.Get(uiPlume); }
size CCitySmoke::NumDiscs(void) const { return masDiscs.NumElements(); }
SSmokeDisc* CCitySmoke::GetDisc(size uiDisc) { return masDiscs.Get(uiDisc); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSmokePuff* CCitySmoke::GetPuff(SSmokePlume* psPlume, int32 iOlder)
{
	const SSmokeKind*	psKind;

	psKind = &gasSmokeKinds[masSources.Get(psPlume->uiSource)->uiKind];
	return (iOlder < psKind->iLife / psKind->iEvery) ? &psPlume->asPuffs[(psPlume->iNewest - iOlder) % SMOKE_PUFFS] : NULL;
}

