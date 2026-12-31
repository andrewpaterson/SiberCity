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


#define HEDGES_CITY		224
#define HEDGES_LATER	20000
#define HEDGES_MOMENTS	60		//A twentieth of a second apart.
#define HEDGES_WIDE		400
#define HEDGES_HIGH		300


//One that's not the same everywhere.
class CUnevenWind : public CSwayWind
{
public:
	float32	mfStrength;

	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);
};


//A city's pictures, and one prop's of them in one turn, as a view.
class CHedgeFixture
{
public:
	CCity				mcCity;
	CPictureStore		mcStore;
	CSwayView			mcView;
	CDepthPicture		mcDepths;
	SPropPicture*		mpsPicture;
	const SPropShape*	mpsShape;
	SInt32Vec2			msFrom;			//Where the view is on the prop's picture, less the room round what's drawn of it.

	void	Init(void);
	void	Kill(void);
	void	Cut(uint16 uiProp, uint8 uiTurn, bool bDead = false);
	void	Drop(void);
	int32	CountUnlike(CSwayPicture* pcPicture);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CUnevenWind::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds)
{
	return SFloat32Vec2(mfStrength * (2.0f + sinf((float32)sPlace.x * 0.7f + (float32)iMilliseconds / 400.0f)), mfStrength * (1.0f + cosf((float32)sPlace.y * 0.5f)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHedgeFixture::Init(void)
{
	mcCity.Init();
	MakeCity(&mcCity, 1, HEDGES_CITY, HEDGES_CITY, CITY_RELIEF);
	mcStore.Init(mcCity.GetGrid(), mcCity.GetPictures(), TEST_PICTURES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHedgeFixture::Kill(void)
{
	mcStore.Kill();
	mcCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHedgeFixture::Cut(uint16 uiProp, uint8 uiTurn, bool bDead)
{
	CHedgeCutter		cHedge;
	CFlowerBedCutter	cBed;
	SInt32Vec2			sHome;
	size				uiPicture;

	uiPicture = mcStore.GetPropPictures()->Find(uiProp, uiTurn);
	mpsPicture = mcStore.GetPropPictures()->Get(uiPicture);
	mpsShape = mcCity.GetGrid()->GetPropTable()->Get(uiProp);
	mcDepths.Init();
	mcStore.GetPropPictures()->DrawDepths(&mcDepths, uiPicture);
	if (IsHedge(uiProp))
	{
		cHedge.Cut(&mcView, mpsShape, uiTurn, bDead, mpsPicture, &mcDepths);
	}
	else
	{
		cBed.Cut(&mcView, mpsShape, uiTurn, mpsPicture, &mcDepths);
	}
	sHome = mpsShape->asHomes[uiTurn];
	msFrom = GetFineScreenPlace(SInt32Vec3(sHome.x, sHome.y, 0));
	msFrom.Init(mcView.GetCorner().x - msFrom.x - mpsPicture->sCorner.x - SWAY_BESIDE, mcView.GetCorner().y - msFrom.y - mpsPicture->sCorner.y - SWAY_ABOVE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHedgeFixture::Drop(void)
{
	mcView.Kill();
	mcDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the view's pixels aren't its prop's own.
//
//////////////////////////////////////////////////////////////////////////
int32 CHedgeFixture::CountUnlike(CSwayPicture* pcPicture)
{
	int32	iUnlike;
	int32	x;
	int32	y;

	iUnlike = 0;
	for (y = 0; y < mpsPicture->cColours.GetHeight(); y++)
	{
		for (x = 0; x < mpsPicture->cColours.GetWidth(); x++)
		{
			iUnlike += (pcPicture->Get(x - msFrom.x, y - msFrom.y) != mpsPicture->cColours.Get(x, y)) ? 1 : 0;
		}
	}
	return iUnlike;
}


//////////////////////////////////////////////////////////////////////////
//
// With no wind each is the prop's own picture, to the pixel.  In a wind it isn't.
//
//////////////////////////////////////////////////////////////////////////
static void TestHedgePictures(CHedgeFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CSwayPicture	cPicture;
	CUnevenWind		cWind;
	uint16			uiProp;
	uint8			uiTurn;

	cPicture.Init();
	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		for (uiTurn = 0; (IsHedge(uiProp) || IsFlowerBed(uiProp)) && (uiTurn < PATTERN_TURNS); uiTurn++)
		{
			pcFixture->Cut(uiProp, uiTurn, IsDeadHedge(uiProp));
			AssertInt(2, pcFixture->mcView.NumLayers());
			cPicture.Draw(&pcFixture->mcView, NULL);
			AssertInt(0, pcFixture->CountUnlike(&cPicture));
			cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), SInt32Vec3(88, 80, 16));
			cWind.mfStrength = 0.0f;
			cSprings.MoveTo(&cWind, HEDGES_LATER);
			cPicture.Draw(&pcFixture->mcView, &cSprings);
			AssertInt(0, pcFixture->CountUnlike(&cPicture));
			cWind.mfStrength = 2.0f;
			cSprings.MoveTo(&cWind, HEDGES_LATER * 2);
			cPicture.Draw(&pcFixture->mcView, &cSprings);
			AssertTrue(pcFixture->CountUnlike(&cPicture) > 60);
			cSprings.Kill();
			pcFixture->Drop();
		}
	}
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far a layer's moved at a place on the screen from its game cell's corner: between the corners of its quads, as it's drawn.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 GetMovedAt(CSwayView* pcView, CSwaySprings* pcSprings, float32 x, float32 y)
{
	SSwayLayer*		psLayer;
	SFloat32Vec3	sMoved;
	float32			fPart;
	int32			iQuadX;
	int32			iQuadY;
	int32			i;

	psLayer = pcView->Get(0);
	x = fminf(fmaxf((x - (float32)(pcView->GetCorner().x + psLayer->sCard.x)) / SWAY_QUAD, 0.0f), (float32)psLayer->sQuads.x);
	y = fminf(fmaxf((y - (float32)(pcView->GetCorner().y + psLayer->sCard.y)) / SWAY_QUAD, 0.0f), (float32)psLayer->sQuads.y);
	iQuadX = Lesser((int32)x, psLayer->sQuads.x - 1);
	iQuadY = Lesser((int32)y, psLayer->sQuads.y - 1);
	x -= (float32)iQuadX;
	y -= (float32)iQuadY;
	sMoved.Init(0.0f, 0.0f, 0.0f);
	for (i = 0; i < 4; i++)
	{
		fPart = ((i % 2 == 0) ? 1.0f - x : x) * ((i / 2 == 0) ? 1.0f - y : y);
		sMoved += pcSprings->GetMoved(0, psLayer->masCorners.Get((size)(iQuadY + i / 2) * (psLayer->sQuads.x + 1) + iQuadX + i % 2)) * fPart;
	}
	return sMoved;
}


//////////////////////////////////////////////////////////////////////////
//
// A thin one's isn't as high as others are.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnCard(CSwayView* pcView, SInt32Vec2 sPlace)
{
	SSwayLayer*	psLayer;

	psLayer = pcView->Get(0);
	sPlace -= pcView->GetCorner();
	sPlace -= psLayer->sCard;
	return (sPlace.x >= 0) && (sPlace.y >= 0) && (sPlace.x < psLayer->sSize.x) && (sPlace.y < psLayer->sSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Two pieces next to each other move by the same, all the way up where they meet and over its top, whatever health each is in and however unlike the wind is at their
// other ends.  Their feet stay still.  False if one of them doesn't get as far as the other, as a dead one may not.
//
//////////////////////////////////////////////////////////////////////////
static bool TestHedgeMeets(CHedgeFixture* pcFixture, uint16 uiFirst, uint16 uiSecond, uint8 uiTurn)
{
	CSwaySprings	acSprings[2];
	CSwayView		acViews[2];
	CUnevenWind		cWind;
	SInt32Vec2		asEnds[2];
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	SInt32Vec2		sNext;			//Where the second one is from the first, on the screen.
	SInt32Vec2		sSize;
	SInt32Vec2		sHome;
	SFloat32Vec3	sMoved;
	float32			fMost;
	float32			fApart;
	float32			fFoot;
	float32			fTop;
	float32			x;
	float32			y;
	float32			fAcross;
	bool			bTop;		//They meet higher up than halfway.
	int32			iMoment;
	int32			iUp;
	int32			i;

	sMoved.Init(0.0f, 0.0f, 0.0f);
	for (i = 0; i < 2; i++)
	{
		pcFixture->Cut((i == 0) ? uiFirst : uiSecond, uiTurn, IsDeadHedge((i == 0) ? uiFirst : uiSecond));
		acViews[i] = pcFixture->mcView;
		pcFixture->mcDepths.Kill();
		GetHedgeEnds(pcFixture->mpsShape, uiTurn, &asEnds[0], &asEnds[1]);
		sStep.Init(asEnds[1].x - asEnds[0].x, asEnds[1].y - asEnds[0].y);
		sPlace.Init(400 + sStep.x * i + asEnds[0].x, 400 + sStep.y * i + asEnds[0].y);
		acSprings[i].Init(&acViews[i], SInt32Vec3(sPlace.x, sPlace.y, 16), SInt32Vec3(sPlace.x + sStep.x, sPlace.y + sStep.y, 16));
	}
	sHome = pcFixture->mpsShape->asHomes[uiTurn];
	sSize = pcFixture->mpsShape->asSizes[uiTurn];
	fTop = (float32)(pcFixture->mpsShape->iHeight - 1);
	sNext = GetFineScreenPlace(SInt32Vec3(sStep.x, sStep.y, 0));
	cWind.mfStrength = 3.0f;
	fMost = 0.0f;
	fApart = 0.0f;
	fFoot = 0.0f;
	bTop = false;
	for (iMoment = 0; iMoment < HEDGES_MOMENTS; iMoment++)
	{
		acSprings[0].MoveTo(&cWind, HEDGES_LATER + iMoment * 50);
		acSprings[1].MoveTo(&cWind, HEDGES_LATER + iMoment * 50);
		for (iUp = 0; iUp <= 16; iUp++)
		{
			//Up the near side to the top in the first 8, and then over that to the far side.
			fAcross = (float32)((iUp <= 8) ? 0 : iUp - 8) / 8.0f;
			if (sStep.y == 0)
			{
				x = (float32)PATTERN_SIZE;
				y = (float32)(sHome.y + sSize.y) - fAcross * (float32)sSize.y;
			}
			else
			{
				x = (float32)(sHome.x + sSize.x) - fAcross * (float32)sSize.x;
				y = (float32)PATTERN_SIZE;
			}
			for (i = 0; i < 2; i++)
			{
				sPlace.Init((int32)roundf((x - y) * CELL_HALF_WIDTH / PATTERN_SIZE), (int32)roundf((x + y) * CELL_HALF_HEIGHT / PATTERN_SIZE - fminf((float32)iUp / 8.0f, 1.0f) * fTop * FINE_HEIGHT));
				if (!IsOnCard(&acViews[0], sPlace) || !IsOnCard(&acViews[1], SInt32Vec2(sPlace.x - sNext.x, sPlace.y - sNext.y)))
				{
					continue;
				}
				bTop |= (iUp >= 4) && (iUp <= 12);
				if (i == 0)
				{
					sMoved = GetMovedAt(&acViews[0], &acSprings[0], (float32)sPlace.x, (float32)sPlace.y);
					fMost = fmaxf(fMost, sMoved.Magnitude());
					fFoot = (iUp == 0) ? fmaxf(fFoot, sMoved.Magnitude()) : fFoot;
				}
				else
				{
					sMoved -= GetMovedAt(&acViews[1], &acSprings[1], (float32)(sPlace.x - sNext.x), (float32)(sPlace.y - sNext.y));
					fApart = fmaxf(fApart, sMoved.Magnitude());
				}
			}
		}
	}
	AssertTrue(!bTop || (fMost * CELL_HALF_WIDTH / PATTERN_SIZE > 1.5f));
	AssertTrue(fApart * CELL_HALF_WIDTH / PATTERN_SIZE < 0.5f);		//Of a pixel.
	AssertTrue(fFoot * CELL_HALF_WIDTH / PATTERN_SIZE < 0.5f);
	for (i = 0; i < 2; i++)
	{
		acSprings[i].Kill();
		acViews[i].Kill();
	}
	return bTop;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestHedgesMeet(CHedgeFixture* pcFixture)
{
	int32	iMeet;
	uint16	uiProp;
	uint8	uiTurn;

	iMeet = 0;
	for (uiProp = PR_BoxHedgeLush; uiProp <= PR_HibiscusHedgeDead; uiProp += PR_BarberryHedgeLush - PR_BoxHedgeLush)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			iMeet += TestHedgeMeets(pcFixture, uiProp, uiProp, uiTurn) ? 1 : 0;
			TestHedgeMeets(pcFixture, uiProp, uiProp + PR_BoxHedgeDead - PR_BoxHedgeLush, uiTurn);
			TestHedgeMeets(pcFixture, uiProp + PR_BoxHedgeDying - PR_BoxHedgeLush, uiProp + PR_BoxHedgeWell - PR_BoxHedgeLush, uiTurn);
		}
	}
	AssertTrue(iMeet >= 20);		//A round one doesn't have its top at its ends in every turn.
}


//////////////////////////////////////////////////////////////////////////
//
// How far the middle of a hedge's top goes, on average.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetHedgeMiddle(CHedgeFixture* pcFixture, uint16 uiProp, bool bDead)
{
	CSwaySprings	cSprings;
	CUnevenWind		cWind;
	SSwayCorner*	psCorner;
	SSwayCorner*	psTop;
	float32			fMoved;
	int32			iMoment;
	size			ui;

	pcFixture->Cut(uiProp, 0, bDead);
	psTop = pcFixture->mcView.Get(0)->masCorners.Get(0);
	for (ui = 0; ui < pcFixture->mcView.Get(0)->masCorners.NumElements(); ui++)
	{
		psCorner = pcFixture->mcView.Get(0)->masCorners.Get(ui);
		psTop = (psCorner->fShake > psTop->fShake) ? psCorner : psTop;
	}
	cSprings.Init(&pcFixture->mcView, SInt32Vec3(400, 400, 16), SInt32Vec3(408, 400, 16));
	cWind.mfStrength = 3.0f;
	fMoved = 0.0f;
	for (iMoment = 0; iMoment < HEDGES_MOMENTS; iMoment++)
	{
		cSprings.MoveTo(&cWind, HEDGES_LATER + iMoment * 50);
		fMoved += cSprings.GetMoved(0, psTop).Magnitude() / HEDGES_MOMENTS;
	}
	cSprings.Kill();
	pcFixture->Drop();
	return fMoved;
}
static void TestHedgeDead(CHedgeFixture* pcFixture)
{
	AssertTrue(IsDeadHedge(PR_BoxHedgeDead));
	AssertTrue(IsDeadHedge(PR_HibiscusHedgeDead));
	AssertFalse(IsDeadHedge(PR_HibiscusHedgeDying));
	AssertFalse(IsDeadHedge(PR_BarberryHedgeLush));
	AssertTrue(GetHedgeMiddle(pcFixture, PR_PrivetHedgeDead, true) < GetHedgeMiddle(pcFixture, PR_PrivetHedgeDead, false) * 0.7f);
	AssertTrue(GetHedgeMiddle(pcFixture, PR_PrivetHedgeDead, true) > 0.02f);
}


//////////////////////////////////////////////////////////////////////////
//
// The kerb's outside doesn't move while the flowers nod, and nothing opens in the bed.
//
//////////////////////////////////////////////////////////////////////////
static void TestFlowerBeds(CHedgeFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CSwayPicture	cPicture;
	CUnevenWind		cWind;
	CColourPicture*	pcColours;
	int32			iKerb;
	int32			iMoved;
	int32			iHoles;
	int32			iNods;		//The most pixels that aren't as they are with no wind.
	int32			iFoot;		//The lowest row of a column.
	int32			iMoment;
	int32			x;
	int32			y;
	uint16			uiProp;
	uint8			uiTurn;

	cPicture.Init();
	cWind.mfStrength = 3.0f;
	for (uiProp = PR_FlowerBedPink; uiProp <= PR_FlowerBedViolet; uiProp++)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			pcFixture->Cut(uiProp, uiTurn);
			AssertInt(SWH_Still, pcFixture->mcView.Get(0)->eHold);
			AssertInt(SWH_Flowers, pcFixture->mcView.Get(1)->eHold);
			cSprings.Init(&pcFixture->mcView, SInt32Vec3(400, 400, 16), false);
			pcColours = &pcFixture->mpsPicture->cColours;
			iKerb = 0;
			iMoved = 0;
			iHoles = 0;
			iNods = 0;
			for (iMoment = 0; iMoment < HEDGES_MOMENTS; iMoment += 6)
			{
				cSprings.MoveTo(&cWind, HEDGES_LATER + iMoment * 50);
				cPicture.Draw(&pcFixture->mcView, &cSprings);
				iNods = Greater(iNods, pcFixture->CountUnlike(&cPicture));
				for (x = 0; x < pcColours->GetWidth(); x++)
				{
					for (iFoot = pcColours->GetHeight() - 1; (iFoot > 0) && (pcColours->Get(x, iFoot) == COLOUR_CLEAR); iFoot--)
					{
					}
					for (y = iFoot; (iFoot > 0) && (y > iFoot - 6); y--)
					{
						iKerb++;
						iMoved += (cPicture.Get(x - pcFixture->msFrom.x, y - pcFixture->msFrom.y) != pcColours->Get(x, y)) ? 1 : 0;
					}
					for (y = iFoot; (iFoot > 0) && (y > iFoot - 12); y--)
					{
						iHoles += ((cPicture.Get(x - pcFixture->msFrom.x, y - pcFixture->msFrom.y) == COLOUR_CLEAR) && (pcColours->Get(x, y) != COLOUR_CLEAR)) ? 1 : 0;
					}
				}
			}
			AssertTrue(iKerb > 1000);
			AssertTrue(iNods > 200);
			AssertInt(0, iMoved);
			AssertInt(0, iHoles);
			cSprings.Kill();
			pcFixture->Drop();
		}
	}
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell that the most of them are round.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindHedges(CCityGrid* pcGrid)
{
	SCityProp*	psProps;
	SInt32Vec2	sMost;
	int32		iMost;
	int32		iHedges;
	int32		x;
	int32		y;
	int32		i;
	size		uiProps;
	size		ui;

	iMost = 0;
	sMost.Init(0, 0);
	for (y = 16; y < HEDGES_CITY - 16; y += 2)
	{
		for (x = 16; x < HEDGES_CITY - 16; x += 2)
		{
			iHedges = 0;
			for (i = 0; i < 64; i++)
			{
				uiProps = pcGrid->GetProps(x + i % 8 - 4, y + i / 8 - 4, &psProps);
				for (ui = 0; ui < uiProps; ui++)
				{
					iHedges += IsHedge(psProps[ui].uiProp) ? 1 : 0;
				}
			}
			if (iHedges > iMost)
			{
				iMost = iHedges;
				sMost.Init(x, y);
			}
		}
	}
	AssertTrue(iMost > 3);
	return sMost;
}


//////////////////////////////////////////////////////////////////////////
//
// The strongest wind there is doesn't throw one farther than it's high, or have it jump about.
//
//////////////////////////////////////////////////////////////////////////
static void TestHedgeStorms(CHedgeFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CUnevenWind		cWind;
	SSwayLayer*		psLayer;
	SSwayCorner*	psTop;
	SFloat32Vec3	sMoved;
	SFloat32Vec3	sBefore;
	float32			fJump;
	int32			iMoment;
	size			ui;
	uint16			uiProp;

	cWind.mfStrength = 30.0f;
	for (uiProp = PR_FlowerBedPink; uiProp <= PR_BoxHedgeLush; uiProp += (uiProp == PR_FlowerBedViolet) ? PR_BoxHedgeLush - PR_FlowerBedViolet : 1)
	{
		pcFixture->Cut(uiProp, 0);
		psLayer = pcFixture->mcView.Get(IsHedge(uiProp) ? 0 : 1);
		psTop = psLayer->masCorners.Get(0);
		for (ui = 0; ui < psLayer->masCorners.NumElements(); ui++)
		{
			psTop = (psLayer->masCorners.Get(ui)->sFromJoint.z > psTop->sFromJoint.z) ? psLayer->masCorners.Get(ui) : psTop;
		}
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(400, 400, 16), SInt32Vec3(408, 400, 16));
		sBefore.Init(0.0f, 0.0f, 0.0f);
		fJump = 0.0f;
		for (iMoment = 0; iMoment < 400; iMoment++)
		{
			cSprings.MoveTo(&cWind, HEDGES_LATER + iMoment * SWAY_STEP);
			sMoved = cSprings.GetMoved(IsHedge(uiProp) ? 0 : 1, psTop);
			AssertTrue(sMoved.Magnitude() < psTop->sFromJoint.z);
			sBefore -= sMoved;
			fJump = (iMoment > 0) ? fmaxf(fJump, sBefore.Magnitude()) : fJump;
			sBefore = sMoved;
		}
		AssertTrue(fJump < 0.3f);
		cSprings.Kill();
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's own: two pieces that are in a row there, or go round a corner, feel the wind at one place where they meet.
//
//////////////////////////////////////////////////////////////////////////
static void TestHedgeEnds(CHedgeFixture* pcFixture)
{
	CAreaSways		cSways;
	Ptr<CCityArea>	pArea;
	SAreaSway*		psSway;
	SAreaSway*		psOther;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	SInt32Vec2		asEnds[2][2];
	SInt32Vec3		sPlace;
	int32			iMeet;
	int32			i;
	size			ui;
	size			uiOther;

	sFrom = FindHedges(pcFixture->mcCity.GetGrid());
	pArea = OTMalloc<CCityArea>(pcFixture->mcCity.GetGrid(), &pcFixture->mcStore, HEDGES_WIDE, HEDGES_HIGH);
	pArea->Choose(sFrom, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cSways.Init(pcFixture->mcCity.GetGrid(), &pcFixture->mcStore, TEST_PICTURES);
	cSways.Find(pArea, NULL);
	iMeet = 0;
	for (ui = 0; ui < cSways.NumSways(); ui++)
	{
		psSway = cSways.GetSway(ui);
		for (uiOther = 0; (psSway->psKind->eFrom == SWF_Hedge) && (uiOther < ui); uiOther++)
		{
			psOther = cSways.GetSway(uiOther);
			if (psOther->psKind->eFrom != SWF_Hedge)
			{
				continue;
			}
			AssertInt(2, psSway->cSprings.NumPlaces());
			GetHedgeEnds(pcFixture->mcCity.GetGrid()->GetPropTable()->Get(psSway->psKind->uiProp), psSway->uiTurn, &asEnds[0][0], &asEnds[0][1]);
			GetHedgeEnds(pcFixture->mcCity.GetGrid()->GetPropTable()->Get(psOther->psKind->uiProp), psOther->uiTurn, &asEnds[1][0], &asEnds[1][1]);
			for (i = 0; i < 4; i++)
			{
				sFrom.Init(psSway->sCell.x * PATTERN_SIZE + asEnds[0][i % 2].x, psSway->sCell.y * PATTERN_SIZE + asEnds[0][i % 2].y);
				sTo.Init(psOther->sCell.x * PATTERN_SIZE + asEnds[1][i / 2].x, psOther->sCell.y * PATTERN_SIZE + asEnds[1][i / 2].y);
				if ((sFrom.x == sTo.x) && (sFrom.y == sTo.y))
				{
					sPlace = psSway->cSprings.GetPlace(i % 2);
					AssertTrue(sPlace == psOther->cSprings.GetPlace(i / 2));
					AssertTrue((sPlace.x >= sFrom.x - 1) && (sPlace.x <= sFrom.x) && (sPlace.y >= sFrom.y - 1) && (sPlace.y <= sFrom.y));
					iMeet++;
				}
			}
		}
	}
	AssertTrue(iMeet > 2);
	cSways.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHedgePieces(void)
{
	CHedgeFixture	cFixture;

	BeginTests();

	ObjectsInit();
	cFixture.Init();
	TestHedgePictures(&cFixture);
	TestHedgesMeet(&cFixture);
	TestHedgeDead(&cFixture);
	TestFlowerBeds(&cFixture);
	TestHedgeStorms(&cFixture);
	TestHedgeEnds(&cFixture);
	cFixture.Kill();
	ObjectsKill(false);

	TestStatistics();
}

