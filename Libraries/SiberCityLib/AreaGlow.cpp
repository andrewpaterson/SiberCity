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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "AreaGlow.h"


#define SIGN_BRIGHT			130		//The most of a lit pixel's red, green and blue is this, and
#define SIGN_COLOURED		50		//as far as this from the least.
#define SIGN_LEAST_LIT		12		//Pixels.
#define SIGN_REACH			13		//In fine cells: 2.9 m, and
#define SIGN_REACH_MOST		24		//5.3 m, for the largest.
#define SIGNAL_REACH		24		//A railway's, down to the track.
#define SIGN_BEHIND			5		//Fine cells back from the middle of a sign: the far side of the wall, that it doesn't light.
#define GLOW_MOST			125		//The most that one sign lights anything, of 255,
#define GLOW_MOST_TUBE		42		//as there are many tubes in a row,
#define GLOW_MOST_SIGNAL	190		//a railway's signal is small and high up, and
#define GLOW_MOST_SCREEN	80		//a screen is two.
#define GLOW_MOST_PROGRAMME	92		//What a television lights anything by,
#define GLOW_MOST_TEXT		60		//what a terminal does, and
#define GLOW_MOST_STEADY	70		//what else has a screen.
#define GLOW_MOST_LAMP		135		//What a lamp lights the ground right by it by.
#define LAMP_RED			205		//Its bulb or its tube is as bright as this, and
#define LAMP_GREEN			165		//no more orange than this.
#define LAMP_LEAST_LIT		4		//Pixels.
#define LAMP_OVER			1		//Fine cells over the middle of a lamp's light that it still lights.
#define LAMPS_IN_ROW		64		//At most, that light any of the one row.
#define LAMP_WHITENESS		20		//Of 100, as SCREEN_WHITENESS.
#define GLOW_MOST_BEAM		200		//What a floodlight lights something right in front of it by.
#define BEAM_EDGE			108		//The cosine of how far a floodlight's beam goes to each side, squared, of 256: 50 degrees, and
#define BEAM_WHOLE			166		//within 36 degrees all of it is there.
#define SCREEN_REACH		9		//In fine cells: 2 m, and one more for each
#define SCREEN_REACH_LIT	30		//pixels of it.
#define SCREEN_BRIGHTEST	140		//Of 100: how bright a frame may be next to how it was painted.
#define SCREEN_WHITENESS	35		//Of 100: how much of a screen's light isn't in its colour.
#define SCREEN_OUT			30		//One that's less than this gives no light.
#define REFLECTION_MOST		150
#define REFLECTION_MORE		10		//Pixels further than what's lit.
#define GLOW_BESIDE			250		//Pixels: a sign further than this from the area doesn't light any of it.
#define GLOW_OWN			420		//How much of its own colour what's lit shows, and
#define GLOW_OVER			44		//how much of the light's, of 256.
#define GLOW_PARTS			8		//What's lit is measured in: so many to a fine cell, which is
#define GLOW_CELL_WIDTH		(CELL_HALF_WIDTH / PATTERN_SIZE)	//as many pixels across as this and half as many down,
#define GLOW_GROUND			12		//and in those parts, how far from the ground the wet of it is still seen.


//////////////////////////////////////////////////////////////////////////
//
// The store outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Init(CPictureStore* pcStore, CPropTable* pcProps, int32 iWidth, int32 iHeight)
{
	mpcStore = pcStore;
	mpcProps = pcProps;
	miWidth = iWidth;
	miHeight = iHeight;
	masSigns.Init();
	masFrames.Init();
	masLights.Init();
	masReaches.Init();
	mcHeadlights.Init(iWidth, iHeight);
	mauiLight.Init();
	mauiLight.AddNum((size)iWidth * iHeight * 3);
	mauiLight.Zero();
	mbLamps = false;
	mauiLamps.Init();
	mauiLamps.AddNum((size)iWidth * iHeight * 3);
	maiLampDepths.Init();
	maiLampDepths.AddNum((size)iWidth * iHeight);
	mauiLampRows.Init();
	mauiLampRows.AddNum(iHeight);
	mauiLampRows.Zero();
	muiLamps = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Kill(void)
{
	mauiLampRows.Kill();
	maiLampDepths.Kill();
	mauiLamps.Kill();
	mauiLight.Kill();
	mcHeadlights.Kill();
	masReaches.Kill();
	masLights.Kill();
	masFrames.Kill();
	masSigns.Kill();
	mpcProps = NULL;
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Clear(void)
{
	masReaches.ReInit();
	masLights.ReInit();
	mcHeadlights.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaGlow::NumLights(void) const { return masLights.NumElements(); }
SAreaLight* CAreaGlow::GetLight(size uiLight) { return masLights.Get(uiLight); }
CHeadlights* CAreaGlow::GetHeadlights(void) { return &mcHeadlights; }
void CAreaGlow::SetLamps(bool bLamps) { mbLamps = bLamps; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSignLight* CAreaGlow::GetSign(size uiPicture)
{
	SPropPicture*	psProp;
	SSignLight*		psSign;
	size			uiFirst;

	uiFirst = masSigns.NumElements();
	if (uiPicture >= uiFirst)
	{
		masSigns.AddNum(uiPicture + 1 - uiFirst);
		memset(masSigns.Get(uiFirst), 0, (uiPicture + 1 - uiFirst) * sizeof(SSignLight));
	}
	psSign = masSigns.Get(uiPicture);
	psProp = mpcStore->GetProp(uiPicture);
	if (!psSign->bLooked)
	{
		psSign->bLooked = true;
		psSign->uiFront = uiPicture;
		if ((psProp != NULL) && IsFloodlight(psProp->uiProp))
		{
			if (IsSeenSide(psProp->uiTurn))
			{
				psSign->uiFront = mpcStore->NumPatternPictures() + mpcStore->GetPropPictures()->Find(psProp->uiProp, (uint8)((psProp->uiTurn + PATTERN_TURNS / 2) % PATTERN_TURNS));
			}
			LookAt(psSign, psSign->uiFront, &mpcStore->GetProp(psSign->uiFront)->cColours);
			TurnRound(psSign, uiPicture);
			psSign->bBeam = true;
			psSign->iMost = GLOW_MOST_BEAM;
		}
		else if ((psProp != NULL) && (IsNeon(psProp->uiProp) || IsSignal(psProp->uiProp) || (GetLampReach(psProp->uiProp) > 0)))
		{
			LookAt(psSign, uiPicture, &psProp->cColours);
		}
		else if ((psProp != NULL) && (GetScreenKind(psProp->uiProp) != SN_None))
		{
			if (IsSeenSide(psProp->uiTurn))
			{
				psSign->uiFront = mpcStore->NumPatternPictures() + mpcStore->GetPropPictures()->Find(psProp->uiProp, (uint8)((psProp->uiTurn + PATTERN_TURNS / 2) % PATTERN_TURNS));
			}
			LookAtScreen(psSign, psSign->uiFront, &mpcStore->GetProp(psSign->uiFront)->cColours);
			TurnRound(psSign, uiPicture);
		}
	}
	return psSign;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture that what's lit of it is on, whose frames it goes by.
//
//////////////////////////////////////////////////////////////////////////
size CAreaGlow::GetFront(SAreaLight* psLight) { return GetSign(psLight->uiPicture)->uiFront; }


//////////////////////////////////////////////////////////////////////////
//
// As it is in the frame that it shows.
//
//////////////////////////////////////////////////////////////////////////
SSignLight* CAreaGlow::GetSignNow(SAreaLight* psLight)
{
	SSignLight*	psSign;

	psSign = GetSign(psLight->uiPicture);
	return (psLight->iFrame < 0) ? psSign : masFrames.Get(psSign->uiFrames + psLight->iFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// What a sign gives off in each of its frames, by how much of it's lit then.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LookAtFrames(size uiPicture, SChangingPicture* psChanging)
{
	CColourPicture	cColours;
	SChangingPixel*	psPixel;
	SSignLight*		psSign;
	SSignLight		sFrame;
	bool			bScreen;
	size			uiFront;
	size			ui;
	int32			iPercent;
	int32			i;

	psSign = GetSign(uiPicture);
	psSign->uiFrames = masFrames.NumElements();
	psSign->iFrames = psChanging->iFrames;
	bScreen = psSign->bScreen;
	uiFront = psSign->uiFront;
	cColours.Init();
	cColours.Copy(&mpcStore->GetProp(uiFront)->cColours);
	for (i = 0; i < psChanging->iFrames; i++)
	{
		for (ui = 0; ui < psChanging->asPixels.NumElements(); ui++)
		{
			psPixel = psChanging->asPixels.Get(ui);
			cColours.Set(psPixel->uiX, psPixel->uiY, *psChanging->asColours.Get((size)i * psChanging->asPixels.NumElements() + ui));
		}
		memset(&sFrame, 0, sizeof(sFrame));
		if (bScreen)
		{
			LookAtScreen(&sFrame, uiFront, &cColours);
			TurnRound(&sFrame, uiPicture);
			iPercent = (int32)Lesser(SCREEN_BRIGHTEST, (int32)(sFrame.iBright * 100 / psSign->iBright));
			sFrame.bLit = sFrame.bLit && (iPercent >= SCREEN_OUT);
			sFrame.iMost = sFrame.iMost * iPercent / 100;
		}
		else
		{
			LookAt(&sFrame, uiPicture, &cColours);
			sFrame.iMost = (int32)Lesser(sFrame.iMost, (int32)(sFrame.iMost * sFrame.iBright / Greater(1, (int32)psSign->iBright)));
		}
		masFrames.Add(&sFrame);
	}
	cColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which frame one of the area's lights shows from now on, and what its picture's frames are.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::SetFrame(size uiLight, int32 iFrame, SChangingPicture* psChanging)
{
	SAreaLight*	psLight;

	psLight = masLights.Get(uiLight);
	if (GetSign(psLight->uiPicture)->iFrames == 0)
	{
		LookAtFrames(psLight->uiPicture, psChanging);
	}
	psLight->iFrame = iFrame;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of those pixels of its picture that pauiOn has, how many there are, and what colour they are between them.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::SumColour(SSignLight* psSign, CColourPicture* pcColours, CDepthPicture* pcDepths, CArrayTemplate<uint8>* pauiOn)
{
	CInt32Rect	cBox;		//Of what's lit.
	ARGB32		sColour;
	int32		aiSum[3];
	int32		iMost;
	int32		iGrey;
	int32		i;
	int32		x;
	int32		y;
	int64		iDepths;

	memset(aiSum, 0, sizeof(aiSum));
	iDepths = 0;
	psSign->iLit = 0;
	psSign->iBright = 0;
	cBox.Init(pcColours->GetWidth(), pcColours->GetHeight(), 0, 0);
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			if ((*pauiOn->Get((size)y * pcColours->GetWidth() + x) == 0) || (pcDepths->Get(x, y) == 0))
			{
				continue;
			}
			sColour = pcColours->Get(x, y);
			iGrey = (GetBrightest(sColour) - GetSpread(sColour)) * 3 / 4;		//Its light is deeper in colour than the tube itself.
			aiSum[0] += Get8BitRedColour(sColour) - iGrey;
			aiSum[1] += Get8BitGreenColour(sColour) - iGrey;
			aiSum[2] += Get8BitBlueColour(sColour) - iGrey;
			iDepths += pcDepths->Get(x, y) - 1;
			psSign->iBright += GetBrightest(sColour);
			psSign->iLit++;
			cBox.GrowToContain(x, y);
		}
	}
	if (psSign->iLit < (psSign->bLamp ? LAMP_LEAST_LIT : SIGN_LEAST_LIT))
	{
		return;
	}
	psSign->bLit = true;
	psSign->sMiddle.Init((cBox.GetLeft() + cBox.GetRight() - 1) / 2, (cBox.GetTop() + cBox.GetBottom() - 1) / 2);
	psSign->sHalf.Init((cBox.GetWidth() - 1) / 2 + 1, (cBox.GetHeight() - 1) / 2 + 1);
	psSign->iDepth = (int32)(iDepths / psSign->iLit);
	iMost = Greater(1, Greater(aiSum[0], Greater(aiSum[1], aiSum[2])));
	for (i = 0; i < 3; i++)
	{
		psSign->aiColour[i] = (int32)((int64)aiSum[i] * 255 / iMost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A lamp's bulb, or its tube, that may be as good as white.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLampLight(ARGB32 sColour) { return (sColour != COLOUR_CLEAR) && (Get8BitRedColour(sColour) >= LAMP_RED) && (Get8BitGreenColour(sColour) >= LAMP_GREEN); }


//////////////////////////////////////////////////////////////////////////
//
// What a sign gives off by the bright pixels of its picture, as that is in pcColours.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LookAt(SSignLight* psSign, size uiPicture, CColourPicture* pcColours)
{
	CArrayTemplate<uint8>	auiOn;
	SPropPicture*			psProp;
	CDepthPicture			cDepths;
	int32					x;
	int32					y;
	int32					i;

	psProp = mpcStore->GetProp(uiPicture);
	psSign->bLamp = GetLampReach(psProp->uiProp) > 0;
	cDepths.Init();
	mpcStore->DrawDepths(&cDepths, uiPicture);
	auiOn.Init();
	auiOn.AddNum((size)pcColours->GetWidth() * pcColours->GetHeight());
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			*auiOn.Get((size)y * pcColours->GetWidth() + x) = (psSign->bLamp ? IsLampLight(pcColours->Get(x, y)) : IsLitColour(pcColours->Get(x, y), SIGN_BRIGHT, SIGN_COLOURED)) ? 1 : 0;
		}
	}
	SumColour(psSign, pcColours, &cDepths, &auiOn);
	auiOn.Kill();
	cDepths.Kill();
	psSign->uiFront = uiPicture;
	psSign->uiTurn = psProp->uiTurn;
	psSign->iBehind = SIGN_BEHIND * GLOW_PARTS;
	psSign->iMost = GLOW_MOST;
	if (IsNeonTube(psProp->uiProp))
	{
		psSign->iMost = GLOW_MOST_TUBE;
	}
	else if (IsSignal(psProp->uiProp))
	{
		psSign->iMost = GLOW_MOST_SIGNAL;
	}
	else if (IsBigScreen(psProp->uiProp))
	{
		psSign->iMost = GLOW_MOST_SCREEN;
	}
	psSign->iReach = IsSignal(psProp->uiProp) ? SIGNAL_REACH : Lesser(SIGN_REACH + psSign->iLit / 60, SIGN_REACH_MOST);
	if (psSign->bLamp)
	{
		psSign->iMost = GLOW_MOST_LAMP;
		psSign->iReach = GetLampReach(psProp->uiProp);
		for (i = 0; i < 3; i++)
		{
			psSign->aiColour[i] = (psSign->aiColour[i] * (100 - LAMP_WHITENESS) + 255 * LAMP_WHITENESS) / 100;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a screen gives off, by the picture of it from the front.  Which of its pixels those are goes by how it's painted, and what
// they give by how they are in pcColours.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LookAtScreen(SSignLight* psSign, size uiFront, CColourPicture* pcColours)
{
	CArrayTemplate<uint8>	auiOn;
	SPropPicture*			psProp;
	CDepthPicture			cDepths;
	int32					i;

	psProp = mpcStore->GetProp(uiFront);
	cDepths.Init();
	mpcStore->DrawDepths(&cDepths, uiFront);
	auiOn.Init();
	FindScreen(&auiOn, &psProp->cColours);
	SumColour(psSign, pcColours, &cDepths, &auiOn);
	auiOn.Kill();
	cDepths.Kill();
	for (i = 0; i < 3; i++)
	{
		psSign->aiColour[i] = (psSign->aiColour[i] * (100 - SCREEN_WHITENESS) + 255 * SCREEN_WHITENESS) / 100;
	}
	psSign->bScreen = true;
	psSign->uiFront = uiFront;
	psSign->uiTurn = psProp->uiTurn;
	psSign->iBehind = 0;
	switch (GetScreenKind(psProp->uiProp))
	{
	case SN_Programme:	psSign->iMost = GLOW_MOST_PROGRAMME;	break;
	case SN_Text:		psSign->iMost = GLOW_MOST_TEXT;			break;
	default:			psSign->iMost = GLOW_MOST_STEADY;		break;
	}
	psSign->iReach = Lesser(SCREEN_REACH + psSign->iLit / SCREEN_REACH_LIT, SIGN_REACH_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// What was found from the picture of its front, for one that's the other way round: as far from the other corner of the ground it
// stands on, and measured on its own picture.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::TurnRound(SSignLight* psSign, size uiPicture)
{
	SPropPicture*	psFront;
	SPropPicture*	psProp;
	SInt32Vec2		sSize;
	SInt32Vec2		sPlace;		//Of its middle, from the prop's corner.
	int32			iDepth;

	if (psSign->uiFront == uiPicture)
	{
		return;
	}
	psFront = mpcStore->GetProp(psSign->uiFront);
	psProp = mpcStore->GetProp(uiPicture);
	sSize = mpcProps->Get(psProp->uiProp)->asSizes[psProp->uiTurn];
	sPlace.Init(psFront->sCorner.x + psSign->sMiddle.x, psFront->sCorner.y + psSign->sMiddle.y);
	iDepth = (sSize.x + sSize.y) * DEPTH_UNITS - psSign->iDepth;
	psSign->sMiddle.x = (sSize.x - sSize.y) * GLOW_CELL_WIDTH - sPlace.x - psProp->sCorner.x;
	psSign->sMiddle.y = sPlace.y + (iDepth - psSign->iDepth) * GLOW_CELL_WIDTH / (2 * DEPTH_UNITS) - psProp->sCorner.y;
	psSign->iDepth = iDepth;
	psSign->uiTurn = psProp->uiTurn;
}


//////////////////////////////////////////////////////////////////////////
//
// How far in front of it something is, that's so far from it along x + y and x - y.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetInFront(const SSignLight* psSign, int32 iNear, int32 iAside)
{
	switch (psSign->uiTurn)
	{
	case CS_North:	return (iNear - iAside) / 2;
	case CS_South:	return (iAside - iNear) / 2;
	case CS_East:	return -(iNear + iAside) / 2;
	default:		return (iNear + iAside) / 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever is on the area or near it, if it's lit as it was painted.  sFine is where in the city it is, and sCell its game cell and
// its level from the ground.  A screen lights nothing until its uiCells say what its room is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Add(size uiPicture, SInt32Vec2 sPlace, SInt32Vec3 sFine, int32 iGround, SInt32Vec3 sCell)
{
	SAreaLight	sLight;
	SSignLight*	psSign;

	if ((sPlace.x < -GLOW_BESIDE) || (sPlace.y < -GLOW_BESIDE) || (sPlace.x > miWidth + GLOW_BESIDE) || (sPlace.y > miHeight + GLOW_BESIDE))
	{
		return;
	}
	psSign = GetSign(uiPicture);
	if (psSign->bLit)
	{
		sLight.uiPicture = uiPicture;
		sLight.sPlace = sPlace;
		sLight.iDepth = (sFine.x + sFine.y) * DEPTH_UNITS;
		sLight.sFine = sFine;
		sLight.iGround = iGround;
		sLight.uiX = (uint16)sCell.x;
		sLight.uiY = (uint16)sCell.y;
		sLight.uiLevel = (uint16)sCell.z;
		sLight.iFrame = -1;
		sLight.uiBeforeX = GLOW_ROOM_BEFORE;
		sLight.uiBeforeY = GLOW_ROOM_BEFORE;
		if (psSign->bBeam)
		{
			//Most of what it lights is in front of it.
			sLight.uiBeforeX = (uint8)(GLOW_ROOM_BEFORE - GetInFront(psSign, GLOW_ROOM_BEAM, GLOW_ROOM_BEAM));
			sLight.uiBeforeY = (uint8)(GLOW_ROOM_BEFORE - GetInFront(psSign, GLOW_ROOM_BEAM, -GLOW_ROOM_BEAM));
		}
		sLight.uiCells = 0;
		sLight.uiSouth = 0;
		sLight.uiEast = 0;
		masLights.Add(&sLight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The light on those rows from iTop up to iEnd, once everything on them is in the depths.  FindReaches is called first.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::MakeRows(CAreaDepths* pcDepths, int32 iTop, int32 iEnd)
{
	size	ui;
	int32	y;

	memset(mauiLight.GetData() + (size)iTop * miWidth * 3, 0, (size)(iEnd - iTop) * miWidth * 3);
	for (ui = 0; ui < masReaches.NumElements(); ui++)
	{
		if (!masReaches.Get(ui)->psSign->bLamp)
		{
			Shed(masReaches.Get(ui), pcDepths, iTop, iEnd);
		}
	}
	for (y = iTop; y < iEnd; y++)
	{
		ShedLamps(pcDepths, y);
		mcHeadlights.LightRow(mauiLight.GetData() + (size)y * miWidth * 3, pcDepths->GetRow(y), 0, y, miWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much of a floodlight's beam is on something, of 256.  It points forwards and down by as much, and what's iFar from it, squared,
// is in it by how far along that it is: none of it is on what's more than BEAM_EDGE to one side, and all of it within BEAM_WHOLE.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetInBeam(const SSignLight* psSign, int32 iNear, int32 iAside, int32 iHigh, int32 iFar)
{
	int32	iAlong;
	int32	iCosine;		//Squared, of 256.

	iAlong = GetInFront(psSign, iNear, iAside) - iHigh;
	if ((iAlong <= 0) || (iFar <= 0))
	{
		return 0;
	}
	iCosine = (int32)((int64)iAlong * iAlong * 128 / iFar);
	if (iCosine <= BEAM_EDGE)
	{
		return 0;
	}
	return (int32)Lesser(256, (iCosine - BEAM_EDGE) * 256 / (BEAM_WHOLE - BEAM_EDGE));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's in the room that a screen lights, and not on the outside of the wall round it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaGlow::IsInRoom(SGlowReach* psReach, int32 iNear, int32 iAside, int32 iHigh)
{
	SAreaLight*	psLight;
	uint64		uiCell;
	int32		x;
	int32		y;

	if ((iHigh < psReach->iFloor) || (iHigh > psReach->iCeiling))
	{
		return false;
	}
	psLight = psReach->psLight;
	x = psReach->sRoom.x + (iNear + iAside) / 2;
	y = psReach->sRoom.y + (iNear - iAside) / 2;
	if ((x < 0) || (y < 0) || (x >= GLOW_ROOM * PATTERN_SIZE * GLOW_PARTS) || (y >= GLOW_ROOM * PATTERN_SIZE * GLOW_PARTS))
	{
		return false;
	}
	uiCell = 1ULL << (y / (PATTERN_SIZE * GLOW_PARTS) * GLOW_ROOM + x / (PATTERN_SIZE * GLOW_PARTS));
	return ((psLight->uiCells & uiCell) != 0) && (((psLight->uiSouth & uiCell) == 0) || (y % (PATTERN_SIZE * GLOW_PARTS) < (PATTERN_SIZE - 1) * GLOW_PARTS)) &&
		(((psLight->uiEast & uiCell) == 0) || (x % (PATTERN_SIZE * GLOW_PARTS) < (PATTERN_SIZE - 1) * GLOW_PARTS));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's out of doors, or on the outside of a wall that faces whoever looks, which a lamp lights as well.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaGlow::IsOutside(SGlowReach* psReach, int32 iNear, int32 iAside)
{
	SAreaLight*	psLight;
	uint64		uiCell;
	int32		x;
	int32		y;

	psLight = psReach->psLight;
	x = psReach->sRoom.x + (iNear + iAside) / 2;
	y = psReach->sRoom.y + (iNear - iAside) / 2;
	if ((x < 0) || (y < 0) || (x >= GLOW_ROOM * PATTERN_SIZE * GLOW_PARTS) || (y >= GLOW_ROOM * PATTERN_SIZE * GLOW_PARTS))
	{
		return false;
	}
	uiCell = 1ULL << (y / (PATTERN_SIZE * GLOW_PARTS) * GLOW_ROOM + x / (PATTERN_SIZE * GLOW_PARTS));
	return ((psLight->uiCells & uiCell) != 0) || (((psLight->uiSouth & uiCell) != 0) && (y % (PATTERN_SIZE * GLOW_PARTS) >= (PATTERN_SIZE - 1) * GLOW_PARTS)) ||
		(((psLight->uiEast & uiCell) != 0) && (x % (PATTERN_SIZE * GLOW_PARTS) >= (PATTERN_SIZE - 1) * GLOW_PARTS));
}


//////////////////////////////////////////////////////////////////////////
//
// How brightly a sign lights what a pixel shows, that's iNear from it along x + y in GLOW_PARTS.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaGlow::GetLightAt(SGlowReach* psReach, int32 iNear, int32 x, int32 y)
{
	SSignLight*	psSign;
	int32		iAside;		//Along x - y from the sign, and
	int32		iHigh;		//up.
	int32		iFar;
	int32		iFade;

	psSign = psReach->psSign;
	iAside = (x - psReach->sMiddle.x) * GLOW_PARTS / GLOW_CELL_WIDTH;
	iHigh = (iNear * GLOW_CELL_WIDTH / 2 - (y - psReach->sMiddle.y) * GLOW_PARTS) / FINE_HEIGHT;
	if (psSign->bLamp ? (iHigh > LAMP_OVER * GLOW_PARTS) : (GetInFront(psSign, iNear, iAside) < -psSign->iBehind))
	{
		return 0;
	}

	//Most of what's on the screen near a sign isn't near it, so that's found out first.
	iFar = (iNear * iNear + iAside * iAside) / 2 + iHigh * iHigh;
	if ((iFar >= psReach->iSquare) || (psSign->bScreen && !IsInRoom(psReach, iNear, iAside, iHigh)) || (psSign->bLamp && !IsOutside(psReach, iNear, iAside)))
	{
		return 0;
	}
	iFade = (psReach->iSquare - iFar) / ((psReach->iSquare >> 8) + 1);
	iFade = (iFade * iFade >> 8) * psSign->iMost >> 8;
	return psSign->bBeam ? iFade * GetInBeam(psSign, iNear, iAside, iHigh, iFar) >> 8 : iFade;
}


//////////////////////////////////////////////////////////////////////////
//
// How brightly the sign's seen there upside down, if the pixel shows the ground under it and that's in front of it.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaGlow::GetReflectionAt(SGlowReach* psReach, int32 iNear, int32 x, int32 y)
{
	int32	iAside;
	int32	iHigh;

	iAside = (x - psReach->sMiddle.x) * GLOW_PARTS / GLOW_CELL_WIDTH;
	iHigh = (iNear * GLOW_CELL_WIDTH / 2 - (y - psReach->sMiddle.y) * GLOW_PARTS) / FINE_HEIGHT;
	if (!psReach->bGround || (abs(iHigh - psReach->iGround) >= GLOW_GROUND) || (GetInFront(psReach->psSign, iNear, iAside) < -psReach->psSign->iBehind))
	{
		return 0;
	}
	return GetReflection(psReach->psSign, abs(x - psReach->sMiddle.x), abs(y - psReach->sMiddle.y - psReach->iMirror), y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::SetReach(SGlowReach* psReach, SAreaLight* psLight, SSignLight* psSign)
{
	SInt32Vec2	sFrom;		//The prop's corner to the middle of what's lit, along x + y and x - y in GLOW_PARTS.
	int32		iHigh;		//And up.
	int32		iReach;

	iReach = psSign->iReach * GLOW_PARTS;
	psReach->psSign = psSign;
	psReach->psLight = psLight;
	psReach->sMiddle.Init(psLight->sPlace.x + psSign->sMiddle.x, psLight->sPlace.y + psSign->sMiddle.y);
	psReach->sSize = mpcStore->GetSize(psLight->uiPicture);
	psReach->iSquare = iReach * iReach;
	psReach->bGround = (psLight->iGround > 0) && !psSign->bScreen && !psSign->bLamp;
	psReach->iGround = -(psLight->iGround * GLOW_PARTS + psSign->sHalf.y * GLOW_PARTS / FINE_HEIGHT);
	psReach->iMirror = -psReach->iGround * FINE_HEIGHT * 2 / GLOW_PARTS;
	psReach->iWide = psSign->iReach * 7;
	psReach->iTop = psReach->sMiddle.y - psSign->iReach * (psSign->bLamp ? 4 : 8);
	psReach->iEnd = psReach->sMiddle.y + ((psSign->bScreen || psSign->bLamp) ? psSign->iReach * 8 : Greater(psSign->iReach * 8, psReach->iMirror + psSign->sHalf.y + 8));
	if (psSign->bScreen || psSign->bLamp)
	{
		sFrom.x = psSign->iDepth * GLOW_PARTS / DEPTH_UNITS;
		sFrom.y = (mpcStore->GetProp(psLight->uiPicture)->sCorner.x + psSign->sMiddle.x) * GLOW_PARTS / GLOW_CELL_WIDTH;
		iHigh = (sFrom.x * GLOW_CELL_WIDTH / 2 - (mpcStore->GetProp(psLight->uiPicture)->sCorner.y + psSign->sMiddle.y) * GLOW_PARTS) / FINE_HEIGHT;
		psReach->sRoom.x = (psLight->sFine.x - (psLight->uiX - psLight->uiBeforeX) * PATTERN_SIZE) * GLOW_PARTS + (sFrom.x + sFrom.y) / 2;
		psReach->sRoom.y = (psLight->sFine.y - (psLight->uiY - psLight->uiBeforeY) * PATTERN_SIZE) * GLOW_PARTS + (sFrom.x - sFrom.y) / 2;
		psReach->iFloor = -(iHigh + psLight->iGround * GLOW_PARTS) - GLOW_PARTS;
		psReach->iCeiling = psReach->iFloor + (LEVELS_IN_STOREY * PATTERN_SIZE - 1) * GLOW_PARTS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those of the signs that are lit now, before the threads begin.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::FindReaches(void)
{
	SSignLight*	psSign;
	SGlowReach	sReach;
	uint32		uiLamps;
	size		ui;

	masReaches.ReInit();
	uiLamps = 1;
	for (ui = 0; ui < masLights.NumElements(); ui++)
	{
		psSign = GetSignNow(masLights.Get(ui));
		if (psSign->bLit && (mbLamps || !psSign->bLamp))
		{
			SetReach(&sReach, masLights.Get(ui), psSign);
			masReaches.Add(&sReach);
			if (psSign->bLamp)
			{
				uiLamps = HashMix32(uiLamps + (uint32)sReach.psLight->uiPicture);
				uiLamps = HashMix32(uiLamps + (uint32)sReach.sMiddle.x * 65537 + (uint32)sReach.sMiddle.y);
				uiLamps = HashMix32(uiLamps + (uint32)sReach.psLight->iDepth);
				uiLamps = HashMix32(uiLamps + (uint32)(sReach.psLight->uiCells ^ (sReach.psLight->uiCells >> 32)));
			}
		}
	}
	muiLamps = Greater(uiLamps, 1u);
}


//////////////////////////////////////////////////////////////////////////
//
// Which pixels of a row it may light.  However near what's there is, it's further off than this lets it be outside a circle
// on the screen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::GetAcross(SGlowReach* psReach, int32 y, int32* piFrom, int32* piTo)
{
	int32	iAcross;

	iAcross = psReach->iSquare - (y - psReach->sMiddle.y) * (y - psReach->sMiddle.y) * 5 / 4;
	iAcross = (iAcross > 0) ? (int32)sqrtf((float)iAcross * 4 / 5) + 3 : 0;
	iAcross = Lesser(psReach->iWide, (!psReach->psSign->bScreen && !psReach->psSign->bLamp && (abs(y - psReach->sMiddle.y - psReach->iMirror) < psReach->psSign->sHalf.y + REFLECTION_MORE)) ? Greater(iAcross, psReach->psSign->sHalf.x + 5) : iAcross);
	*piFrom = Greater(0, psReach->sMiddle.x - iAcross);
	*piTo = Lesser(miWidth, psReach->sMiddle.x + iAcross);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's seen there is the sign itself, which isn't lit by its own light.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaGlow::IsOwn(SGlowReach* psReach, CAreaDepths* pcDepths, int32 x, int32 y)
{
	SAreaLight*	psLight;
	SInt32Vec2	sOwn;		//Of its own picture.

	psLight = psReach->psLight;
	sOwn.Init(x - psLight->sPlace.x, y - psLight->sPlace.y);
	return (sOwn.x >= 0) && (sOwn.y >= 0) && (sOwn.x < psReach->sSize.x) && (sOwn.y < psReach->sSize.y) && pcDepths->IsSeen(psLight->uiPicture, psLight->sPlace.x, psLight->sPlace.y, psLight->iDepth, sOwn.x, sOwn.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a pixel shows something is known from where it is and how near it is, so how far that is from the sign is too.  A
// sign's own picture is where it was put from, its bottom's middle being iGround over the ground, and is as bright as it's
// painted.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Shed(SGlowReach* psReach, CAreaDepths* pcDepths, int32 iTop, int32 iEnd)
{
	SSignLight*	psSign;
	SAreaLight*	psLight;
	uint8*		puiLight;
	int32*		piDepths;
	int32		iNearest;		//The most along x + y that anything lit is, on the ground that shines as well.
	int32		iFrom;
	int32		iTo;
	int32		iNear;
	int32		iLight;
	int32		i;
	int32		x;
	int32		y;

	psSign = psReach->psSign;
	psLight = psReach->psLight;
	iNearest = (psSign->bScreen || psSign->bLamp) ? psSign->iReach * GLOW_PARTS * 3 / 2 : Greater(psSign->iReach * GLOW_PARTS * 3 / 2, (abs(psReach->iGround) + GLOW_GROUND) * FINE_HEIGHT + (psReach->iMirror + psSign->sHalf.y + REFLECTION_MORE) * GLOW_PARTS);
	for (y = Greater(iTop, psReach->iTop); y < Lesser(iEnd, psReach->iEnd); y++)
	{
		GetAcross(psReach, y, &iFrom, &iTo);
		puiLight = mauiLight.GetData() + ((size)y * miWidth + iFrom) * 3;
		piDepths = pcDepths->GetRow(y);
		for (x = iFrom; x < iTo; x++, puiLight += 3)
		{
			iNear = (piDepths[x] - psLight->iDepth - psSign->iDepth) / (DEPTH_UNITS / GLOW_PARTS);
			if ((piDepths[x] < 0) || (abs(iNear) > iNearest))
			{
				continue;
			}
			iLight = GetLightAt(psReach, iNear, x, y) + GetReflectionAt(psReach, iNear, x, y);
			if ((iLight > 0) && !IsOwn(psReach, pcDepths, x, y))
			{
				for (i = 0; i < 3; i++)
				{
					puiLight[i] = (uint8)Lesser(255, puiLight[i] + (psSign->aiColour[i] * iLight >> 8));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What all of the lamps light a pixel by.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::FindLampLight(SLampSpan* pasSpans, size uiSpans, CAreaDepths* pcDepths, int32 x, int32 y)
{
	SGlowReach*	psReach;
	uint8*		puiLamps;
	size		ui;
	int32		iDepth;
	int32		iLight;
	int32		i;

	puiLamps = mauiLamps.GetData() + ((size)y * miWidth + x) * 3;
	memset(puiLamps, 0, 3);
	iDepth = pcDepths->GetRow(y)[x];
	for (ui = 0; (ui < uiSpans) && (iDepth >= 0); ui++)
	{
		if ((x < pasSpans[ui].iFrom) || (x >= pasSpans[ui].iTo))
		{
			continue;
		}
		psReach = pasSpans[ui].psReach;
		iLight = GetLightAt(psReach, (iDepth - psReach->psLight->iDepth - psReach->psSign->iDepth) / (DEPTH_UNITS / GLOW_PARTS), x, y);
		if ((iLight > 0) && !IsOwn(psReach, pcDepths, x, y))
		{
			for (i = 0; i < 3; i++)
			{
				puiLamps[i] = (uint8)Lesser(255, puiLamps[i] + (psReach->psSign->aiColour[i] * iLight >> 8));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the lamps' light to a row.  It's only worked out again for what's nearer or further than it was the last time, such as a door that
// opens, as a street's lamps light a lot of it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::ShedLamps(CAreaDepths* pcDepths, int32 y)
{
	SLampSpan	asSpans[LAMPS_IN_ROW];		//By where they start.
	SLampSpan	sSpan;
	SGlowReach*	psReach;
	uint8*		puiLight;
	uint8*		puiLamps;
	int32*		piWere;
	int32*		piDepths;
	size		uiSpans;
	size		uiAt;
	size		ui;
	int32		iDone;
	int32		i;
	int32		x;

	uiSpans = 0;
	for (ui = 0; (ui < masReaches.NumElements()) && (uiSpans < LAMPS_IN_ROW); ui++)
	{
		psReach = masReaches.Get(ui);
		if (!psReach->psSign->bLamp || (y < psReach->iTop) || (y >= psReach->iEnd))
		{
			continue;
		}
		sSpan.psReach = psReach;
		GetAcross(psReach, y, &sSpan.iFrom, &sSpan.iTo);
		for (uiAt = uiSpans; (uiAt > 0) && (asSpans[uiAt - 1].iFrom > sSpan.iFrom); uiAt--)
		{
			asSpans[uiAt] = asSpans[uiAt - 1];
		}
		asSpans[uiAt] = sSpan;
		uiSpans++;
	}
	if (uiSpans == 0)
	{
		return;
	}
	piWere = maiLampDepths.GetData() + (size)y * miWidth;
	piDepths = pcDepths->GetRow(y);
	if (*mauiLampRows.Get(y) != muiLamps)
	{
		for (x = 0; x < miWidth; x++)
		{
			piWere[x] = INT32_MIN;
		}
		*mauiLampRows.Get(y) = muiLamps;
	}
	iDone = 0;
	for (ui = 0; ui < uiSpans; ui++)
	{
		iDone = Greater(iDone, asSpans[ui].iFrom);
		puiLight = mauiLight.GetData() + ((size)y * miWidth + iDone) * 3;
		puiLamps = mauiLamps.GetData() + ((size)y * miWidth + iDone) * 3;
		for (x = iDone; x < asSpans[ui].iTo; x++, puiLight += 3, puiLamps += 3)
		{
			if (piWere[x] != piDepths[x])
			{
				piWere[x] = piDepths[x];
				FindLampLight(asSpans, uiSpans, pcDepths, x, y);
			}
			for (i = 0; i < 3; i++)
			{
				puiLight[i] = (uint8)Lesser(255, puiLight[i] + puiLamps[i]);
			}
		}
		iDone = Greater(iDone, asSpans[ui].iTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, that many pixels from the middle of where it's seen.  The
// ground isn't flat, so each row of it is seen as far each way as chance
// has it.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaGlow::GetReflection(SSignLight* psSign, int32 iAside, int32 iDown, int32 y)
{
	int32	iWide;
	int32	iHigh;

	iWide = (psSign->sHalf.x + 4) * (int32)(40 + ((uint32)y * 2654435761u >> 26)) / 100;
	iHigh = psSign->sHalf.y + REFLECTION_MORE;
	if ((iAside >= iWide) || (iDown >= iHigh))
	{
		return 0;
	}
	return (REFLECTION_MOST * psSign->iMost / GLOW_MOST) * (iWide - iAside) / iWide * (iHigh - iDown) / iHigh;
}


//////////////////////////////////////////////////////////////////////////
//
// The three bytes of a colour, lit.  What gives off light itself stays as it is.
//
//////////////////////////////////////////////////////////////////////////
static void LightColour(uint8* puiColour, const uint8* puiLight, bool bBlueFirst)
{
	uint8*	puiPart;
	int32	i;

	if (Greater(puiColour[0], Greater(puiColour[1], puiColour[2])) >= SIGN_BRIGHT)
	{
		return;
	}
	for (i = 0; i < 3; i++)
	{
		puiPart = &puiColour[bBlueFirst ? 2 - i : i];
		*puiPart = (uint8)Lesser(255, *puiPart + ((puiLight[i] * (*puiPart * GLOW_OWN / 256 + GLOW_OVER)) >> 8));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A colour that's to be drawn there, lit.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::Light(int32 x, int32 y, ARGB32* psColour)
{
	uint8*	puiLight;

	puiLight = mauiLight.GetData() + ((size)y * miWidth + x) * 3;
	if ((puiLight[0] | puiLight[1] | puiLight[2]) != 0)
	{
		LightColour((uint8*)psColour, puiLight, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up to GLOW_PIXELS of a row, from x on, of something that isn't part of the area's pictures, by how near each of them is.
// Those whose depth is -1 aren't lit.  FindReaches is called first.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LightPixels(ARGB32* psColours, const int32* piDepths, int32 x, int32 y, int32 iPixels)
{
	SGlowReach*	psReach;
	uint8		aauiLight[GLOW_PIXELS][3];
	size		ui;
	int32		iFrom;
	int32		iTo;
	int32		iLight;
	int32		i;
	int32		iPart;

	memset(aauiLight, 0, (size)iPixels * sizeof(aauiLight[0]));
	for (ui = 0; ui < masReaches.NumElements(); ui++)
	{
		psReach = masReaches.Get(ui);
		if ((y < psReach->iTop) || (y >= psReach->iEnd) || (x >= psReach->sMiddle.x + psReach->iWide) || (x + iPixels <= psReach->sMiddle.x - psReach->iWide))
		{
			continue;
		}
		GetAcross(psReach, y, &iFrom, &iTo);
		for (i = Greater(0, iFrom - x); i < Lesser(iPixels, iTo - x); i++)
		{
			iLight = (piDepths[i] < 0) ? 0 : GetLightAt(psReach, (piDepths[i] - psReach->psLight->iDepth - psReach->psSign->iDepth) / (DEPTH_UNITS / GLOW_PARTS), x + i, y);
			for (iPart = 0; (iLight > 0) && (iPart < 3); iPart++)
			{
				aauiLight[i][iPart] = (uint8)Lesser(255, aauiLight[i][iPart] + (psReach->psSign->aiColour[iPart] * iLight >> 8));
			}
		}
	}
	mcHeadlights.LightRow(aauiLight[0], piDepths, x, y, iPixels);
	for (i = 0; i < iPixels; i++)
	{
		if ((piDepths[i] >= 0) && ((aauiLight[i][0] | aauiLight[i][1] | aauiLight[i][2]) != 0))
		{
			LightColour((uint8*)&psColours[i], aauiLight[i], false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn on those rows of the area, once.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGlow::LightRows(const SAreaRows* psRows)
{
	uint8*	puiLight;
	size	uiEnd;
	size	ui;

	if (masLights.IsEmpty() && (mcHeadlights.NumBeams() == 0))
	{
		return;
	}
	uiEnd = (size)psRows->iEnd * miWidth;
	for (ui = (size)psRows->iTop * miWidth; ui < uiEnd; ui++)
	{
		puiLight = mauiLight.GetData() + ui * 3;
		if ((puiLight[0] | puiLight[1] | puiLight[2]) != 0)
		{
			LightColour((uint8*)&psRows->puiColours[ui], puiLight, psRows->bBlueFirst);
		}
	}
}
