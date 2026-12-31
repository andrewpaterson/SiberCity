/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Noise.h"
#include "BaseLib/Numbers.h"
#include "SiberCityLib/CityNumbers.h"
#include "TreeTracer.h"


#define TREE_THREADS		64
#define TREE_BOUNCES		4			//What a ray may meet before it's given up as dark.
#define TREE_START			60.0f		//Fine cells from the ground's plane to where a ray starts, on this side of any tree.
#define TREE_OFF			0.0006f		//How far off what it met a ray goes on from.
#define TREE_BRIGHTEST		6.0f		//More than that of one ray is a speck.
#define TREE_EXPOSURE		1.15f
#define TREE_SUN_SOFT		0.05f

//As PaintCity's Model.cpp has them: a fine cell in the game's pixels, across, down for one going back, and up.
#define TREE_VIEW_X			5.0f
#define TREE_VIEW_Y			2.5f
#define TREE_VIEW_LEFT		(-94)
#define TREE_VIEW_TOP		(-138)
#define TREE_VIEW_UP		6.0f		//One going up.
#define TREE_VIEW_FOOT		40			//From TREE_VIEW_TOP's corner down to where a trunk stands.
#define TREE_VIEW_EDGE		2			//Clear pixels round a tree that's bigger than the view.
#define TREE_VIEW_BACK		1.2f		//How far x and y go for each z along what a pixel sees.
#define TREE_MIDDLE			8.0f		//Of its game cells, where its trunk stands, in fine cells.


//Numbers from 0 up to, but never, 1, one after another: the same ones for a pixel's ray each time, whichever thread draws it.
struct STreeRandom
{
	uint32	uiSeed;
	int32	iNext;

	float32	Next(void) { return NoiseHashUnit(NoiseHash(iNext++, 0, 0, uiSeed)); }
};


//Some of a picture's rows, for a thread.
struct STreeRowsJob
{
	CTreeTracer*	pcTracer;
	CColourPicture*	pcDest;
	int32			iRays;
	int32*			piStop;
	int32			iFirst;
	int32			iEvery;
};


static const SFloat32Vec3	gsTreeSun(0.45f, 0.95f, 1.25f);		//Towards it: east, south and up in the picture.
static const SFloat32Vec3	gsTreeSunLight(2.5f, 2.4f, 2.2f);
static const SFloat32Vec3	gsTreeSky(0.80f, 0.90f, 1.05f);		//Overhead,
static const SFloat32Vec3	gsTreeHaze(0.62f, 0.66f, 0.70f);	//at the horizon,
static const SFloat32Vec3	gsTreeGround(0.17f, 0.17f, 0.16f);	//and what the ground gives back.


//////////////////////////////////////////////////////////////////////////
//
// From a way in the picture (x to its lower right, y to its lower left, z up) to one in the tree's mesh, where up is y.  It undoes PaintCity's
// TurnPoint.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 GetTreeWay(int32 iTurn, const SFloat32Vec3& s)
{
	switch (iTurn)
	{
	case 1:
		return SFloat32Vec3(s.y, s.z, -s.x);

	case 2:
		return SFloat32Vec3(-s.x, s.z, -s.y);

	case 3:
		return SFloat32Vec3(-s.y, s.z, s.x);
	}
	return SFloat32Vec3(s.x, s.z, s.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 Tint(const SFloat32Vec3& a, const SFloat32Vec3& b)
{
	return SFloat32Vec3(a.x * b.x, a.y * b.y, a.z * b.z);
}


//////////////////////////////////////////////////////////////////////////
//
// The light from a way with nothing in it.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 GetSky(SFloat32Vec3* psWay)
{
	SFloat32Vec3	sResult;

	if (psWay->y < 0.0f)
	{
		return gsTreeGround;
	}
	Float32Vec3Lerp(&sResult, &gsTreeHaze, &gsTreeSky, sqrtf(psWay->y));
	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Any way from a surface, by how much light from there would count.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 Scatter(SFloat32Vec3* psNormal, STreeRandom* psRandom)
{
	SFloat32Vec3	sWay;
	float32			fTurn;
	float32			fOut;

	fTurn = 2.0f * N_PI * psRandom->Next();
	sWay.y = 1.0f - 2.0f * psRandom->Next();
	fOut = sqrtf(fmaxf(1.0f - sWay.y * sWay.y, 0.0f)) * 0.999f;
	sWay.x = fOut * cosf(fTurn);
	sWay.y *= 0.999f;
	sWay.z = fOut * sinf(fTurn);
	sWay += *psNormal;
	sWay.Normalize();
	return sWay;
}


//////////////////////////////////////////////////////////////////////////
//
// What of the sun's light a place gives back.  It comes through a leaf that's lit from behind.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 GetSunLight(CStagedTree* pcTree, STreeMeeting* psMeeting, SFloat32Vec3* psSun, STreeRandom* psRandom)
{
	SFloat32Ray		sRay;
	SFloat32Vec3	sTowards;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sResult;
	float32			fFacing;
	float32			fShare;

	sTowards.x = psSun->x + (psRandom->Next() - 0.5f) * TREE_SUN_SOFT;
	sTowards.y = psSun->y + (psRandom->Next() - 0.5f) * TREE_SUN_SOFT;
	sTowards.z = psSun->z + (psRandom->Next() - 0.5f) * TREE_SUN_SOFT;
	sTowards.Normalize();
	fFacing = Float32Vec3Dot(&psMeeting->sNormal, &sTowards);
	fShare = (fFacing > 0.0f) ? fFacing * (1.0f - psMeeting->fThrough) : -fFacing * psMeeting->fThrough;
	if (fShare <= 0.0f)
	{
		return SFloat32Vec3(0.0f, 0.0f, 0.0f);
	}
	sFrom = psMeeting->sPosition + psMeeting->sNormal * ((fFacing > 0.0f) ? TREE_OFF : -TREE_OFF);
	if (!sRay.Init(&sFrom, &sTowards) || pcTree->IsBlocked(&sRay))
	{
		return SFloat32Vec3(0.0f, 0.0f, 0.0f);
	}
	sResult = Tint(psMeeting->sColour, gsTreeSunLight);
	sResult *= fShare;
	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The light that comes back along a ray.  False if it met nothing above the ground, so the picture's clear there.
//
//////////////////////////////////////////////////////////////////////////
static bool TraceRay(SFloat32Vec3* psDest, CStagedTree* pcTree, bool bLayer, SFloat32Vec3 sFrom, SFloat32Vec3 sWay, SFloat32Vec3* psSun, float32 fWidth, STreeRandom* psRandom)
{
	STreeMeeting	sMeeting;
	SFloat32Ray		sRay;
	SFloat32Vec3	sShare;
	bool			bThrough;
	bool			bMet;
	int32			i;

	psDest->Zero();
	sShare.Init(1.0f, 1.0f, 1.0f);
	for (i = 0; i < TREE_BOUNCES; i++)
	{
		bMet = sRay.Init(&sFrom, &sWay);
		if (bMet)
		{
			bMet = ((i == 0) && bLayer) ? pcTree->MeetLayer(&sRay, fWidth, &sMeeting) : pcTree->Meet(&sRay, fWidth, &sMeeting);
		}
		if (!bMet)
		{
			*psDest += Tint(sShare, GetSky(&sWay));
			break;
		}
		if ((i == 0) && (sMeeting.sPosition.y < 0.0f))
		{
			return false;
		}
		*psDest += Tint(sShare, GetSunLight(pcTree, &sMeeting, psSun, psRandom));
		bThrough = psRandom->Next() < sMeeting.fThrough;
		sShare = Tint(sShare, sMeeting.sColour);
		sMeeting.sNormal *= bThrough ? -1.0f : 1.0f;
		sFrom = sMeeting.sPosition + sMeeting.sNormal * TREE_OFF;
		sWay = Scatter(&sMeeting.sNormal, psRandom);
	}
	psDest->x = fminf(psDest->x, TREE_BRIGHTEST);
	psDest->y = fminf(psDest->y, TREE_BRIGHTEST);
	psDest->z = fminf(psDest->z, TREE_BRIGHTEST);
	return i > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What's brighter than white comes down to it smoothly, and the rest is nearly as it is.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetShown(float32 fLight)
{
	fLight *= TREE_EXPOSURE;
	fLight = fLight * (1.0f + fLight * 0.25f) / (1.0f + fLight * 0.5f);
	return (uint8)(255.0f * powf(fminf(fLight, 1.0f), 1.0f / 2.2f) + 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
// As clear as the share of its rays that met nothing.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetPixelColour(STreePixel* psPixel, int32 iRays)
{
	SFloat32Vec3	sLight;

	if (psPixel->iSeen == 0)
	{
		return COLOUR_CLEAR;
	}
	sLight = psPixel->sLight;
	sLight *= 1.0f / psPixel->iSeen;
	return Set32BitColour(GetShown(sLight.x), GetShown(sLight.y), GetShown(sLight.z), (uint8)((psPixel->iSeen * 255) / iRays));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunRowsJob(void* pvJob)
{
	STreeRowsJob*	psJob;
	int32			y;

	psJob = (STreeRowsJob*)pvJob;
	for (y = psJob->iFirst; y < psJob->pcDest->GetHeight(); y += psJob->iEvery)
	{
		if ((psJob->piStop != NULL) && (AtomicLoad(psJob->piStop) != 0))
		{
			return;
		}
		psJob->pcTracer->AddRow(psJob->pcDest->GetRow(y), y, psJob->iRays);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::Init(void)
{
	mcJobs.Init(Greater(Lesser(NumHardwareThreads() - 2, TREE_THREADS), 1));
	masPixels.Init();
	mpcTree = NULL;
	mbLayer = false;
	msSize = {1.0f, 0.0f, 0.0f};
	miLeft = TREE_VIEW_LEFT;
	miTop = TREE_VIEW_TOP;
	miWide = TREE_VIEW_WIDTH;
	miHigh = TREE_VIEW_HEIGHT;
	miTurn = 0;
	miTurns = 0;
	miScale = 1;
	miRays = 0;
}


void CTreeTracer::Kill(void)
{
	masPixels.Kill();
	mcJobs.Kill();
}


int32 CTreeTracer::NumRays(void) const { return miRays; }
int32 CTreeTracer::GetWidth(void) const { return miWide * miScale * miTurns; }


//////////////////////////////////////////////////////////////////////////
//
// The corners of the round it stands in are the farthest it can be seen, and it's no higher over the back of that.
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::FitView(void)
{
	float32	fRound;
	int32	iSide;
	int32	iUp;
	int32	iDown;

	fRound = msSize.fWide * sqrtf(2.0f);
	iSide = Greater((int32)ceilf(fRound * TREE_VIEW_X) + TREE_VIEW_EDGE, -TREE_VIEW_LEFT);
	iUp = Greater((int32)ceilf(msSize.fHigh * TREE_VIEW_UP + fRound * TREE_VIEW_Y) + TREE_VIEW_EDGE, TREE_VIEW_FOOT - TREE_VIEW_TOP);
	iDown = Greater((int32)ceilf(fRound * TREE_VIEW_Y) + TREE_VIEW_EDGE, TREE_VIEW_HEIGHT + TREE_VIEW_TOP - TREE_VIEW_FOOT);
	miLeft = -iSide;
	miTop = TREE_VIEW_FOOT - iUp;
	miWide = iSide * 2;
	miHigh = iUp + iDown;
}


//////////////////////////////////////////////////////////////////////////
//
// pcTree has to be there until the last of its rays has been added.
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::Begin(CStagedTree* pcTree, const STreeSize* psSize, int32 iTurn, int32 iScale)
{
	mpcTree = pcTree;
	mbLayer = false;
	msSize = *psSize;
	FitView();
	miTurn = (iTurn == TREE_ALL_TURNS) ? 0 : iTurn;
	miTurns = (iTurn == TREE_ALL_TURNS) ? TREE_TURNS : 1;
	miScale = iScale;
	miRays = 0;
	masPixels.Resize((lsize)GetWidth() * miHigh * miScale);
	memset(masPixels.GetData(), 0, masPixels.NumElements() * sizeof(STreePixel));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::BeginLayer(CStagedTree* pcTree, const STreeSize* psSize, int32 iTurn, int32 iScale)
{
	Begin(pcTree, psSize, iTurn, iScale);
	mbLayer = true;
}


//////////////////////////////////////////////////////////////////////////
//
// It undoes GetTreeWay, and then goes the other way from AddRay.
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::GetSeen(STreeSeen* psDest, SFloat32Vec3* psPosition, int32 iTurn)
{
	SFloat32Vec3	sPlace;

	sPlace = *psPosition * msSize.fFit;
	switch (iTurn)
	{
	case 0:
		sPlace = SFloat32Vec3(sPlace.x, sPlace.z, sPlace.y);
		break;

	case 1:
		sPlace = SFloat32Vec3(-sPlace.z, sPlace.x, sPlace.y);
		break;

	case 2:
		sPlace = SFloat32Vec3(-sPlace.x, -sPlace.z, sPlace.y);
		break;

	case 3:
		sPlace = SFloat32Vec3(sPlace.z, -sPlace.x, sPlace.y);
		break;
	}
	psDest->fX = (sPlace.x - sPlace.y) * TREE_VIEW_X - miLeft;
	psDest->fY = (sPlace.x + sPlace.y + 2.0f * TREE_MIDDLE) * TREE_VIEW_Y - sPlace.z * TREE_VIEW_UP - miTop;
	psDest->fNear = sPlace.x + sPlace.y;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel's place on the ground's plane is as CModel::Draw finds it, and what it sees is along (1.2, 1.2, 1) from there.
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::AddRay(STreePixel* psPixel, int32 x, int32 y, int32 iTurn, int32 iRay)
{
	STreeRandom		sRandom;
	SFloat32Vec3	sSun;
	SFloat32Vec3	sWay;
	SFloat32Vec3	sFrom;
	SFloat32Vec3	sLight;
	float32			fAcross;
	float32			fDown;

	sRandom.uiSeed = NoiseHash(x, y, iTurn, (uint32)iRay);
	sRandom.iNext = 0;
	sSun = GetTreeWay(iTurn, gsTreeSun);
	sSun.Normalize();
	sWay = GetTreeWay(iTurn, SFloat32Vec3(-TREE_VIEW_BACK, -TREE_VIEW_BACK, -1.0f));
	sWay.Normalize();
	fAcross = ((x + sRandom.Next()) / miScale + miLeft) / TREE_VIEW_X;
	fDown = ((y + sRandom.Next()) / miScale + miTop) / TREE_VIEW_Y - 2.0f * TREE_MIDDLE;
	sFrom = SFloat32Vec3((fDown + fAcross) * 0.5f, (fDown - fAcross) * 0.5f, 0.0f);
	sFrom += SFloat32Vec3(TREE_VIEW_BACK, TREE_VIEW_BACK, 1.0f) * fmaxf(TREE_START, fmaxf(msSize.fHigh, msSize.fWide) + 1.0f);
	sFrom = GetTreeWay(iTurn, sFrom) * (1.0f / msSize.fFit);
	if (TraceRay(&sLight, mpcTree, mbLayer, sFrom, sWay, &sSun, 1.0f / (TREE_VIEW_X * miScale * msSize.fFit), &sRandom))
	{
		psPixel->sLight += sLight;
		psPixel->iSeen++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeTracer::AddRow(ARGB32* puiDest, int32 y, int32 iRays)
{
	STreePixel*	psPixel;
	int32		iWidth;
	int32		iRay;
	int32		x;

	iWidth = miWide * miScale;
	psPixel = masPixels.Get((lsize)y * GetWidth());
	for (x = 0; x < GetWidth(); x++)
	{
		for (iRay = miRays; iRay < miRays + iRays; iRay++)
		{
			AddRay(psPixel, x % iWidth, y, miTurn + x / iWidth, iRay);
		}
		puiDest[x] = GetPixelColour(psPixel, miRays + iRays);
		psPixel++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeTracer::AddRays(CColourPicture* pcDest, int32 iRays, int32* piStop)
{
	STreeRowsJob	asJobs[TREE_THREADS];
	int32			i;

	if ((pcDest->GetWidth() != GetWidth()) || (pcDest->GetHeight() != miHigh * miScale))
	{
		pcDest->Kill();
		pcDest->Init(GetWidth(), miHigh * miScale);
	}
	for (i = 0; i < mcJobs.NumThreads(); i++)
	{
		asJobs[i].pcTracer = this;
		asJobs[i].pcDest = pcDest;
		asJobs[i].iRays = iRays;
		asJobs[i].piStop = piStop;
		asJobs[i].iFirst = i;
		asJobs[i].iEvery = mcJobs.NumThreads();
		mcJobs.Run(RunRowsJob, &asJobs[i]);
	}
	mcJobs.Wait();
	miRays += iRays;
	return (piStop == NULL) || (AtomicLoad(piStop) == 0);
}
