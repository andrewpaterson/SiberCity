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
#define REEL_HEIGHT		7		//As much of a pinball machine's score reel as is seen: a digit, and a row over and under it.
#define REEL_TOP		1		//Where the reels are on its glass.
#define REEL_TURNED		4		//Rows that one's gone up when it's half way to the next digit.
#define REELS			3
#define WEAVER_ROWS		3		//How many each weaver has to weave.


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
static const ARGB32	gsBaize = Set32BitColour(54u, 130u, 140u);			//A pinball machine's bed,
static const ARGB32	gsRail = Set32BitColour(24u, 44u, 52u);				//what's round it,
static const ARGB32	gsLamp = Set32BitColour(255u, 224u, 140u);			//a lamp in it that's lit, and
static const ARGB32	gsDullLamp = Set32BitColour(150u, 122u, 70u);		//one that isn't,
static const ARGB32	gsBumper = Set32BitColour(250u, 110u, 150u);		//and the same of what the ball's thrown back by.
static const ARGB32	gsDullBumper = Set32BitColour(150u, 56u, 90u);
static const ARGB32	gsBall = Set32BitColour(240u, 242u, 236u);
static const ARGB32	gsGlass = Set32BitColour(60u, 90u, 150u);			//The glass of its back, lit from behind, and
static const ARGB32	gsDullGlass = Set32BitColour(24u, 32u, 62u);		//not.
static const ARGB32	gsReel = Set32BitColour(226u, 222u, 200u);
static const ARGB32	gsDullReel = Set32BitColour(112u, 112u, 104u);


//////////////////////////////////////////////////////////////////////////
//
// As much of it as is on the screen.
//
//////////////////////////////////////////////////////////////////////////
static void Block(CColourPicture* pcScreen, int32 x, int32 y, int32 iWidth, int32 iHeight, ARGB32 sColour)
{
	int32	iAcross;
	int32	iDown;

	for (iDown = Greater(y, 0); iDown < Lesser(y + iHeight, pcScreen->GetHeight()); iDown++)
	{
		for (iAcross = Greater(x, 0); iAcross < Lesser(x + iWidth, pcScreen->GetWidth()); iAcross++)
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


static const uint16	auiDigits[] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717};		//A row of three in each octal digit.


//////////////////////////////////////////////////////////////////////////
//
// The score, two digits at the top on the right.
//
//////////////////////////////////////////////////////////////////////////
static void Digits(CColourPicture* pcScreen, int32 iNumber, ARGB32 sColour)
{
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


//////////////////////////////////////////////////////////////////////////
//
// The table game, Weavers, seen from above: a loom's threads go from one player to the other, and each throws a shuttle across them and
// back, which leaves a row of their own colour.  Amber never drops the shuttle and cyan does once, so amber's cloth is done first.
//
//////////////////////////////////////////////////////////////////////////
static void DrawWeaver(CColourPicture* pcScreen, int32 iHalves, int32 iFirst, int32 iNext, ARGB32 sColour, ARGB32 sShuttle)
{
	int32	iRow;
	int32	x;
	int32	iFrom;		//Where the shuttle's thrown from, and
	int32	iTo;		//how far it's gone.
	bool	bDown;

	for (iRow = 0; (iRow < WEAVER_ROWS) && (iRow * 2 < iHalves); iRow++)
	{
		x = iFirst + iRow * iNext;
		bDown = (iRow & 1) == 0;
		iFrom = bDown ? 0 : TABLE_GAME_HEIGHT - 1;
		iTo = bDown ? TABLE_GAME_HEIGHT - 1 : 0;
		if (iRow * 2 + 1 == iHalves)
		{
			iTo = TABLE_GAME_HEIGHT / 2;
		}
		Line(pcScreen, SInt32Vec2(x, iFrom), SInt32Vec2(x, iTo), sColour);
		if (iRow * 2 + 2 >= iHalves)
		{
			Block(pcScreen, (iNext > 0) ? x : x - 1, Lesser(iTo, TABLE_GAME_HEIGHT - 2), 2, 2, sShuttle);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of its GAME_STEPS, or GAME_WAITING: the loom's frame, bare, and a coin.  The screen is TABLE_GAME_WIDTH by TABLE_GAME_HEIGHT.
//
//////////////////////////////////////////////////////////////////////////
void DrawTableGame(CColourPicture* pcScreen, int32 iStep)
{
	static const int32	aiAmber[GAME_STEPS] = {1, 2, 3, 4, 5, 6, 6, 6};		//Half rows that each has woven.
	static const int32	aiCyan[GAME_STEPS] = {0, 1, 2, 2, 3, 4, 4, 5};
	int32				y;
	bool				bWon;

	Block(pcScreen, 0, 0, TABLE_GAME_WIDTH, TABLE_GAME_HEIGHT, gsBlack);
	if (iStep == GAME_WAITING)
	{
		Block(pcScreen, 0, 0, TABLE_GAME_WIDTH, TABLE_GAME_HEIGHT, gsAmber);
		Block(pcScreen, 1, 1, TABLE_GAME_WIDTH - 2, TABLE_GAME_HEIGHT - 2, gsBlack);
		Block(pcScreen, TABLE_GAME_WIDTH / 2 - 1, TABLE_GAME_HEIGHT / 2 - 1, 2, 2, gsAmber);
		return;
	}
	for (y = 1; y < TABLE_GAME_HEIGHT; y += 2)
	{
		Block(pcScreen, 0, y, TABLE_GAME_WIDTH, 1, gsDarkBlue);
	}
	//Its cloth's bright once it's done.
	bWon = (iStep >= GAME_STEPS - 2) && ((iStep & 1) == 0);
	DrawWeaver(pcScreen, aiAmber[iStep], 1, 2, bWon ? gsWhite : gsAmber, bWon ? gsAmber : gsWhite);
	DrawWeaver(pcScreen, aiCyan[iStep], TABLE_GAME_WIDTH - 2, -2, gsCyan, gsWhite);
}


//////////////////////////////////////////////////////////////////////////
//
// How many times the ball's scored by one of a pinball machine's pictures, and whether it does in that one.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPinballHits(int32 iFrame, bool* pbHit)
{
	static const int32	aiHits[PINBALL_HITS] = {3, 6, 8, 10};		//The steps that it's at something in.
	int32				iStep;
	int32				iHits;
	int32				i;

	*pbHit = false;
	if (iFrame <= PINBALL_LURES)
	{
		return PINBALL_HITS;		//What the last to play left on it.
	}
	iStep = iFrame - 1 - PINBALL_LURES;
	iHits = 0;
	for (i = 0; i < PINBALL_HITS; i++)
	{
		iHits += (iStep >= aiHits[i]) ? 1 : 0;
		*pbHit = *pbHit || (iStep == aiHits[i]);
	}
	return iHits;
}


//////////////////////////////////////////////////////////////////////////
//
// What its reels say, once they've stopped.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPinballScore(int32 iFrame)
{
	bool	bHit;

	return 120 + GetPinballHits(iFrame, &bHit) * 10;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of its lamps is lit: each when the ball's at it, and one after another, iLamp of iLamps, while nobody plays.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPinballLampLit(int32 iFrame, int32 iLamp, int32 iLamps, int32 iStep)
{
	if (iFrame == PINBALL_OFF)
	{
		return false;
	}
	if (iFrame <= PINBALL_LURES)
	{
		return (iFrame - 1) % iLamps == iLamp;
	}
	return iFrame - 1 - PINBALL_LURES == iStep;
}


//////////////////////////////////////////////////////////////////////////
//
// A pinball machine's bed from above, PINBALL_BED_WIDTH by PINBALL_BED_HEIGHT: three lanes under its arch, three bumpers, a target at each
// side, two lamps and the flippers.  The ball goes round all of it in PINBALL_STEPS, and each thing is lit while the ball's at it.
//
//////////////////////////////////////////////////////////////////////////
void DrawPinballBed(CColourPicture* pcBed, int32 iFrame)
{
	static const SInt32Vec2	asBall[PINBALL_STEPS] = {{6, 19}, {8, 16}, {10, 12}, {10, 7}, {8, 3}, {4, 3}, {2, 7}, {4, 8}, {6, 10}, {4, 12}, {2, 12}, {4, 15}, {6, 17}, {9, 19}, {5, 16}, {3, 19}};
	int32					iStep;
	bool					bLeft;		//Whether that flipper's up.
	bool					bRight;

	iStep = (iFrame > PINBALL_LURES) ? iFrame - 1 - PINBALL_LURES : -1;
	Block(pcBed, 0, 0, PINBALL_BED_WIDTH, PINBALL_BED_HEIGHT, gsBaize);
	Block(pcBed, 0, 0, PINBALL_BED_WIDTH, 1, gsRail);
	Block(pcBed, 0, PINBALL_BED_HEIGHT - 1, PINBALL_BED_WIDTH, 1, gsRail);
	Block(pcBed, 2, 1, 2, 2, IsPinballLampLit(iFrame, 0, 3, 5) ? gsLamp : gsDullLamp);
	Block(pcBed, 6, 1, 2, 2, IsPinballLampLit(iFrame, 1, 3, 4) ? gsLamp : gsDullLamp);
	Block(pcBed, 10, 1, 2, 2, IsPinballLampLit(iFrame, 2, 3, 4) ? gsLamp : gsDullLamp);
	Block(pcBed, 2, 5, 2, 2, IsPinballLampLit(iFrame, 0, 3, 6) ? gsBumper : gsDullBumper);
	Block(pcBed, 10, 5, 2, 2, IsPinballLampLit(iFrame, 2, 3, 3) ? gsBumper : gsDullBumper);
	Block(pcBed, 6, 8, 2, 2, IsPinballLampLit(iFrame, 1, 3, 8) ? gsBumper : gsDullBumper);
	Block(pcBed, 0, 12, 2, 2, IsPinballLampLit(iFrame, 0, 2, 10) ? gsLamp : gsDullLamp);
	Block(pcBed, 12, 12, 2, 2, IsPinballLampLit(iFrame, 1, 2, 2) ? gsLamp : gsDullLamp);
	Block(pcBed, 4, 15, 2, 2, IsPinballLampLit(iFrame, 1, 2, 11) ? gsLamp : gsDullLamp);
	Block(pcBed, 8, 15, 2, 2, IsPinballLampLit(iFrame, 0, 2, 1) ? gsLamp : gsDullLamp);
	Line(pcBed, SInt32Vec2(0, 18), SInt32Vec2(2, 21), gsRail);
	Line(pcBed, SInt32Vec2(PINBALL_BED_WIDTH - 1, 18), SInt32Vec2(PINBALL_BED_WIDTH - 3, 21), gsRail);
	bLeft = (iStep == PINBALL_STEPS - 1);
	bRight = (iStep == PINBALL_STEPS - 3);
	Line(pcBed, SInt32Vec2(2, 21), SInt32Vec2(5, bLeft ? 20 : 22), gsRed);
	Line(pcBed, SInt32Vec2(PINBALL_BED_WIDTH - 3, 21), SInt32Vec2(PINBALL_BED_WIDTH - 6, bRight ? 20 : 22), gsRed);
	if (iStep >= 0)
	{
		Block(pcBed, asBall[iStep].x, asBall[iStep].y, 2, 2, gsBall);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of its score reels: a digit, dark on pale, or the lower part of it and the top of the next one as it turns.
//
//////////////////////////////////////////////////////////////////////////
static void DrawReel(CColourPicture* pcGlass, int32 x, int32 iDigit, bool bTurning, ARGB32 sColour)
{
	int32	iPart;
	int32	iTop;		//Of that digit, in the glass's rows.
	int32	iAcross;
	int32	iDown;
	int32	y;

	Block(pcGlass, x, REEL_TOP, DIGIT_WIDTH, REEL_HEIGHT, sColour);
	for (iPart = 0; iPart < (bTurning ? 2 : 1); iPart++)
	{
		iTop = REEL_TOP + 1 + (bTurning ? REEL_HEIGHT * iPart - REEL_TURNED : 0);
		for (iDown = 0; iDown < DIGIT_HEIGHT; iDown++)
		{
			y = iTop + iDown;
			for (iAcross = 0; (iAcross < DIGIT_WIDTH) && (y >= REEL_TOP) && (y < REEL_TOP + REEL_HEIGHT); iAcross++)
			{
				if (((auiDigits[(iDigit + iPart) % 10] >> ((DIGIT_HEIGHT - 1 - iDown) * 3 + (DIGIT_WIDTH - 1 - iAcross))) & 1) != 0)
				{
					Block(pcGlass, x + iAcross, y, 1, 1, gsBlack);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The glass of a pinball machine's back, GAME_WIDTH by GAME_HEIGHT: a row of lamps that go along, three score reels, a disc that's lit
// when the ball scores, and under it a lamp for each time it has.  It's as the city's day has them: reels that a coil turns, and lamps.
//
//////////////////////////////////////////////////////////////////////////
void DrawPinballGlass(CColourPicture* pcGlass, int32 iFrame)
{
	int32	iHits;
	int32	iScore;
	int32	iDigit;
	int32	i;
	bool	bHit;
	bool	bLit;

	iHits = GetPinballHits(iFrame, &bHit);
	iScore = GetPinballScore(iFrame);
	Block(pcGlass, 0, 0, GAME_WIDTH, GAME_HEIGHT, (iFrame == PINBALL_OFF) ? gsDullGlass : gsGlass);
	for (i = 0; i < GAME_WIDTH; i++)
	{
		bLit = (iFrame != PINBALL_OFF) && (((i + iFrame) & 1) == 0);
		Block(pcGlass, i, 0, 1, 1, bLit ? gsAmber : gsDarkAmber);
	}
	Block(pcGlass, 0, REEL_TOP, GAME_WIDTH, REEL_HEIGHT, gsBlack);
	for (i = 0; i < REELS; i++)
	{
		//The tens are on their way to what they'll say while the ball's at something.
		iDigit = (i == 0) ? iScore / 100 % 10 : ((i == 1) ? iScore / 10 % 10 : iScore % 10);
		DrawReel(pcGlass, i * (DIGIT_WIDTH + 1), (bHit && (i == 1)) ? (iDigit + 9) % 10 : iDigit, bHit && (i == 1), (iFrame == PINBALL_OFF) ? gsDullReel : gsReel);
	}
	bLit = bHit || ((iFrame != PINBALL_OFF) && (iFrame <= PINBALL_LURES) && ((iFrame & 1) == 0));
	Block(pcGlass, 4, 9, 4, 4, bLit ? gsBumper : gsDullBumper);
	Block(pcGlass, 3, 10, 6, 2, bLit ? gsBumper : gsDullBumper);
	for (i = 0; i < PINBALL_HITS; i++)
	{
		bLit = (iFrame > PINBALL_LURES) ? (i < iHits) : IsPinballLampLit(iFrame, i, PINBALL_HITS, -1);
		Block(pcGlass, 1 + i * 3, GAME_HEIGHT - 2, 1, 1, bLit ? gsLamp : gsDullLamp);		//The glass is a little higher than its rows, and the last of them is stretched.
	}
}
