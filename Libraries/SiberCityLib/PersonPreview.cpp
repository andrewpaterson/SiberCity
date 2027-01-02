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
#include "SupportLib/ImageAccessorCreator.h"
#include "CityArea.h"
#include "PropBoxes.h"
#include "SwingSeats.h"
#include "RoomSpots.h"
#include "PersonPreview.h"
#include "CityUnits.h"


#define PREVIEW_LIGHT			40		//How much of the light under someone is white where they stand, of 255.
#define PREVIEW_LIGHT_RADIUS	30		//Pixels along the ground.
#define PREVIEW_THROUGH			110		//How much of what someone's seen through is seen over them, of 255.
#define PREVIEW_SEEN_PARTS		4		//They are if less than one part of this many of them would be seen in front of it.
#define PREVIEW_SITTING_UP		38		//Pixels from what's under someone who sits to the top of their head,
#define PREVIEW_LYING_UP		14		//or who lies there.
#define PREVIEW_ASIDE			20		//Either way of that,
#define PREVIEW_DOWN			8		//and below it.
#define ON_NEAR					(4 * WALK_UNITS)	//As far outside a thing as somebody on it can be, who may be swinging.
#define ON_LEVELS_UP			8		//Fine cells over the foot of it: the upper of two bunks is this high.
#define ON_NONE					((size)-1)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::Init(CCityGrid* pcGrid, CPictureStore* pcStore, CSwingSeats* pcSeats)
{
	int32	i;

	mpcGrid = pcGrid;
	mpcStore = pcStore;
	mpcSeats = pcSeats;
	for (i = 0; i < PREVIEW_ON_MOST; i++)
	{
		masOn[i].uiPicture = ON_NONE;
		masOn[i].cDepths.Init();
		masOn[i].pcSeat = NULL;
		masOn[i].sFrom.Init(0, 0);
		masOn[i].sTo.Init(0, 0);
		masOn[i].sAt.Init(0, 0);
		masOn[i].iNear = 0;
	}
	miOn = 0;
	mpsPerson = NULL;
	msPerson.Init(0, 0);
	miPerson = 0;
	mbThrough = false;
	msCorner.Init(0, 0);
	msFoot.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::Kill(void)
{
	int32	i;

	for (i = 0; i < PREVIEW_ON_MOST; i++)
	{
		masOn[i].cDepths.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place, someone's feet or a vehicle's middle, is on the screen from the city's northern corner.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetWalkScreenPlace(SInt32Vec3 sPlace)
{
	SInt32Vec2	sScreen;

	//More than it can be is added before dividing, so that it's always rounded the same way.
	sScreen.x = ((sPlace.x - sPlace.y) + 0x1000000) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS) - 0x1000000 / (PATTERN_SIZE * WALK_UNITS) * CELL_HALF_WIDTH;
	sScreen.y = (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS;
	return sScreen;
}


//////////////////////////////////////////////////////////////////////////
//
// All of sBackground.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> MakePreviewImage(ARGB32 sBackground)
{
	CColourPicture	cEmpty;
	Ptr<CImage>		pImage;

	cEmpty.Init(PREVIEW_WIDTH, PREVIEW_HEIGHT);
	cEmpty.Fill(sBackground);
	pImage = cEmpty.MakeImage(LT_Transient);
	cEmpty.Kill();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// sBackground with a soft light on the ground round its middle, that's x and y pixels away: twice as wide as it's deep, as the
// city's ground is, and less of it the further away it is.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetPreviewGround(ARGB32 sBackground, int32 x, int32 y)
{
	int32	iFar;
	int32	iLight;

	iFar = x * x + y * y * 4;
	if (iFar >= PREVIEW_LIGHT_RADIUS * PREVIEW_LIGHT_RADIUS)
	{
		return sBackground;
	}
	iLight = PREVIEW_LIGHT - PREVIEW_LIGHT * iFar / (PREVIEW_LIGHT_RADIUS * PREVIEW_LIGHT_RADIUS);
	return MixColour(Set32BitColour((uint32)255, (uint32)255, (uint32)255, (uint32)iLight), sBackground);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is outside iLong fine cells from iFrom, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetOutside(int32 iPlace, int32 iFrom, int32 iLong)
{
	return Greater(0, Greater(iFrom * WALK_UNITS - iPlace, iPlace - (iFrom + iLong) * WALK_UNITS));
}


//////////////////////////////////////////////////////////////////////////
//
// The seat or the bed that someone's on, and the game cell it's in.  A stall's stools are of either half of it, and whoever's in a bath sits
// lower for the water over them.  NULL if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
SCityProp* CPersonPreview::FindOn(SPersonShown* psPerson, SInt32Vec2* psCell)
{
	SCityProp*	psProp;
	SCityProp*	psBest;
	SInt32Vec3	sCorner;
	SInt32Vec2	sSize;
	SInt32Vec2	sCell;
	size		uiProps;
	uint16		uiProp;
	int32		iFar;
	int32		iBest;
	int32		iUp;
	int32		x;
	int32		y;

	psBest = NULL;
	iBest = ON_NEAR + 1;
	sCell.Init(psPerson->sPlace.x / (PATTERN_SIZE * WALK_UNITS), psPerson->sPlace.y / (PATTERN_SIZE * WALK_UNITS));
	for (y = Greater(0, sCell.y - 1); y <= Lesser(mpcGrid->GetDepth() - 1, sCell.y + 1); y++)
	{
		for (x = Greater(0, sCell.x - 1); x <= Lesser(mpcGrid->GetWidth() - 1, sCell.x + 1); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				uiProp = GetPlainProp(psProp->uiProp);
				if (((psProp->uiState & PROP_GONE) != 0) || ((uiProp != psPerson->uiOn) && (!IsStall(psPerson->uiOn) || (uiProp != psPerson->uiOn + 1))))
				{
					continue;
				}
				sCorner = mpcGrid->GetPropPlace(x, y, psProp);
				sSize = mpcGrid->GetPropTable()->Get(psProp->uiProp)->asSizes[GetPropTurn(psProp)];
				iFar = Greater(GetOutside(psPerson->sPlace.x, sCorner.x, sSize.x), GetOutside(psPerson->sPlace.y, sCorner.y, sSize.y));
				iUp = psPerson->sPlace.z - sCorner.z * WALK_UNITS;
				if ((iFar < iBest) && (iUp >= -WALK_UNITS - psPerson->iWater) && (iUp <= ON_LEVELS_UP * WALK_UNITS))
				{
					iBest = iFar;
					psBest = psProp;
					psCell->Init(x, y);
				}
			}
		}
	}
	return psBest;
}


//////////////////////////////////////////////////////////////////////////
//
// How near each pixel of a prop that someone's on is, and how much of its picture it takes, till somebody's on something else.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::KeepOn(SPreviewOn* psOn, size uiPicture)
{
	int32	x;
	int32	y;

	if (uiPicture == psOn->uiPicture)
	{
		return;
	}
	psOn->uiPicture = uiPicture;
	psOn->cDepths.Kill();
	psOn->cDepths.Init();
	mpcStore->DrawDepths(&psOn->cDepths, uiPicture);
	psOn->sFrom.Init(psOn->cDepths.GetWidth(), psOn->cDepths.GetHeight());
	psOn->sTo.Init(0, 0);
	for (y = 0; y < psOn->cDepths.GetHeight(); y++)
	{
		for (x = 0; x < psOn->cDepths.GetWidth(); x++)
		{
			if (psOn->cDepths.Get(x, y) != 0)
			{
				psOn->sFrom.Init(Lesser(psOn->sFrom.x, x), Lesser(psOn->sFrom.y, y));
				psOn->sTo.Init(Greater(psOn->sTo.x, x + 1), Greater(psOn->sTo.y, y + 1));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::AddOn(SInt32Vec2 sCell, SCityProp* psProp)
{
	SPreviewOn*	psOn;
	SInt32Vec3	sCorner;
	size		uiPicture;

	psOn = &masOn[miOn];
	mpcStore->FindProp(sCell.x, sCell.y, psProp, &uiPicture, &psOn->sAt);
	KeepOn(psOn, uiPicture);
	psOn->pcSeat = NULL;
	sCorner = mpcGrid->GetPropPlace(sCell.x, sCell.y, psProp);
	psOn->iNear = (sCorner.x + sCorner.y) * DEPTH_UNITS;
	miOn++;
}


//////////////////////////////////////////////////////////////////////////
//
// The seat that they're on, if that's a swing's: it isn't in the swings' own picture.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::AddSeat(SPersonShown* psPerson, SInt32Vec2 sCell, SCityProp* psProp)
{
	SPreviewOn*	psOn;
	SSwingSeat	sSeat;
	SSwingSeat	sBest;
	SInt32Vec3	sHome;
	uint8		uiTurn;
	uint8		ui;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	uiTurn = GetPropTurn(psProp);
	if (!IsSwings(psProp->uiProp) || (mpcSeats->Get(uiTurn, 0) == NULL))
	{
		return;
	}
	sHome = GetSwingsHome(sCell, mpcGrid->GetPropPlace(sCell.x, sCell.y, psProp).z, psProp->uiProp, uiTurn);
	sBest = GetSwingSeat(sHome, uiTurn, 0, &psPerson->sPlace, 1);
	iBest = INT32_MAX;
	for (ui = 0; ui < PLAYTHING_PLACES; ui++)
	{
		sSeat = GetSwingSeat(sHome, uiTurn, ui, &psPerson->sPlace, 1);
		iFar = abs(sSeat.sPlace.x - psPerson->sPlace.x) + abs(sSeat.sPlace.y - psPerson->sPlace.y);
		if (iFar < iBest)
		{
			iBest = iFar;
			sBest = sSeat;
		}
	}

	psOn = &masOn[miOn];
	psOn->uiPicture = ON_NONE;
	psOn->pcSeat = mpcSeats->Get(uiTurn, sBest.iOut);
	psOn->sAt = GetWalkScreenPlace(sBest.sRest);
	psOn->sAt.Init(psOn->sAt.x - TURNING_MIDDLE_X, psOn->sAt.y - TURNING_MIDDLE_Y);
	psOn->iNear = sBest.iDepth;
	psOn->sFrom.Init(TURNING_BOX, TURNING_BOX);
	psOn->sTo.Init(0, 0);
	for (y = 0; y < TURNING_BOX; y++)
	{
		for (x = 0; x < TURNING_BOX; x++)
		{
			if (psOn->pcSeat->Get(x, y) != COLOUR_CLEAR)
			{
				psOn->sFrom.Init(Lesser(psOn->sFrom.x, x), Lesser(psOn->sFrom.y, y));
				psOn->sTo.Init(Greater(psOn->sTo.x, x + 1), Greater(psOn->sTo.y, y + 1));
			}
		}
	}
	miOn++;
}


//////////////////////////////////////////////////////////////////////////
//
// All of a bed, which has its foot in the next game cell.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::SetOn(SPersonShown* psPerson)
{
	SCityProp*	psProp;
	SCityProp*	psOther;
	SInt32Vec3	sCorner;
	SInt32Vec2	sSize;
	SInt32Vec2	sCell;
	SInt32Vec2	sCells;
	SInt32Vec2	sFirst;
	SInt32Vec2	sAt;
	size		uiProps;
	uint8		uiTurn;
	int32		i;

	miOn = 0;
	psProp = (psPerson->uiOn != PR_Max) ? FindOn(psPerson, &sCell) : NULL;
	mbThrough = psPerson->bInside;
	if (psProp == NULL)
	{
		return;
	}
	AddOn(sCell, psProp);
	AddSeat(psPerson, sCell, psProp);
	uiTurn = GetPropTurn(psProp);
	sCorner = mpcGrid->GetPropPlace(sCell.x, sCell.y, psProp);
	sSize = mpcGrid->GetPropTable()->Get(psProp->uiProp)->asSizes[uiTurn];
	if (IsLainOn(GetPlainProp(psProp->uiProp)))
	{
		GetWholeThing(mpcGrid->GetPropTable(), psProp->uiProp, uiTurn, &sCorner, &sSize);
		sCells = GetThingSize(psProp->uiProp, uiTurn);
		sFirst.Init(sCorner.x >> PATTERN_SHIFT, sCorner.y >> PATTERN_SHIFT);
		for (i = 0; (i < sCells.x * sCells.y) && (miOn < PREVIEW_ON_MOST); i++)
		{
			sAt.Init(sFirst.x + i % sCells.x, sFirst.y + i / sCells.x);
			for (uiProps = mpcGrid->GetProps(sAt.x, sAt.y, &psOther); (uiProps > 0) && (miOn < PREVIEW_ON_MOST); uiProps--, psOther++)
			{
				if ((psOther != psProp) && (mpcGrid->GetPropPlace(sAt.x, sAt.y, psOther).z == sCorner.z) && (GetPropTurn(psOther) == uiTurn) && (psOther->uiProp != psProp->uiProp) && (psOther->uiProp == GetThingPart(psProp->uiProp, uiTurn, i % sCells.x, i / sCells.x)))
				{
					AddOn(sAt, psOther);
				}
			}
		}
	}
	mbThrough = mbThrough || IsHidden();
	msFoot = GetFineScreenPlace(SInt32Vec3(sCorner.x + sSize.x / 2, sCorner.y + sSize.y / 2, sCorner.z));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they're on is in front of nearly all of them, as a noodle bar's back is.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPreview::IsHidden(void)
{
	SInt32Vec2	sPoint;
	int32		iDrawn;
	int32		iSeen;
	int32		iOn;
	int32		x;
	int32		y;

	iDrawn = 0;
	iSeen = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			if (mpsPerson->cColours.Get(x, y) != COLOUR_CLEAR)
			{
				sPoint.Init(msPerson.x + x, msPerson.y + y);
				iDrawn++;
				iSeen += (GetOnDepth(sPoint, &iOn) <= GetPersonDepth(x, y)) ? 1 : 0;
			}
		}
	}
	return iSeen * PREVIEW_SEEN_PARTS < iDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// How near one of them is at a pixel of its own picture.  -1 where there's none of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonPreview::GetDepthOn(SPreviewOn* psOn, SInt32Vec2 sAt)
{
	if (psOn->pcSeat != NULL)
	{
		return ((sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < TURNING_BOX) && (sAt.y < TURNING_BOX) && (psOn->pcSeat->Get(sAt.x, sAt.y) != COLOUR_CLEAR)) ? psOn->iNear : -1;
	}
	if ((sAt.x < 0) || (sAt.y < 0) || (sAt.x >= psOn->cDepths.GetWidth()) || (sAt.y >= psOn->cDepths.GetHeight()) || (psOn->cDepths.Get(sAt.x, sAt.y) == 0))
	{
		return -1;
	}
	return psOn->iNear + psOn->cDepths.Get(sAt.x, sAt.y) - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// How near what they're on is at a point of the screen, as the area's depths are, and which prop of it that is.  -1 where there's none of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonPreview::GetOnDepth(SInt32Vec2 sPoint, int32* piOn)
{
	int32	iDepth;
	int32	iNearest;
	int32	i;

	iNearest = -1;
	*piOn = 0;
	for (i = 0; i < miOn; i++)
	{
		iDepth = GetDepthOn(&masOn[i], SInt32Vec2(sPoint.x - masOn[i].sAt.x, sPoint.y - masOn[i].sAt.y));
		if (iDepth > iNearest)
		{
			iNearest = iDepth;
			*piOn = i;
		}
	}
	return iNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a pixel of their own picture.
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonPreview::GetPersonDepth(int32 x, int32 y) { return miPerson + mpsPerson->cDepths.Get(x, y) - MOVER_DEPTH_MIDDLE; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on nothing always has their feet at the same place.  What somebody's on is in the middle with them, and if there
// isn't room for all of it, what's left out is as far from them as it can be.
//
// They're taken to be as large as anybody is, and not as they are now, so that nothing moves when only an arm does.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::SetCorner(SPersonShown* psPerson, SInt32Vec2 sFeet)
{
	SPreviewOn*	psOn;
	int32		iUp;
	int32		iTop;
	int32		iBottom;
	int32		iLeft;
	int32		iRight;
	int32		i;

	if (miOn == 0)
	{
		msFoot = sFeet;
		msCorner.Init(sFeet.x - PREVIEW_FEET_X, sFeet.y - PREVIEW_FEET_Y);
		return;
	}
	iUp = ((psPerson->ePose == PO_Lying) || (psPerson->ePose == PO_Fallen)) ? PREVIEW_LYING_UP : PREVIEW_SITTING_UP;
	iTop = sFeet.y - iUp;
	iBottom = sFeet.y + PREVIEW_DOWN;
	iLeft = INT32_MAX;
	iRight = INT32_MIN;
	for (i = 0; i < miOn; i++)
	{
		psOn = &masOn[i];
		iTop = Lesser(psOn->sAt.y + psOn->sFrom.y, iTop);
		iBottom = Greater(psOn->sAt.y + psOn->sTo.y, iBottom);
		iLeft = Lesser(psOn->sAt.x + psOn->sFrom.x, iLeft);
		iRight = Greater(psOn->sAt.x + psOn->sTo.x, iRight);
	}
	msCorner.x = (iLeft + iRight - PREVIEW_WIDTH) / 2;
	msCorner.x = Greater(sFeet.x + PREVIEW_ASIDE - PREVIEW_WIDTH, Lesser(sFeet.x - PREVIEW_ASIDE, msCorner.x));
	msCorner.y = (iTop + iBottom - PREVIEW_HEIGHT) / 2;
	msCorner.y = Greater(sFeet.y + PREVIEW_DOWN - PREVIEW_HEIGHT, Lesser(sFeet.y - iUp, msCorner.y));
}


//////////////////////////////////////////////////////////////////////////
//
// Someone and what they're on at a point of the screen, whichever's nearer in front, as CAreaMovers draws them.  If they're
// bLit it's in the light that falls on them in the area, where they're seen in it.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CPersonPreview::GetPixel(Ptr<CCityArea> pArea, SInt32Vec2 sPoint, bool bLit, ARGB32 sGround)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sAt;
	ARGB32		sOn;
	ARGB32		sPerson;
	ARGB32		sPixel;
	int32		iOn;
	int32		iWhich;
	int32		iPerson;
	int32		iNearest;

	sOn = COLOUR_CLEAR;
	iOn = GetOnDepth(sPoint, &iWhich);
	if (iOn >= 0)
	{
		sOn = ((masOn[iWhich].pcSeat != NULL) ? masOn[iWhich].pcSeat : mpcStore->GetColours(masOn[iWhich].uiPicture))->Get(sPoint.x - masOn[iWhich].sAt.x, sPoint.y - masOn[iWhich].sAt.y);
	}
	sPerson = COLOUR_CLEAR;
	iPerson = -1;
	sAt.Init(sPoint.x - msPerson.x, sPoint.y - msPerson.y);
	if ((sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < PERSON_PICTURE_WIDTH) && (sAt.y < PERSON_PICTURE_HEIGHT))
	{
		sPerson = mpsPerson->cColours.Get(sAt.x, sAt.y);
		iPerson = GetPersonDepth(sAt.x, sAt.y);
	}

	sPixel = MixColour(sOn, sGround);
	iNearest = iOn;
	if ((sPerson != COLOUR_CLEAR) && (mbThrough || (iOn <= iPerson)))
	{
		sPixel = MixColour(sPerson, sPixel);
		iNearest = iPerson;
		if (mbThrough && (sOn != COLOUR_CLEAR))
		{
			sPixel = MixColour(Set32BitColour((uint32)Get8BitRedColour(sOn), (uint32)Get8BitGreenColour(sOn), (uint32)Get8BitBlueColour(sOn), (uint32)PREVIEW_THROUGH), sPixel);
		}
	}
	if (bLit && (iNearest >= 0))
	{
		sNorth = pArea->GetPlace(0, 0, 0);
		sAt.Init(sNorth.x + sPoint.x, sNorth.y + sPoint.y);
		if ((sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < pArea->GetWidth()) && (sAt.y < pArea->GetHeight()) && (pArea->GetDepths()->GetStill(sAt.x, sAt.y) <= iNearest))
		{
			pArea->GetGlow()->LightPixels(&sPixel, &iNearest, sAt.x, sAt.y, 1);
		}
	}
	return sPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone and what they're on, or only sBackground if psPicture's NULL, on an image of MakePreviewImage's with its colours in any
// order.  psPicture's what CAreaMovers draws of them in the area, iNearer than where they are, and bLit is whether it does.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPreview::Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, SPersonShown* psPerson, SPersonPicture* psPicture, int32 iNearer, bool bLit, ARGB32 sBackground)
{
	CImageAccessor*	pcColour;
	SInt32Vec2		sFeet;
	SInt32Vec2		sPoint;
	ARGB32			sPixel;
	int32			x;
	int32			y;

	mpsPerson = psPicture;
	if (mpsPerson != NULL)
	{
		sFeet = GetWalkScreenPlace(psPerson->sPlace);
		msPerson.Init(sFeet.x - PERSON_FEET_X, sFeet.y - PERSON_FEET_Y);
		miPerson = psPerson->sPlace.x + psPerson->sPlace.y + iNearer;
		SetOn(psPerson);
		SetCorner(psPerson, sFeet);
	}
	pcColour = CreateColourAccessor(pImage);
	for (y = 0; y < PREVIEW_HEIGHT; y++)
	{
		for (x = 0; x < PREVIEW_WIDTH; x++)
		{
			sPixel = sBackground;
			if (mpsPerson != NULL)
			{
				sPoint.Init(msCorner.x + x, msCorner.y + y);
				sPixel = GetPixel(pArea, sPoint, bLit, GetPreviewGround(sBackground, sPoint.x - msFoot.x, sPoint.y - msFoot.y));
			}
			pcColour->Set(x, y, &sPixel);
		}
	}
	pcColour->Kill();
	pImage->Changed();
}

