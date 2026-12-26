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
#include "PeoplePictures.h"


#define OUTLINE_MOST		600				//Pixels of one.


struct SPersonOutline
{
	uint8	uiX;
	uint8	uiY;
	uint16	uiDepth;
};


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then everyone is drawn plainly.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::Init(const char* szDirectory)
{
	SPersonPicture*	psPicture;
	size			ui;

	mcParts.Init(szDirectory);
	mcPaintings.Init(szDirectory);
	mszProblems.Init();
	mcThings.Init(szDirectory, &mszProblems);
	masPictures.Init();
	for (ui = 0; ui < PEOPLE_PICTURES_MOST; ui++)
	{
		psPicture = masPictures.Add();
		psPicture->cColours.Init();
		psPicture->cDepths.Init();
	}
	muiPictures = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->cDepths.Kill();
		masPictures.Get(ui)->cColours.Kill();
	}
	masPictures.Kill();
	mcThings.Kill();
	mszProblems.Kill();
	mcPaintings.Kill();
	mcParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pictures there were aren't wanted any longer.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::Restart(void) { muiPictures = 0; }
const char* CPeoplePictures::GetProblems(void) { return mcParts.GetProblems(); }
const char* CPeoplePictures::GetThingProblems(void) { return mszProblems.Text(); }
const char* CPeoplePictures::GetPaintingProblems(void) { return mcPaintings.GetProblems(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonJoint AddPersonJoints(SPersonJoint sOne, SPersonJoint sOther)
{
	sOne.iX = (int8)(sOne.iX + sOther.iX);
	sOne.iY = (int8)(sOne.iY + sOther.iY);
	sOne.iNear = (int8)(sOne.iNear + sOther.iNear);
	return sOne;
}


//////////////////////////////////////////////////////////////////////////
//
// The next picture there is, with nothing on it.
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CPeoplePictures::Clear(void)
{
	SPersonPicture*	psPicture;

	psPicture = masPictures.Get(muiPictures);
	muiPictures = (muiPictures < PEOPLE_PICTURES_MOST - 1) ? muiPictures + 1 : muiPictures;
	if (psPicture->cColours.GetWidth() == 0)
	{
		psPicture->cColours.Init(PERSON_PICTURE_WIDTH, PERSON_PICTURE_HEIGHT);
		psPicture->cDepths.Init(PERSON_PICTURE_WIDTH, PERSON_PICTURE_HEIGHT);
	}
	psPicture->cColours.Fill(COLOUR_CLEAR);
	psPicture->cDepths.Fill(0);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone in a pose, whose frames go round, and what they've in front of them.  The picture lasts until Restart.  Past
// the most there can be, it's drawn over the last.
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CPeoplePictures::Draw(const SPersonWear* psWear, EPersonPose ePose, uint8 uiFacing, uint32 uiFrame, EPersonThing eCarried)
{
	SPersonPicture*		psPicture;
	SPaintedWear		sPainted;
	uint8				uiFace;
	bool				bMirror;

	psPicture = Clear();
	bMirror = (uiFacing == CS_South) || (uiFacing == CS_North);
	uiFace = (uint8)(((uiFacing == CS_East) || (uiFacing == CS_South)) ? 0 : 1);
	if (mcPaintings.Find(psWear, &sPainted))
	{
		DrawPainted(psPicture, psWear, &sPainted, ePose, uiFace, uiFrame, eCarried, bMirror);
	}
	else
	{
		DrawModelled(psPicture, psWear, ePose, uiFace, uiFrame, eCarried, bMirror);
	}
	DrawOutline(psPicture);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawModelled(SPersonPicture* psDest, const SPersonWear* psWear, EPersonPose ePose, uint8 uiFace, uint32 uiFrame, EPersonThing eCarried, bool bMirror)
{
	const SPersonPose*	psPose;
	SPersonJoint		sFeet;
	SPersonJoint		sHips;
	uint8				uiLegs;
	uint8				uiArms;

	psPose = &gasPersonPoses[ePose];
	uiLegs = (uint8)(psPose->uiLegs + uiFrame % psPose->uiLegFrames);
	uiArms = (uint8)(psPose->uiArms + uiFrame % psPose->uiArmFrames);
	sFeet.iX = 0;
	sFeet.iY = 0;
	sFeet.iNear = 0;
	sHips = gaaasPersonHips[psWear->uiBuild][uiFace][uiLegs];
	DrawPart(psDest, psWear, PS_Legs, uiFace, uiLegs, sFeet, bMirror);
	DrawPart(psDest, psWear, PS_Middle, uiFace, uiLegs, sFeet, bMirror);
	DrawPart(psDest, psWear, PS_Top, uiFace, uiArms, sHips, bMirror);
	if (psWear->auiStyles[PS_Pack] != PERSON_NO_PACK)
	{
		DrawPart(psDest, psWear, PS_Pack, uiFace, gauiPersonPackFrames[uiArms], sHips, bMirror);
	}
	DrawPart(psDest, psWear, PS_Head, uiFace, gauiPersonHeadFrames[uiArms], AddPersonJoints(sHips, gaaasPersonHeads[psWear->uiBuild][uiFace][uiArms]), bMirror);
	if (eCarried != TH_None)
	{
		DrawThingAt(psDest, eCarried, uiFace, AddPersonJoints(sHips, gaasPersonHands[psWear->uiBuild][uiFace]), bMirror);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The hips are where the legs' painting has them, and the head's where the top's has its own.  A pack that nobody's
// painted with is the modelled one.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPainted(SPersonPicture* psDest, const SPersonWear* psWear, const SPaintedWear* psPainted, EPersonPose ePose, uint8 uiFace, uint32 uiFrame, EPersonThing eCarried, bool bMirror)
{
	const SPersonPose*	psPose;
	SPersonJoint		sFeet;
	SPersonJoint		sHips;
	SPersonJoint		sHead;
	uint8				uiLegs;
	uint8				uiTop;

	psPose = &gasPaintingPoses[ePose];
	uiLegs = (uint8)(psPose->uiLegs + uiFrame % psPose->uiLegFrames);
	uiTop = (uint8)(psPose->uiArms + uiFrame % psPose->uiArmFrames);
	sFeet.iX = 0;
	sFeet.iY = 0;
	sFeet.iNear = 0;
	sHips = gaaasPaintingJoints[psPainted->auiPaintings[PP_Legs]][uiFace][uiLegs].sHips;
	sHead = AddPersonJoints(sHips, gaaasPaintingJoints[psPainted->auiPaintings[PP_Top]][uiFace][uiTop].sHead);
	DrawPaintedPart(psDest, psWear, psPainted->auiPaintings[PP_Legs], PP_Legs, uiFace, uiLegs, sFeet, bMirror);
	if (psPainted->auiPaintings[PP_Pack] != PAINTING_NONE)
	{
		DrawPaintedPart(psDest, psWear, psPainted->auiPaintings[PP_Pack], PP_Pack, uiFace, uiTop, sHips, bMirror);
	}
	else if (psWear->auiStyles[PS_Pack] != PERSON_NO_PACK)
	{
		DrawPart(psDest, psWear, PS_Pack, uiFace, gauiPersonPackFrames[gasPersonPoses[ePose].uiArms], sHips, bMirror);
	}
	DrawPaintedPart(psDest, psWear, psPainted->auiPaintings[PP_Top], PP_Top, uiFace, uiTop, sHips, bMirror);
	DrawPaintedPart(psDest, psWear, psPainted->auiPaintings[PP_Head], PP_Head, uiFace, (uint8)((ePose == PO_Lying) ? 1 : 0), sHead, bMirror);
	if (eCarried != TH_None)
	{
		DrawThingAt(psDest, eCarried, uiFace, AddPersonJoints(sHips, gaasPersonHands[psWear->uiBuild][uiFace]), bMirror);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a painted part's pixels that are nearer than what's been drawn, or as near.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPaintedPart(SPersonPicture* psDest, const SPersonWear* psWear, uint8 uiPainting, EPaintingPart ePart, uint8 uiFace, uint8 uiFrame, SPersonJoint sJoint, bool bMirror)
{
	SPersonPart*	psPart;
	SPaintedPixel*	psPixel;
	ARGB32			sColour;
	int32			iDepth;
	int32			iX;
	int32			iY;
	int32			x;
	int32			y;

	psPart = mcPaintings.Get(uiPainting, ePart, uiFace, uiFrame);
	if ((psPart->uiWidth == 0) || (psPart->uiHeight == 0))
	{
		return;
	}
	psPixel = mcPaintings.GetPixels(psPart);
	for (y = 0; y < psPart->uiHeight; y++)
	{
		iY = PERSON_FEET_Y + sJoint.iY + psPart->iTop + y;
		for (x = 0; x < psPart->uiWidth; x++)
		{
			iX = PERSON_FEET_X + sJoint.iX + psPart->iLeft + x;
			iX = bMirror ? 2 * PERSON_FEET_X - 1 - iX : iX;
			iDepth = PERSON_DEPTH_MIDDLE + (psPixel->uiNear - PERSON_NEAR_MIDDLE + sJoint.iNear) * DEPTH_UNITS / PERSON_NEAR_UNITS;
			if ((psPixel->sColour != COLOUR_CLEAR) && (iX >= 0) && (iX < PERSON_PICTURE_WIDTH) && (iY >= 0) && (iY < PERSON_PICTURE_HEIGHT) && (iDepth >= psDest->cDepths.Get(iX, iY)))
			{
				sColour = (psPixel->uiTag == PT_Max) ? psPixel->sColour : ShadeColour(GetWearColour(psWear, PS_Head, (EPersonTag)psPixel->uiTag), psPixel->uiPercent, 100);
				psDest->cColours.Set(iX, iY, sColour);
				psDest->cDepths.Set(iX, iY, (uint16)iDepth);
			}
			psPixel++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A thing by itself, where someone's feet would be.
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CPeoplePictures::DrawThing(EPersonThing eThing, uint8 uiFacing)
{
	SPersonPicture*	psPicture;
	SPersonJoint	sPlace;

	psPicture = Clear();
	sPlace.iX = 0;
	sPlace.iY = 0;
	sPlace.iNear = 0;
	DrawThingAt(psPicture, eThing, (uint8)(((uiFacing == CS_East) || (uiFacing == CS_South)) ? 0 : 1), sPlace, (uiFacing == CS_South) || (uiFacing == CS_North));
	DrawOutline(psPicture);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Those of its pixels that are nearer than what's been drawn, or as near.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawThingAt(SPersonPicture* psDest, EPersonThing eThing, uint8 uiFace, SPersonJoint sJoint, bool bMirror)
{
	ARGB32	sColour;
	uint8	uiNear;
	int32	iDepth;
	int32	iX;
	int32	iY;
	int32	x;
	int32	y;

	for (y = 0; y < THING_HEIGHT; y++)
	{
		iY = PERSON_FEET_Y + sJoint.iY + y - THING_Y;
		for (x = 0; x < THING_WIDTH; x++)
		{
			iX = PERSON_FEET_X + sJoint.iX + x - THING_X;
			iX = bMirror ? 2 * PERSON_FEET_X - 1 - iX : iX;
			if (mcThings.Get(eThing, uiFace, x, y, &sColour, &uiNear) && (iX >= 0) && (iX < PERSON_PICTURE_WIDTH) && (iY >= 0) && (iY < PERSON_PICTURE_HEIGHT))
			{
				iDepth = PERSON_DEPTH_MIDDLE + (uiNear - PERSON_NEAR_MIDDLE + sJoint.iNear) * DEPTH_UNITS / PERSON_NEAR_UNITS;
				if (iDepth >= psDest->cDepths.Get(iX, iY))
				{
					psDest->cColours.Set(iX, iY, sColour);
					psDest->cDepths.Set(iX, iY, (uint16)iDepth);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a part's pixels that are nearer than what's been drawn, or as
// near.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPart(SPersonPicture* psDest, const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiFace, uint8 uiFrame, SPersonJoint sJoint, bool bMirror)
{
	SPersonPart*	psPart;
	SPartPixel*		psPixel;
	uint32			auiColours[PT_Max];
	int32			iDepth;
	int32			iLeft;
	int32			iTop;
	int32			iX;
	int32			i;
	int32			x;
	int32			y;

	for (i = 0; i < PT_Max; i++)
	{
		auiColours[i] = GetWearColour(psWear, eSlot, (EPersonTag)i);
	}
	psPart = mcParts.Get(eSlot, psWear->auiStyles[eSlot], psWear->uiBuild, uiFace, uiFrame);
	if ((psPart->uiWidth == 0) || (psPart->uiHeight == 0))
	{
		return;
	}
	psPixel = mcParts.GetPixels(psPart);
	iLeft = PERSON_FEET_X + sJoint.iX + psPart->iLeft;
	iTop = PERSON_FEET_Y + sJoint.iY + psPart->iTop;
	for (y = iTop; y < iTop + psPart->uiHeight; y++)
	{
		for (x = iLeft; x < iLeft + psPart->uiWidth; x++)
		{
			iX = bMirror ? 2 * PERSON_FEET_X - 1 - x : x;
			iDepth = PERSON_DEPTH_MIDDLE + (psPixel->uiNear - PERSON_NEAR_MIDDLE + sJoint.iNear) * DEPTH_UNITS / PERSON_NEAR_UNITS;
			if ((psPixel->uiTag != PT_Max) && (iX >= 0) && (iX < PERSON_PICTURE_WIDTH) && (y >= 0) && (y < PERSON_PICTURE_HEIGHT) && (iDepth >= psDest->cDepths.Get(iX, y)))
			{
				psDest->cColours.Set(iX, y, ShadeColour(auiColours[psPixel->uiTag], psPixel->uiPercent, 100));
				psDest->cDepths.Set(iX, y, (uint16)iDepth);
			}
			psPixel++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Round the outside, so that someone's plain to see on a dark street.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawOutline(SPersonPicture* psDest)
{
	SPersonOutline	asPixels[OUTLINE_MOST];
	uint16			uiDepth;
	int32			iPixels;
	int32			i;
	int32			x;
	int32			y;

	//They're set afterwards, or an outline would have one of its own.
	iPixels = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			if (psDest->cDepths.Get(x, y) == 0)
			{
				uiDepth = (uint16)Greater(Greater((int32)psDest->cDepths.Get(x - 1, y), (int32)psDest->cDepths.Get(x + 1, y)), Greater((int32)psDest->cDepths.Get(x, y - 1), (int32)psDest->cDepths.Get(x, y + 1)));
				if ((uiDepth != 0) && (iPixels < OUTLINE_MOST))
				{
					asPixels[iPixels].uiX = (uint8)x;
					asPixels[iPixels].uiY = (uint8)y;
					asPixels[iPixels].uiDepth = uiDepth;
					iPixels++;
				}
			}
		}
	}
	for (i = 0; i < iPixels; i++)
	{
		psDest->cColours.Set(asPixels[i].uiX, asPixels[i].uiY, PERSON_OUTLINE_COLOUR);
		psDest->cDepths.Set(asPixels[i].uiX, asPixels[i].uiY, asPixels[i].uiDepth);
	}
}

