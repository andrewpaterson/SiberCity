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
#include "BaseLib/IntegerHelper.h"
#include "SupportLib/ColourARGB32.h"
#include "GameScreens.h"


#define DIGIT_WIDTH		3
#define DIGIT_HEIGHT	5


static const ARGB32	gsBlack = Set32BitColour(5u, 6u, 10u);
static const ARGB32	gsWhite = Set32BitColour(226u, 234u, 230u);
static const ARGB32	gsGreen = Set32BitColour(96u, 232u, 120u);
static const ARGB32	gsDarkGreen = Set32BitColour(30u, 92u, 48u);
static const ARGB32	gsAmber = Set32BitColour(255u, 178u, 60u);
static const ARGB32	gsDarkAmber = Set32BitColour(110u, 70u, 22u);
static const ARGB32	gsBlue = Set32BitColour(70u, 130u, 240u);
static const ARGB32	gsDarkBlue = Set32BitColour(26u, 44u, 104u);
static const ARGB32	gsCyan = Set32BitColour(96u, 224u, 236u);
static const ARGB32	gsRed = Set32BitColour(240u, 78u, 70u);


//////////////////////////////////////////////////////////////////////////
//
// As much of it as is on the screen.
//
//////////////////////////////////////////////////////////////////////////
static void Block(CColourPicture* pcScreen, int32 x, int32 y, int32 iWidth, int32 iHeight, ARGB32 sColour)
{
	int32	iAcross;
	int32	iDown;

	for (iDown = Greater(y, 0); iDown < Lesser(y + iHeight, GAME_HEIGHT); iDown++)
	{
		for (iAcross = Greater(x, 0); iAcross < Lesser(x + iWidth, GAME_WIDTH); iAcross++)
		{
			pcScreen->Set(iAcross, iDown, sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A thin one, both ends of it lit.
//
//////////////////////////////////////////////////////////////////////////
static void Line(CColourPicture* pcScreen, SInt32Vec2 sFrom, SInt32Vec2 sTo, ARGB32 sColour)
{
	int32	iSteps;
	int32	i;

	iSteps = Greater(1, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)));
	for (i = 0; i <= iSteps; i++)
	{
		Block(pcScreen, sFrom.x + ((sTo.x - sFrom.x) * i * 2 + iSteps) / (iSteps * 2), sFrom.y + ((sTo.y - sFrom.y) * i * 2 + iSteps) / (iSteps * 2), 1, 1, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The score, two digits at the top on the right.
//
//////////////////////////////////////////////////////////////////////////
static void Digits(CColourPicture* pcScreen, int32 iNumber, ARGB32 sColour)
{
	static const uint16	auiDigits[] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717};		//A row of three in each octal digit.
	uint16				uiDigit;
	int32				i;
	int32				x;
	int32				y;

	for (i = 0; i < 2; i++)
	{
		uiDigit = auiDigits[(i == 0) ? iNumber / 10 % 10 : iNumber % 10];
		for (y = 0; y < DIGIT_HEIGHT; y++)
		{
			for (x = 0; x < DIGIT_WIDTH; x++)
			{
				if (((uiDigit >> ((DIGIT_HEIGHT - 1 - y) * 3 + (DIGIT_WIDTH - 1 - x))) & 1) != 0)
				{
					Block(pcScreen, GAME_WIDTH - (2 - i) * (DIGIT_WIDTH + 1) + x, y, 1, 1, sColour);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawLamplighter(CColourPicture* pcScreen, int32 iStep)
{
	int32	iWalker;
	int32	iLit;
	int32	i;
	bool	bLit;

	iWalker = iStep * 3 / 2;
	iLit = 0;
	Block(pcScreen, 0, 14, GAME_WIDTH, 1, gsDarkAmber);
	for (i = 0; i < 4; i++)
	{
		//The wind's two lamps behind.
		bLit = (iWalker >= i * 3 + 1) && (iWalker < i * 3 + 9);
		Block(pcScreen, i * 3 + 1, 8, 1, 6, gsDarkAmber);
		Block(pcScreen, i * 3 + 1 - (bLit ? 1 : 0), 7, bLit ? 3 : 1, 1, bLit ? gsAmber : gsDarkAmber);
		iLit += bLit ? 1 : 0;
	}
	Block(pcScreen, iWalker, 11 + (iStep & 1), 1, 3 - (iStep & 1), gsAmber);
	Digits(pcScreen, 20 + iLit, gsAmber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawLockKeeper(CColourPicture* pcScreen, int32 iStep)
{
	static const int32	aiBoats[GAME_STEPS] = {-1, 2, 4, 4, 4, 4, 7, 10};
	static const int32	aiWaters[GAME_STEPS] = {12, 12, 12, 11, 10, 9, 9, 9};
	int32				iWater;

	iWater = aiWaters[iStep];
	Block(pcScreen, 0, 12, 4, 3, gsBlue);
	Block(pcScreen, 4, iWater, 5, GAME_HEIGHT - iWater, gsBlue);
	Block(pcScreen, 9, 9, 3, 6, gsBlue);
	if (iStep >= 2)
	{
		Block(pcScreen, 3, 7, 1, 8, gsWhite);
	}
	if (iStep < 6)
	{
		Block(pcScreen, 9, 7, 1, 8, gsWhite);
	}
	iWater = (aiBoats[iStep] < 3) ? 12 : iWater;
	Block(pcScreen, aiBoats[iStep], iWater - 1, 3, 1, gsRed);
	Block(pcScreen, aiBoats[iStep] + 1, iWater - 2, 1, 1, gsRed);
	Digits(pcScreen, (iStep < 7) ? 14 : 15, gsWhite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawShepherd(CColourPicture* pcScreen, int32 iStep)
{
	static const int32	aaiSheep[3][2] = {{1, 7}, {0, 10}, {2, 12}};
	int32				i;
	int32				x;
	int32				y;

	//The pen's open towards them.
	Block(pcScreen, 8, 7, 4, 1, gsDarkGreen);
	Block(pcScreen, 8, 13, 4, 1, gsDarkGreen);
	Block(pcScreen, 11, 7, 1, 7, gsDarkGreen);
	for (i = 0; i < 3; i++)
	{
		x = aaiSheep[i][0] + iStep;
		y = aaiSheep[i][1] + (9 + i - aaiSheep[i][1]) * iStep / (GAME_STEPS - 1);
		Block(pcScreen, x, y + ((iStep + i) & 1) * ((iStep < 5) ? 1 : 0), 1, 1, gsGreen);
	}
	Block(pcScreen, iStep - 1, 8 + (iStep * 3) % 5, 2, 1, gsWhite);
	Digits(pcScreen, (iStep < 7) ? 33 : 36, gsGreen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawSignalBox(CColourPicture* pcScreen, int32 iStep)
{
	int32	iTrain;

	Line(pcScreen, SInt32Vec2(0, 7), SInt32Vec2(11, 7), gsDarkGreen);
	Line(pcScreen, SInt32Vec2(0, 13), SInt32Vec2(11, 13), gsDarkGreen);
	Line(pcScreen, SInt32Vec2(3, 7), SInt32Vec2(9, 13), gsDarkGreen);
	Block(pcScreen, 3, 9, 1, 2, (iStep < 4) ? gsRed : gsGreen);
	Block(pcScreen, 9 - iStep * 3, 13, 3, 1, gsAmber);

	//It waits at its signal, and then goes over.
	iTrain = (iStep < 4) ? Lesser(iStep, 2) : (iStep - 3) * 2 + 1;
	Block(pcScreen, iTrain, 7 + ((iStep < 4) ? 0 : iTrain - 3), 1, 1, gsCyan);
	Block(pcScreen, iTrain - 1, 7 + ((iStep < 4) ? 0 : Greater(iTrain - 4, 0)), 1, 1, gsCyan);
	Digits(pcScreen, 48, gsGreen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawKiteFlyer(CColourPicture* pcScreen, int32 iStep)
{
	static const int32	aaiKites[GAME_STEPS][2] = {{6, 7}, {7, 6}, {9, 7}, {9, 9}, {8, 10}, {7, 9}, {5, 8}, {5, 7}};
	SInt32Vec2			sKite;

	sKite.Init(aaiKites[iStep][0], aaiKites[iStep][1]);
	Line(pcScreen, SInt32Vec2(1, 12), sKite, gsWhite);
	Block(pcScreen, sKite.x - 1, sKite.y, 3, 1, gsRed);
	Block(pcScreen, sKite.x, sKite.y - 1, 1, 3, gsRed);
	Block(pcScreen, 0, 12, 1, 2, gsWhite);
	Block(pcScreen, 0, 14, GAME_WIDTH, 1, gsWhite);

	//A gust.
	Block(pcScreen, iStep * 2 - 2, 11 - (iStep & 2), 2, 1, gsCyan);
	Digits(pcScreen, 50 + iStep, gsWhite);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawBeeKeeper(CColourPicture* pcScreen, int32 iStep)
{
	static const int32	aaiRound[GAME_STEPS][2] = {{4, 0}, {3, -2}, {0, -4}, {-3, -2}, {-4, 0}, {-3, 2}, {0, 3}, {3, 2}};
	const int32*		piBee;
	int32				i;

	Block(pcScreen, 4, 9, 4, 3, gsDarkAmber);
	Block(pcScreen, 5, 8, 2, 1, gsDarkAmber);
	Block(pcScreen, 5, 11, 1, 1, gsBlack);
	for (i = 0; i < 4; i++)
	{
		//Those that the smoke's come to go home.
		if ((i > 0) || (iStep < 5))
		{
			piBee = aaiRound[(iStep * ((i & 1) * 2 + 1) + i * 2) % GAME_STEPS];
			Block(pcScreen, 6 + piBee[0], 10 + piBee[1], 1, 1, gsAmber);
		}
	}
	Block(pcScreen, 0, 12, 1, 3, gsWhite);
	Block(pcScreen, 1 + iStep / 2, 13 - iStep / 2, 1 + iStep / 3, 1 + iStep / 3, gsWhite);
	Digits(pcScreen, (iStep < 5) ? 8 : 9, gsAmber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawPlankLayer(CColourPicture* pcScreen, int32 iStep)
{
	int32	iCart;

	//Each row's the colour of the strip of gel that's stuck over it.
	iCart = iStep - 1;
	Block(pcScreen, 0, 12, 4, 1, gsRed);
	Block(pcScreen, 6, 12, 2, 1, gsRed);
	Block(pcScreen, 10, 12, 2, 1, gsRed);
	Block(pcScreen, 1, 13, 1, 2, gsRed);
	Block(pcScreen, 7, 13, 1, 2, gsRed);
	Block(pcScreen, 11, 13, 1, 2, gsRed);
	Block(pcScreen, 4, Lesser(12, 6 + iStep * 3), 2, 1, (iStep < 2) ? ((iStep == 0) ? gsCyan : gsAmber) : gsRed);
	if (iStep >= 3)
	{
		Block(pcScreen, 8, Lesser(12, 6 + (iStep - 3) * 2), 2, 1, (iStep < 5) ? gsCyan : ((iStep < 6) ? gsAmber : gsRed));
	}
	Block(pcScreen, iCart, 10, 3, 1, gsAmber);
	Block(pcScreen, iCart + (iStep & 1), 11, 1, 1, gsAmber);
	Block(pcScreen, iCart + 2 - (iStep & 1), 11, 1, 1, gsAmber);
	Digits(pcScreen, 60 + iStep / 3, gsCyan);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawWindowWasher(CColourPicture* pcScreen, int32 iStep)
{
	int32	iCradle;
	int32	x;
	int32	y;

	iCradle = 6 + iStep;
	for (y = 0; y < 4; y++)
	{
		for (x = 0; x < 3; x++)
		{
			Block(pcScreen, 2 + x * 3, 6 + y * 2, 2, 1, (6 + y * 2 < iCradle) ? gsCyan : gsDarkBlue);
		}
	}
	Line(pcScreen, SInt32Vec2(1, 5), SInt32Vec2(1, iCradle), gsWhite);
	Line(pcScreen, SInt32Vec2(10, 5), SInt32Vec2(10, iCradle), gsWhite);
	Block(pcScreen, 1, iCradle, 10, 1, gsWhite);
	Block(pcScreen, 3 + ((iStep * 3) % 5), iCradle - 1, 1, 1, gsRed);
	Digits(pcScreen, 72 + (iStep + 1) / 2, gsCyan);
}


//////////////////////////////////////////////////////////////////////////
//
// No score, and a coin by the slot that it goes in.
//
//////////////////////////////////////////////////////////////////////////
static void DrawWaiting(CColourPicture* pcScreen, int32 iGame)
{
	static const ARGB32	asColours[AVG_Max] = {gsAmber, gsBlue, gsGreen, gsCyan, gsWhite, gsAmber, gsRed, gsCyan};

	Block(pcScreen, 0, 6, GAME_WIDTH, 9, asColours[iGame]);
	Block(pcScreen, 1, 7, GAME_WIDTH - 2, 7, gsBlack);
	Block(pcScreen, 3, 9, 2, 3, asColours[iGame]);
	Block(pcScreen, 7, 8, 1, 5, asColours[iGame]);
	Digits(pcScreen, 0, asColours[iGame]);
}


//////////////////////////////////////////////////////////////////////////
//
// One of a game's GAME_STEPS, or GAME_WAITING.  The screen is GAME_WIDTH by GAME_HEIGHT.
//
//////////////////////////////////////////////////////////////////////////
void DrawGame(CColourPicture* pcScreen, int32 iGame, int32 iStep)
{
	Block(pcScreen, 0, 0, GAME_WIDTH, GAME_HEIGHT, gsBlack);
	if (iStep == GAME_WAITING)
	{
		DrawWaiting(pcScreen, iGame);
		return;
	}
	switch (iGame)
	{
	case AVG_Lamplighter:	DrawLamplighter(pcScreen, iStep);	break;
	case AVG_LockKeeper:		DrawLockKeeper(pcScreen, iStep);	break;
	case AVG_Shepherd:		DrawShepherd(pcScreen, iStep);		break;
	case AVG_SignalBox:		DrawSignalBox(pcScreen, iStep);		break;
	case AVG_KiteFlyer:		DrawKiteFlyer(pcScreen, iStep);		break;
	case AVG_BeeKeeper:		DrawBeeKeeper(pcScreen, iStep);		break;
	case AVG_PlankLayer:		DrawPlankLayer(pcScreen, iStep);	break;
	default:				DrawWindowWasher(pcScreen, iStep);	break;
	}
}

