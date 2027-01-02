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
#include "CityUnits.h"


#define WATER_LINE_COLOUR	GetColour(0x96e8e2)
#define OUTLINE_MOST		600				//Pixels of one.
#define SMOKE_PAPER		GetColour(0xe0e0d8)
#define SMOKE_GLOW		GetColour(0xe06020)
#define SMOKE_BRIGHT	GetColour(0xffb060)
#define SMOKE_GREY		GetColour(0xb8c0c8)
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


static const SPersonJoint	gsFeet = {0, 0, 0};		//What they stand on, or the place a thing's at.


//////////////////////////////////////////////////////////////////////////
//
// Whether someone's seen from in front, 0, or from behind, 1.  Seen the
// other way of each, they're mirrored.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetFace(uint8 uiFacing)
{
	return IsSeenSide(uiFacing) ? 0 : 1;
}


#define ARC_FAR			16			//Pixels that a torch's light goes.
#define ARC_BRIGHT_FAR	21
#define ARC_DIM_FAR		11
#define ARC_LESS_BEHIND	2			//Their back's to us and the arc's in front of them, so it's only on their arms.
#define ARC_COLOUR		0x9fdcff
#define ARC_MOST		170			//Of 255: how much of what's by it is its colour.


//Where the arc is from a welder's hands, from in front and from behind: ARC_FORWARD and ARC_UP in PaintCity's PeopleThings.cpp.
static const int32	gaiArcAcross[PERSON_FACES] = {5, -5};
static const int32	gaiArcDown[PERSON_FACES] = {5, 0};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsTorchLit(EPersonThing eThing)
{
	return (eThing == TH_TorchLit) || (eThing == TH_TorchBright) || (eThing == TH_TorchDim);
}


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
	for (ui = 0; ui < FLASHES_MOST; ui++)
	{
		masFlashes[ui].cColours.Init();
		masFlashes[ui].cDepths.Init();
	}
	muiFlashes = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < FLASHES_MOST; ui++)
	{
		masFlashes[ui].cDepths.Kill();
		masFlashes[ui].cColours.Kill();
	}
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
void CPeoplePictures::Restart(void)
{
	muiPictures = 0;
	muiFlashes = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPeoplePictures::GetProblems(void) { return mcParts.GetProblems(); }
const char* CPeoplePictures::GetThingProblems(void) { return mszProblems.Text(); }
const char* CPeoplePictures::GetPaintingProblems(void) { return mcPaintings.GetProblems(); }
CPersonPaintings* CPeoplePictures::GetPaintings(void) { return &mcPaintings; }


//////////////////////////////////////////////////////////////////////////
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
	psPicture->iWeaponFace = 0;
	psPicture->bMirror = false;
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone in a pose, whose frames go round, and what they've in front of them.  The picture lasts until Restart.  Past
// the most there can be, it's drawn over the last.  iTwist is -1 or 1 for 30 degrees left or right of uiFacing.  Whoever isn't painted facing there
// is drawn as if they weren't twisted.
//
//////////////////////////////////////////////////////////////////////////
SPersonPicture* CPeoplePictures::Draw(const SPersonWear* psWear, EPersonPose ePose, uint8 uiFacing, uint32 uiFrame, EPersonThing eCarried, int32 iTwist)
{
	SPersonPicture*		psPicture;
	SPaintedWear		sPainted;
	SPaintedFrames		sFrames;
	uint8				uiFace;
	bool				bMirror;

	psPicture = Clear();
	bMirror = !IsAlongX(uiFacing);
	psPicture->bMirror = bMirror;
	uiFace = GetFace(uiFacing);
	if (mcPaintings.Find(psWear, &sPainted))
	{
		sFrames = FindFrames(&sPainted, ePose, uiFacing, uiFrame, iTwist);
		DrawPainted(psPicture, psWear, &sPainted, &sFrames, ePose, uiFace, eCarried, bMirror);
	}
	else
	{
		DrawModelled(psPicture, psWear, ePose, uiFace, uiFrame, eCarried, bMirror);
	}
	DrawOutline(psPicture);
	if (IsTorchLit(eCarried))
	{
		DrawArc(psPicture, eCarried, uiFace, bMirror);
	}
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawModelled(SPersonPicture* psDest, const SPersonWear* psWear, EPersonPose ePose, uint8 uiFace, uint32 uiFrame, EPersonThing eCarried, bool bMirror)
{
	const SPersonPose*	psPose;
	SPersonJoint		sHips;
	uint8				uiLegs;
	uint8				uiArms;

	psPose = &gasPersonPoses[ePose];
	uiLegs = (uint8)(psPose->uiLegs + uiFrame % psPose->uiLegFrames);
	uiArms = (uint8)(psPose->uiArms + uiFrame % psPose->uiArmFrames);
	sHips = gaaasPersonHips[psWear->uiBuild][uiFace][uiLegs];
	DrawPart(psDest, psWear, PS_Legs, uiFace, uiLegs, gsFeet, bMirror);
	DrawPart(psDest, psWear, PS_Middle, uiFace, uiLegs, gsFeet, bMirror);
	DrawPart(psDest, psWear, PS_Top, uiFace, uiArms, sHips, bMirror);
	if (psWear->auiStyles[PS_Pack] != PERSON_NO_PACK)
	{
		DrawPart(psDest, psWear, PS_Pack, uiFace, gauiPersonPackFrames[uiArms], sHips, bMirror);
	}
	psDest->sHead = AddPersonJoints(sHips, gaaasPersonHeads[psWear->uiBuild][uiFace][uiArms]);
	DrawPart(psDest, psWear, PS_Head, uiFace, gauiPersonHeadFrames[uiArms], psDest->sHead, bMirror);
	psDest->sHands = AddPersonJoints(sHips, gaaasPersonHands[psWear->uiBuild][uiFace][uiArms]);
	DrawCarried(psDest, eCarried, uiFace, TURNED_NONE, bMirror);
}


//////////////////////////////////////////////////////////////////////////
//
// Upright, lying, bowed, or hanging.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetHeadFrame(EPersonPose ePose)
{
	switch (ePose)
	{
	case PO_Lying:				return 1;
	case PO_StandingBowed:
	case PO_WalkingBowed:
	case PO_StandingEmbracing:	return 2;
	case PO_FallingHit:
	case PO_FallingKneeling:
	case PO_FallingOnHands:
	case PO_Fallen:				return 3;
	default:					return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they go with their arms still.  Those aren't painted turned, but whoever stands with theirs down is, and that's nearly the same.
//
//////////////////////////////////////////////////////////////////////////
static bool IsStrolling(EPersonPose ePose) { return (ePose == PO_Dawdling) || (ePose == PO_WalkingInPockets) || (ePose == PO_DawdlingInPockets); }


//////////////////////////////////////////////////////////////////////////
//
// The turned sheets are only for whoever's turned between two ways (iTwist), if everything they've on is painted so.
//
//////////////////////////////////////////////////////////////////////////
SPaintedFrames CPeoplePictures::FindFrames(const SPaintedWear* psPainted, EPersonPose ePose, uint8 uiFacing, uint32 uiFrame, int32 iTwist)
{
	const SPersonPose*	psPose;
	SPaintedFrames		sFrames;
	uint8				uiArms;
	uint8				uiTurned;

	psPose = &gasPaintingPoses[ePose];
	sFrames.uiLegs = (uint8)(psPose->uiLegs + uiFrame % psPose->uiLegFrames);
	sFrames.uiTop = (uint8)(psPose->uiArms + uiFrame % psPose->uiArmFrames);
	sFrames.uiHead = GetHeadFrame(ePose);
	uiTurned = (iTwist == 0) ? (uint8)TURNED_NONE : (uint8)(GetFace(uiFacing) * 2 + (((iTwist > 0) != !IsAlongX(uiFacing)) ? 1 : 0));		//In a mirror right's left.
	uiArms = (IsStrolling(ePose) && !mcPaintings.HasTurned(psPainted->auiPaintings[PP_Top], PP_Top, uiTurned, sFrames.uiTop)) ? gasPaintingPoses[PO_Standing].uiArms : sFrames.uiTop;
	sFrames.uiTurned = mcPaintings.IsTurned(psPainted, uiTurned, sFrames.uiLegs, uiArms, sFrames.uiHead) ? uiTurned : (uint8)TURNED_NONE;
	sFrames.uiTop = (sFrames.uiTurned != TURNED_NONE) ? uiArms : sFrames.uiTop;
	sFrames.bPackTurned = (psPainted->auiPaintings[PP_Pack] != PAINTING_NONE) && mcPaintings.HasTurned(psPainted->auiPaintings[PP_Pack], PP_Pack, sFrames.uiTurned, sFrames.uiTop);
	return sFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// The hips are where the legs' painting has them, and the head's where the top's has its own.  A pack that nobody's
// painted with is the modelled one.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPainted(SPersonPicture* psDest, const SPersonWear* psWear, const SPaintedWear* psPainted, const SPaintedFrames* psFrames, EPersonPose ePose, uint8 uiFace, EPersonThing eCarried, bool bMirror)
{
	SPersonJoint	sHips;
	SPersonJoint	sHead;
	uint8			uiLegs;
	uint8			uiTop;
	uint8			uiTurned;
	uint8			uiBuild;

	uiLegs = psFrames->uiLegs;
	uiTop = psFrames->uiTop;
	uiTurned = psFrames->uiTurned;
	if (uiTurned != TURNED_NONE)
	{
		sHips = mcPaintings.GetTurnedJoints(psPainted->auiPaintings[PP_Legs], uiTurned, uiLegs)->sHips;
		sHead = AddPersonJoints(sHips, mcPaintings.GetTurnedJoints(psPainted->auiPaintings[PP_Top], uiTurned, uiTop)->sHead);
	}
	else
	{
		sHips = gaaasPaintingJoints[psPainted->auiPaintings[PP_Legs]][uiFace][uiLegs].sHips;
		sHead = AddPersonJoints(sHips, gaaasPaintingJoints[psPainted->auiPaintings[PP_Top]][uiFace][uiTop].sHead);
	}
	psDest->sHead = sHead;
	DrawPaintedPart(psDest, psWear, GetPaintedPart(psPainted, PP_Legs, uiFace, uiTurned, uiLegs), gsFeet, bMirror);
	if (psPainted->auiPaintings[PP_Pack] != PAINTING_NONE)
	{
		DrawPaintedPart(psDest, psWear, GetPaintedPart(psPainted, PP_Pack, uiFace, psFrames->bPackTurned ? uiTurned : (uint8)TURNED_NONE, uiTop), sHips, bMirror);
	}
	else if (psWear->auiStyles[PS_Pack] != PERSON_NO_PACK)
	{
		DrawPart(psDest, psWear, PS_Pack, uiFace, gauiPersonPackFrames[gasPersonPoses[ePose].uiArms], sHips, bMirror);
	}
	DrawPaintedPart(psDest, psWear, GetPaintedPart(psPainted, PP_Top, uiFace, uiTurned, uiTop), sHips, bMirror);
	DrawPaintedPart(psDest, psWear, GetPaintedPart(psPainted, PP_Head, uiFace, uiTurned, psFrames->uiHead), sHead, bMirror);
	uiTop = gasPersonPoses[ePose].uiArms;
	uiBuild = gasPersonPaintings[psPainted->auiPaintings[PP_Top]].uiBuild;
	psDest->sHands = AddPersonJoints(sHips, (uiTurned != TURNED_NONE) ? gaaasPersonTurnedHands[uiBuild][uiTurned][uiTop] : gaaasPersonHands[uiBuild][uiFace][uiTop]);
	DrawCarried(psDest, eCarried, uiFace, uiTurned, bMirror);
}


//////////////////////////////////////////////////////////////////////////
//
// One pixel of theirs, from their feet, if it's nearer than what's been drawn there, or as near.  iNear is a part's
// (SPartPixel) with its joint's.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::PutNearer(SPersonPicture* psDest, int32 x, int32 y, bool bMirror, int32 iNear, ARGB32 sColour)
{
	int32	iDepth;

	x = bMirror ? PERSON_FEET_X - 1 - x : PERSON_FEET_X + x;
	y += PERSON_FEET_Y;
	iDepth = MOVER_DEPTH_MIDDLE + (iNear - PERSON_NEAR_MIDDLE) * DEPTH_UNITS / PERSON_NEAR_UNITS;
	if (iDepth >= psDest->cDepths.Get(x, y))
	{
		psDest->cColours.Set(x, y, sColour);
		psDest->cDepths.Set(x, y, (uint16)iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonPart* CPeoplePictures::GetPaintedPart(const SPaintedWear* psPainted, EPaintingPart ePart, uint8 uiFace, uint8 uiTurned, uint8 uiFrame)
{
	return (uiTurned != TURNED_NONE) ? mcPaintings.GetTurned(psPainted->auiPaintings[ePart], ePart, uiTurned, uiFrame) : mcPaintings.Get(psPainted->auiPaintings[ePart], ePart, uiFace, uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPaintedPart(SPersonPicture* psDest, const SPersonWear* psWear, SPersonPart* psPart, SPersonJoint sJoint, bool bMirror)
{
	SPaintedPixel*	psPixel;
	ARGB32			sColour;
	int32			x;
	int32			y;

	if ((psPart->uiWidth == 0) || (psPart->uiHeight == 0))
	{
		return;
	}
	psPixel = mcPaintings.GetPixels(psPart);
	for (y = 0; y < psPart->uiHeight; y++)
	{
		for (x = 0; x < psPart->uiWidth; x++)
		{
			if (psPixel->sColour != COLOUR_CLEAR)
			{
				sColour = (psPixel->uiTag == PT_Max) ? psPixel->sColour : ScaleColour(GetColour(GetWearColour(psWear, (psPixel->uiTag == PT_Cloth) ? PS_Top : PS_Head, (EPersonTag)psPixel->uiTag)), psPixel->uiPercent, 100);
				PutNearer(psDest, sJoint.iX + psPart->iLeft + x, sJoint.iY + psPart->iTop + y, bMirror, sJoint.iNear + psPixel->uiNear, sColour);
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

	psPicture = Clear();
	DrawThingAt(psPicture, eThing, GetFace(uiFacing), gsFeet, !IsAlongX(uiFacing));
	DrawOutline(psPicture);
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawThingAt(SPersonPicture* psDest, EPersonThing eThing, uint8 uiFace, SPersonJoint sJoint, bool bMirror)
{
	ARGB32	sColour;
	uint8	uiNear;
	int32	x;
	int32	y;

	for (y = 0; y < THING_HEIGHT; y++)
	{
		for (x = 0; x < THING_WIDTH; x++)
		{
			if (mcThings.Get(eThing, uiFace, x, y, &sColour, &uiNear))
			{
				PutNearer(psDest, sJoint.iX + x - THING_X, sJoint.iY + y - THING_Y, bMirror, sJoint.iNear + uiNear, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's in their hands, and the mask that goes with a torch.  Its arc has no line round it, so that's drawn later.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawCarried(SPersonPicture* psDest, EPersonThing eCarried, uint8 uiFace, uint8 uiTurned, bool bMirror)
{
	if (eCarried == TH_None)
	{
		return;
	}
	if (IsWeapon(eCarried))
	{
		DrawWeapon(psDest, eCarried, (uiTurned != TURNED_NONE) ? PERSON_FACES + uiTurned : uiFace, bMirror);
		return;
	}
	DrawThingAt(psDest, IsTorchLit(eCarried) ? TH_Torch : eCarried, uiFace, psDest->sHands, bMirror);
	if ((eCarried == TH_Torch) || (eCarried == TH_TorchReady) || IsTorchLit(eCarried))
	{
		DrawThingAt(psDest, (eCarried == TH_Torch) ? TH_MaskUp : TH_MaskDown, uiFace, psDest->sHead, bMirror);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the hand that has it.  Its line's only between it and them, as what's outermost gets one with the rest of them.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawWeapon(SPersonPicture* psDest, EPersonThing eWeapon, int32 iFace, bool bMirror)
{
	SPersonJoint	sHands;
	ARGB32			sColour;
	uint8			uiNear;
	int32			xDest;
	int32			yDest;
	int32			x;
	int32			y;
	bool			bLine;

	psDest->iWeaponFace = iFace;
	sHands = psDest->sHands;
	for (y = 0; y < WEAPON_HEIGHT; y++)
	{
		for (x = 0; x < WEAPON_WIDTH; x++)
		{
			if (!mcThings.GetWeapon(eWeapon, iFace, x, y, &sColour, &uiNear, &bLine))
			{
				continue;
			}
			xDest = sHands.iX + x - WEAPON_X;
			yDest = sHands.iY + y - WEAPON_Y;
			if (!bLine || (psDest->cDepths.Get(bMirror ? PERSON_FEET_X - 1 - xDest : PERSON_FEET_X + xDest, PERSON_FEET_Y + yDest) != 0))
			{
				PutNearer(psDest, xDest, yDest, bMirror, sHands.iNear + uiNear, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the gun in the hands of somebody who's been drawn, as it's fired.  Whoever points it away from us is in front of its flash, and there's none if
// they hide all of it but a few pixels.
//
//////////////////////////////////////////////////////////////////////////
SFlashPicture* CPeoplePictures::DrawFlash(SPersonPicture* psWho, EPersonThing eWeapon)
{
	SFlashPicture*	psFlash;
	ARGB32			sColour;
	uint8			uiNear;
	int32			iSeen;
	int32			xWho;
	int32			yWho;
	int32			x;
	int32			y;
	bool			bOver;

	if (muiFlashes >= FLASHES_MOST)
	{
		return NULL;
	}
	psFlash = &masFlashes[muiFlashes];
	if (psFlash->cColours.GetWidth() == 0)
	{
		psFlash->cColours.Init(FLASH_WIDTH, FLASH_HEIGHT);
		psFlash->cDepths.Init(FLASH_WIDTH, FLASH_HEIGHT);
	}
	psFlash->cColours.Fill(COLOUR_CLEAR);
	psFlash->cDepths.Fill(0);
	psFlash->sCorner.Init(psWho->bMirror ? FLASH_X - FLASH_WIDTH - psWho->sHands.iX : psWho->sHands.iX - FLASH_X, psWho->sHands.iY - FLASH_Y);
	iSeen = 0;
	for (y = 0; y < FLASH_HEIGHT; y++)
	{
		for (x = 0; x < FLASH_WIDTH; x++)
		{
			if (!mcThings.GetFlash(eWeapon, psWho->iWeaponFace, psWho->bMirror ? FLASH_WIDTH - 1 - x : x, y, &sColour, &uiNear, &bOver))
			{
				continue;
			}
			xWho = PERSON_FEET_X + psFlash->sCorner.x + x;
			yWho = PERSON_FEET_Y + psFlash->sCorner.y + y;
			if (!bOver && (xWho >= 0) && (xWho < PERSON_PICTURE_WIDTH) && (yWho >= 0) && (yWho < PERSON_PICTURE_HEIGHT) && (psWho->cColours.Get(xWho, yWho) != COLOUR_CLEAR))
			{
				continue;
			}
			psFlash->cColours.Set(x, y, sColour);
			psFlash->cDepths.Set(x, y, (uint16)(MOVER_DEPTH_MIDDLE + (psWho->sHands.iNear + uiNear - PERSON_NEAR_MIDDLE) * DEPTH_UNITS / PERSON_NEAR_UNITS));
			iSeen++;
		}
	}
	if (iSeen < FLASH_LEAST)
	{
		return NULL;
	}
	muiFlashes++;
	return psFlash;
}


//////////////////////////////////////////////////////////////////////////
//
// A torch's arc and its sparks, and its light on whoever has it.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawArc(SPersonPicture* psDest, EPersonThing eTorch, uint8 uiFace, bool bMirror)
{
	SInt32Vec2	sArc;
	int32		x;

	x = psDest->sHands.iX + gaiArcAcross[uiFace];
	sArc.Init(bMirror ? PERSON_FEET_X - 1 - x : PERSON_FEET_X + x, PERSON_FEET_Y + psDest->sHands.iY + gaiArcDown[uiFace]);
	LightFrom(psDest, sArc, ((eTorch == TH_TorchBright) ? ARC_BRIGHT_FAR : ((eTorch == TH_TorchDim) ? ARC_DIM_FAR : ARC_FAR)) / ((uiFace == 0) ? 1 : ARC_LESS_BEHIND));
	DrawThingAt(psDest, eTorch, uiFace, psDest->sHands, bMirror);
}


//////////////////////////////////////////////////////////////////////////
//
// Pale blue on what's within iFar pixels of an arc, and more of it the closer that is.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::LightFrom(SPersonPicture* psDest, SInt32Vec2 sArc, int32 iFar)
{
	ARGB32	sColour;
	int32	iLight;
	int32	x;
	int32	y;

	for (y = Greater(0, sArc.y - iFar); y < Lesser(PERSON_PICTURE_HEIGHT, sArc.y + iFar); y++)
	{
		for (x = Greater(0, sArc.x - iFar); x < Lesser(PERSON_PICTURE_WIDTH, sArc.x + iFar); x++)
		{
			sColour = psDest->cColours.Get(x, y);
			iLight = 100 - ((x - sArc.x) * (x - sArc.x) + (y - sArc.y) * (y - sArc.y)) * 100 / (iFar * iFar);
			if ((sColour != COLOUR_CLEAR) && (sColour != PERSON_OUTLINE_COLOUR) && (iLight > 0))
			{
				psDest->cColours.Set(x, y, MixColour((GetColour(ARC_COLOUR) & 0x00ffffff) | ((uint32)(iLight * ARC_MOST / 100) << 24), ScaleColour(sColour, 100 + iLight / 2, 100)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPart(SPersonPicture* psDest, const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiFace, uint8 uiFrame, SPersonJoint sJoint, bool bMirror)
{
	SPersonPart*	psPart;
	SPartPixel*		psPixel;
	ARGB32			asColours[PT_Max];
	int32			i;
	int32			x;
	int32			y;

	for (i = 0; i < PT_Max; i++)
	{
		asColours[i] = GetColour(GetWearColour(psWear, eSlot, (EPersonTag)i));
	}
	psPart = mcParts.Get(eSlot, psWear->auiStyles[eSlot], psWear->uiBuild, uiFace, uiFrame);
	if ((psPart->uiWidth == 0) || (psPart->uiHeight == 0))
	{
		return;
	}
	psPixel = mcParts.GetPixels(psPart);
	for (y = 0; y < psPart->uiHeight; y++)
	{
		for (x = 0; x < psPart->uiWidth; x++)
		{
			if (psPixel->uiTag != PT_Max)
			{
				PutNearer(psDest, sJoint.iX + psPart->iLeft + x, sJoint.iY + psPart->iTop + y, bMirror, sJoint.iNear + psPixel->uiNear, ScaleColour(asColours[psPixel->uiTag], psPixel->uiPercent, 100));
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

	sUnder = psDest->cColours.Get(x, y);
	psDest->cColours.Set(x, y, (sUnder != COLOUR_CLEAR) ? MixColour(sColour, sUnder) : sColour);
	psDest->cDepths.Set(x, y, (uint16)Greater((int32)psDest->cDepths.Get(x, y), MOVER_DEPTH_MIDDLE));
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

	iFace = GetFace(uiFacing);
	iBack = (iFace == 0) ? -1 : 1;
	if (uiSmoke == SK_AtMouth)
	{
		sEnd.Init(PERSON_FEET_X + psDest->sHead.iX + aaiEnds[iFace][0], PERSON_FEET_Y + psDest->sHead.iY + aaiEnds[iFace][1]);
	}
	else
	{
		sEnd.Init(PERSON_FEET_X + aaiHands[iFace][0], PERSON_FEET_Y + aaiHands[iFace][1]);
	}
	if (!IsAlongX(uiFacing))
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
			PutOver(psDest, x, sEnd.y - 2 - iUp, (SMOKE_GREY & ~COLOUR_OPAQUE) | Set8BitAlphaColour(uiThick));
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
	ARGB32	sColour;
	int32	iSide;
	int32	iSteps;
	int32	i;
	int32	x;
	int32	y;

	sColour = GetColour(GetWearColour(psWear, PS_Top, PT_Skin));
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
// Whatever's less than so many rows over their feet is under water, and there's a line of light along that.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::CutAtWater(SPersonPicture* psDest, int32 iRows)
{
	int32	iSurface;
	int32	x;
	int32	y;

	iSurface = PERSON_FEET_Y - iRows;
	for (y = iSurface; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			if ((y == iSurface) && (psDest->cDepths.Get(x, y) != 0))
			{
				psDest->cColours.Set(x, y, WATER_LINE_COLOUR);
				continue;
			}
			psDest->cColours.Set(x, y, COLOUR_CLEAR);
			psDest->cDepths.Set(x, y, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far someone goes in one of a pose's frames, in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetFrameUnits(EPersonPose ePose) { return ((ePose == PO_Running) || (ePose == PO_RunningForward)) ? PERSON_RUN_UNITS : PERSON_FRAME_UNITS; }

