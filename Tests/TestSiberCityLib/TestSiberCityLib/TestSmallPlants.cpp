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
#include "SiberCityLib/AreaSways.h"
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"


#define PLANTS_LATER		20000
#define PLANTS_MOMENTS		100		//A twentieth of a second apart.
#define PLANTS_CITY			160
#define PLANTS_AREA_WIDE	400
#define PLANTS_AREA_HIGH	300


//One that's as strong all the time but for when it begins: there's none until then.
class CLateWind : public CSwayWind
{
public:
	SFloat32Vec2	msWind;
	int64			miFrom;

	void			Init(float32 x, float32 y, int64 iFrom);
	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);
};


//A city's pictures, and one small plant's of them in one turn, as a view.
class CPlantFixture
{
public:
	CCity			mcCity;
	CPictureStore	mcStore;
	CSwayView		mcView;
	CDepthPicture	mcDepths;
	SPropPicture*	mpsPicture;
	SInt32Vec2		msHome;
	SInt32Vec2		msFrom;			//Where the view is on the prop's picture, less the room round what's drawn of it.

	void	Init(void);
	void	Kill(void);
	void	Cut(const SSmallPlant* psPlant, uint8 uiTurn);
	void	Drop(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLateWind::Init(float32 x, float32 y, int64 iFrom)
{
	msWind.Init(x, y);
	miFrom = iFrom;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CLateWind::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds) { return (iMilliseconds >= miFrom) ? msWind : SFloat32Vec2(0.0f, 0.0f); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantFixture::Init(void)
{
	mcCity.Init();
	MakeCity(&mcCity, 1, PLANTS_CITY, PLANTS_CITY, CITY_RELIEF);
	mcStore.Init(mcCity.GetGrid(), mcCity.GetPictures(), TEST_PICTURES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantFixture::Kill(void)
{
	mcStore.Kill();
	mcCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantFixture::Cut(const SSmallPlant* psPlant, uint8 uiTurn)
{
	CPlantCutter	cCutter;
	size			uiPicture;

	uiPicture = mcStore.GetPropPictures()->Find(psPlant->uiProp, uiTurn);
	mpsPicture = mcStore.GetPropPictures()->Get(uiPicture);
	msHome = mcCity.GetGrid()->GetPropTable()->Get(psPlant->uiProp)->asHomes[uiTurn];
	mcDepths.Init();
	mcStore.GetPropPictures()->DrawDepths(&mcDepths, uiPicture);
	cCutter.Cut(&mcView, psPlant, mpsPicture, &mcDepths, msHome);
	msFrom = GetFineScreenPlace(SInt32Vec3(msHome.x, msHome.y, 0));
	msFrom.Init(mcView.GetCorner().x - msFrom.x - mpsPicture->sCorner.x - SWAY_BESIDE, mcView.GetCorner().y - msFrom.y - mpsPicture->sCorner.y - SWAY_ABOVE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlantFixture::Drop(void)
{
	mcView.Kill();
	mcDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The left corner of the plant's card that's the highest up.
//
//////////////////////////////////////////////////////////////////////////
static SSwayCorner* GetTop(CSwayView* pcView) { return pcView->Get(0)->masCorners.Get(0); }


//////////////////////////////////////////////////////////////////////////
//
// What's longer than a person is high has two springs, one over the other.  What isn't has one.  Each half of one in halves
// has its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantParts(CPlantFixture* pcFixture)
{
	const SSmallPlant*	psPlant;
	SSwayCorner*		psCorner;
	float32				fBend;		//How high it bends from: a sapling does from its stake's top.
	size				ui;
	size				uiCorner;
	uint8				uiTurn;

	for (ui = 0; ui < NumSmallPlants(); ui++)
	{
		psPlant = GetSmallPlant(ui);
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			pcFixture->Cut(psPlant, uiTurn);
			AssertInt(((psPlant->uiProp == PR_Weeds) || (psPlant->eHold == SWH_Bags)) ? 1 : (psPlant->bHalves ? 4 : 2) + ((psPlant->eHold == SWH_Sapling) ? 1 : 0), pcFixture->mcView.NumLayers());
			AssertInt(psPlant->eHold, pcFixture->mcView.Get(0)->eHold);
			if (pcFixture->mcView.NumLayers() > 1)
			{
				AssertInt(SWH_PlantPart, pcFixture->mcView.Get(1)->eHold);
				AssertTrue(pcFixture->mcView.Get(1)->sJoint.z > 3.0f);
			}
			fBend = pcFixture->mcView.GetHigh();
			for (uiCorner = 0; uiCorner < pcFixture->mcView.Get(0)->masCorners.NumElements(); uiCorner++)
			{
				fBend = fminf(fBend, pcFixture->mcView.GetHigh() - pcFixture->mcView.Get(0)->masCorners.Get(uiCorner)->fHigh);
			}
			for (uiCorner = 0; uiCorner < pcFixture->mcView.Get(0)->masCorners.NumElements(); uiCorner++)
			{
				psCorner = pcFixture->mcView.Get(0)->masCorners.Get(uiCorner);
				AssertTrue((psCorner->fHigh > 0.0f) || ((psCorner->fWeight == 0.0f) && (psCorner->fPartWeight == 0.0f)));
				AssertTrue((psCorner->fPartWeight == 0.0f) || (fBend + psCorner->fHigh > pcFixture->mcView.Get(1)->sJoint.z * 0.7f));
			}
			pcFixture->Drop();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a view's pixels, and of how near they are, aren't its prop's own.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnlike(CPlantFixture* pcFixture, CSwayPicture* pcPicture)
{
	ARGB32	sPixel;
	int32	iUnlike;
	int32	x;
	int32	y;

	iUnlike = 0;
	for (y = 0; y < pcFixture->mpsPicture->cColours.GetHeight(); y++)
	{
		for (x = 0; x < pcFixture->mpsPicture->cColours.GetWidth(); x++)
		{
			sPixel = pcPicture->Get(x - pcFixture->msFrom.x, y - pcFixture->msFrom.y);
			iUnlike += (sPixel != pcFixture->mpsPicture->cColours.Get(x, y)) ? 1 : 0;
			iUnlike += ((sPixel != COLOUR_CLEAR) && (pcFixture->mcDepths.Get(x, y) != 0) && (pcPicture->GetDepth(x - pcFixture->msFrom.x, y - pcFixture->msFrom.y) !=
				pcFixture->mcDepths.Get(x, y) - 1 + (pcFixture->msHome.x + pcFixture->msHome.y) * DEPTH_UNITS)) ? 1 : 0;
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// With no wind it's the prop's own picture, to the pixel and as near, from every side.  In a wind it isn't, but as much of it's there and it's still where it
// comes up.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantPictures(CPlantFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CSwayPicture	cPicture;
	CLateWind		cWind;
	SInt32Vec2		sSize;
	int32			iPainted;
	int32			iNow;
	int32			iFootUnlike;
	int32			iMoment;
	int32			x;
	int32			y;
	size			ui;
	uint8			uiTurn;

	for (ui = 0; ui < NumSmallPlants(); ui++)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			pcFixture->Cut(GetSmallPlant(ui), uiTurn);
			cPicture.Init();
			cPicture.Draw(&pcFixture->mcView, NULL);
			AssertInt(0, CountUnlike(pcFixture, &cPicture));
			cWind.Init(0.0f, 0.0f, 0);
			cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
			cSprings.MoveTo(&cWind, PLANTS_LATER);
			cPicture.Draw(&pcFixture->mcView, &cSprings);
			AssertInt(0, CountUnlike(pcFixture, &cPicture));

			sSize = cPicture.GetSize();
			iPainted = 0;
			for (y = 0; y < sSize.y; y++)
			{
				for (x = 0; x < sSize.x; x++)
				{
					iPainted += (cPicture.Get(x, y) != COLOUR_CLEAR) ? 1 : 0;
				}
			}
			cWind.Init(3.0f, 2.0f, 0);
			for (iMoment = 0; iMoment < PLANTS_MOMENTS; iMoment += 10)
			{
				cSprings.MoveTo(&cWind, PLANTS_LATER * 2 + iMoment * 50);
				cPicture.Draw(&pcFixture->mcView, &cSprings);
				AssertTrue(CountUnlike(pcFixture, &cPicture) > 50);
				iNow = 0;
				iFootUnlike = 0;
				for (y = 0; y < sSize.y; y++)
				{
					for (x = 0; x < sSize.x; x++)
					{
						iNow += (cPicture.Get(x, y) != COLOUR_CLEAR) ? 1 : 0;
						iFootUnlike += ((y >= sSize.y - SWAY_ABOVE - 2) && (x >= SWAY_BESIDE) && (x < sSize.x - SWAY_BESIDE) &&
							(cPicture.Get(x, y) != pcFixture->mpsPicture->cColours.Get(x + pcFixture->msFrom.x, y + pcFixture->msFrom.y))) ? 1 : 0;
					}
				}
				AssertTrue((iNow > iPainted * 3 / 5) && (iNow < iPainted * 5 / 4));		//It covers fewer rows as it leans.
				AssertInt(0, iFootUnlike);
			}
			cSprings.Kill();
			cPicture.Kill();
			pcFixture->Drop();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way that it leans is the wind's, and it gets no longer.  One in the next game cell doesn't do the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantWinds(CPlantFixture* pcFixture)
{
	static const SFloat32Vec2	asWinds[] = {SFloat32Vec2(4.0f, 0.0f), SFloat32Vec2(-4.0f, 0.0f), SFloat32Vec2(0.0f, 4.0f), SFloat32Vec2(0.0f, -4.0f)};
	CSwaySprings				cSprings;
	CSwaySprings				cBeside;
	CLateWind					cWind;
	SSwayCorner*				psTop;
	SFloat32Vec3				sMoved;
	SFloat32Vec3				sNow;
	float32						fAlong;
	float32						fApart;
	int32						iMoment;
	size						ui;
	size						uiWind;

	for (ui = 0; ui < NumSmallPlants(); ui++)
	{
		pcFixture->Cut(GetSmallPlant(ui), 0);
		psTop = GetTop(&pcFixture->mcView);
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
		cBeside.Init(&pcFixture->mcView, SInt32Vec3(88, 80, 16), false);
		for (uiWind = 0; uiWind < sizeof(asWinds) / sizeof(asWinds[0]); uiWind++)
		{
			cWind.Init(asWinds[uiWind].x, asWinds[uiWind].y, 0);
			fAlong = 0.0f;
			fApart = 0.0f;
			for (iMoment = 0; iMoment < PLANTS_MOMENTS; iMoment++)
			{
				cSprings.MoveTo(&cWind, PLANTS_LATER * ((int32)uiWind + 1) + iMoment * 50);
				cBeside.MoveTo(&cWind, PLANTS_LATER * ((int32)uiWind + 1) + iMoment * 50);
				sMoved = cSprings.GetMoved(0, psTop);
				sNow = psTop->sFromJoint;
				sNow += sMoved;
				AssertTrue(fabsf(sNow.Magnitude() - psTop->fHigh) < 0.01f);
				fAlong += (sMoved.x * asWinds[uiWind].x + sMoved.y * asWinds[uiWind].y) / (4.0f * PLANTS_MOMENTS);
				sMoved -= cBeside.GetMoved(0, psTop);
				fApart = fmaxf(fApart, sMoved.Magnitude());
			}
			AssertTrue((GetSmallPlant(ui)->eHold == SWH_Bags) ? ((fAlong > 0.0f) && (fAlong < psTop->fHigh * 0.1f)) : ((fAlong > psTop->fHigh * 0.1f) && (fAlong < psTop->fHigh * 0.8f)));
			AssertTrue(fApart > 0.1f);
		}
		cBeside.Kill();
		cSprings.Kill();
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The strongest wind there is doesn't throw it farther than it's long, or have it jump about.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantStorms(CPlantFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CLateWind		cWind;
	SSwayCorner*	psTop;
	SFloat32Vec3	sMoved;
	SFloat32Vec3	sBefore;
	float32			fJump;
	int32			iMoment;
	size			ui;

	for (ui = 0; ui < NumSmallPlants(); ui++)
	{
		pcFixture->Cut(GetSmallPlant(ui), 0);
		psTop = GetTop(&pcFixture->mcView);
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
		cWind.Init(40.0f, 20.0f, 0);
		sBefore.Init(0.0f, 0.0f, 0.0f);
		fJump = 0.0f;
		for (iMoment = 0; iMoment < PLANTS_MOMENTS * 4; iMoment++)
		{
			cSprings.MoveTo(&cWind, PLANTS_LATER + iMoment * SWAY_STEP);
			sMoved = cSprings.GetMoved(0, psTop);
			AssertTrue(sMoved.Magnitude() < psTop->fHigh * 1.5f);		//It isn't, if it's not a number.
			sBefore -= sMoved;
			fJump = (iMoment > 0) ? fmaxf(fJump, sBefore.Magnitude()) : fJump;
			sBefore = sMoved;
		}
		AssertTrue(fJump < psTop->fHigh * 0.15f);
		cSprings.Kill();
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// When a wind begins the lower part of a long plant's half way before the upper one is.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantUpperLater(CPlantFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CLateWind		cWind;
	SSwayCorner		sLower;
	SSwayCorner		sUpper;
	int32			iLower;		//The step that each gets there in.
	int32			iUpper;
	int32			iStep;
	float32			fLowerMost;
	float32			fUpperMost;
	int32			iPass;		//How far they go is found first.

	pcFixture->Cut(GetSmallPlant(2), 0);
	AssertInt(PR_Reeds, GetSmallPlant(2)->uiProp);
	sLower = *GetTop(&pcFixture->mcView);
	sLower.fWeight = 1.0f;
	sLower.fPartWeight = 0.0f;
	sUpper = sLower;
	sUpper.fWeight = 0.0f;
	sUpper.fPartWeight = 1.0f;
	cWind.Init(4.0f, 0.0f, PLANTS_LATER);
	fLowerMost = 0.0f;
	fUpperMost = 0.0f;
	iLower = 0;
	iUpper = 0;
	for (iPass = 0; iPass < 2; iPass++)
	{
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
		cSprings.MoveTo(&cWind, PLANTS_LATER - SWAY_STEP);
		for (iStep = 1; iStep <= 60; iStep++)
		{
			cSprings.MoveTo(&cWind, PLANTS_LATER + iStep * SWAY_STEP);
			if (iPass == 0)
			{
				fLowerMost = fmaxf(fLowerMost, cSprings.GetMoved(0, &sLower).x);
				fUpperMost = fmaxf(fUpperMost, cSprings.GetMoved(0, &sUpper).x);
				continue;
			}
			iLower = ((iLower == 0) && (cSprings.GetMoved(0, &sLower).x > fLowerMost / 2.0f)) ? iStep : iLower;
			iUpper = ((iUpper == 0) && (cSprings.GetMoved(0, &sUpper).x > fUpperMost / 2.0f)) ? iStep : iUpper;
		}
		cSprings.Kill();
	}
	AssertTrue(fUpperMost > fLowerMost);
	AssertTrue((iLower > 0) && (iLower < iUpper));
	pcFixture->Drop();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a layer's pixels aren't joined to its lowest rows, through others of its own.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountLoose(SSwayLayer* psLayer)
{
	CArrayTemplate<int32>	aiJoined;
	int32					iPainted;
	int32					iAt;
	int32					x;
	int32					y;
	int32					i;
	size					ui;

	iPainted = 0;
	aiJoined.Init();
	for (i = 0; i < (int32)psLayer->masPixels.NumElements(); i++)
	{
		if (*psLayer->masPixels.Get(i) != COLOUR_CLEAR)
		{
			iPainted++;
			if (i / psLayer->sSize.x >= psLayer->sSize.y - 3)
			{
				aiJoined.Add(&i);
				*psLayer->masPixels.Get(i) = COLOUR_CLEAR;
			}
		}
	}
	for (ui = 0; ui < aiJoined.NumElements(); ui++)
	{
		iAt = *aiJoined.Get(ui);
		for (i = 0; i < 9; i++)
		{
			x = iAt % psLayer->sSize.x + i % 3 - 1;
			y = iAt / psLayer->sSize.x + i / 3 - 1;
			if ((x >= 0) && (y >= 0) && (x < psLayer->sSize.x) && (y < psLayer->sSize.y) && (*psLayer->masPixels.Get((size)y * psLayer->sSize.x + x) != COLOUR_CLEAR))
			{
				iAt = y * psLayer->sSize.x + x;
				aiJoined.Add(&iAt);
				*psLayer->masPixels.Get(iAt) = COLOUR_CLEAR;
				iAt = *aiJoined.Get(ui);
			}
		}
	}
	iPainted -= (int32)aiJoined.NumElements();
	aiJoined.Kill();
	return iPainted;
}


//////////////////////////////////////////////////////////////////////////
//
// The line between two halves goes between stems, however they lean, and doesn't take the top off one.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantLine(void)
{
	CColourPicture	cPicture;
	CPlantHalves	cHalves;
	int32			iWrong;
	int32			x;
	int32			y;

	cPicture.Init(40, 50);
	for (y = 0; y < 50; y++)
	{
		x = 10 + (49 - y) / 4;		//Two stems that lean to the right, 8 apart.
		cPicture.Set(x, y, GetColour(0x708040));
		cPicture.Set(x + 1, y, GetColour(0x708040));
		cPicture.Set(x + 8, y, GetColour(0x708040));
		cPicture.Set(x + 9, y, GetColour(0x708040));
	}
	cHalves.Init(&cPicture, 10, 0, 32, 50);
	iWrong = 0;
	for (y = 0; y < 50; y++)
	{
		x = 10 + (49 - y) / 4;
		iWrong += (cHalves.IsRight(x, y) || cHalves.IsRight(x + 1, y) || !cHalves.IsRight(x + 8, y) || !cHalves.IsRight(x + 9, y)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cHalves.Kill();
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tall weed's halves are each a good part of it with nothing cut off, and their tops don't move together.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantHalves(CPlantFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CLateWind		cWind;
	SSwayCorner		sTop;
	SFloat32Vec3	sApart;
	float32			fMost;
	float32			fAll;
	int32			aiPainted[2];
	int32			iMoment;
	int32			i;
	size			ui;
	uint8			uiTurn;

	AssertInt(PR_TallWeeds, GetSmallPlant(1)->uiProp);
	AssertTrue(GetSmallPlant(1)->bHalves);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		pcFixture->Cut(GetSmallPlant(1), uiTurn);
		AssertInt(4, pcFixture->mcView.NumLayers());
		AssertTrue(pcFixture->mcView.Get(0)->sMiddle.x < pcFixture->mcView.Get(2)->sMiddle.x);

		sTop = *GetTop(&pcFixture->mcView);
		cWind.Init(3.0f, 2.0f, 0);
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80 + uiTurn * 8, 80, 16), false);
		fMost = 0.0f;
		fAll = 0.0f;
		for (iMoment = 0; iMoment < PLANTS_MOMENTS; iMoment++)
		{
			cSprings.MoveTo(&cWind, PLANTS_LATER + iMoment * 50);
			sApart = cSprings.GetMoved(0, &sTop);
			sApart -= cSprings.GetMoved(2, &sTop);
			fMost = fmaxf(fMost, sApart.Magnitude());
			fAll += sApart.Magnitude() / PLANTS_MOMENTS;
		}
		AssertTrue(fMost > 0.8f);
		AssertTrue(fAll > 0.3f);
		cSprings.Kill();

		for (i = 0; i < 2; i++)
		{
			AssertInt(SWH_Plant, pcFixture->mcView.Get(i * 2)->eHold);
			AssertInt(SWH_PlantPart, pcFixture->mcView.Get(i * 2 + 1)->eHold);
			aiPainted[i] = 0;
			for (ui = 0; ui < pcFixture->mcView.Get(i * 2)->masPixels.NumElements(); ui++)
			{
				aiPainted[i] += (*pcFixture->mcView.Get(i * 2)->masPixels.Get(ui) != COLOUR_CLEAR) ? 1 : 0;
			}
			AssertInt(0, CountLoose(pcFixture->mcView.Get(i * 2)));
		}
		AssertTrue((aiPainted[0] > aiPainted[1] / 2) && (aiPainted[1] > aiPainted[0] / 2));
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell that the most weeds are round.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindWeeds(CCityGrid* pcGrid)
{
	SCityProp*	psProps;
	SInt32Vec2	sMost;
	int32		iMost;
	int32		iWeeds;
	int32		x;
	int32		y;
	int32		i;
	size		uiProps;
	size		ui;

	iMost = 0;
	for (y = 16; y < PLANTS_CITY - 16; y += 4)
	{
		for (x = 16; x < PLANTS_CITY - 16; x += 4)
		{
			iWeeds = 0;
			for (i = 0; i < 36; i++)
			{
				uiProps = pcGrid->GetProps(x + i % 6 - 3, y + i / 6 - 3, &psProps);
				for (ui = 0; ui < uiProps; ui++)
				{
					iWeeds += (psProps[ui].uiProp == PR_Weeds) ? 1 : 0;
				}
			}
			if (iWeeds > iMost)
			{
				iMost = iWeeds;
				sMost.Init(x, y);
			}
		}
	}
	AssertTrue(iMost > 2);
	return sMost;
}


//////////////////////////////////////////////////////////////////////////
//
// Each weed that's in view is found once, and is the same one when the area's chosen again.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlantArea(CPlantFixture* pcFixture)
{
	CAreaSways			cSways;
	Ptr<CCityArea>		pArea;
	SInt32Vec2			sMiddle;
	SAreaSway*			psSway;
	SAreaSway*			psOther;
	SAreaSway*			psFirst;
	size				uiSways;
	size				ui;
	size				uiOther;
	int32				iWeeds;

	sMiddle = FindWeeds(pcFixture->mcCity.GetGrid());
	pArea = OTMalloc<CCityArea>(pcFixture->mcCity.GetGrid(), &pcFixture->mcStore, PLANTS_AREA_WIDE, PLANTS_AREA_HIGH);
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cSways.Init(pcFixture->mcCity.GetGrid(), &pcFixture->mcStore, TEST_PICTURES);
	cSways.Find(pArea, NULL);
	uiSways = cSways.NumSways();
	iWeeds = 0;
	psFirst = NULL;
	for (ui = 0; ui < uiSways; ui++)
	{
		psSway = cSways.GetSway(ui);
		AssertInt(psSway->psKind->eFrom == SWF_Files ? psSway->iShown : 1, psSway->iShown);
		if (psSway->psKind->uiProp == PR_Weeds)
		{
			AssertInt(SWF_Plant, psSway->psKind->eFrom);
			psFirst = (psFirst == NULL) ? psSway : psFirst;
			iWeeds++;
		}
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			psOther = cSways.GetSway(uiOther);
			AssertFalse((psOther->psKind == psSway->psKind) && (psOther->sCell == psSway->sCell) && (psOther->uiTurn == psSway->uiTurn));
		}
	}
	AssertTrue(iWeeds > 2);
	AssertNotNull(psFirst);

	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(1, 0), CITY_AREA_OWN_GROUND);
	cSways.Find(pArea, NULL);
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cSways.Find(pArea, NULL);
	AssertSize(uiSways, cSways.NumSways());
	for (ui = 0; (ui < cSways.NumSways()) && (cSways.GetSway(ui) != psFirst); ui++)
	{
	}
	AssertTrue(ui < cSways.NumSways());
	cSways.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSmallPlants(void)
{
	CPlantFixture	cFixture;

	BeginTests();

	ObjectsInit();
	cFixture.Init();
	TestPlantParts(&cFixture);
	TestPlantLine();
	TestPlantHalves(&cFixture);
	TestPlantPictures(&cFixture);
	TestPlantWinds(&cFixture);
	TestPlantStorms(&cFixture);
	TestPlantUpperLater(&cFixture);
	TestPlantArea(&cFixture);
	cFixture.Kill();
	ObjectsKill(false);

	TestStatistics();
}

