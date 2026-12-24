/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "PeoplePictures.h"


#define HEAD_TOP		2			//Rows of the picture: someone is 48 pixels high, an eighth of it their head.
#define NECK_TOP		8
#define SHOULDERS_TOP	10
#define HIPS_TOP		26
#define ANKLES_TOP		47
#define PERSON_SHADE	72			//The brightness of the side away from the light, of 100.
#define PLAIN_LOOKS		8

#define HEAD_ROWS				11	//Of a painted person's picture, where what's brown is hair.
#define LIGHTS_BRIGHTNESS		240	//What each part's colour is given at: its commonest or its brightest as they're painted.
#define LENSES_BRIGHTNESS		246
#define SKIN_BRIGHTNESS			225
#define HAIR_BRIGHTNESS			84


struct SPersonColours
{
	uint32	uiCoat;		//As 0xRRGGBB.
	uint32	uiLegs;
	uint32	uiHair;
	uint32	uiSkin;
	int32	iCoatEnd;	//The row their coat comes down to.
};


//Mostly the concept art's colours, a few with something bright.
static const SPersonColours	gasPersonColours[PLAIN_LOOKS] =
{
	{0x3d5358, 0x1e2126, 0x1c1a1c, 0xc89a78, 36},
	{0x5c4c41, 0x22323a, 0x3b2a20, 0x8a5c44, 34},
	{0x4c6882, 0x2f2825, 0x7a5a38, 0xd4a888, 28},
	{0x292e31, 0x292e31, 0x181a1d, 0xa87858, 40},
	{0x7d6e5d, 0x31393f, 0x4a4648, 0xc89a78, 38},
	{0x8f646b, 0x1c2931, 0x141216, 0x6e4836, 28},
	{0x9a9584, 0x2b3d46, 0x8a3a30, 0xdcb494, 29},
	{0x506d6e, 0x3c3e40, 0x20181a, 0xb88860, 30},
};


//Which of a painted person's colours are their clothes, all others being left as they are.  Hues are in degrees and
//strengths of 100.
struct SPersonBody
{
	const char*	szName;
	int32		iClothFrom;
	int32		iClothTo;
	int32		iClothStrength;		//And stronger.
	int32		iClothBrightness;	//That of a look's uiCloth.
	int32		iLightsBrightness;	//And brighter, if it's cyan: any darker is cloth.
};


static const SPersonBody	gasPersonBodies[PB_Max] =
{
	{"armoured coat, walking", 165, 200, 38, 84, 130},
	{"bomber jacket, walking", 290, 340, 55, 82, 60},
};


//As 0xRRGGBB, or 0 for as it's painted.
struct SPersonLook
{
	EPersonBody	eBody;
	uint32		uiCloth;
	uint32		uiLights;
	uint32		uiLenses;
	uint32		uiHair;
	uint32		uiSkin;
};


static const SPersonLook	gasPersonLooks[PERSON_LOOKS] =
{
	{PB_ArmouredCoat, 0, 0, 0, 0, 0},
	{PB_BomberJacket, 0, 0, 0, 0, 0},
	{PB_ArmouredCoat, 0x4a4d55, 0xf0603c, 0xf0603c, 0x2a2624, 0xc48a68},
	{PB_BomberJacket, 0x5a5a34, 0xf0b040, 0x40e0d0, 0x6a4a2c, 0x8a5a40},
	{PB_ArmouredCoat, 0x6a4030, 0xf0b040, 0x58d8f0, 0x18181c, 0x7a4c38},
	{PB_BomberJacket, 0x2c4668, 0xf060b0, 0xf060b0, 0x8c8478, 0xe8b894},
	{PB_ArmouredCoat, 0x38466c, 0xf060b0, 0xf060b0, 0x7a3428, 0xeab892},
	{PB_BomberJacket, 0x42464c, 0x60e070, 0x60e070, 0x1a181c, 0x6e4634},
	{PB_ArmouredCoat, 0x6c6450, 0x60e070, 0xf0b040, 0x86603a, 0xd8a07c},
	{PB_BomberJacket, 0x7a3c24, 0x0ff9f0, 0xf0d060, 0x2a2220, 0xc08a66},
	{PB_ArmouredCoat, 0x4c3456, 0x58d8f0, 0x58d8f0, 0x9a948c, 0x9c6a4c},
	{PB_BomberJacket, 0x7c7868, 0xf0603c, 0xf0603c, 0x4a2c1c, 0xdca884},
};


//How far each leg is forward, in pixels along the ground, over the walk's frames.  The other leg is half a walk behind.
static const int32	gaiStrides[PERSON_FRAMES] = {5, 4, 1, -2, -5, -3, 0, 3};
static const int32	gaiLifts[PERSON_FRAMES] = {0, 0, 0, 0, 1, 2, 2, 1};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetPersonColour(uint32 uiRGB, int32 iPercent)
{
	return Set32BitColour((uint32)(((uiRGB >> 16) & 0xff) * iPercent / 100), (uint32)(((uiRGB >> 8) & 0xff) * iPercent / 100), (uint32)((uiRGB & 0xff) * iPercent / 100), (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPersonBody GetPersonBody(uint8 uiLook) { return gasPersonLooks[uiLook].eBody; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetPersonFileName(CChars* pszDest, const char* szDirectory, EPersonBody eBody)
{
	pszDest->Init(szDirectory);
	pszDest->Append(_FS_ "People" _FS_)->Append(gasPersonBodies[eBody].szName)->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
// uiRGB made darker or lighter by as much as iBrightness is than iOf.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 ShadePersonColour(uint32 uiRGB, int32 iBrightness, int32 iOf)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;

	iRed = Lesser((int32)((uiRGB >> 16) & 0xff) * iBrightness / iOf, 255);
	iGreen = Lesser((int32)((uiRGB >> 8) & 0xff) * iBrightness / iOf, 255);
	iBlue = Lesser((int32)(uiRGB & 0xff) * iBrightness / iOf, 255);
	return Set32BitColour((uint32)iRed, (uint32)iGreen, (uint32)iBlue, (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// A painted pixel in a look's colours, its shading kept.  Which part of
// them it is is told from its colour.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetPersonPixel(ARGB32 sPixel, uint8 uiLook, bool bHead)
{
	const SPersonLook*	psLook;
	const SPersonBody*	psBody;
	uint32				uiRGB;
	int32				iRed;
	int32				iGreen;
	int32				iBlue;
	int32				iMost;
	int32				iRange;
	int32				iHue;
	int32				iStrength;
	int32				iOf;

	psLook = &gasPersonLooks[uiLook];
	psBody = &gasPersonBodies[psLook->eBody];
	iRed = Get8BitRedColour(sPixel);
	iGreen = Get8BitGreenColour(sPixel);
	iBlue = Get8BitBlueColour(sPixel);
	iMost = Greater(iRed, Greater(iGreen, iBlue));
	iRange = iMost - Lesser(iRed, Lesser(iGreen, iBlue));
	if ((sPixel == COLOUR_CLEAR) || (iRange == 0))
	{
		return sPixel;
	}
	if (iMost == iRed)
	{
		iHue = (360 * iRange + 60 * (iGreen - iBlue)) / iRange % 360;
	}
	else if (iMost == iGreen)
	{
		iHue = (120 * iRange + 60 * (iBlue - iRed)) / iRange;
	}
	else
	{
		iHue = (240 * iRange + 60 * (iRed - iGreen)) / iRange;
	}
	iStrength = iRange * 100 / iMost;

	uiRGB = 0;
	iOf = 1;
	if ((iHue >= 160) && (iHue <= 200) && (iStrength >= 60) && (iMost >= psBody->iLightsBrightness))
	{
		uiRGB = psLook->uiLights;
		iOf = LIGHTS_BRIGHTNESS;
	}
	else if ((iHue >= psBody->iClothFrom) && (iHue <= psBody->iClothTo) && (iStrength >= psBody->iClothStrength))
	{
		uiRGB = psLook->uiCloth;
		iOf = psBody->iClothBrightness;
	}
	else if ((iHue <= 30) && (iStrength >= 80) && (iMost >= 200))
	{
		uiRGB = psLook->uiLenses;
		iOf = LENSES_BRIGHTNESS;
	}
	else if ((iHue >= 14) && (iHue <= 30) && (iStrength >= 36) && (iStrength <= 55) && (iMost >= 140))
	{
		uiRGB = psLook->uiSkin;
		iOf = SKIN_BRIGHTNESS;
	}
	else if (bHead && (iHue <= 30) && (iStrength >= 20) && (iMost >= 24) && (iMost <= 90))
	{
		uiRGB = psLook->uiHair;
		iOf = HAIR_BRIGHTNESS;
	}
	return (uiRGB == 0) ? sPixel : ShadePersonColour(uiRGB, iMost, iOf);
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then everyone is drawn plainly.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::Init(const char* szDirectory)
{
	CColourPicture	acSheets[PB_Max];
	CColourPicture*	pcPicture;
	size			ui;
	uint8			uiLook;
	ECitySide		eFacing;
	int32			iFrame;
	int32			iBody;

	mszProblems.Init();
	for (iBody = 0; iBody < PB_Max; iBody++)
	{
		acSheets[iBody].Init();
		mabPainted[iBody] = (szDirectory != NULL) && LoadBody(&acSheets[iBody], szDirectory, (EPersonBody)iBody);
	}

	macPictures.Init();
	macPictures.AddNum(PERSON_LOOKS * CS_Max * PERSON_FRAMES);
	for (ui = 0; ui < macPictures.NumElements(); ui++)
	{
		uiLook = (uint8)(ui / (CS_Max * PERSON_FRAMES));
		eFacing = (ECitySide)(ui / PERSON_FRAMES % CS_Max);
		iFrame = (int32)(ui % PERSON_FRAMES);
		pcPicture = macPictures.Get(ui);
		pcPicture->Init(PERSON_PICTURE_WIDTH, PERSON_PICTURE_HEIGHT);
		if (IsPainted(uiLook))
		{
			CutPerson(pcPicture, &acSheets[GetPersonBody(uiLook)], uiLook, eFacing, iFrame);
		}
		else
		{
			DrawPerson(pcPicture, uiLook, eFacing, iFrame);
		}
	}

	for (iBody = 0; iBody < PB_Max; iBody++)
	{
		acSheets[iBody].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < macPictures.NumElements(); ui++)
	{
		macPictures.Get(ui)->Kill();
	}
	macPictures.Kill();
	mszProblems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPeoplePictures::IsPainted(uint8 uiLook) const { return mabPainted[GetPersonBody(uiLook)]; }
const char* CPeoplePictures::GetProblems(void) { return mszProblems.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a sheet that can be used.
//
//////////////////////////////////////////////////////////////////////////
bool CPeoplePictures::LoadBody(CColourPicture* pcSheet, const char* szDirectory, EPersonBody eBody)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;
	const char*	szProblem;
	bool		bExists;

	szProblem = NULL;
	GetPersonFileName(&szFileName, szDirectory, eBody);
	bExists = cFileUtil.Exists(szFileName.Text());
	if (bExists)
	{
		if (!pcSheet->Load(szFileName.Text()))
		{
			szProblem = ": can't be read\n";
		}
		else if ((pcSheet->GetWidth() != PERSON_FRAMES * PERSON_SHEET_FRAME) || (pcSheet->GetHeight() != 2 * PERSON_SHEET_FRAME))
		{
			szProblem = ": isn't the size of a walk's frames\n";
		}
	}
	if (szProblem != NULL)
	{
		mszProblems.Append(szFileName.Text())->Append(szProblem);
	}
	szFileName.Kill();
	return bExists && (szProblem == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// One frame from a painted sheet, in a look's colours.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::CutPerson(CColourPicture* pcDest, CColourPicture* pcSheet, uint8 uiLook, ECitySide eFacing, int32 iFrame)
{
	int32	iLeft;
	int32	iTop;
	int32	x;
	int32	y;
	bool	bMirror;

	bMirror = (eFacing == CS_South) || (eFacing == CS_North);
	iLeft = iFrame * PERSON_SHEET_FRAME + PERSON_SHEET_LEFT;
	iTop = (((eFacing == CS_East) || (eFacing == CS_South)) ? 0 : PERSON_SHEET_FRAME) + PERSON_SHEET_TOP;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			pcDest->Set(bMirror ? PERSON_PICTURE_WIDTH - 1 - x : x, y, GetPersonPixel(pcSheet->Get(iLeft + x, iTop + y), uiLook, y < HEAD_ROWS));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frames go round.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPeoplePictures::Get(uint8 uiLook, uint8 uiFacing, uint32 uiFrame)
{
	return macPictures.Get(((size)uiLook * CS_Max + uiFacing) * PERSON_FRAMES + uiFrame % PERSON_FRAMES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::FillBox(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, ARGB32 sColour)
{
	int32	x;
	int32	y;

	for (y = Greater(iTop, 0); y < Lesser(iBottom, pcDest->GetHeight()); y++)
	{
		for (x = Greater(iLeft, 0); x < Lesser(iRight, pcDest->GetWidth()); x++)
		{
			pcDest->Set(x, y, sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arm or a leg from its top, which stays where it is, to its end, which
// is iSwing to the side.  The last two rows are the hand or the shoe.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawLimb(CColourPicture* pcDest, int32 iX, int32 iTop, int32 iBottom, int32 iSwing, int32 iWidth, ARGB32 sColour, ARGB32 sEnd)
{
	int32	y;
	int32	iLeft;

	for (y = iTop; y < iBottom; y++)
	{
		iLeft = iX + (iSwing * (y - iTop) + ((iSwing >= 0) ? 1 : -1) * (iBottom - iTop) / 2) / (iBottom - iTop);
		FillBox(pcDest, iLeft, y, iLeft + iWidth, y + 1, (y >= iBottom - 2) ? sEnd : sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// East is towards the lower right, south the lower left, west the upper
// left and north the upper right.  The light is from the upper left.
//
//////////////////////////////////////////////////////////////////////////
void CPeoplePictures::DrawPerson(CColourPicture* pcDest, uint8 uiLook, ECitySide eFacing, int32 iFrame)
{
	const SPersonColours*	psColours;
	ARGB32					sCoat;
	ARGB32					sCoatShade;
	ARGB32					sLegs;
	ARGB32					sLegsShade;
	ARGB32					sSkin;
	ARGB32					sHair;
	ARGB32					sShoe;
	int32					iAcross;	//1 if they walk to the right.
	int32					iDown;		//1 if they walk towards us.
	int32					iNear;		//How far the nearer leg is forward.
	int32					iFar;
	int32					iX;
	int32					iBob;

	psColours = &gasPersonColours[uiLook % PLAIN_LOOKS];
	sCoat = GetPersonColour(psColours->uiCoat, 100);
	sCoatShade = GetPersonColour(psColours->uiCoat, PERSON_SHADE);
	sLegs = GetPersonColour(psColours->uiLegs, 115);
	sLegsShade = GetPersonColour(psColours->uiLegs, 85);
	sSkin = GetPersonColour(psColours->uiSkin, 100);
	sHair = GetPersonColour(psColours->uiHair, 100);
	sShoe = GetPersonColour(0x141418, 100);

	iAcross = ((eFacing == CS_East) || (eFacing == CS_North)) ? 1 : -1;
	iDown = ((eFacing == CS_East) || (eFacing == CS_South)) ? 1 : -1;
	iNear = gaiStrides[iFrame];
	iFar = gaiStrides[(iFrame + PERSON_FRAMES / 2) % PERSON_FRAMES];
	iBob = ((iNear > 3) || (iNear < -3)) ? 1 : 0;		//Lower with the legs apart.
	iX = PERSON_FEET_X;

	//The farther arm and leg, the nearer leg, the body, and the nearer arm.
	DrawLimb(pcDest, iX - 1 + iAcross * 2, SHOULDERS_TOP + 1 + iBob, HIPS_TOP + 2 + iBob, iAcross * iNear * 2 / 3, 2, sCoatShade, sSkin);
	DrawLimb(pcDest, iX - 1 + iAcross, HIPS_TOP + iBob, PERSON_FEET_Y - 1 + iDown * iFar / 3 - gaiLifts[(iFrame + PERSON_FRAMES / 2) % PERSON_FRAMES], iAcross * iFar, 3, sLegsShade, sShoe);
	DrawLimb(pcDest, iX - 1 - iAcross, HIPS_TOP + iBob, PERSON_FEET_Y + iDown * iNear / 3 - gaiLifts[iFrame], iAcross * iNear, 3, sLegs, sShoe);
	FillBox(pcDest, iX - 4, SHOULDERS_TOP + iBob, iX + 4, psColours->iCoatEnd + iBob, sCoat);
	FillBox(pcDest, iX + 1, SHOULDERS_TOP + iBob, iX + 4, psColours->iCoatEnd + iBob, sCoatShade);
	FillBox(pcDest, iX - 3, SHOULDERS_TOP - 1 + iBob, iX + 3, SHOULDERS_TOP + iBob, sCoat);
	DrawLimb(pcDest, iX - 1 - iAcross * 4, SHOULDERS_TOP + 1 + iBob, HIPS_TOP + 3 + iBob, iAcross * iFar * 2 / 3, 2, (iAcross > 0) ? sCoat : sCoatShade, sSkin);

	//The head: hair over the top and down the back of it, the face the way they're going.
	FillBox(pcDest, iX - 1, NECK_TOP + iBob, iX + 1, SHOULDERS_TOP + iBob, sSkin);
	FillBox(pcDest, iX - 3, HEAD_TOP + 1 + iBob, iX + 3, NECK_TOP + iBob, sHair);
	FillBox(pcDest, iX - 2, HEAD_TOP + iBob, iX + 2, HEAD_TOP + 1 + iBob, sHair);
	pcDest->Set(iX - 3 * iAcross - ((iAcross < 0) ? 1 : 0), NECK_TOP + iBob, sHair);
	if (iDown > 0)
	{
		FillBox(pcDest, (iAcross > 0) ? iX - 1 : iX - 3, HEAD_TOP + 3 + iBob, (iAcross > 0) ? iX + 3 : iX + 1, NECK_TOP + iBob, sSkin);
	}
}

