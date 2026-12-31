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
#include <string.h>
#include "SmokePainter.h"


#define SMOKE_CLOSE			0.55f	//Of how wide a puff is, that it's to the next or there's some put between them.
#define SMOKE_MOST_BETWEEN	6
#define SMOKE_FLAT			0.85f	//How high one is for its width.
#define SMOKE_FULL			700.0f	//What a kind's thickness is times, in the middle of a puff.
#define SMOKE_DEPTH			(2 * DEPTH_UNITS)

#define SMOKE_MOUTH_DISCS	7		//That fill a wide mouth, in a ring,
#define SMOKE_MOUTH_RING	0.6f	//which is this much of the way to its edge.
#define SMOKE_MOUTH_SIZE	0.9f	//Of a puff's, how wide each is,
#define SMOKE_MOUTH_THICK	0.9f	//and how thick, as they're over one another.

#define SMOKE_FLAME_LOW		5.0f	//Cells from the bottom of a flame's air that its smoke isn't all there in,
#define SMOKE_FLAME_SIDE	8.0f	//from its sides,
#define SMOKE_FLAME_HIGH	13.0f	//and from its top.

#define SMOKE_BLACK			GetColour(0x0b0a0d)
#define SMOKE_STEAM			GetColour(0x9eb2b0)
#define SMOKE_WHITE			GetColour(0xdee2e4)


static const int32	gaiSmokeFrom[] = {70, 190, 380, 640};	//How thick it is from where it's next as thick as this,
static const uint32	gauiSmokeThick[] = {45, 90, 135, 178};	//of 256.

#define SMOKE_THICKNESSES	((int32)(sizeof(gaiSmokeFrom) / sizeof(gaiSmokeFrom[0])))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSmokePainter::Init(void)
{
	masDiscs.Init();
	masFlames.Init();
	maiThick.Init();
	maiTone.Init();
	msNorth.Init(0, 0);
	memset(mauiColours, 0, sizeof(mauiColours));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSmokePainter::Kill(void)
{
	maiTone.Kill();
	maiThick.Kill();
	masFlames.Kill();
	masDiscs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the plumes are on the area as they are now.  A flame that's seen has the first of its smoke in its own air.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePainter::Find(CCityArea* pcArea, CSmokePlumes* pcPlumes, CLiveFlames* pcFlames)
{
	SSmokeSource*		psSource;
	const SSmokeKind*	psKind;
	SSmokeFlame			sFlame;
	size				uiPixels;
	size				ui;

	uiPixels = (size)pcArea->GetWidth() * pcArea->GetHeight();
	if (maiThick.NumElements() != uiPixels)
	{
		maiThick.Resize(uiPixels);
		maiTone.Resize(uiPixels);
		maiThick.Zero();
		maiTone.Zero();
	}
	MakeColours(pcArea->GetDrawer()->IsBlueFirst());
	msNorth = pcArea->GetPlace(0, 0, 0);
	masDiscs.ReInit();
	masFlames.ReInit();
	for (ui = 0; ui < pcPlumes->NumPlumes(); ui++)
	{
		psSource = pcPlumes->GetSourceOf(pcPlumes->GetPlume(ui));
		psKind = GetSmokeKind(psSource->uiKind);
		sFlame.psSeen = ((psKind->fInFlame > 0.0f) && (pcFlames != NULL)) ? pcFlames->FindSeen(psSource->uiFire) : NULL;
		if (sFlame.psSeen != NULL)
		{
			sFlame.fThick = psKind->fInFlame;
			sFlame.iTone = psKind->iTone + psKind->iTonesApart / 2;
			masFlames.Add(&sFlame);
		}
		AddDiscs(pcPlumes, pcPlumes->GetPlume(ui), sFlame.psSeen);
	}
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
void CSmokePainter::AddDiscs(CSmokePlumes* pcPlumes, SSmokePlume* psPlume, SFlameSeen* psFlame)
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

	psSource = pcPlumes->GetSourceOf(psPlume);
	psKind = GetSmokeKind(psSource->uiKind);
	sNext = psSource->sPlace;
	fNextAge = 0.0f;
	fNextSize = 1.0f;
	fNextThick = 1.0f;
	for (iOlder = 0; (psPuff = pcPlumes->GetPuff(psPlume, iOlder)) != NULL; iOlder++)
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
			AddDisc(psSource, sPlace, fAge + (fNextAge - fAge) * fPart, psPuff->fSize + (fNextSize - psPuff->fSize) * fPart, fEach * (psPuff->fThick + (fNextThick - psPuff->fThick) * fPart), iTone, psFlame);
		}
		sNext = psPuff->sPlace;
		fNextAge = fAge;
		fNextSize = psPuff->fSize;
		fNextThick = psPuff->fThick;
	}
	psPuff = pcPlumes->GetPuff(psPlume, 0);
	if ((psSource->uiKind == SO_White) && (psPuff != NULL))
	{
		AddMouth(psSource, psPuff);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The wind takes each puff from a chimney as soon as it's out, so what's still in its mouth is all that shows that it comes from the
// whole of that.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePainter::AddMouth(SSmokeSource* psSource, SSmokePuff* psNewest)
{
	SSmokeSpread*	psSpread;
	SFloat32Vec3	sPlace;
	float32			fAcross;
	float32			fUp;
	int32			i;

	psSpread = &psSource->sSpread;
	for (i = 0; i < SMOKE_MOUTH_DISCS; i++)
	{
		fAcross = SMOKE_MOUTH_RING * cosf(2.0f * 3.14159f * i / SMOKE_MOUTH_DISCS);
		fUp = SMOKE_MOUTH_RING * sinf(2.0f * 3.14159f * i / SMOKE_MOUTH_DISCS);
		sPlace.Init(psSource->sPlace.x + psSpread->sAcross.x * fAcross + psSpread->sUp.x * fUp, psSource->sPlace.y + psSpread->sAcross.y * fAcross + psSpread->sUp.y * fUp, psSource->sPlace.z);
		AddDisc(psSource, sPlace, 0.0f, SMOKE_MOUTH_SIZE, SMOKE_MOUTH_THICK * psNewest->fThick, GetSmokeKind(psSource->uiKind)->iTone, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// fSize and fThick are of its source's.  psFlame is what it comes out of, if that has smoke of its own, and NULL otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CSmokePainter::AddDisc(SSmokeSource* psSource, SFloat32Vec3 sPlace, float32 fAge, float32 fSize, float32 fThick, int32 iTone, SFlameSeen* psFlame)
{
	const SSmokeKind*	psKind;
	SSmokeDisc			sDisc;
	float32				fWide;
	float32				fFine;		//Fine cells in a metre.
	float32				fLife;

	psKind = GetSmokeKind(psSource->uiKind);
	fFine = 1.0f / FINE_CELL_METRES;
	fLife = psKind->iLife * 0.001f * psSource->fLasts;
	if ((fAge >= fLife) || (fThick <= 0.0f))
	{
		return;
	}
	fWide = psKind->fNarrow + psKind->fWidens * fAge;
	sDisc.x = msNorth.x + (sPlace.x - sPlace.y) * fFine * CELL_HALF_WIDTH / PATTERN_SIZE;
	sDisc.y = msNorth.y + (sPlace.x + sPlace.y) * fFine * CELL_HALF_HEIGHT / PATTERN_SIZE - sPlace.z * fFine * FINE_HEIGHT;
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
void CSmokePainter::MakeColours(bool bBlueFirst)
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
void CSmokePainter::DrawRows(const SAreaRows* psRows)
{
	SSmokeDisc*		psDisc;
	size			ui;
	int32			iTop;
	int32			iEnd;
	int32			iFirst;		//Of the rows that have any,
	int32			iPast;		//and past the last.
	int32			y;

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
void CSmokePainter::AddUp(const SAreaRows* psRows, SSmokeDisc* psDisc, int32 iTop, int32 iEnd)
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
void CSmokePainter::AddFlame(const SAreaRows* psRows, SSmokeFlame* psFlame, int32 iTop, int32 iEnd)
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
void CSmokePainter::MixRow(const SAreaRows* psRows, int32 y)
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
size CSmokePainter::NumDiscs(void) const { return masDiscs.NumElements(); }
SSmokeDisc* CSmokePainter::GetDisc(size uiDisc) { return masDiscs.Get(uiDisc); }
