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
#include "SwaySprings.h"


//What the springs are like was tried out on a birch of SWAY_HIGH fine cells.  A smaller tree goes less far, and its branches swing as fast.
#define SWAY_HIGH			19.3f
#define SWAY_REACH			3.4f		//A branch this long, in fine cells, swings SWAY_BRANCH times a second.  A longer one's slower.
#define SWAY_BRANCH			1.0f
#define SWAY_TRUNK_SWINGS	0.42f		//The same, for the trunk.
#define SWAY_DAMPING		0.13f		//Of what would stop it with no swing at all.
#define SWAY_WIND			2.5f		//Metres a second: how soon a wind gets as strong as it feels at the most.  Most trees have less than this.
#define SWAY_WIND_MOST		1.3f		//That.  0.75 is light and 1.1 strong.
#define SWAY_EDDIES			0.55f		//How much more and less it blows as eddies go by, which are too small for the city's air to have, and
#define SWAY_ACROSS			0.4f		//how much they blow across it, of that 1.
#define SWAY_ROLLS			20.0f		//How fast they go by, in fine cells a second.
#define SWAY_EDDIES_AGAIN	100000		//Milliseconds until they're the same again: a whole number of each of theirs.
#define SWAY_PUSH			9.3f		//How far a wind of 1 pushes, in fine cells a second each second.
#define SWAY_SPEED			9.9f		//As fast as this, in fine cells a second, a branch goes with it and isn't pushed.
#define SWAY_LEAST_SPEED	0.036f		//That's never less than this many seconds of its push, or what's light and quick would be thrown back harder each step.
#define SWAY_GUST			24.0f		//How fast a gust goes through the tree, in fine cells a second.
#define SWAY_ALONG			0.4f		//How much of a push goes along a branch, and not across it, as it isn't all one stiff piece.
#define SWAY_BOUNCE			0.22f		//How much of the push goes up and down.
#define SWAY_FLUTTER		0.14f		//How far leaves shake by themselves, in fine cells.
#define SWAY_RIPPLE			0.73f		//How much later they do for each fine cell up, in radians.
#define SWAY_BARE			0.5f		//How much of the wind branches without leaves catch.
#define SWAY_TIP_FARTHEST	0.95f		//How far a tip goes in a strong wind at the most, in fine cells: a large tree's branches are long, but stiff.
#define SWAY_LEAN			0.8f		//How much of what the branches pull the trunk feels.
#define SWAY_LINE_PULL		0.1f		//The same, for a line and what's on it.
#define SWAY_LINE_SWINGS	1.3f

#define HANG_LONG			3.6f		//Something this long, in fine cells, that hangs from its top swings HANG_SWINGS times a second.  A longer one's slower.
#define HANG_SWINGS			0.56f

#define PLANT_HIGH			8.0f		//A small plant this high, in fine cells, swings PLANT_SWINGS times a second.  A lower one's quicker.
#define PLANT_SWINGS		1.1f
#define PLANT_PART_SWINGS	0.72f		//An upper part's, of the lower one's: it comes after.
#define PLANT_RIGHT_SWINGS	0.74f		//The right half's or side's, of the left one's, so that they're soon apart after a gust.
#define PLANT_RIGHT_FAR		1.3f		//It also goes farther.
#define PLANT_DAMPING		0.2f

#define HEDGE_SWINGS		1.6f		//It's stiff, so it swings fast and
#define HEDGE_FAR			0.5f		//a wind of 1 holds its top out by this, in fine cells.


//How something that hangs by its top swings, for how long it is.
struct SHangingSpring
{
	ESwayHold	eHold;
	float32		fSwings;		//Of what it would by its weight alone.
	float32		fDamping;
	float32		fFar;			//How far a wind of 1 holds it out, of how long it is.
	float32		fKeep;			//How much of a push goes the way that it's stiff.
	float32		fFlutter;		//Of how long it is.
	float32		fRipples;
	float32		fRippleUp;
	float32		fRippleAcross;
};


//How a small plant that's held by its foot bends, for how high it is.
struct SPlantSpring
{
	ESwayHold	eHold;
	float32		fFar;			//How far a wind of 1 holds its top out, of how high it is.  Half of a long one is stiffer: it goes a quarter as far.
	float32		fPartFar;		//The same for an upper part.
	float32		fFlutter;		//Of how high the plant is.
	float32		fRipples;
	float32		fRippleUp;
	float32		fRippleAcross;
};


static const SHangingSpring gasHangingSprings[] =
{
	{SWH_Cloth,	1.0f,	0.2f,	0.8f,	0.15f,	0.11f,	2.0f,	0.9f,	0.5f},
	{SWH_Sheet,	2.2f,	0.2f,	0.08f,	0.0f,	0.035f,	2.0f,	0.0f,	0.9f},
	{SWH_Plate,	1.0f,	0.08f,	0.055f,	0.0f,	0.0f,	1.0f,	0.0f,	0.0f},
	{SWH_Ball,	1.0f,	0.08f,	0.3f,	1.0f,	0.0f,	1.0f,	0.0f,	0.0f},
	{SWH_Canopy,	1.6f,	0.12f,	0.13f,	1.0f,	0.02f,	2.0f,	0.0f,	3.0f},	//Its rim has three waves all the way round.
	{SWH_Whip,	5.5f,	0.06f,	0.07f,	1.0f,	0.004f,	2.0f,	0.4f,	0.0f},	//Their own stiffness holds these two up, and not their weight.
	{SWH_Mast,	4.6f,	0.1f,	0.045f,	1.0f,	0.0f,	1.0f,	0.0f,	0.0f},
};


//What's next to each other in a hedge or a bed doesn't shake together, and it does on stalks.
static const SPlantSpring gasPlantSprings[] =
{
	//				Far		Part	Flutter	Ripples	Up		Across
	{SWH_Plant,		0.26f,	0.8f,	0.035f,	2.0f,	0.5f,	0.4f},
	{SWH_Sapling,	0.08f,	0.24f,	0.02f,	2.0f,	0.9f,	0.7f},
	{SWH_Flowers,	0.2f,	0.0f,	0.12f,	1.0f,	1.9f,	1.5f},
	{SWH_Bags,		0.03f,	0.0f,	0.085f,	2.0f,	1.3f,	1.7f},
	{SWH_Hedge,		0.0f,	0.0f,	0.055f,	2.0f,	1.9f,	1.5f},
};


//////////////////////////////////////////////////////////////////////////
//
// Both ends' places are what the pieces next to it have there.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::Init(CSwayView* pcView, SInt32Vec3 sFirst, SInt32Vec3 sSecond)
{
	Init(pcView, sFirst, false);
	masFelt[1].sPlace = sSecond;
	miFelt = 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::Init(CSwayView* pcView, SInt32Vec3 sPlace, bool bBare)
{
	CArrayTemplate<int32>	aiWeights;	//The branches', the least first.
	SSwayLayer*				psLayer;
	SSwaySpring				sSpring;
	ESwayHold				ePlant;		//That of the plant that a part is of.
	bool					bHanging;
	int32					i;
	int32					j;

	bHanging = false;
	ePlant = SWH_Plant;
	mpcView = pcView;
	memset(masFelt, 0, sizeof(masFelt));
	masFelt[0].sPlace = sPlace;
	miFelt = 1;
	mbBare = bBare;
	mbMoved = false;
	miTime = 0;
	miBefore = SWAY_BEFORE;
	mfScale = pcView->GetHigh() / SWAY_HIGH;
	mfMass = 0.0f;
	mfWide = 0.0f;
	msLean.Init(0.0f, 0.0f, 0.0f);
	msLeanSpeed.Init(0.0f, 0.0f, 0.0f);
	masSprings.Init();

	aiWeights.Init();
	for (i = 0; i < pcView->NumLayers(); i++)
	{
		psLayer = pcView->Get(i);
		if (psLayer->IsSwinging())
		{
			for (j = 0; (j < (int32)aiWeights.NumElements()) && (*aiWeights.Get(j) < psLayer->sPlace.iWeight); j++)
			{
			}
			aiWeights.InsertAt(&psLayer->sPlace.iWeight, j);
			mfWide = fmaxf(mfWide, SFloat32Vec2(psLayer->sMiddle.x, psLayer->sMiddle.y).Magnitude());
		}
	}
	for (i = 0; i < pcView->NumLayers(); i++)
	{
		memset(&sSpring, 0, sizeof(SSwaySpring));
		if (pcView->Get(i)->eHold >= SWH_Plant)
		{
			ePlant = (pcView->Get(i)->eHold != SWH_PlantPart) ? pcView->Get(i)->eHold : ePlant;
			MakePlant(&sSpring, pcView->Get(i), ePlant);
			if (ePlant == SWH_Hedge)
			{
				MakeHedge(&sSpring);
				sSpring.iFelt = (pcView->Get(i)->eHold == SWH_PlantPart) ? 1 : 0;
			}
			bHanging = true;
			miBefore = PLANT_BEFORE;
		}
		else if (pcView->Get(i)->eHold > SWH_Branches)
		{
			MakeHanging(&sSpring, pcView->Get(i));
			bHanging = true;
		}
		else if (pcView->Get(i)->IsSwinging())
		{
			MakeSpring(&sSpring, pcView->Get(i), Greater(1, *aiWeights.Get(aiWeights.NumElements() / 2)));
			mfMass += sSpring.fMass;
		}
		masSprings.Add(&sSpring);
	}
	if (bHanging)
	{
		SetTrunk(1.0f, SWAY_LINE_SWINGS, SWAY_LINE_PULL);
	}
	else
	{
		SetTrunk(mfMass * 0.5f + 2.0f, SWAY_TRUNK_SWINGS, SWAY_LEAN);
	}
	aiWeights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::SetTrunk(float32 fMass, float32 fSwings, float32 fPull)
{
	mfMass = fMass;
	mfSpring = mfMass * (ONCE_ROUND * fSwings) * (ONCE_ROUND * fSwings);
	mfDamping = 2.0f * SWAY_DAMPING * sqrtf(mfSpring * mfMass);
	mfPull = fPull;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it is in its own movements, in radians, so that two of a kind next to each other don't move together.
//
//////////////////////////////////////////////////////////////////////////
float32 CSwaySprings::GetOwn(void) { return (float32)((masFelt[0].sPlace.x * 7 + masFelt[0].sPlace.y * 13 + masFelt[0].sPlace.z * 5) & 63) * ONCE_ROUND / 64.0f; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::Kill(void) { masSprings.Kill(); }
int32 CSwaySprings::NumPlaces(void) const { return miFelt; }
SInt32Vec3 CSwaySprings::GetPlace(int32 iFelt) const { return masFelt[iFelt].sPlace; }


//////////////////////////////////////////////////////////////////////////
//
// What a layer catches of the wind goes by its face and not by its weight, so a heavy one goes less far.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::MakeSpring(SSwaySpring* psSpring, SSwayLayer* psLayer, int32 iMiddle)
{
	SFloat32Vec3	sReach;
	float32			fReach;
	float32			fSwings;	//A second, all the way round: ONCE_ROUND for each.
	float32			fTip;		//How many times as far as its middle its tip goes.
	float32			fFar;
	size			ui;

	sReach = psLayer->sMiddle - psLayer->sJoint;
	fReach = fmaxf(SWAY_LEAST_REACH, sReach.Magnitude() / mfScale);
	psSpring->sAlong = sReach / (fReach * mfScale);
	psSpring->fTurn = (float32)psLayer->sPlace.iLayer + GetOwn();
	fSwings = ONCE_ROUND * SWAY_BRANCH * powf(SWAY_REACH / fReach, 0.35f) * (1.0f + 0.12f * sinf((float32)psLayer->sPlace.iLayer * 2.4f));
	psSpring->fMass = powf((float32)Greater(1, psLayer->sPlace.iWeight) / (float32)iMiddle, 0.6f);
	psSpring->fSpring = fSwings * fSwings * psSpring->fMass;
	psSpring->fDamping = 2.0f * SWAY_DAMPING * fSwings * psSpring->fMass;
	psSpring->fRiseSpring = (fSwings * 1.35f) * (fSwings * 1.35f);
	psSpring->fRiseDamping = 0.3f * fSwings * 1.35f;
	psSpring->fPush = SWAY_PUSH * mfScale * powf(psSpring->fMass, 0.8f) * (mbBare ? SWAY_BARE : 1.0f);
	fTip = 0.0f;
	for (ui = 0; ui < psLayer->masCorners.NumElements(); ui++)
	{
		fTip = fmaxf(fTip, psLayer->masCorners.Get(ui)->fWeight);
	}
	fFar = psSpring->fPush * SWAY_WIND_MOST / psSpring->fSpring * fTip;
	psSpring->fPush *= (fFar > SWAY_TIP_FARTHEST) ? SWAY_TIP_FARTHEST / fFar : 1.0f;
	psSpring->fHeight = GetSwayLean(psLayer->sJoint.z, mpcView->GetHigh());
	psSpring->fRiseTurn = ONCE_ROUND * (float32)(5 + psLayer->sPlace.iLayer % 3) / 8.0f;
	psSpring->fBounce = SWAY_BOUNCE;
	psSpring->fKeep = SWAY_ALONG;
	psSpring->fFlutter = SWAY_FLUTTER * mfScale * (mbBare ? SWAY_BARE : 1.0f);
	psSpring->fRipples = 1.0f;
	psSpring->fRippleUp = SWAY_RIPPLE;
	psSpring->fRippleAcross = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// It's held by its weight, so how heavy it is makes no difference to how fast it swings.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::MakeHanging(SSwaySpring* psSpring, SSwayLayer* psLayer)
{
	const SHangingSpring*	psHanging;
	SFloat32Vec3			sLong;
	float32					fLong;
	float32					fSwings;
	size					ui;

	psHanging = &gasHangingSprings[0];
	for (ui = 0; ui < sizeof(gasHangingSprings) / sizeof(SHangingSpring); ui++)
	{
		psHanging = (gasHangingSprings[ui].eHold == psLayer->eHold) ? &gasHangingSprings[ui] : psHanging;
	}
	sLong = psLayer->sMiddle - psLayer->sJoint;
	fLong = fmaxf(0.5f, sLong.Magnitude() * 2.0f);
	psSpring->sAlong = psLayer->sStiff;
	psSpring->fTurn = (float32)psLayer->sPlace.iLayer * 2.4f + GetOwn();
	fSwings = ONCE_ROUND * HANG_SWINGS * psHanging->fSwings * sqrtf(HANG_LONG / fLong) * (1.0f + 0.1f * sinf(psSpring->fTurn));
	psSpring->fMass = 1.0f;
	psSpring->fSpring = fSwings * fSwings;
	psSpring->fDamping = 2.0f * psHanging->fDamping * fSwings;
	psSpring->fRiseSpring = psSpring->fSpring;
	psSpring->fRiseDamping = psSpring->fDamping;
	psSpring->fPush = psHanging->fFar * fLong * psSpring->fSpring;
	psSpring->fHeight = psLayer->masCorners.Get(0)->fLean;
	psSpring->fKeep = psHanging->fKeep;
	psSpring->fFlutter = psHanging->fFlutter * fLong;
	psSpring->fRipples = psHanging->fRipples;
	psSpring->fRippleUp = psHanging->fRippleUp;
	psSpring->fRippleAcross = psHanging->fRippleAcross;
}


//////////////////////////////////////////////////////////////////////////
//
// How quick its parts are goes by the whole plant's height.  An upper part is slower than what it's on, and a right half than the left one.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::MakePlant(SSwaySpring* psSpring, SSwayLayer* psLayer, ESwayHold eHold)
{
	const SPlantSpring*	psPlant;
	float32				fLong;		//From where this part bends to its end.
	float32				fSwings;
	float32				fBare;
	bool				bUpper;
	bool				bRight;
	size				ui;

	psPlant = &gasPlantSprings[0];
	for (ui = 0; ui < sizeof(gasPlantSprings) / sizeof(SPlantSpring); ui++)
	{
		psPlant = (gasPlantSprings[ui].eHold == eHold) ? &gasPlantSprings[ui] : psPlant;
	}
	fBare = mbBare ? SWAY_BARE : 1.0f;
	bUpper = psLayer->sJoint.z > 0.0f;
	bRight = psLayer->sMiddle.x > 0.0f;
	fLong = psLayer->sMiddle.z - psLayer->sJoint.z;
	psSpring->fTurn = (float32)psLayer->sPlace.iLayer * 2.4f + GetOwn();
	fSwings = ONCE_ROUND * PLANT_SWINGS * sqrtf(PLANT_HIGH / fmaxf(1.0f, mpcView->GetHigh())) * (bUpper ? PLANT_PART_SWINGS : 1.0f) * (bRight ? PLANT_RIGHT_SWINGS : 1.0f) *
		(1.0f + 0.12f * sinf(psSpring->fTurn));
	psSpring->fMass = 1.0f;
	psSpring->fSpring = fSwings * fSwings;
	psSpring->fDamping = 2.0f * PLANT_DAMPING * fSwings;
	psSpring->fRiseSpring = psSpring->fSpring;
	psSpring->fRiseDamping = psSpring->fDamping;
	psSpring->fPush = (bUpper ? psPlant->fPartFar : psPlant->fFar) * fBare * (bRight ? PLANT_RIGHT_FAR : 1.0f) * fLong * fLong / mpcView->GetHigh() * psSpring->fSpring;
	psSpring->fKeep = 1.0f;
	psSpring->fFlutter = psPlant->fFlutter * fBare * mpcView->GetHigh();
	psSpring->fRipples = psPlant->fRipples;
	psSpring->fRippleUp = psPlant->fRippleUp;
	psSpring->fRippleAcross = psPlant->fRippleAcross;
}


//////////////////////////////////////////////////////////////////////////
//
// How it leans is the same for every end of every piece, so that two that meet do the same.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::MakeHedge(SSwaySpring* psSpring)
{
	float32	fSwings;

	fSwings = ONCE_ROUND * HEDGE_SWINGS;
	psSpring->fSpring = fSwings * fSwings;
	psSpring->fDamping = 2.0f * PLANT_DAMPING * fSwings;
	psSpring->fRiseSpring = psSpring->fSpring;
	psSpring->fRiseDamping = psSpring->fDamping;
	psSpring->fPush = HEDGE_FAR * psSpring->fSpring;
}


//////////////////////////////////////////////////////////////////////////
//
// The wind of the step that it's at.  A light one already moves it, and one twice as strong as another strong one hardly does more.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CSwaySprings::FeelWind(CSwayWind* pcWind, SInt32Vec3 sPlace, SFloat32Vec2 sStir)
{
	SFloat32Vec2	sWind;
	float32			fSpeed;
	float32			fStrength;
	float32			fTime;		//In seconds, as it is where the eddies come from.
	float32			fAlong;
	float32			fAcross;

	sWind = pcWind->GetWind(sPlace, miTime);
	sWind += sStir;
	fSpeed = sWind.Magnitude();
	if (fSpeed > 0.0f)
	{
		sWind /= fSpeed;
		fStrength = SWAY_WIND_MOST * (1.0f - expf(-fSpeed / SWAY_WIND));
		fTime = (float32)(miTime % SWAY_EDDIES_AGAIN) / 1000.0f - ((float32)sPlace.x * sWind.x + (float32)sPlace.y * sWind.y) / SWAY_ROLLS;
		fAlong = fStrength * (1.0f + SWAY_EDDIES * (0.6f * sinf(fTime * ONCE_ROUND * 0.41f) + 0.4f * sinf(fTime * ONCE_ROUND * 0.93f + 1.0f)));
		fAcross = fStrength * SWAY_ACROSS * (0.6f * sinf(fTime * ONCE_ROUND * 0.57f + 2.0f) + 0.4f * sinf(fTime * ONCE_ROUND * 1.21f));
		sWind = SFloat32Vec2(sWind.x * fAlong - sWind.y * fAcross, sWind.y * fAlong + sWind.x * fAcross);
	}
	return sWind;
}


//////////////////////////////////////////////////////////////////////////
//
// At each place that it feels it at.  psStirs may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::KeepWinds(CSwayWind* pcWind, const SFloat32Vec2* psStirs)
{
	int32	i;

	for (i = 0; i < miFelt; i++)
	{
		masFelt[i].asWinds[(miTime / SWAY_STEP) & (SWAY_KEPT - 1)] = FeelWind(pcWind, masFelt[i].sPlace, (psStirs != NULL) ? psStirs[i] : SFloat32Vec2(0.0f, 0.0f));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A gust gets to what's upwind first.  Everything's a little late, so that nothing has to feel what hasn't blown yet.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwaySprings::GetWind(SSwayLayer* psLayer, SSwaySpring* psSpring)
{
	SFloat32Vec2*	psWinds;
	SFloat32Vec2*	psNow;
	SFloat32Vec2*	psWind;
	float32			fStrength;
	float32			fDownwind;	//From what's farthest upwind, in fine cells.
	int32			iLate;		//In steps.

	psWinds = masFelt[psSpring->iFelt].asWinds;
	psNow = &psWinds[(miTime / SWAY_STEP) & (SWAY_KEPT - 1)];
	fStrength = psNow->Magnitude();
	fDownwind = mfWide + ((fStrength > 0.0f) ? (psLayer->sMiddle.x * psNow->x + psLayer->sMiddle.y * psNow->y) / fStrength : 0.0f);
	iLate = Greater(0, Lesser((int32)(fDownwind * 1000.0f / (SWAY_GUST * SWAY_STEP)), SWAY_KEPT - 1));
	psWind = &psWinds[(miTime / SWAY_STEP - iLate) & (SWAY_KEPT - 1)];
	return SFloat32Vec3(psWind->x, psWind->y, 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Twice the wind pushes four times as hard.  A branch hardly goes the way that it points, and a sheet that's held all round only goes up.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwaySprings::GetPush(SSwayLayer* psLayer, SSwaySpring* psSpring, SFloat32Vec3 sWind)
{
	SFloat32Vec3	sPush;
	float32			fAlong;

	if (psLayer->eHold == SWH_Sheet)
	{
		return SFloat32Vec3(0.0f, 0.0f, psSpring->fPush * (sWind.x * sWind.x + sWind.y * sWind.y));
	}
	sPush = sWind * (psSpring->fPush * sWind.Magnitude());
	fAlong = Float32Vec3Dot(&sPush, &psSpring->sAlong);
	sPush -= psSpring->sAlong * (fAlong * (1.0f - psSpring->fKeep));
	return sPush;
}


//////////////////////////////////////////////////////////////////////////
//
// What its own small movements come to at the most.  Leaves shake along the wind, and a cloth ripples to its sides, whichever way the wind blows.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwaySprings::GetFlutter(SSwayLayer* psLayer, SSwaySpring* psSpring, SFloat32Vec3 sWind)
{
	float32	fStrength;

	fStrength = sWind.Magnitude();
	if ((psLayer->eHold == SWH_Sheet) || (psLayer->eHold == SWH_Canopy))
	{
		return SFloat32Vec3(0.0f, 0.0f, psSpring->fFlutter * fStrength);
	}
	if (psLayer->eHold == SWH_Cloth)
	{
		return SFloat32Vec3(-psSpring->sAlong.y * psSpring->fFlutter * fStrength, psSpring->sAlong.x * psSpring->fFlutter * fStrength, 0.0f);
	}
	sWind *= psSpring->fFlutter / fmaxf(1.0f, fStrength);
	return sWind;
}


//////////////////////////////////////////////////////////////////////////
//
// It begins where the wind there was then would hold it.  By the time it's seen it's as if it had always been in the wind.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::Begin(CSwayWind* pcWind)
{
	SSwaySpring*	psSpring;
	int64			iTime;
	int32			i;

	iTime = miTime;
	for (i = SWAY_KEPT - 1; i >= 0; i--)
	{
		miTime = iTime - i * SWAY_STEP;
		KeepWinds(pcWind, NULL);
	}
	msLean.Init(0.0f, 0.0f, 0.0f);
	msLeanSpeed.Init(0.0f, 0.0f, 0.0f);
	for (i = 0; i < mpcView->NumLayers(); i++)
	{
		psSpring = masSprings.Get(i);
		if (psSpring->fMass > 0.0f)
		{
			psSpring->sMoved = GetPush(mpcView->Get(i), psSpring, GetWind(mpcView->Get(i), psSpring)) / psSpring->fSpring;
			psSpring->sSpeed.Init(0.0f, 0.0f, 0.0f);
			psSpring->fRise = 0.0f;
			psSpring->fRiseSpeed = 0.0f;
			if (!mbBare)
			{
				msLean += psSpring->sMoved * (psSpring->fHeight * psSpring->fSpring * mfPull / mfSpring);
			}
		}
	}
	msLean.z = 0.0f;
	mbMoved = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::Step(void)
{
	SSwaySpring*	psSpring;
	SFloat32Vec3	sWind;
	SFloat32Vec3	sAgainst;	//The same, as it's felt by what's going along with it.
	SFloat32Vec3	sPush;
	SFloat32Vec3	sBack;
	SFloat32Vec3	sPull;		//What the branches do to the trunk.
	float32			fPassed;	//In seconds.
	float32			fTime;
	int32			i;

	fPassed = SWAY_STEP / 1000.0f;
	fTime = (float32)(miTime % 8000) / 1000.0f;
	sPull.Init(0.0f, 0.0f, 0.0f);
	for (i = 0; i < mpcView->NumLayers(); i++)
	{
		psSpring = masSprings.Get(i);
		if (psSpring->fMass > 0.0f)
		{
			sWind = GetWind(mpcView->Get(i), psSpring);
			psSpring->sFlutter = GetFlutter(mpcView->Get(i), psSpring, sWind);
			sAgainst = sWind;
			sAgainst -= psSpring->sSpeed / fmaxf(SWAY_SPEED * mfScale, SWAY_LEAST_SPEED * psSpring->fPush / psSpring->fMass);
			sPush = GetPush(mpcView->Get(i), psSpring, sAgainst);
			sBack = psSpring->sMoved * -psSpring->fSpring - psSpring->sSpeed * psSpring->fDamping;
			sPull -= sBack * (psSpring->fHeight * mfPull);
			psSpring->sSpeed += (sPush + sBack) * (fPassed / psSpring->fMass);
			psSpring->sMoved += psSpring->sSpeed * fPassed;
			psSpring->fRiseSpeed += (psSpring->fBounce * sPush.Magnitude() / psSpring->fMass * sinf(fTime * psSpring->fRiseTurn + psSpring->fTurn) - psSpring->fRiseSpring * psSpring->fRise -
				psSpring->fRiseDamping * psSpring->fRiseSpeed) * fPassed;
			psSpring->fRise += psSpring->fRiseSpeed * fPassed;
		}
	}
	if (!mbBare)
	{
		sPull.z = 0.0f;
		msLeanSpeed += (sPull - msLean * mfSpring - msLeanSpeed * mfDamping) * (fPassed / mfMass);
		msLean += msLeanSpeed * fPassed;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tree that's new, or hasn't been seen for as long as it would take to forget, begins some time ago.
//
//////////////////////////////////////////////////////////////////////////
void CSwaySprings::MoveTo(CSwayWind* pcWind, int64 iMilliseconds, const SFloat32Vec2* psStirs)
{
	int64	iTo;

	iTo = iMilliseconds / SWAY_STEP * SWAY_STEP;
	if (!mbMoved || (iTo < miTime) || (iTo - miTime > miBefore))
	{
		miTime = iTo - miBefore / SWAY_STEP * SWAY_STEP;
		Begin(pcWind);
	}
	while (miTime < iTo)
	{
		miTime += SWAY_STEP;
		KeepWinds(pcWind, psStirs);
		Step();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far a spring has its middle at a corner, with its own small movements there, and those alone.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwaySprings::GetSwung(SSwaySpring* psSpring, SSwayCorner* psCorner)
{
	SFloat32Vec3	sSwung;

	sSwung = GetShaken(psSpring, psCorner);
	sSwung += psSpring->sMoved;
	return sSwung;
}
SFloat32Vec3 CSwaySprings::GetShaken(SSwaySpring* psSpring, SSwayCorner* psCorner)
{
	SFloat32Vec3	sShaken;
	float32			fRipple;

	fRipple = (float32)(miTime % 1000) / 1000.0f * ONCE_ROUND * psSpring->fRipples + psCorner->fHigh * psSpring->fRippleUp + psCorner->fAcross * psSpring->fRippleAcross - psSpring->fTurn;
	sShaken = psSpring->sFlutter * sinf(fRipple);
	return sShaken;
}


//////////////////////////////////////////////////////////////////////////
//
// A canopy's all one piece: it goes down on the side away from the wind as far as it comes up on the other.  Only its rim flutters.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwaySprings::GetTipped(SSwayLayer* psLayer, SSwaySpring* psSpring, SSwayCorner* psCorner)
{
	SFloat32Vec3	sTip;		//In radians, away from the wind.
	SFloat32Vec3	sLong;
	SFloat32Vec3	sMoved;

	sLong = psLayer->sMiddle - psLayer->sJoint;
	sTip = psSpring->sMoved / (sLong.Magnitude() * 2.0f);
	sMoved = sTip * psCorner->sFromJoint.z;
	sMoved.z = -(sTip.x * psCorner->sFromJoint.x + sTip.y * psCorner->sFromJoint.y);
	sMoved += GetShaken(psSpring, psCorner) * psCorner->fWeight;
	return sMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// A group goes with the trunk where it leaves it, and swings from there.  A small plant bends by its own spring and its other part's.
// A hedge's leaves shake as its first end's do, but not where it meets another piece.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSwaySprings::GetMoved(int32 iLayer, SSwayCorner* psCorner)
{
	SSwaySpring*	psSpring;
	SFloat32Vec3	sMoved;
	SFloat32Vec3	sNow;		//From the joint.
	float32			fLong;
	float32			fNow;

	psSpring = masSprings.Get(iLayer);
	sMoved = msLean * psCorner->fLean;
	fLong = psCorner->sFromJoint.Magnitude();
	if (mpcView->Get(iLayer)->eHold == SWH_Sheet)
	{
		sMoved += GetSwung(psSpring, psCorner) * psCorner->fWeight;
	}
	else if (mpcView->Get(iLayer)->eHold == SWH_Canopy)
	{
		sMoved += GetTipped(mpcView->Get(iLayer), psSpring, psCorner);
	}
	else if ((psSpring->fMass > 0.0f) && (psCorner->fWeight + psCorner->fPartWeight > 0.0f) && (fLong > 0.0f))
	{
		if (mpcView->Get(iLayer)->eHold == SWH_Hedge)
		{
			sNow = psCorner->sFromJoint + psSpring->sMoved * psCorner->fWeight + masSprings.Get(iLayer + 1)->sMoved * psCorner->fPartWeight + GetShaken(psSpring, psCorner) * psCorner->fShake;
		}
		else
		{
			sNow = GetSwung(psSpring, psCorner);
			sNow.z += psSpring->fRise;
			sNow = psCorner->sFromJoint + sNow * psCorner->fWeight;
		}
		if ((psCorner->fPartWeight > 0.0f) && (mpcView->Get(iLayer)->eHold != SWH_Hedge))
		{
			sNow += GetSwung(masSprings.Get(iLayer + 1), psCorner) * psCorner->fPartWeight;
		}
		fNow = sNow.Magnitude();
		if (fNow > 0.0f)
		{
			sMoved += sNow * (fLong / fNow) - psCorner->sFromJoint;
		}
	}
	return sMoved;
}

