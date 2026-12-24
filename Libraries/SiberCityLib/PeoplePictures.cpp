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
#define PERSON_DYES		6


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


//What of a painted person a look has its own colour for.
enum EPersonPart
{
	PP_Cloth,
	PP_Lights,
	PP_Lenses,
	PP_Head,		//Their hair or their hat.
	PP_Skin,

	PP_Max,
};


//Which of a sheet's colours are of a part.  A hue is in degrees, and goes on past 0 if it's from more than it's to; a
//strength is of 100; and a brightness is the most of the red, the green and the blue.
struct SPersonDye
{
	EPersonPart	ePart;
	int32		iHueFrom;
	int32		iHueTo;
	int32		iStrengthFrom;
	int32		iStrengthTo;
	int32		iBrightnessFrom;
	int32		iBrightnessTo;
	int32		iRowFrom;		//Of the person's picture.
	int32		iRowTo;
	int32		iGiven;			//The brightness that becomes a look's own colour, any other being as much darker or lighter.  0 for
								//no dye.
};


//A pixel is of the first dye it's in, and if it's in none it's left as it is.
struct SPersonBody
{
	const char*	szName;
	SPersonDye	asDyes[PERSON_DYES];
};


static const SPersonBody	gasPersonBodies[PB_Max] =
{
	{"armoured coat, walking",
	{
		{PP_Lights, 160, 200, 60, 100, 130, 255, 0, 53, 240},
		{PP_Cloth, 165, 200, 38, 100, 0, 255, 0, 53, 84},
		{PP_Lenses, 0, 30, 80, 100, 200, 255, 0, 53, 246},
		{PP_Skin, 14, 30, 36, 55, 140, 255, 0, 53, 225},
		{PP_Head, 0, 30, 20, 100, 24, 90, 0, 10, 84},
	}},
	{"bomber jacket, walking",
	{
		{PP_Lights, 160, 200, 60, 100, 60, 255, 0, 53, 240},
		{PP_Cloth, 290, 340, 55, 100, 0, 255, 0, 53, 82},
		{PP_Lenses, 0, 30, 80, 100, 200, 255, 0, 53, 246},
		{PP_Skin, 14, 30, 36, 55, 140, 255, 0, 53, 225},
		{PP_Head, 0, 30, 20, 100, 24, 90, 0, 10, 84},
	}},
	{"cropped jacket, walking",
	{
		{PP_Lights, 160, 185, 60, 100, 90, 255, 0, 53, 232},
		{PP_Skin, 12, 32, 30, 56, 120, 255, 0, 53, 240},
		{PP_Lenses, 20, 31, 90, 100, 230, 255, 0, 53, 254},
		{PP_Cloth, 22, 62, 57, 100, 24, 255, 9, 53, 205},
		{PP_Head, 225, 359, 3, 100, 14, 100, 0, 12, 52},
	}},
	{"worker, walking",
	{
		{PP_Lights, 160, 195, 40, 100, 110, 255, 0, 53, 250},
		{PP_Head, 28, 50, 70, 100, 60, 255, 0, 9, 235},
		{PP_Skin, 12, 32, 30, 58, 185, 255, 0, 53, 240},
		{PP_Cloth, 0, 32, 50, 100, 30, 255, 9, 53, 176},
	}},
	{"armour suit, walking",
	{
		{PP_Lenses, 340, 12, 45, 100, 50, 255, 0, 11, 225},
		{PP_Lights, 340, 12, 50, 100, 45, 255, 12, 53, 225},
		{PP_Skin, 12, 32, 30, 60, 150, 255, 0, 53, 240},
		{PP_Cloth, 195, 240, 24, 100, 195, 255, 11, 53, 150},	//The pack, which is much lighter than the rest.
		{PP_Cloth, 195, 240, 24, 100, 20, 194, 11, 53, 92},
		{PP_Head, 150, 260, 0, 23, 75, 255, 0, 12, 235},
	}},
};


//Each part's colour as 0xRRGGBB, or 0 for as it's painted.
//
//So that they go together and with the streets, their clothes are dull, about as strong as the concept art's colours, and
//each has one bright colour, that isn't their clothes' own: cyan, amber or, on something purple, pink.
struct SPersonLook
{
	EPersonBody	eBody;
	uint32		auiColours[PP_Max];
};


static const SPersonLook	gasPersonLooks[PERSON_LOOKS] =
{
	{PB_ArmouredCoat, {0, 0, 0, 0, 0}},
	{PB_BomberJacket, {0, 0, 0, 0, 0}},
	{PB_ArmouredCoat, {0x4a5058, 0xe0aa62, 0xe0aa62, 0x2a2624, 0xc48a68}},
	{PB_BomberJacket, {0x52543c, 0xe0aa62, 0xe0aa62, 0x4c3826, 0x8a5a40}},
	{PB_ArmouredCoat, {0x5c4c41, 0x6fd0d4, 0x6fd0d4, 0x18181c, 0x7a4c38}},
	{PB_BomberJacket, {0x3e5468, 0xe0aa62, 0xe0aa62, 0x7c766c, 0xe8b894}},
	{PB_ArmouredCoat, {0x3d4f66, 0xe0aa62, 0xe0aa62, 0x4a3428, 0xeab892}},
	{PB_BomberJacket, {0x3c4248, 0x6fd0d4, 0x6fd0d4, 0x1a181c, 0x6e4634}},
	{PB_ArmouredCoat, {0x6a6252, 0x6fd0d4, 0x6fd0d4, 0x6a4c34, 0xd8a07c}},
	{PB_BomberJacket, {0x6c4434, 0x6fd0d4, 0x6fd0d4, 0x2a2220, 0xc08a66}},
	{PB_ArmouredCoat, {0x54475c, 0xcf90c8, 0xcf90c8, 0x8a8680, 0x9c6a4c}},
	{PB_BomberJacket, {0x6e685a, 0xe0aa62, 0xe0aa62, 0x4a2c1c, 0xdca884}},
	{PB_CroppedJacket, {0xa88248, 0x6fd0d4, 0, 0, 0}},
	{PB_Worker, {0x985a3c, 0x6fd0d4, 0, 0xc89848, 0}},
	{PB_ArmourSuit, {0x40506a, 0xd0584c, 0xd0584c, 0, 0}},
	{PB_CroppedJacket, {0x8a4e48, 0x6fd0d4, 0, 0x3a3434, 0xb07850}},
	{PB_Worker, {0x646850, 0xe0aa62, 0, 0x9a9584, 0x7a4c38}},
	{PB_ArmourSuit, {0x4a5056, 0x6fd0d4, 0x6fd0d4, 0x30282a, 0xc08860}},
	{PB_CroppedJacket, {0x4c7680, 0xe0aa62, 0, 0x5c3424, 0xf0bc98}},
	{PB_Worker, {0x465c70, 0xe0aa62, 0, 0xc89848, 0xe0a884}},
	{PB_ArmourSuit, {0x5c4046, 0xe0aa62, 0xe0aa62, 0x7a5638, 0xf0c0a0}},
	{PB_CroppedJacket, {0x9a9584, 0xe0aa62, 0, 0x3c2a20, 0x7c4e38}},
	{PB_Worker, {0x7c776a, 0x6fd0d4, 0, 0x5a8587, 0xb07c58}},
	{PB_ArmourSuit, {0x42564e, 0x6fd0d4, 0x6fd0d4, 0x4a3428, 0x8a5a40}},
	{PB_CroppedJacket, {0x72607c, 0xcf90c8, 0, 0x2e2a36, 0xe0a884}},
	{PB_Worker, {0x80683e, 0x6fd0d4, 0, 0x9a9584, 0x8a5a40}},
	{PB_ArmourSuit, {0x52465e, 0xcf90c8, 0xcf90c8, 0xc8b888, 0xd8a07c}},
	{PB_CroppedJacket, {0x5c666c, 0x6fd0d4, 0, 0x80643e, 0x8a5a40}},
	{PB_Worker, {0x5e4c5a, 0xe0aa62, 0, 0xa88a5c, 0xd8a07c}},
	{PB_ArmourSuit, {0x74766f, 0xe0aa62, 0xe0aa62, 0x6a3828, 0x704834}},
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
// them it is is told from its colour and its row of the picture.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetPersonPixel(ARGB32 sPixel, uint8 uiLook, int32 iRow)
{
	const SPersonLook*	psLook;
	const SPersonDye*	psDye;
	int32				iRed;
	int32				iGreen;
	int32				iBlue;
	int32				iMost;
	int32				iRange;
	int32				iHue;
	int32				iStrength;
	int32				i;
	bool				bHue;

	psLook = &gasPersonLooks[uiLook];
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

	for (i = 0; i < PERSON_DYES; i++)
	{
		psDye = &gasPersonBodies[psLook->eBody].asDyes[i];
		bHue = (psDye->iHueFrom <= psDye->iHueTo) ? ((iHue >= psDye->iHueFrom) && (iHue <= psDye->iHueTo)) : ((iHue >= psDye->iHueFrom) || (iHue <= psDye->iHueTo));
		if ((psDye->iGiven != 0) && bHue && (iStrength >= psDye->iStrengthFrom) && (iStrength <= psDye->iStrengthTo) &&
			(iMost >= psDye->iBrightnessFrom) && (iMost <= psDye->iBrightnessTo) && (iRow >= psDye->iRowFrom) && (iRow <= psDye->iRowTo))
		{
			return (psLook->auiColours[psDye->ePart] == 0) ? sPixel : ShadePersonColour(psLook->auiColours[psDye->ePart], iMost, psDye->iGiven);
		}
	}
	return sPixel;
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
			pcDest->Set(bMirror ? PERSON_PICTURE_WIDTH - 1 - x : x, y, GetPersonPixel(pcSheet->Get(iLeft + x, iTop + y), uiLook, y));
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

