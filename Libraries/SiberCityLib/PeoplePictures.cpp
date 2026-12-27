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
#define SMOKE_PAPER		0xffd8e0e0	//Red's the lowest byte.
#define SMOKE_GLOW		0xff2060e0
#define SMOKE_BRIGHT	0xff60b0ff
#define SMOKE_GREY		0x00c8c0b8
#define SMOKE_THICK		150			//Of 255, just over the cigarette.
#define SMOKE_WISP		9			//Pixels high.
#define SMOKE_FLICKER	8			//Ticks.
#define SMOKE_RISE		5			//The same, to a pixel,
#define SMOKE_SWAY		9			//and before it bends the other way.
#define HELD_SHOULDER	3			//Pixels from the middle of a child to their shoulder,
#define HELD_HIGH		19			//that it's above their feet,
#define HELD_HAND		20			//and that a grown-up's hand is above theirs.
#define HELD_LEAST		3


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
CPersonPaintings* CPeoplePictures::GetPaintings(void) { return &mcPaintings; }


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
	psDest->sHead = AddPersonJoints(sHips, gaaasPersonHeads[psWear->uiBuild][uiFace][uiArms]);
	DrawPart(psDest, psWear, PS_Head, uiFace, gauiPersonHeadFrames[uiArms], psDest->sHead, bMirror);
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
	psDest->sHead = sHead;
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


//////////////////////////////////////////////////////////////////////////
//
// Over everything of theirs, as near as where they stand, and mixed with what's there if it can be seen through.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::PutOver(SPersonPicture* psDest, int32 x, int32 y, ARGB32 sColour)
{
	ARGB32	sUnder;
	ARGB32	sMixed;
	uint32	uiThick;
	int32	i;

	if ((x >= 0) && (x < PERSON_PICTURE_WIDTH) && (y >= 0) && (y < PERSON_PICTURE_HEIGHT))
	{
		sUnder = psDest->cColours.Get(x, y);
		uiThick = sColour >> 24;
		if ((sUnder != COLOUR_CLEAR) && (uiThick != 255))
		{
			sMixed = 0xff000000;
			for (i = 0; i < 24; i += 8)
			{
				sMixed |= ((((sColour >> i) & 0xff) * uiThick + ((sUnder >> i) & 0xff) * (255 - uiThick)) / 255) << i;
			}
			sColour = sMixed;
		}
		psDest->cColours.Set(x, y, sColour);
		psDest->cDepths.Set(x, y, (uint16)Greater((int32)psDest->cDepths.Get(x, y), PERSON_DEPTH_MIDDLE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A cigarette with its end alight, and a wisp of smoke that goes up from it and is gone.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawSmoke(SPersonPicture* psDest, uint8 uiSmoke, uint8 uiFacing, uint32 uiTick)
{
	static const int8	aaiEnds[PERSON_FACES][2] = {{6, 5}, {-7, 5}};			//Where its end is if it's at the mouth, from the head's joint,
	static const int8	aaiHands[PERSON_FACES][2] = {{-4, -16}, {-9, -20}};		//and if it's in the hand, from the feet.
	SInt32Vec2			sEnd;
	uint32				uiThick;
	int32				iFace;
	int32				iBack;
	int32				iUp;
	int32				x;

	iFace = ((uiFacing == CS_East) || (uiFacing == CS_South)) ? 0 : 1;
	iBack = (iFace == 0) ? -1 : 1;
	if (uiSmoke == SK_AtMouth)
	{
		sEnd.Init(PERSON_FEET_X + psDest->sHead.iX + aaiEnds[iFace][0], PERSON_FEET_Y + psDest->sHead.iY + aaiEnds[iFace][1]);
	}
	else
	{
		sEnd.Init(PERSON_FEET_X + aaiHands[iFace][0], PERSON_FEET_Y + aaiHands[iFace][1]);
	}
	if ((uiFacing == CS_South) || (uiFacing == CS_North))
	{
		sEnd.x = 2 * PERSON_FEET_X - 1 - sEnd.x;
		iBack = -iBack;
	}
	PutOver(psDest, sEnd.x + iBack, sEnd.y, SMOKE_PAPER);
	PutOver(psDest, sEnd.x, sEnd.y, ((uiSmoke == SK_AtMouth) && (uiTick / SMOKE_FLICKER % 3 != 0)) ? SMOKE_BRIGHT : SMOKE_GLOW);
	for (iUp = 0; iUp < SMOKE_WISP; iUp++)
	{
		x = sEnd.x + (int32)(((uint32)iUp + uiTick / SMOKE_SWAY) / 3 & 1);
		if ((uiTick / SMOKE_RISE + SMOKE_WISP - (uint32)iUp) % 4 != 0)
		{
			uiThick = (uint32)(SMOKE_THICK * (SMOKE_WISP - iUp) / SMOKE_WISP);
			PutOver(psDest, x, sEnd.y - 2 - iUp, SMOKE_GREY | (uiThick << 24));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A child's arm that's up to the hand of whoever they walk beside, who's sFrom pixels away.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawHeldHand(SPersonPicture* psDest, const SPersonWear* psWear, SInt32Vec2 sFrom)
{
	uint32	uiSkin;
	ARGB32	sColour;
	int32	iSide;
	int32	iSteps;
	int32	i;
	int32	x;
	int32	y;

	uiSkin = GetWearColour(psWear, PS_Top, PT_Skin);
	sColour = 0xff000000 | ((uiSkin & 0xff) << 16) | (uiSkin & 0xff00) | ((uiSkin >> 16) & 0xff);
	iSide = (sFrom.x >= 0) ? 1 : -1;
	iSteps = Greater(abs(sFrom.x) - HELD_SHOULDER, HELD_LEAST);
	for (i = 0; i <= iSteps; i++)
	{
		x = PERSON_FEET_X + iSide * (HELD_SHOULDER + i);
		y = PERSON_FEET_Y - HELD_HIGH + (sFrom.y + HELD_HIGH - HELD_HAND) * i / iSteps;
		PutOver(psDest, x, y - 1, PERSON_OUTLINE_COLOUR);
		PutOver(psDest, x, y, sColour);
		PutOver(psDest, x, y + 1, (i == iSteps) ? sColour : PERSON_OUTLINE_COLOUR);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't part of any pose: a cigarette, and a hand that's held.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawTouches(SPersonPicture* psDest, const SPersonShown* psShown, uint32 uiTick)
{
	SInt32Vec2	sFrom;

	if (psShown->uiSmoke != SK_None)
	{
		DrawSmoke(psDest, psShown->uiSmoke, psShown->uiFacing, uiTick);
	}
	if (psShown->bHeld)
	{
		sFrom.x = (psShown->sHeldFrom.x - psShown->sHeldFrom.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS);
		sFrom.y = (psShown->sHeldFrom.x + psShown->sHeldFrom.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS);
		DrawHeldHand(psDest, psShown->psWear, sFrom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far someone goes in one of a pose's frames, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetFrameUnits(EPersonPose ePose) { return ((ePose == PO_Running) || (ePose == PO_RunningForward)) ? PERSON_RUN_UNITS : PERSON_FRAME_UNITS; }

