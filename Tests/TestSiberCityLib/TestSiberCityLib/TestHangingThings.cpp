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


#define HANGS_LATER		20000
#define HANGS_WHIPS		3		//Three of the five are in one column, and go as one.
#define HANGS_MOMENTS	100		//A twentieth of a second apart.
#define HANGS_CITY		160
#define HANGS_AREA_WIDE	400
#define HANGS_AREA_HIGH	300


//One that's as strong all the time.
class CSteadyWind : public CSwayWind
{
public:
	SFloat32Vec2	msWind;

	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);
};


//A city's pictures, and one prop's of them in one turn, cut up.
class CHangingFixture
{
public:
	CCity			mcCity;
	CPictureStore	mcStore;
	CSwayView		mcView;
	CDepthPicture	mcDepths;
	SPropPicture*	mpsPicture;
	SInt32Vec2		msHome;

	void	Init(int32 iWide);
	void	Kill(void);
	bool	Cut(uint16 uiProp, uint8 uiTurn);
	void	Drop(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CSteadyWind::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds) { return msWind; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHangingFixture::Init(int32 iWide)
{
	mcCity.Init();
	MakeCity(&mcCity, 1, iWide, iWide, CITY_RELIEF);
	mcStore.Init(mcCity.GetGrid(), mcCity.GetPictures(), TEST_PICTURES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHangingFixture::Kill(void)
{
	mcStore.Kill();
	mcCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no picture of it in that turn.
//
//////////////////////////////////////////////////////////////////////////
bool CHangingFixture::Cut(uint16 uiProp, uint8 uiTurn)
{
	CHangingCutter	cCutter;
	size			uiPicture;

	uiPicture = mcStore.GetPropPictures()->Find(uiProp, uiTurn);
	mpsPicture = mcStore.GetPropPictures()->Get(uiPicture);
	if (mpsPicture->uiTurn != uiTurn)
	{
		return false;
	}
	msHome = mcCity.GetGrid()->GetPropTable()->Get(uiProp)->asHomes[uiTurn];
	mcDepths.Init();
	mcStore.GetPropPictures()->DrawDepths(&mcDepths, uiPicture);
	cCutter.Cut(&mcView, mpsPicture, &mcDepths, msHome);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHangingFixture::Drop(void)
{
	mcView.Kill();
	mcDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first of a prop's parts, for each prop.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFirstPart(size uiPart) { return (uiPart == 0) || (GetHangingPart(uiPart - 1)->uiProp != GetHangingPart(uiPart)->uiProp); }


//////////////////////////////////////////////////////////////////////////
//
// A prop's are together, and none is inside out.
//
//////////////////////////////////////////////////////////////////////////
static void TestHangingParts(void)
{
	const SHangingPart*	psPart;
	size				ui;
	size				uiOther;

	for (ui = 0; ui < NumHangingParts(); ui++)
	{
		psPart = GetHangingPart(ui);
		AssertTrue((psPart->eHold == SWH_Still) || (psPart->eHold == SWH_Whip) || (psPart->eHold == SWH_Mast) || (psPart->fFrom < psPart->fTo));
		AssertTrue((psPart->eHold == SWH_Trunk) || (psPart->fBottom < psPart->fTop));
		for (uiOther = 0; IsFirstPart(ui) && (uiOther < ui); uiOther++)
		{
			AssertTrue(GetHangingPart(uiOther)->uiProp != psPart->uiProp);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With no wind what's cut up is the prop's own picture again, and as near.  Every part that moves is there.
//
//////////////////////////////////////////////////////////////////////////
static void TestHangingAtRest(CHangingFixture* pcFixture)
{
	CSwayPicture	cPicture;
	size			ui;
	size			uiPart;
	uint8			uiTurn;
	int32			iParts;
	int32			iUnlike;
	int32			x;
	int32			y;

	for (ui = 0; ui < NumHangingParts(); ui++)
	{
		for (uiTurn = 0; IsFirstPart(ui) && (uiTurn < PATTERN_TURNS); uiTurn++)
		{
			if (!pcFixture->Cut(GetHangingPart(ui)->uiProp, uiTurn))
			{
				AssertTrue(uiTurn != 0);
				continue;
			}
			iParts = 1;
			for (uiPart = ui; (uiPart < NumHangingParts()) && (GetHangingPart(uiPart)->uiProp == GetHangingPart(ui)->uiProp); uiPart++)
			{
				iParts += (GetHangingPart(uiPart)->eHold != SWH_Still) ? 1 : 0;
			}
			iParts = (GetHangingPart(ui)->eHold == SWH_Whip) ? 1 + HANGS_WHIPS : iParts;
			AssertInt(iParts, pcFixture->mcView.NumLayers());

			cPicture.Init();
			cPicture.Draw(&pcFixture->mcView, NULL);
			iUnlike = 0;
			for (y = 0; y < pcFixture->mpsPicture->cColours.GetHeight(); y++)
			{
				for (x = 0; x < pcFixture->mpsPicture->cColours.GetWidth(); x++)
				{
					iUnlike += (cPicture.Get(x + SWAY_BESIDE, y + SWAY_ABOVE) != pcFixture->mpsPicture->cColours.Get(x, y)) ? 1 : 0;
					iUnlike += ((pcFixture->mcDepths.Get(x, y) != 0) && (cPicture.GetDepth(x + SWAY_BESIDE, y + SWAY_ABOVE) !=
						pcFixture->mcDepths.Get(x, y) - 1 + (pcFixture->msHome.x + pcFixture->msHome.y) * DEPTH_UNITS)) ? 1 : 0;
				}
			}
			AssertInt(0, iUnlike);
			cPicture.Kill();
			pcFixture->Drop();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From behind, a food trailer's sign is in front of its awning, and it doesn't move with it.  From both sides the awning's there to be moved.
//
//////////////////////////////////////////////////////////////////////////
static void TestSignBeforeAwning(CHangingFixture* pcFixture)
{
	SSwayLayer*	psLayer;
	SInt32Vec2	sSign;
	SInt32Vec2	sAt;
	SInt32Vec2	sTurned;
	uint8		uiTurn;
	int32		i;
	int32		iMoves;

	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		AssertTrue(pcFixture->Cut(PR_FoodStall2, uiTurn));
		sTurned = (uiTurn == 0) ? SInt32Vec2(5, 1) : ((uiTurn == 1) ? SInt32Vec2(7, 5) : ((uiTurn == 2) ? SInt32Vec2(3, 7) : SInt32Vec2(1, 3)));
		sSign = GetFineScreenPlace(SInt32Vec3(sTurned.x, sTurned.y, 10));
		sSign -= GetFineScreenPlace(SInt32Vec3(pcFixture->msHome.x, pcFixture->msHome.y, 0));
		sSign -= pcFixture->mpsPicture->sCorner;
		iMoves = 0;
		for (i = 0; i < pcFixture->mcView.NumLayers(); i++)
		{
			psLayer = pcFixture->mcView.Get(i);
			sAt.Init(sSign.x - psLayer->sCard.x, sSign.y - psLayer->sCard.y);
			if ((sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < psLayer->sSize.x) && (sAt.y < psLayer->sSize.y))
			{
				AssertTrue((*psLayer->masPixels.Get((size)sAt.y * psLayer->sSize.x + sAt.x) != COLOUR_CLEAR) == (psLayer->eHold == SWH_Still));
			}
			iMoves += (psLayer->eHold == SWH_Sheet) ? 1 : 0;
		}
		AssertInt(1, iMoves);
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tables of a market out in the open have awnings, and those in a hall have none.
//
//////////////////////////////////////////////////////////////////////////
static void TestMarketTables(CCity* pcCity)
{
	SCityProp*	psProps;
	size		uiProps;
	size		ui;
	int32		iOutside;
	int32		x;
	int32		y;
	bool		bRoom;

	AssertTrue(pcCity->GetGrid()->GetPropTable()->Get(PR_MarketElectronicsStall)->iHeight > pcCity->GetGrid()->GetPropTable()->Get(PR_MarketElectronics)->iHeight);
	iOutside = 0;
	for (y = 0; y < HANGS_CITY; y++)
	{
		for (x = 0; x < HANGS_CITY; x++)
		{
			uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				bRoom = pcCity->GetRooms()->GetRoomAt(x, y, psProps[ui].uiLevel / LEVELS_IN_STOREY) != CITY_NONE;
				AssertTrue((psProps[ui].uiProp != PR_MarketElectronics) || bRoom);
				if ((psProps[ui].uiProp == PR_MarketTable) || (psProps[ui].uiProp == PR_MarketElectronicsStall))
				{
					AssertFalse(bRoom);
					iOutside++;
				}
			}
		}
	}
	AssertTrue(iOutside > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// There's nothing behind the washing on an open line but its poles.  A balcony goes on behind its.
//
//////////////////////////////////////////////////////////////////////////
static void TestHangingBehind(CHangingFixture* pcFixture)
{
	SSwayLayer*	psStill;
	SSwayLayer*	psCloth;
	int32		iBehind;
	int32		i;
	int32		x;
	int32		y;
	uint16		uiProp;

	for (uiProp = PR_WashingLine; uiProp != 0; uiProp = (uiProp == PR_WashingLine) ? (uint16)PR_BalconyWashing : 0)
	{
		AssertTrue(pcFixture->Cut(uiProp, 0));
		psStill = pcFixture->mcView.Get(0);
		AssertInt(SWH_Still, psStill->eHold);
		iBehind = 0;
		for (i = 1; i < pcFixture->mcView.NumLayers(); i++)
		{
			psCloth = pcFixture->mcView.Get(i);
			for (y = 0; (psCloth->eHold == SWH_Cloth) && (y < psCloth->sSize.y); y++)
			{
				for (x = 0; x < psCloth->sSize.x; x++)
				{
					iBehind += ((*psCloth->masPixels.Get((size)y * psCloth->sSize.x + x) != COLOUR_CLEAR) &&
						(*psStill->masPixels.Get((size)(psCloth->sCard.y + y) * psStill->sSize.x + psCloth->sCard.x + x) != COLOUR_CLEAR)) ? 1 : 0;
				}
			}
		}
		if (uiProp == PR_WashingLine)
		{
			AssertInt(0, iBehind);
		}
		else
		{
			AssertTrue(iBehind > 40);
		}
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a corner of a layer does in the wind, by how it's held.
//
//////////////////////////////////////////////////////////////////////////
static void AssertMoved(SSwayLayer* psLayer, SSwayCorner* psCorner, SFloat32Vec3 sMoved)
{
	SFloat32Vec3	sNow;

	AssertTrue(sMoved.Magnitude() < 16.0f);
	if (psLayer->eHold == SWH_Sheet)
	{
		AssertFloat(0.0f, sMoved.x, 0);
		AssertFloat(0.0f, sMoved.y, 0);
		AssertTrue((psCorner->fWeight > 0.0f) || (sMoved.z == 0.0f));
	}
	else if ((psLayer->eHold == SWH_Plate) || (psLayer->eHold == SWH_Ball))
	{
		sNow = psCorner->sFromJoint;
		sNow += sMoved;
		AssertTrue(fabsf(sNow.Magnitude() - psCorner->sFromJoint.Magnitude()) < 0.01f);
		AssertTrue((psLayer->eHold == SWH_Ball) || (fabsf(Float32Vec3Dot(&sMoved, &psLayer->sStiff)) < 0.01f));
	}
	if ((psLayer->eHold != SWH_Trunk) && (psCorner->fLean == 0.0f) && (psCorner->fWeight == 0.0f))
	{
		AssertTrue(sMoved.Magnitude() == 0.0f);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// None moves with no wind.  In a strong one each does, from what holds it, and one next to it doesn't do the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestHangingWinds(CHangingFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CSwaySprings	cBeside;
	CSteadyWind		cWind;
	SSwayLayer*		psLayer;
	SFloat32Vec3	sMoved;
	SFloat32Vec3	sBeside;
	float32			fFarthest;
	float32			fApart;
	size			ui;
	size			uiCorner;
	int32			iMoment;
	int32			i;

	for (ui = 0; ui < NumHangingParts(); ui++)
	{
		if (!IsFirstPart(ui))
		{
			continue;
		}
		AssertTrue(pcFixture->Cut(GetHangingPart(ui)->uiProp, 0));
		cWind.msWind.Init(0.0f, 0.0f);
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
		cSprings.MoveTo(&cWind, HANGS_LATER);
		for (i = 0; i < pcFixture->mcView.NumLayers(); i++)
		{
			psLayer = pcFixture->mcView.Get(i);
			for (uiCorner = 0; uiCorner < psLayer->masCorners.NumElements(); uiCorner++)
			{
				AssertTrue(cSprings.GetMoved(i, psLayer->masCorners.Get(uiCorner)).Magnitude() < 0.001f);
			}
		}
		cSprings.Kill();

		cWind.msWind.Init(6.0f, 4.0f);
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
		cBeside.Init(&pcFixture->mcView, SInt32Vec3(88, 80, 16), false);
		for (i = 0; i < pcFixture->mcView.NumLayers(); i++)
		{
			psLayer = pcFixture->mcView.Get(i);
			fFarthest = 0.0f;
			fApart = 0.0f;
			for (iMoment = 0; (psLayer->eHold != SWH_Still) && (iMoment < HANGS_MOMENTS); iMoment++)
			{
				cSprings.MoveTo(&cWind, HANGS_LATER * (i + 1) + iMoment * 50);
				cBeside.MoveTo(&cWind, HANGS_LATER * (i + 1) + iMoment * 50);
				for (uiCorner = 0; uiCorner < psLayer->masCorners.NumElements(); uiCorner++)
				{
					sMoved = cSprings.GetMoved(i, psLayer->masCorners.Get(uiCorner));
					sBeside = cBeside.GetMoved(i, psLayer->masCorners.Get(uiCorner));
					AssertMoved(psLayer, psLayer->masCorners.Get(uiCorner), sMoved);
					fFarthest = fmaxf(fFarthest, sMoved.Magnitude());
					sBeside -= sMoved;
					fApart = fmaxf(fApart, sBeside.Magnitude());
				}
			}
			AssertTrue((psLayer->eHold == SWH_Still) || (fFarthest > ((psLayer->eHold == SWH_Trunk) ? 0.02f : 0.3f)));
			AssertTrue((psLayer->eHold == SWH_Still) || (fApart > fFarthest * 0.1f));
		}
		cBeside.Kill();
		cSprings.Kill();
		pcFixture->Drop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Washing swings away from the wind, whichever side it's on.
//
//////////////////////////////////////////////////////////////////////////
static void TestHangingSides(CHangingFixture* pcFixture)
{
	CSwaySprings	cSprings;
	CSteadyWind		cWind;
	SSwayLayer*		psLayer;
	float32			fMoved;
	int32			iSide;
	int32			iMoment;

	AssertTrue(pcFixture->Cut(PR_WashingLine, 0));
	psLayer = pcFixture->mcView.Get(1);
	AssertInt(SWH_Cloth, psLayer->eHold);
	for (iSide = -1; iSide <= 1; iSide += 2)
	{
		cWind.msWind.Init(0.0f, 5.0f * iSide);
		cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
		fMoved = 0.0f;
		for (iMoment = 0; iMoment < HANGS_MOMENTS; iMoment++)
		{
			cSprings.MoveTo(&cWind, HANGS_LATER + iMoment * 50);
			fMoved += cSprings.GetMoved(1, psLayer->masCorners.Get(psLayer->masCorners.NumElements() - 1)).y / HANGS_MOMENTS;
		}
		AssertTrue(fMoved * iSide > 1.0f);
		cSprings.Kill();
	}
	pcFixture->Drop();
}


//////////////////////////////////////////////////////////////////////////
//
// An umbrella goes down on the side away from the wind and up on the other, and its middle stays on its pole.  What's right under it goes on behind it, so that
// nothing opens when it tips.
//
//////////////////////////////////////////////////////////////////////////
static void TestCanopyTips(CHangingFixture* pcFixture)
{
	const uint16	auiProps[] = {PR_TeaCart, PR_CafeUmbrella, PR_MarketUmbrella};
	CSwaySprings	cSprings;
	CSteadyWind		cWind;
	SSwayLayer*		psLayer;
	SSwayCorner*	psCorner;
	SFloat32Vec3	sMoved;
	float32			fUpwind;
	float32			fDownwind;
	uint8			uiTurn;
	size			ui;
	size			uiCorner;
	int32			iMoment;
	int32			iBehind;
	int32			x;
	int32			y;

	for (ui = 0; ui < sizeof(auiProps) / sizeof(uint16); ui++)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			AssertTrue(pcFixture->Cut(auiProps[ui], uiTurn));
			psLayer = pcFixture->mcView.Get(1);
			AssertInt(SWH_Canopy, psLayer->eHold);
			cWind.msWind.Init(5.0f, 0.0f);
			cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
			fUpwind = 0.0f;
			fDownwind = 0.0f;
			for (iMoment = 0; iMoment < HANGS_MOMENTS; iMoment++)
			{
				cSprings.MoveTo(&cWind, HANGS_LATER + iMoment * 50);
				for (uiCorner = 0; uiCorner < psLayer->masCorners.NumElements(); uiCorner++)
				{
					psCorner = psLayer->masCorners.Get(uiCorner);
					sMoved = cSprings.GetMoved(1, psCorner);
					fUpwind += (psCorner->sFromJoint.x < -2.0f) ? sMoved.z : 0.0f;
					fDownwind += (psCorner->sFromJoint.x > 2.0f) ? sMoved.z : 0.0f;
				}
			}
			AssertTrue(fUpwind > 10.0f);
			AssertTrue(fDownwind < -10.0f);
			cSprings.Kill();

			iBehind = 0;
			for (y = 0; y < psLayer->sSize.y; y++)
			{
				for (x = 0; x < psLayer->sSize.x; x++)
				{
					iBehind += ((*psLayer->masPixels.Get((size)y * psLayer->sSize.x + x) != COLOUR_CLEAR) &&
						(*pcFixture->mcView.Get(0)->masPixels.Get((size)(psLayer->sCard.y + y) * pcFixture->mcView.Get(0)->sSize.x + psLayer->sCard.x + x) != COLOUR_CLEAR)) ? 1 : 0;
				}
			}
			AssertTrue(iBehind >= 4);
			pcFixture->Drop();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An aerial bends the way the wind blows, the most at its top, and its foot
// stays where it is with whatever it stands on.
//
//////////////////////////////////////////////////////////////////////////
static void TestAerialsBend(CHangingFixture* pcFixture)
{
	const uint16	auiProps[] = {PR_WhipAerials, PR_CombAerial, PR_HomeAerials};
	CSwaySprings	cSprings;
	CSteadyWind		cWind;
	SSwayLayer*		psLayer;
	SSwayCorner*	psCorner;
	SFloat32Vec3	sMoved;
	float32			fTop;
	float32			fFoot;
	uint8			uiTurn;
	size			ui;
	size			uiLayer;
	size			uiCorner;
	int32			iMoment;

	for (ui = 0; ui < sizeof(auiProps) / sizeof(uint16); ui++)
	{
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			AssertTrue(pcFixture->Cut(auiProps[ui], uiTurn));
			cWind.msWind.Init(5.0f, 0.0f);
			cSprings.Init(&pcFixture->mcView, SInt32Vec3(80, 80, 16), false);
			for (uiLayer = 1; uiLayer < (size)pcFixture->mcView.NumLayers(); uiLayer++)
			{
				psLayer = pcFixture->mcView.Get((int32)uiLayer);
				AssertInt((ui == 0) ? SWH_Whip : SWH_Mast, psLayer->eHold);
				fTop = 0.0f;
				fFoot = 0.0f;
				for (iMoment = 0; iMoment < HANGS_MOMENTS; iMoment++)
				{
					cSprings.MoveTo(&cWind, HANGS_LATER + iMoment * 50);
					for (uiCorner = 0; uiCorner < psLayer->masCorners.NumElements(); uiCorner++)
					{
						psCorner = psLayer->masCorners.Get(uiCorner);
						sMoved = cSprings.GetMoved((int32)uiLayer, psCorner);
						fTop += (psCorner->fWeight > 0.7f) ? sMoved.x : 0.0f;
						fFoot = (psCorner->fWeight == 0.0f) ? fmaxf(fFoot, sMoved.Magnitude()) : fFoot;
					}
				}
				AssertTrue(fTop > 5.0f);
				AssertFloat(0.0f, fFoot, 0);
			}
			cSprings.Kill();
			pcFixture->Drop();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first washing line on a roof, clear of the city's sides.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec3 FindOnRoof(CCityGrid* pcGrid)
{
	SCityProp*	psProps;
	size		uiProps;
	size		ui;
	int32		x;
	int32		y;

	for (y = 30; y < HANGS_CITY - 16; y++)
	{
		for (x = 30; x < HANGS_CITY - 16; x++)
		{
			uiProps = pcGrid->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if ((psProps[ui].uiProp == PR_WashingLine) && (psProps[ui].uiLevel > pcGrid->GetGroundLevel(x, y)))
				{
					AssertInt(pcGrid->GetLevels(x, y) - 1, psProps[ui].uiLevel);
					return SInt32Vec3(x, y, psProps[ui].uiLevel);
				}
			}
		}
	}
	return SInt32Vec3(0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A roof's a level of its building, which there's no wind inside, but what's on it is out in the open.
//
//////////////////////////////////////////////////////////////////////////
static void TestHangingOnRoof(CHangingFixture* pcFixture)
{
	CAreaSways				cSways;
	CCityAir				cAir;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SAreaSway*				psSway;
	SInt32Vec3				sPlace;
	SInt32Vec2				sMiddle;
	SFloat32Vec3			sMoved;
	float32					fFarthest;
	int32					iTime;
	int32					iUp;		//How many game cells farther back what's as high as it is on the screen.
	size					ui;
	size					uiCorner;

	sPlace = FindOnRoof(pcFixture->mcCity.GetGrid());
	AssertTrue(sPlace.x != 0);
	iUp = sPlace.z * LEVEL_HEIGHT / (CELL_HALF_HEIGHT * 2);
	sMiddle.Init(sPlace.x - iUp, sPlace.y - iUp);
	pSimulation = OPMalloc<CCitySimulation>(&pcFixture->mcCity, 840);
	pArea = OTMalloc<CCityArea>(pcFixture->mcCity.GetGrid(), &pcFixture->mcStore, HANGS_AREA_WIDE, HANGS_AREA_HIGH);
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cSways.Init(pcFixture->mcCity.GetGrid(), &pcFixture->mcStore, TEST_PICTURES);
	cSways.Find(pArea, NULL);
	cAir.Init(pcFixture->mcCity.GetGrid(), false);
	for (iTime = 0; iTime <= 5000; iTime += 50)
	{
		cAir.MoveTo(iTime, sMiddle, pSimulation->GetTraffic());
		cSways.Choose(pArea, &cAir, iTime, NULL);
	}
	fFarthest = 0.0f;
	for (ui = 0; ui < cSways.NumSways(); ui++)
	{
		psSway = cSways.GetSway(ui);
		if ((psSway->psKind->uiProp == PR_WashingLine) && (psSway->sCell.x == sPlace.x) && (psSway->sCell.y == sPlace.y))
		{
			AssertInt(SWF_Hanging, psSway->psKind->eFrom);
			for (uiCorner = 0; uiCorner < psSway->psKind->acViews[psSway->uiTurn].Get(1)->masCorners.NumElements(); uiCorner++)
			{
				sMoved = psSway->cSprings.GetMoved(1, psSway->psKind->acViews[psSway->uiTurn].Get(1)->masCorners.Get(uiCorner));
				fFarthest = fmaxf(fFarthest, sMoved.Magnitude());
			}
		}
	}
	AssertTrue(fFarthest > 0.3f);
	cAir.Kill();
	cSways.Kill();
	pArea = NULL;
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHangingThings(void)
{
	CHangingFixture	cFixture;

	BeginTests();

	ObjectsInit();
	cFixture.Init(HANGS_CITY);
	TestHangingParts();
	TestHangingAtRest(&cFixture);
	TestSignBeforeAwning(&cFixture);
	TestMarketTables(&cFixture.mcCity);
	TestHangingBehind(&cFixture);
	TestHangingWinds(&cFixture);
	TestHangingSides(&cFixture);
	TestCanopyTips(&cFixture);
	TestAerialsBend(&cFixture);
	TestHangingOnRoof(&cFixture);
	cFixture.Kill();
	ObjectsKill(false);

	TestStatistics();
}

