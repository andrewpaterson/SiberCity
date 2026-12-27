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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "StagePicture.h"


#define STAGE_BACKGROUND	0xff18120e		//Red's the lowest byte.
#define STAGE_THIN_LINE		0xff3c322a
#define STAGE_GAME_LINE		0xff9c8a70
#define STAGE_SEAT_LINE		0xff3c90d8

#define STAGE_LIKE			100000000	//What a pixel counts that's just the background's colour is this over the next.
#define STAGE_NEAR			1000

#define STAGE_MIDDLE_DOWN	20		//Pixels that whoever's in the middle has their feet under it.
#define STAGE_CELL			(PATTERN_SIZE * WALK_UNITS)
#define STAGE_FAR			((int64)STAGE_CELL << 32)	//Further than anybody walks, and a whole number of cells.
#define STAGE_LINES			4		//In a game cell: at each fine cell they'd be too close together to follow.
#define STAGE_LINE_WIDTH	(2 * CELL_HALF_WIDTH / STAGE_LINES)	//Pixels across from one to the next.


//////////////////////////////////////////////////////////////////////////
//
// iPercent of the way to white.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 LightenColour(ARGB32 sColour, int32 iPercent)
{
	ARGB32	sLight;
	int32	iPart;
	int32	iShift;

	sLight = COLOUR_BLACK;
	for (iShift = 0; iShift < 24; iShift += 8)
	{
		iPart = (int32)((sColour >> iShift) & 0xff);
		sLight |= (ARGB32)(iPart + (255 - iPart) * iPercent / 100) << iShift;
	}
	return sLight;
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory is Pictures.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::Init(const char* szDirectory)
{
	mcPeople.Init(szDirectory);
	mcPicture.Init();
	msCamera.Init(0, 0);
	mbFloorMoves = true;
	mbStandsOut = false;
	memset(&msWear, 0, sizeof(SPersonWear));
	msBackground = STAGE_BACKGROUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::Kill(void)
{
	mcPicture.Kill();
	mcPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::SetSize(int32 iWidth, int32 iHeight)
{
	mcPicture.Kill();
	mcPicture.Init(iWidth, iHeight);
	mcPicture.Fill(STAGE_BACKGROUND);		//An image of it's as opaque as this, whatever's copied to it.
}


SInt32Vec2 CStagePicture::GetSize(void) { return SInt32Vec2(mcPicture.GetWidth(), mcPicture.GetHeight()); }
void CStagePicture::SetFloorMoves(bool bMoves) { mbFloorMoves = bMoves; }
bool CStagePicture::IsFloorMoving(void) { return mbFloorMoves; }
bool CStagePicture::IsStandingOut(void) { return mbStandsOut; }
void CStagePicture::Restart(void) { msCamera.Init(0, 0); }
Ptr<CImage> CStagePicture::MakeImage(void) { return mcPicture.MakeImage(LT_Transient); }
const char* CStagePicture::GetProblems(void) { return mcPeople.GetProblems(); }
CPersonPaintings* CStagePicture::GetPaintings(void) { return mcPeople.GetPaintings(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::Draw(CPersonStage* pcStage)
{
	MoveCamera(pcStage->GetShown()->sPlace);
	if (mbStandsOut && (memcmp(&msWear, pcStage->GetShown()->psWear, sizeof(SPersonWear)) != 0))
	{
		ChooseBackground(pcStage->GetShown()->psWear);
	}
	mcPicture.Fill(msBackground);
	DrawFloor();
	if (pcStage->GetSeat() != NULL)
	{
		DrawSeat(pcStage->GetSeat());
	}
	DrawPerson(pcStage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::SetStandsOut(bool bStandsOut)
{
	mbStandsOut = bStandsOut;
	msBackground = STAGE_BACKGROUND;
	memset(&msWear, 0, sizeof(SPersonWear));		//It's chosen when they're next drawn.
}


//////////////////////////////////////////////////////////////////////////
//
// It stays the same while they move, as it comes from how they look from in front and from behind and not from their pose.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::ChooseBackground(const SPersonWear* psWear)
{
	static const ARGB32	asColours[] = { 0xffd020d0, 0xff30b020, 0xffe05028, 0xff20c0d8, 0xffc8b820, 0xff2070e8, 0xff3030d0, 0xffc04088 };
	SPersonPicture*		psFront;
	SPersonPicture*		psBehind;
	uint32				uiLikeness;
	uint32				uiLeast;
	size				ui;

	msWear = *psWear;
	uiLeast = 0xffffffff;
	mcPeople.Restart();
	psFront = mcPeople.Draw(psWear, PO_Standing, CS_East, 0);
	psBehind = mcPeople.Draw(psWear, PO_Standing, CS_West, 0);
	for (ui = 0; ui < sizeof(asColours) / sizeof(ARGB32); ui++)
	{
		uiLikeness = GetLikeness(psFront, asColours[ui]) + GetLikeness(psBehind, asColours[ui]);
		if (uiLikeness < uiLeast)
		{
			uiLeast = uiLikeness;
			msBackground = asColours[ui];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// More for each pixel the nearer it is to the colour, and hardly anything for one that's far from it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CStagePicture::GetLikeness(SPersonPicture* psPicture, ARGB32 sColour)
{
	ARGB32	sPixel;
	uint32	uiLikeness;
	int32	iApart;
	int32	iFar;
	int32	iShift;
	int32	x;
	int32	y;

	uiLikeness = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sPixel = psPicture->cColours.Get(x, y);
			if ((sPixel >> 24) == 0)
			{
				continue;
			}
			iFar = 0;
			for (iShift = 0; iShift < 24; iShift += 8)
			{
				iApart = (int32)((sPixel >> iShift) & 0xff) - (int32)((sColour >> iShift) & 0xff);
				iFar += iApart * iApart;
			}
			uiLikeness += (uint32)(STAGE_LIKE / (iFar + STAGE_NEAR));
		}
	}
	return uiLikeness;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever gets to the edge of a still floor goes on from as far on the other side of its middle, a whole number of game
// cells away, so the lines are where they were.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::MoveCamera(SInt32Vec3 sPlace)
{
	int32	iMost;

	if (mbFloorMoves)
	{
		msCamera.Init(sPlace.x, sPlace.y);
		return;
	}
	iMost = Greater(1, (mcPicture.GetWidth() - PERSON_PICTURE_WIDTH) / CELL_HALF_WIDTH) * STAGE_CELL / 2;
	msCamera.x = (msCamera.x / STAGE_CELL) * STAGE_CELL;
	msCamera.y = (msCamera.y / STAGE_CELL) * STAGE_CELL;
	msCamera.x += (sPlace.x - msCamera.x > iMost) ? 2 * iMost : ((sPlace.x - msCamera.x < -iMost) ? -2 * iMost : 0);
	msCamera.y += (sPlace.y - msCamera.y > iMost) ? 2 * iMost : ((sPlace.y - msCamera.y < -iMost) ? -2 * iMost : 0);
	if ((abs(sPlace.x - msCamera.x) > iMost) || (abs(sPlace.y - msCamera.y) > iMost))
	{
		msCamera.Init(sPlace.x / STAGE_CELL * STAGE_CELL, sPlace.y / STAGE_CELL * STAGE_CELL);		//The floor has only just stopped.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the pixel that the middle of everything's at.  Shifting the numbers rounds them down on both sides of it, as the
// city does.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetFloorPixel(int32 x, int32 y)
{
	SInt32Vec2	sPixel;

	sPixel.x = (int32)(((int64)(x - y) * CELL_HALF_WIDTH + STAGE_FAR) / STAGE_CELL - STAGE_FAR / STAGE_CELL);
	sPixel.y = (int32)(((int64)(x + y) * CELL_HALF_HEIGHT + STAGE_FAR) / STAGE_CELL - STAGE_FAR / STAGE_CELL);
	return sPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the picture.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CStagePicture::GetPixel(SInt32Vec3 sPlace)
{
	SInt32Vec2	sPixel;
	SInt32Vec2	sMiddle;

	sPixel = GetFloorPixel(sPlace.x, sPlace.y);
	sMiddle = GetFloorPixel(msCamera.x, msCamera.y);
	sPixel.x += mcPicture.GetWidth() / 2 - sMiddle.x;
	sPixel.y += mcPicture.GetHeight() / 2 + STAGE_MIDDLE_DOWN - sMiddle.y - sPlace.z * FINE_HEIGHT / WALK_UNITS;
	return sPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// The bright lines go over the thin ones.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::DrawFloor(void)
{
	SInt32Vec2	sNorth;
	int32		iFirst;
	int32		iLast;
	int32		i;
	int32		iBright;
	bool		bBright;
	ARGB32		sThin;
	ARGB32		sBright;

	sThin = mbStandsOut ? LightenColour(msBackground, 25) : STAGE_THIN_LINE;
	sBright = mbStandsOut ? LightenColour(msBackground, 65) : STAGE_GAME_LINE;
	//The lines are counted from a corner of a game cell near the middle.
	sNorth = GetPixel(SInt32Vec3(msCamera.x / STAGE_CELL * STAGE_CELL, msCamera.y / STAGE_CELL * STAGE_CELL, 0));
	for (iBright = 0; iBright < 2; iBright++)
	{
		iFirst = (-(2 * sNorth.y) - (mcPicture.GetWidth() + abs(sNorth.x))) / STAGE_LINE_WIDTH - 1;
		iLast = (2 * (mcPicture.GetHeight() - sNorth.y) + mcPicture.GetWidth() + abs(sNorth.x)) / STAGE_LINE_WIDTH + 1;
		for (i = iFirst; i <= iLast; i++)
		{
			bBright = (i & (STAGE_LINES - 1)) == 0;
			if (bBright == (iBright == 1))
			{
				DrawFloorLine(i * STAGE_LINE_WIDTH + sNorth.x, -1, 2 * sNorth.y, bBright ? sBright : sThin);
				DrawFloorLine(i * STAGE_LINE_WIDTH - sNorth.x, 1, 2 * sNorth.y, bBright ? sBright : sThin);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel in each column of the picture.  The line goes down one for every two to iSide, and iTo and iAt together are twice
// how far down it is in the first.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::DrawFloorLine(int32 iAt, int32 iSide, int32 iTo, ARGB32 sColour)
{
	int32	x;
	int32	iTwice;

	for (x = 0; x < mcPicture.GetWidth(); x++)
	{
		iTwice = iTo + iAt + iSide * x;
		if (iTwice >= 0)
		{
			SetPixel(x, iTwice / 2, sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edges of a box as big as it is.  They're drawn over by whoever's on it.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::DrawSeat(SStageSeat* psSeat)
{
	SInt32Vec3	asCorners[4];
	SInt32Vec3	sTop;
	SInt32Vec3	sNextTop;
	ARGB32		sColour;
	int32		i;

	sColour = mbStandsOut ? COLOUR_BLACK : STAGE_SEAT_LINE;
	asCorners[0].Init(psSeat->sPlace.x - psSeat->sHalf.x, psSeat->sPlace.y - psSeat->sHalf.y, 0);
	asCorners[1].Init(psSeat->sPlace.x + psSeat->sHalf.x, psSeat->sPlace.y - psSeat->sHalf.y, 0);
	asCorners[2].Init(psSeat->sPlace.x + psSeat->sHalf.x, psSeat->sPlace.y + psSeat->sHalf.y, 0);
	asCorners[3].Init(psSeat->sPlace.x - psSeat->sHalf.x, psSeat->sPlace.y + psSeat->sHalf.y, 0);
	for (i = 0; i < 4; i++)
	{
		sTop.Init(asCorners[i].x, asCorners[i].y, psSeat->iHigh);
		sNextTop.Init(asCorners[(i + 1) & 3].x, asCorners[(i + 1) & 3].y, psSeat->iHigh);
		DrawLine(sTop, sNextTop, sColour);
		if (i != 0)
		{
			DrawLine(asCorners[i], sTop, sColour);		//The north corner's is behind it.
		}
	}
	DrawLine(asCorners[1], asCorners[2], sColour);
	DrawLine(asCorners[2], asCorners[3], sColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::DrawLine(SInt32Vec3 sFrom, SInt32Vec3 sTo, ARGB32 sColour)
{
	SInt32Vec2	sStart;
	SInt32Vec2	sEnd;
	int32		iPixels;
	int32		i;

	sStart = GetPixel(sFrom);
	sEnd = GetPixel(sTo);
	iPixels = Greater(1, Greater(abs(sEnd.x - sStart.x), abs(sEnd.y - sStart.y)));
	for (i = 0; i <= iPixels; i++)
	{
		SetPixel(sStart.x + (sEnd.x - sStart.x) * i / iPixels, sStart.y + (sEnd.y - sStart.y) * i / iPixels, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As CAreaMovers draws them, with nothing in front of them.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::DrawPerson(CPersonStage* pcStage)
{
	SPersonPicture*	psPicture;
	SPersonShown*	psShown;
	SInt32Vec2		sFeet;
	ARGB32			sOver;
	ARGB32			sUnder;
	ARGB32			sPixel;
	uint32			uiThick;
	int32			iShift;
	int32			x;
	int32			y;
	int32			iAcross;
	int32			iDown;

	psShown = pcStage->GetShown();
	mcPeople.Restart();
	psPicture = mcPeople.Draw(psShown->psWear, psShown->ePose, psShown->uiFacing, psShown->uiWalked / GetFrameUnits(psShown->ePose), psShown->eCarried);
	mcPeople.DrawTouches(psPicture, psShown, pcStage->GetTick());
	sFeet = GetPixel(psShown->sPlace);
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			iAcross = sFeet.x - PERSON_FEET_X + x;
			iDown = sFeet.y - PERSON_FEET_Y + y;
			sOver = psPicture->cColours.Get(x, y);
			uiThick = sOver >> 24;
			if ((uiThick == 0) || (iAcross < 0) || (iAcross >= mcPicture.GetWidth()) || (iDown < 0) || (iDown >= mcPicture.GetHeight()))
			{
				continue;
			}
			sUnder = mcPicture.Get(iAcross, iDown);
			sPixel = COLOUR_BLACK;
			for (iShift = 0; iShift < 24; iShift += 8)
			{
				sPixel |= ((((sOver >> iShift) & 0xff) * uiThick + ((sUnder >> iShift) & 0xff) * (255 - uiThick)) / 255) << iShift;
			}
			mcPicture.Set(iAcross, iDown, sPixel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::SetPixel(int32 x, int32 y, ARGB32 sColour)
{
	if ((x >= 0) && (x < mcPicture.GetWidth()) && (y >= 0) && (y < mcPicture.GetHeight()))
	{
		mcPicture.Set(x, y, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pImage is as big as the picture, with its colours in any order.
//
//////////////////////////////////////////////////////////////////////////
void CStagePicture::CopyTo(Ptr<CImage> pImage)
{
	CImageAccessor*	pcColour;
	ARGB32			sPixel;
	uint8			auiColour[4];
	int32			x;
	int32			y;

	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	auiColour[3] = 0;
	for (y = 0; y < mcPicture.GetHeight(); y++)
	{
		for (x = 0; x < mcPicture.GetWidth(); x++)
		{
			sPixel = mcPicture.Get(x, y);
			auiColour[0] = (uint8)sPixel;
			auiColour[1] = (uint8)(sPixel >> 8);
			auiColour[2] = (uint8)(sPixel >> 16);
			pcColour->Set(x, y, auiColour);
		}
	}
	pcColour->Kill();
	pImage->Changed();
}

