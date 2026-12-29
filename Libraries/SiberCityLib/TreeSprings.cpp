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
#include "CityLayout.h"
#include "TreeSprings.h"


//What the springs are like was tried out on a birch of TREE_SPRING_HIGH pixels.  A smaller tree goes less far, and its branches swing as fast.
#define TREE_SPRING_HIGH		118.0f
#define TREE_SPRING_REACH		24.0f		//A branch this long, in pixels, swings TREE_SPRING_BRANCH times a second.  A longer one's slower.
#define TREE_SPRING_LEAST_REACH	12.0f
#define TREE_SPRING_BRANCH		1.0f
#define TREE_SPRING_TRUNK		0.42f		//The same, for the trunk.
#define TREE_SPRING_DAMPING		0.13f		//Of what would stop it with no swing at all.
#define TREE_SPRING_PUSH		66.0f		//How far a light wind of 1 pushes, in pixels a second each second.
#define TREE_SPRING_SPEED		70.0f		//As fast as this, in pixels a second, a branch goes with a wind of 1 and isn't pushed.
#define TREE_SPRING_GUST		170.0f		//How fast a gust goes through the tree, in pixels a second.
#define TREE_SPRING_BOUNCE		0.22f		//How much of the push goes up and down.
#define TREE_SPRING_FLUTTER		0.7f		//How far leaves shake by themselves, in pixels.
#define TREE_SPRING_BARE		0.5f		//How much of the wind branches without leaves catch.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeSprings::Init(CTreeLayerView* pcView, SInt32Vec2 sPlace, bool bBare)
{
	CArrayTemplate<int32>	aiWeights;	//The branches', the least first.
	STreeLayerPlace*		psTrunk;
	STreeSpring				sSpring;
	int32					iWeight;
	int32					i;
	int32					j;

	mpcView = pcView;
	msPlace = sPlace;
	mbBare = bBare;
	mbMoved = false;
	miTime = 0;
	mfMiddle = 0.0f;
	mfFoot = 0.0f;
	mfHigh = 1.0f;
	mfMass = 0.0f;
	mfLean = 0.0f;
	mfLeanSpeed = 0.0f;
	mfWind = 0.0f;
	masSprings.Init();

	aiWeights.Init();
	for (i = 0; i < pcView->NumLayers(); i++)
	{
		if (pcView->Get(i)->sPlace.iLayer == TREE_LAYER_TRUNK)
		{
			psTrunk = &pcView->Get(i)->sPlace;
			mfMiddle = psTrunk->sJoint.x;
			mfFoot = (float32)(psTrunk->sPlace.y + psTrunk->sSize.y - 1);
		}
		else if (IsBranches(i))
		{
			iWeight = pcView->Get(i)->sPlace.iWeight;
			for (j = 0; (j < (int32)aiWeights.NumElements()) && (*aiWeights.Get(j) < iWeight); j++)
			{
			}
			aiWeights.InsertAt(&iWeight, j);
		}
	}
	for (i = 0; i < pcView->NumLayers(); i++)
	{
		mfHigh = fmaxf(mfHigh, mfFoot - pcView->Get(i)->sPlace.sPlace.y);
	}
	mfScale = mfHigh / TREE_SPRING_HIGH;

	for (i = 0; i < pcView->NumLayers(); i++)
	{
		memset(&sSpring, 0, sizeof(STreeSpring));
		if (IsBranches(i))
		{
			MakeSpring(&sSpring, &pcView->Get(i)->sPlace, Greater(1, *aiWeights.Get(aiWeights.NumElements() / 2)));
			mfMass += sSpring.fMass;
		}
		masSprings.Add(&sSpring);
	}
	mfMass = mfMass * 0.5f + 2.0f;
	mfSpring = mfMass * (ONCE_ROUND * TREE_SPRING_TRUNK) * (ONCE_ROUND * TREE_SPRING_TRUNK);
	mfDamping = 2.0f * TREE_SPRING_DAMPING * sqrtf(mfSpring * mfMass);
	aiWeights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeSprings::IsBranches(int32 iLayer) { return (mpcView->Get(iLayer)->sPlace.iLayer != TREE_LAYER_TRUNK) && (mpcView->Get(iLayer)->sPlace.iLayer != TREE_LAYER_GROUND); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeSprings::Kill(void) { masSprings.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// What a layer catches of the wind goes by its face and not by its weight, so a heavy one goes less far.
//
//////////////////////////////////////////////////////////////////////////
void CTreeSprings::MakeSpring(STreeSpring* psSpring, STreeLayerPlace* psPlace, int32 iMiddle)
{
	float32	fAcross;
	float32	fDown;
	float32	fReach;
	float32	fSwings;	//A second, all the way round: ONCE_ROUND for each.

	fAcross = psPlace->sMiddle.x - psPlace->sJoint.x;
	fDown = psPlace->sMiddle.y - psPlace->sJoint.y;
	fReach = fmaxf(TREE_SPRING_LEAST_REACH, sqrtf(fAcross * fAcross + fDown * fDown) / mfScale);
	psSpring->fTurn = (float32)psPlace->iLayer;
	fSwings = ONCE_ROUND * TREE_SPRING_BRANCH * powf(TREE_SPRING_REACH / fReach, 0.35f) * (1.0f + 0.12f * sinf(psSpring->fTurn * 2.4f));
	psSpring->fMass = powf(Greater(1, psPlace->iWeight) / (float32)iMiddle, 0.6f);
	psSpring->fSpring = fSwings * fSwings * psSpring->fMass;
	psSpring->fDamping = 2.0f * TREE_SPRING_DAMPING * fSwings * psSpring->fMass;
	psSpring->fRiseSpring = (fSwings * 1.35f) * (fSwings * 1.35f);
	psSpring->fRiseDamping = 0.3f * fSwings * 1.35f;
	psSpring->fPush = TREE_SPRING_PUSH * mfScale * powf(psSpring->fMass, 0.8f) * (mbBare ? TREE_SPRING_BARE : 1.0f);
	psSpring->fTilt = fAcross / (fReach * mfScale) * 0.45f;
	psSpring->fHeight = GetLean(psPlace->sJoint.y);
	psSpring->fRiseTurn = ONCE_ROUND * (5 + psPlace->iLayer % 3) / 8.0f;
	psSpring->iLag = (int32)((psPlace->sMiddle.x - mfMiddle + psPlace->sMiddle.y * 0.25f) * 1000.0f / TREE_SPRING_GUST);
}


//////////////////////////////////////////////////////////////////////////
//
// The part of the trunk's lean that's seen at a height: more the higher it is, as a trunk bends.
//
//////////////////////////////////////////////////////////////////////////
float32 CTreeSprings::GetLean(float32 fRow)
{
	float32	fUp;

	fUp = fmaxf(0.0f, (mfFoot - fRow) / mfHigh);
	return fUp * fUp;
}


//////////////////////////////////////////////////////////////////////////
//
// A gust from the left reaches what's on the right last, and one from the right the other way.
//
//////////////////////////////////////////////////////////////////////////
float32 CTreeSprings::GetWind(CTreeWind* pcWind, int32 iLag) { return pcWind->GetStrength(msPlace, miTime - ((mfWind < 0.0f) ? -iLag : iLag)); }


//////////////////////////////////////////////////////////////////////////
//
// It begins where the wind there was then would hold it.  By the time it's seen it's as if it had always been in the wind.
//
//////////////////////////////////////////////////////////////////////////
void CTreeSprings::Begin(CTreeWind* pcWind)
{
	STreeSpring*	psSpring;
	float32			fWind;
	size			ui;

	mfWind = pcWind->GetStrength(msPlace, miTime);
	mfLean = 0.0f;
	mfLeanSpeed = 0.0f;
	for (ui = 0; ui < masSprings.NumElements(); ui++)
	{
		psSpring = masSprings.Get(ui);
		if (psSpring->fMass > 0.0f)
		{
			fWind = GetWind(pcWind, psSpring->iLag);
			psSpring->fAcross = psSpring->fPush * fWind * fabsf(fWind) / psSpring->fSpring;
			psSpring->fSpeed = 0.0f;
			psSpring->fRise = 0.0f;
			psSpring->fRiseSpeed = 0.0f;
			mfLean += mbBare ? 0.0f : psSpring->fHeight * psSpring->fSpring * psSpring->fAcross * 0.8f / mfSpring;
		}
	}
	mbMoved = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeSprings::Step(CTreeWind* pcWind)
{
	STreeSpring*	psSpring;
	float32			fPassed;	//In seconds.
	float32			fRelative;
	float32			fPush;
	float32			fBack;
	float32			fPull;		//What the branches do to the trunk.
	float32			fTime;
	size			ui;

	miTime += TREE_SPRING_STEP;
	fPassed = TREE_SPRING_STEP / 1000.0f;
	fTime = (miTime % 8000) / 1000.0f;
	mfWind = pcWind->GetStrength(msPlace, miTime);
	fPull = 0.0f;
	for (ui = 0; ui < masSprings.NumElements(); ui++)
	{
		psSpring = masSprings.Get(ui);
		if (psSpring->fMass > 0.0f)
		{
			fRelative = GetWind(pcWind, psSpring->iLag) - psSpring->fSpeed / (TREE_SPRING_SPEED * mfScale);
			fPush = psSpring->fPush * fRelative * fabsf(fRelative);
			fBack = -psSpring->fSpring * psSpring->fAcross - psSpring->fDamping * psSpring->fSpeed;
			fPull -= psSpring->fHeight * fBack * 0.8f;
			psSpring->fSpeed += (fPush + fBack) / psSpring->fMass * fPassed;
			psSpring->fAcross += psSpring->fSpeed * fPassed;
			psSpring->fRiseSpeed += (TREE_SPRING_BOUNCE * fPush / psSpring->fMass * sinf(fTime * psSpring->fRiseTurn + psSpring->fTurn) - psSpring->fRiseSpring * psSpring->fRise -
				psSpring->fRiseDamping * psSpring->fRiseSpeed) * fPassed;
			psSpring->fRise += psSpring->fRiseSpeed * fPassed;
		}
	}
	if (!mbBare)
	{
		mfLeanSpeed += (fPull - mfSpring * mfLean - mfDamping * mfLeanSpeed) / mfMass * fPassed;
		mfLean += mfLeanSpeed * fPassed;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tree that's new, or hasn't been seen for as long as it would take to forget, begins some time ago.
//
//////////////////////////////////////////////////////////////////////////
void CTreeSprings::MoveTo(CTreeWind* pcWind, int64 iMilliseconds)
{
	int64	iTo;

	iTo = iMilliseconds / TREE_SPRING_STEP * TREE_SPRING_STEP;
	if (!mbMoved || (iTo < miTime) || (iTo - miTime > TREE_SPRING_BEFORE))
	{
		miTime = iTo - TREE_SPRING_BEFORE / TREE_SPRING_STEP * TREE_SPRING_STEP;
		Begin(pcWind);
	}
	while (miTime < iTo)
	{
		Step(pcWind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeSprings::GetShift(int32 iLayer, int32 iRow)
{
	STreeSpring*	psSpring;
	float32			fShift;
	float32			fSway;
	float32			fFlutter;

	if (mpcView->Get(iLayer)->sPlace.iLayer == TREE_LAYER_GROUND)
	{
		return 0;
	}
	psSpring = masSprings.Get(iLayer);
	fShift = mfLean * GetLean((float32)iRow);
	if (psSpring->fMass > 0.0f)
	{
		fSway = *mpcView->Get(iLayer)->mafSways.Get(iRow);
		fFlutter = TREE_SPRING_FLUTTER * mfScale * fminf(1.0f, fabsf(mfWind)) * (mbBare ? TREE_SPRING_BARE : 1.0f);
		fShift += fSway * (psSpring->fAcross + fFlutter * sinf((miTime % 1000) / 1000.0f * ONCE_ROUND - iRow * 0.12f - psSpring->fTurn));
	}
	return (int32)floorf(fShift + 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeSprings::GetRise(int32 iLayer)
{
	STreeSpring*	psSpring;

	psSpring = masSprings.Get(iLayer);
	return (int32)floorf((psSpring->fAcross * psSpring->fTilt + psSpring->fRise) * 0.8f + 0.5f);
}
