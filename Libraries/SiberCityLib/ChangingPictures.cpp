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
#include "BaseLib/IntegerHelper.h"
#include "SupportLib/ColourARGB32.h"
#include "ChangingPictures.h"
#include "WeldSparks.h"
#include "CityTraffic.h"


#define CHANGING_FRAMES_MOST	80
#define CHANGING_FEWEST			12		//Pixels, for it to be a window or a shop and not a speck.
#define GLOW_LEAST				60		//How far a lit pixel's brightest of red, green and blue is from its least.
#define GLOW_BRIGHT				145		//And how bright that is.
#define SIGNAL_DARK				16		//Of a hundred, how bright a railway signal's lamp is that's out.
#define TOP_FAN_RADIUS			11.5f	//An air conditioner's, across the screen.
#define MOSS_UP					2.4f	//How far, in pixels, living moss creeps.
#define MOSS_ALONG				1.3f
#define SCREEN_BRIGHT			130		//A screen's pixel is this bright, and
#define SCREEN_COLOURED			50		//as far as this from grey,
#define SCREEN_COLD				120		//but not only red, as what's round it may be painted.
#define SCREEN_WHITE			150		//What's as bright as this among them is of it as well.
#define SCREEN_OFF_PERCENT		14
#define GAME_GLASS_BLUE			12		//A game cabinet's screen is this much bluer than it's red or green, and
#define GAME_GLASS_DARK			80		//no brighter than this.
#define GAME_GLASS_FEWEST		40		//Pixels of it, for it to be glass and not a speck of paint that's as blue.
#define SCENE_BLOCK				5		//Pixels: how big the lighter and darker parts of a scene are.
#define NEON_DIM_PERCENT		72		//Of a sign's or a tube's own light.
#define NEON_FAINT_PERCENT		50
#define EMBER_BRIGHT			200		//How red what glows is, at the least,
#define EMBER_RED				45		//how much more than it's green, and
#define EMBER_WARM				60		//than it's blue.
#define EMBER_LOW_PERCENT		62		//Of its red in the dullest frame.
#define EMBER_OUT_COLOUR		0x2b2d31	//A ring that's cold.
#define ARC_BLUE				225		//A welder's arc is this blue and
#define ARC_GREEN				170		//green at the least, and
#define ARC_COLD				40		//so much bluer than it's red.
#define ARC_OUT_COLOUR			0x3a4650
#define ARC_BRIGHT_COLOUR		0xf4fcff
#define BOOTH_DOOR_WIDTH		19		//The blocks of a toilet's door in an alley, each about a pixel of its picture.
#define BOOTH_DOOR_HEIGHT		57
#define BOOTH_FLOOR				5		//Of those, how high the floor and
#define BOOTH_BOWL_TOP			18		//the bowl come, and
#define BOOTH_BOWL_WIDTH		4		//how far the bowl goes to either side.
#define BOOTH_LAMP_GREEN		40		//Its lamp is greener than it's red or blue by this.
#define LAMP_OUT_PERCENT		42		//How light a lamp's glass is once it's out, and
#define LAMP_OUT_BLUE			14		//how much bluer than grey.
#define MACHINE_LIT				105		//What's as light as this of a vending machine, or
#define MACHINE_BRIGHT			170		//as bright in one of its colours, and
#define MACHINE_COLOURFUL		40		//not grey is its light, and so is what's
#define MACHINE_WHITE			210		//nearly white,
#define MACHINE_DARK_PERCENT	30		//and how much of it's left once it's sold out.
#define SHOP_DIM_PERCENT		82		//Of a shop's light, when something's on its screens,
#define SHOP_FAINT_PERCENT		45		//and when its tube is going.


static_assert((FAN_TURNS <= CHANGING_FRAMES_MOST) && (MOSS_FRAMES <= CHANGING_FRAMES_MOST) && (SHOP_FRAMES <= CHANGING_FRAMES_MOST) && (NEON_FRAMES <= CHANGING_FRAMES_MOST) && (1 + SCREEN_FRAMES + 1 <= CHANGING_FRAMES_MOST) && (2 + PROGRAMME_SCENES <= CHANGING_FRAMES_MOST) && (SCREEN_SHOWS + 1 <= CHANGING_FRAMES_MOST) &&
	(1 + TL_Red + 1 <= CHANGING_FRAMES_MOST) && (EMBER_OUT + 1 <= CHANGING_FRAMES_MOST) && (WA_Max <= CHANGING_FRAMES_MOST) && (1 + AVG_Max * GAME_FRAMES <= CHANGING_FRAMES_MOST) && (1 + PINBALL_FRAMES <= CHANGING_FRAMES_MOST) && (DRUM_FRAMES <= CHANGING_FRAMES_MOST) && (BD_Max <= CHANGING_FRAMES_MOST), "A changing picture's frames are made in an array of CHANGING_FRAMES_MOST.");
static_assert(PROP_LEVELS * LEVEL_HEIGHT + CELL_HALF_HEIGHT * 2 <= UINT8_MAX, "SChangingPixel holds how far down a prop's picture a pixel is in 8 bits.");


//////////////////////////////////////////////////////////////////////////
//
// The orange of a lit window.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWindowLight(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitRedColour(sColour) >= 120) && (Get8BitRedColour(sColour) - Get8BitBlueColour(sColour) >= 65) && (Get8BitRedColour(sColour) - Get8BitGreenColour(sColour) >= 25);
}


//////////////////////////////////////////////////////////////////////////
//
// The cyan of a shop's, and of the lamp over a door.
//
//////////////////////////////////////////////////////////////////////////
static bool IsShopLight(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitGreenColour(sColour) >= 110) && (Get8BitGreenColour(sColour) - Get8BitRedColour(sColour) >= 35) && (Get8BitBlueColour(sColour) - Get8BitRedColour(sColour) >= 25);
}


//////////////////////////////////////////////////////////////////////////
//
// A window's glass with nothing on behind it, a little lighter where its
// light was.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetDarkGlass(ARGB32 sColour)
{
	int32	iBright;

	iBright = (Get8BitRedColour(sColour) * 3 + Get8BitGreenColour(sColour) * 6 + Get8BitBlueColour(sColour)) / 10;
	return Set32BitColour((uint32)(9 + iBright * 10 / 255), (uint32)(18 + iBright * 20 / 255), (uint32)(25 + iBright * 22 / 255));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Init(CPictureStore* pcStore, CPropTable* pcProps)
{
	mpcStore = pcStore;
	mpcProps = pcProps;
	masPictures.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The store has more pictures as more of the city is seen.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Reach(size uiPicture)
{
	SChangingPicture*	psPicture;

	while (masPictures.NumElements() <= uiPicture)
	{
		psPicture = masPictures.Add();
		psPicture->bLookedAt = false;
		psPicture->eChange = PC_None;
		psPicture->iFrames = 0;
		psPicture->iLate = 0;
		psPicture->asPixels.Init();
		psPicture->asColours.Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->asColours.Kill();
		masPictures.Get(ui)->asPixels.Kill();
	}
	masPictures.Kill();
	mpcProps = NULL;
	mpcStore = NULL;
}


//One picture's for each thread at a time.
struct SChangingMaking
{
	CChangingPictures*	pcPictures;
	CArraySize*			pauiPictures;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChanging(void* pvMaking, size uiFrom, size uiEnd)
{
	SChangingMaking*	psMaking;
	size				ui;

	psMaking = (SChangingMaking*)pvMaking;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psMaking->pcPictures->Get(psMaking->pauiPictures->GetValue(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Looks at many at once, none of them more than once in pauiPictures.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::Make(CArraySize* pauiPictures, CCityThreads* pcThreads)
{
	SChangingMaking	sMaking;

	Reach(mpcStore->NumPictures());
	sMaking.pcPictures = this;
	sMaking.pauiPictures = pauiPictures;
	ShareAmong(pcThreads, MakeChanging, &sMaking, pauiPictures->NumElements(), 8);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if nothing in it changes.
//
//////////////////////////////////////////////////////////////////////////
SChangingPicture* CChangingPictures::Get(size uiPicture)
{
	SChangingPicture*	psPicture;

	Reach(uiPicture);
	psPicture = masPictures.Get(uiPicture);
	if (!psPicture->bLookedAt)
	{
		psPicture->bLookedAt = true;
		if ((mpcStore->HasSlab(uiPicture) && !mpcStore->HasLitSlab(uiPicture)) || mpcStore->IsPart(uiPicture))
		{
			return NULL;	//What changes in a room's near walls is what does in the picture that they're some of: see SAreaPicture's uiWhole.
		}
		if (mpcStore->IsProp(uiPicture))
		{
			LookAtProp(psPicture, mpcStore->GetProp(uiPicture));
		}
		else if ((!mpcStore->IsGround(uiPicture) && !mpcStore->HasYellowLine(uiPicture)) || mpcStore->GetWalls()->HasWall(uiPicture))
		{
			LookAt(psPicture, uiPicture);	//A road's orange is paint.
		}
	}
	return (psPicture->eChange != PC_None) ? psPicture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The second and third frames of a shop's: dimmer than it is lit, wherever its light is.
//
//////////////////////////////////////////////////////////////////////////
static void DimShop(CColourPicture* pcFrame, CColourPicture* pcLit, int32 iPercent)
{
	ARGB32	sColour;
	int32	x;
	int32	y;

	for (y = 0; y < pcLit->GetHeight(); y++)
	{
		for (x = 0; x < pcLit->GetWidth(); x++)
		{
			sColour = pcLit->Get(x, y);
			if (IsShopLight(sColour))
			{
				pcFrame->Set(x, y, ScaleColour(sColour, iPercent, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not its paint, which may be red, or its steel, which is grey.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMachineLight(ARGB32 sColour)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iMost;

	iRed = Get8BitRedColour(sColour);
	iGreen = Get8BitGreenColour(sColour);
	iBlue = Get8BitBlueColour(sColour);
	iMost = Greater(Greater(iRed, iGreen), iBlue);
	return (iMost >= MACHINE_WHITE) || ((iMost - Lesser(Lesser(iRed, iGreen), iBlue) >= MACHINE_COLOURFUL) && ((iMost >= MACHINE_BRIGHT) || ((iRed * 3 + iGreen * 6 + iBlue) / 10 >= MACHINE_LIT)));
}


//////////////////////////////////////////////////////////////////////////
//
// A vending machine with nothing left in it: what was lit is dark.
//
//////////////////////////////////////////////////////////////////////////
static void DimMachine(CColourPicture* pcFrame, CColourPicture* pcLit)
{
	ARGB32	sColour;
	int32	x;
	int32	y;

	for (y = 0; y < pcLit->GetHeight(); y++)
	{
		for (x = 0; x < pcLit->GetWidth(); x++)
		{
			sColour = pcLit->Get(x, y);
			if ((sColour != COLOUR_CLEAR) && IsMachineLight(sColour))
			{
				pcFrame->Set(x, y, ScaleColour(sColour, MACHINE_DARK_PERCENT, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window that's lit, with nobody behind it.
//
//////////////////////////////////////////////////////////////////////////
static void DarkenWindow(CColourPicture* pcFrame, CColourPicture* pcLit)
{
	ARGB32	sColour;
	int32	x;
	int32	y;

	for (y = 0; y < pcLit->GetHeight(); y++)
	{
		for (x = 0; x < pcLit->GetWidth(); x++)
		{
			sColour = pcLit->Get(x, y);
			if (IsWindowLight(sColour))
			{
				pcFrame->Set(x, y, GetDarkGlass(sColour));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each the same as a picture, to be changed.
//
//////////////////////////////////////////////////////////////////////////
static void InitFrames(CColourPicture* pacFrames, int32 iFrames, CColourPicture* pcPicture)
{
	int32	i;

	for (i = 0; i < iFrames; i++)
	{
		pacFrames[i].Init();
		pacFrames[i].Copy(pcPicture);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillFrames(CColourPicture* pacFrames, int32 iFrames)
{
	int32	i;

	for (i = 0; i < iFrames; i++)
	{
		pacFrames[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Some of a building.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::LookAt(SChangingPicture* psPicture, size uiPicture)
{
	CColourPicture	acFrames[CHANGING_FRAMES_MOST];
	CColourPicture*	pcColours;
	int32			iFrames;
	int32			iOrange;
	int32			iCyan;
	int32			x;
	int32			y;

	pcColours = mpcStore->GetColours(uiPicture);
	if (mpcStore->GetWalls()->HasFan(uiPicture))
	{
		psPicture->eChange = PC_Fan;
		iFrames = FAN_TURNS;
		InitFrames(acFrames, iFrames, pcColours);
		mpcStore->GetWalls()->DrawTurnedFans(acFrames, uiPicture);
	}
	else if (!mpcStore->GetWalls()->HasGlass(uiPicture))		//What's lit in one that has is its room's.
	{
		iOrange = 0;
		iCyan = 0;
		for (y = 0; y < pcColours->GetHeight(); y++)
		{
			for (x = 0; x < pcColours->GetWidth(); x++)
			{
				iOrange += IsWindowLight(pcColours->Get(x, y)) ? 1 : 0;
				iCyan += IsShopLight(pcColours->Get(x, y)) ? 1 : 0;
			}
		}
		if ((iOrange < CHANGING_FEWEST) && (iCyan < CHANGING_FEWEST))
		{
			return;
		}
		psPicture->eChange = (iOrange >= iCyan) ? PC_Window : PC_Shop;
		iFrames = (psPicture->eChange == PC_Window) ? WINDOW_FRAMES : SHOP_FRAMES;
		InitFrames(acFrames, iFrames, pcColours);
		if (psPicture->eChange == PC_Window)
		{
			DarkenWindow(&acFrames[1], pcColours);
		}
		else
		{
			DimShop(&acFrames[1], pcColours, SHOP_DIM_PERCENT);
			DimShop(&acFrames[2], pcColours, SHOP_FAINT_PERCENT);
		}
	}
	else
	{
		return;
	}
	AddFrames(psPicture, acFrames, iFrames);
	KillFrames(acFrames, iFrames);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::LookAtProp(SChangingPicture* psPicture, SPropPicture* psProp)
{
	CColourPicture	acFrames[CHANGING_FRAMES_MOST];

	switch (psProp->uiProp)
	{
	case PR_Skylight:		psPicture->eChange = PC_Window;			psPicture->iFrames = WINDOW_FRAMES;			break;
	case PR_AirConditioner:	psPicture->eChange = PC_Fan;			psPicture->iFrames = FAN_TURNS;				break;
	case PR_TrafficLight:	psPicture->eChange = PC_TrafficLight;	psPicture->iFrames = 1 + TL_Red + 1;		break;
	case PR_RailSignal:		psPicture->eChange = PC_RailSignal;		psPicture->iFrames = 3;						break;
	case PR_Antenna:		psPicture->eChange = PC_Beacon;			psPicture->iFrames = 2;						break;
	case PR_MossPicture:	psPicture->eChange = PC_Moss;			psPicture->iFrames = MOSS_FRAMES;			break;
	case PR_WeldingBench:
	case PR_WeldingScreen:	psPicture->eChange = PC_Weld;			psPicture->iFrames = WA_Max;				break;
	case PR_GameCabinet:	psPicture->eChange = PC_Game;			psPicture->iFrames = 1 + AVG_Max * GAME_FRAMES;	break;
	case PR_TableGame:		psPicture->eChange = PC_TableGame;		psPicture->iFrames = 1 + GAME_FRAMES;		break;
	case PR_Pinball:		psPicture->eChange = PC_Pinball;		psPicture->iFrames = 1 + PINBALL_FRAMES;	break;
	case PR_AlleyToilet:	psPicture->eChange = PC_Booth;			psPicture->iFrames = BD_Max;				break;
	case PR_VendingMachine:
	case PR_VendingMachine2:
	case PR_VendingMachine3:	psPicture->eChange = PC_Vending;	psPicture->iFrames = 2;						break;
	case PR_WashingMachine:
	case PR_CoinWashers:
	case PR_CoinDryers:		psPicture->eChange = PC_Drum;			psPicture->iFrames = DRUM_FRAMES;			break;
	default:
		if (IsBigScreen(psProp->uiProp))
		{
			psPicture->eChange = PC_Show;
			psPicture->iFrames = SCREEN_SHOWS + 1;
			psPicture->iLate = (psProp->uiProp - PR_BigScreen) / 2 * SHOW_TICKS / SCREEN_SHOWS;
		}
		else if (GetScreenKind(psProp->uiProp) == SN_Text)
		{
			psPicture->eChange = PC_Screen;
			psPicture->iFrames = 1 + SCREEN_FRAMES + 1;
		}
		else if (GetScreenKind(psProp->uiProp) == SN_Programme)
		{
			psPicture->eChange = PC_Programme;
			psPicture->iFrames = 2 + PROGRAMME_SCENES;
		}
		else if (HasEmbers(psProp->uiProp))
		{
			psPicture->eChange = PC_Ember;
			psPicture->iFrames = EMBER_OUT + 1;
		}
		else if (GetLampReach(psProp->uiProp) > 0)
		{
			psPicture->eChange = PC_Lamp;
			psPicture->iFrames = 2;
		}
		else if (IsNeon(psProp->uiProp))
		{
			psPicture->eChange = PC_Neon;
			psPicture->iFrames = NEON_FRAMES;
			psPicture->bTube = IsNeonTube(psProp->uiProp);
		}
		else
		{
			return;
		}
		break;
	}

	InitFrames(acFrames, psPicture->iFrames, &psProp->cColours);
	switch (psPicture->eChange)
	{
	case PC_Window:			DarkenWindow(&acFrames[1], &psProp->cColours);	break;
	case PC_Neon:			MakeNeon(acFrames);				break;
	case PC_Fan:			TurnTopFan(acFrames, psProp);	break;
	case PC_Screen:			MakeScreen(acFrames);			break;
	case PC_Programme:		MakeProgramme(acFrames);		break;
	case PC_Show:			MakeShow(acFrames, psProp);		break;
	case PC_TrafficLight:	MakeTrafficLight(acFrames);		break;
	case PC_RailSignal:		MakeRailSignal(acFrames);		break;
	case PC_Moss:			MakeMoss(acFrames);				break;
	case PC_Ember:			MakeEmber(acFrames);			break;
	case PC_Weld:			MakeWeld(acFrames);				break;
	case PC_Game:			MakeGames(acFrames);			break;
	case PC_TableGame:		MakeTableGame(acFrames, psProp);	break;
	case PC_Pinball:		MakePinball(acFrames, psProp);	break;
	case PC_Drum:			MakeDrums(acFrames, psProp);	break;
	case PC_Booth:			MakeBooth(acFrames, psProp);	break;
	case PC_Lamp:			MakeLamp(acFrames);				break;
	case PC_Vending:		DimMachine(&acFrames[1], &psProp->cColours);	break;
	default:				MakeBeacon(acFrames);			break;
	}
	AddFrames(psPicture, acFrames, psPicture->iFrames);
	KillFrames(acFrames, psPicture->iFrames);
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels that aren't the same in every frame.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::AddFrames(SChangingPicture* psPicture, CColourPicture* pacFrames, int32 iFrames)
{
	SChangingPixel	sPixel;
	ARGB32			sColour;
	size			ui;
	bool			bChanges;
	int32			i;
	int32			x;
	int32			y;

	psPicture->iFrames = iFrames;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			bChanges = false;
			for (i = 1; (pacFrames[0].Get(x, y) != COLOUR_CLEAR) && (i < iFrames); i++)
			{
				bChanges = bChanges || (pacFrames[i].Get(x, y) != pacFrames[0].Get(x, y));
			}
			if (bChanges)
			{
				sPixel.uiX = (uint8)x;
				sPixel.uiY = (uint8)y;
				psPicture->asPixels.Add(&sPixel);
			}
		}
	}
	for (i = 0; i < iFrames; i++)
	{
		for (ui = 0; ui < psPicture->asPixels.NumElements(); ui++)
		{
			sColour = pacFrames[i].Get(psPicture->asPixels.Get(ui)->uiX, psPicture->asPixels.Get(ui)->uiY);
			psPicture->asColours.Add(&sColour);
		}
	}
	if (psPicture->asPixels.IsEmpty())
	{
		psPicture->eChange = PC_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The second frame is out: its letters are dark, and its board isn't lit
// by them.  Each after it has one more part of its letters on, from the
// left, or from the top of a sign that hangs upright.  In the last two all
// of it's darker.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeNeon(CColourPicture* pacFrames)
{
	ARGB32		sColour;
	CInt32Rect	cLetters;
	int32		iLetters;	//Brighter than this: the upper third of how bright it gets.
	int32		iLong;
	int32		iPart;
	int32		i;
	int32		x;
	int32		y;
	bool		bUpright;

	iLetters = 0;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			iLetters = Greater(iLetters, GetBrightest(pacFrames[0].Get(x, y)));
		}
	}
	iLetters = iLetters * 7 / 10;
	cLetters.Init(pacFrames[0].GetWidth(), pacFrames[0].GetHeight(), 0, 0);
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			if (GetBrightest(pacFrames[0].Get(x, y)) > iLetters)
			{
				cLetters.GrowToContain(x, y);
			}
		}
	}
	bUpright = cLetters.GetHeight() > cLetters.GetWidth();
	iLong = Greater(cLetters.GetWidth(), Greater(cLetters.GetHeight(), 1));

	for (i = 1; i <= NEON_LETTERS; i++)
	{
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				sColour = pacFrames[0].Get(x, y);
				if (sColour == COLOUR_CLEAR)
				{
					continue;
				}
				if (GetBrightest(sColour) > iLetters)
				{
					iPart = (bUpright ? y - cLetters.GetTop() : x - cLetters.GetLeft()) * NEON_LETTERS / iLong;
					pacFrames[i].Set(x, y, (iPart < i - 1) ? sColour : ScaleColour(sColour, 38, 100));
				}
				else if (GetSpread(sColour) > 25)
				{
					pacFrames[i].Set(x, y, ScaleColour(sColour, 60 + 10 * (i - 1), 100));
				}
			}
		}
	}

	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			sColour = pacFrames[0].Get(x, y);
			if ((sColour != COLOUR_CLEAR) && ((GetBrightest(sColour) > iLetters) || (GetSpread(sColour) > 25)))
			{
				pacFrames[NEON_DIM].Set(x, y, ScaleColour(sColour, NEON_DIM_PERCENT, 100));
				pacFrames[NEON_FAINT].Set(x, y, ScaleColour(sColour, NEON_FAINT_PERCENT, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which pixels of a picture of something with a screen are of that, and of anything else on it that's lit in colours: 1 for each
// that is, a row after another.  Something that's seen from behind has none.
//
//////////////////////////////////////////////////////////////////////////
void FindScreen(CArrayTemplate<uint8>* pauiOn, CColourPicture* pcColours)
{
	CInt32Rect	cBox;
	ARGB32		sColour;
	bool		bCold;
	int32		x;
	int32		y;

	pauiOn->ReInit();
	pauiOn->AddNum((size)pcColours->GetWidth() * pcColours->GetHeight());
	pauiOn->Zero();
	cBox.Init(pcColours->GetWidth(), pcColours->GetHeight(), 0, 0);
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			sColour = pcColours->Get(x, y);
			if (IsLitColour(sColour, SCREEN_BRIGHT, SCREEN_COLOURED) && (Greater(Get8BitGreenColour(sColour), Get8BitBlueColour(sColour)) >= SCREEN_COLD))
			{
				*pauiOn->Get((size)y * pcColours->GetWidth() + x) = 1;
				cBox.GrowToContain(x, y);
			}
		}
	}
	for (y = cBox.GetTop(); y < cBox.GetBottom(); y++)
	{
		for (x = cBox.GetLeft(); x < cBox.GetRight(); x++)
		{
			sColour = pcColours->Get(x, y);
			bCold = (sColour != COLOUR_CLEAR) && (Greater(Get8BitGreenColour(sColour), Get8BitBlueColour(sColour)) >= SCREEN_COLD);
			if (bCold && (GetBrightest(sColour) >= SCREEN_WHITE))
			{
				*pauiOn->Get((size)y * pcColours->GetWidth() + x) = 1;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Dark glass.
//
//////////////////////////////////////////////////////////////////////////
static void SwitchScreenOff(CColourPicture* pcDest, CColourPicture* pcOn)
{
	CArrayTemplate<uint8>	auiOn;
	int32					x;
	int32					y;

	auiOn.Init();
	FindScreen(&auiOn, pcOn);
	for (y = 0; y < pcOn->GetHeight(); y++)
	{
		for (x = 0; x < pcOn->GetWidth(); x++)
		{
			if (*auiOn.Get((size)y * pcOn->GetWidth() + x) != 0)
			{
				pcDest->Set(x, y, ScaleColour(pcOn->Get(x, y), SCREEN_OFF_PERCENT, 100));
			}
		}
	}
	auiOn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Rows of the lit screen with some of each dark, a row higher in each
// frame.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeScreen(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	int32	iRow;
	int32	i;
	int32	x;
	int32	y;

	for (i = 1; i <= SCREEN_FRAMES; i++)
	{
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				sColour = pacFrames[0].Get(x, y);
				iRow = y + i;
				if (IsLitColour(sColour, GLOW_BRIGHT, GLOW_LEAST) && (Get8BitGreenColour(sColour) > Get8BitRedColour(sColour) + GLOW_LEAST) && ((iRow & 1) == 0) && ((x + (iRow / 2 % 2) * 4) % 9 < 6))
				{
					pacFrames[i].Set(x, y, ScaleColour(sColour, 32, 100));
				}
			}
		}
	}
	SwitchScreenOff(&pacFrames[1 + SCREEN_FRAMES], &pacFrames[0]);
}


//////////////////////////////////////////////////////////////////////////
//
// Off, and then scenes.  Each is the painted picture in its own colours, with some parts of it lighter and some darker, so that it's
// a different picture at the size a screen is.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeProgramme(CColourPicture* pacFrames)
{
	static const int32		aaiPercents[PROGRAMME_SCENES][3] = {{100, 100, 100}, {58, 62, 92}, {135, 108, 74}, {74, 78, 80}, {135, 130, 125}, {66, 96, 62}};
	CArrayTemplate<uint8>	auiOn;
	ARGB32					sColour;
	int32					iPart;
	int32					i;
	int32					x;
	int32					y;

	SwitchScreenOff(&pacFrames[1], &pacFrames[0]);
	auiOn.Init();
	FindScreen(&auiOn, &pacFrames[0]);
	for (i = 0; i < PROGRAMME_SCENES; i++)
	{
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				if (*auiOn.Get((size)y * pacFrames[0].GetWidth() + x) == 0)
				{
					continue;
				}
				sColour = pacFrames[0].Get(x, y);
				iPart = 60 + (int32)(((uint32)(x / SCENE_BLOCK * 7 + y / SCENE_BLOCK * 31 + i * 101) * 2654435761u >> 16) % 70);
				sColour = Set32BitColour((uint32)Lesser(255, Get8BitRedColour(sColour) * aaiPercents[i][0] * iPart / 9400), (uint32)Lesser(255, Get8BitGreenColour(sColour) * aaiPercents[i][1] * iPart / 9400), (uint32)Lesser(255, Get8BitBlueColour(sColour) * aaiPercents[i][2] * iPart / 9400));
				pacFrames[2 + i].Set(x, y, sColour);
			}
		}
	}
	auiOn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The other pictures of the same half of a screen, and bars of them all but
// dark.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeShow(CColourPicture* pacFrames, SPropPicture* psProp)
{
	CPropPictures*	pcProps;
	SPropPicture*	psOther;
	int32			iShow;
	int32			i;
	int32			x;
	int32			y;

	pcProps = mpcStore->GetPropPictures();
	iShow = psProp->uiProp - PR_BigScreen;
	for (i = 1; i < SCREEN_SHOWS; i++)
	{
		psOther = pcProps->Get(pcProps->Find((uint16)(PR_BigScreen + (iShow + i * 2) % (SCREEN_SHOWS * 2)), psProp->uiTurn));
		for (y = 0; y < pacFrames[i].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[i].GetWidth(); x++)
			{
				if ((pacFrames[0].Get(x, y) != COLOUR_CLEAR) && (psOther->cColours.Get(x, y) != COLOUR_CLEAR))
				{
					pacFrames[i].Set(x, y, psOther->cColours.Get(x, y));
				}
			}
		}
	}
	for (y = 0; y < pacFrames[SCREEN_SHOWS].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[SCREEN_SHOWS].GetWidth(); x++)
		{
			if ((pacFrames[0].Get(x, y) != COLOUR_CLEAR) && (GetBrightest(pacFrames[0].Get(x, y)) > 95))
			{
				pacFrames[SCREEN_SHOWS].Set(x, y, ScaleColour(pacFrames[0].Get(x, y), ((y / 5) & 1) ? 30 : 55, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dark blue of a game cabinet's screen that's off, which nothing else on one is.
//
//////////////////////////////////////////////////////////////////////////
bool IsGameGlass(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitBlueColour(sColour) <= GAME_GLASS_DARK) && (Get8BitBlueColour(sColour) >= Get8BitRedColour(sColour) + GAME_GLASS_BLUE) && (Get8BitBlueColour(sColour) >= Get8BitGreenColour(sColour) + GAME_GLASS_BLUE);
}


//////////////////////////////////////////////////////////////////////////
//
// The dark green of a pinball machine's bed before anything's drawn on it, which nothing else on one is.
//
//////////////////////////////////////////////////////////////////////////
bool IsPinballBed(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitGreenColour(sColour) <= GAME_GLASS_DARK) && (Get8BitGreenColour(sColour) >= Get8BitRedColour(sColour) + GAME_GLASS_BLUE) && (Get8BitGreenColour(sColour) >= Get8BitBlueColour(sColour) + GAME_GLASS_BLUE);
}


//////////////////////////////////////////////////////////////////////////
//
// The glass of a machine that's seen from the front.  It's along a wall, so each column of it's half a pixel higher or lower than the
// one before.  Returns false for one that's seen from behind.
//
//////////////////////////////////////////////////////////////////////////
static bool FindGlass(SGameGlass* psGlass, CColourPicture* pcPicture)
{
	int32	iPixels;
	int32	iLeft;		//The lowest row of glass in the first column, and
	int32	iRight;		//in the last.
	int32	x;
	int32	y;

	psGlass->cGlass.Init(pcPicture->GetWidth(), pcPicture->GetHeight(), 0, 0);
	iPixels = 0;
	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			if (IsGameGlass(pcPicture->Get(x, y)))
			{
				psGlass->cGlass.GrowToContain(x, y);
				iPixels++;
			}
		}
	}
	if (iPixels < GAME_GLASS_FEWEST)
	{
		return false;
	}
	iLeft = 0;
	iRight = 0;
	for (y = psGlass->cGlass.GetTop(); y < psGlass->cGlass.GetBottom(); y++)
	{
		iLeft += IsGameGlass(pcPicture->Get(psGlass->cGlass.GetLeft(), y)) ? y - psGlass->cGlass.GetTop() : 0;
		iRight += IsGameGlass(pcPicture->Get(psGlass->cGlass.GetRight() - 1, y)) ? y - psGlass->cGlass.GetTop() : 0;
	}
	psGlass->iSlope = (iRight > iLeft) ? 1 : -1;
	psGlass->iTop = INT32_MAX;
	for (y = psGlass->cGlass.GetTop(); y < psGlass->cGlass.GetBottom(); y++)
	{
		for (x = psGlass->cGlass.GetLeft(); x < psGlass->cGlass.GetRight(); x++)
		{
			psGlass->iTop = IsGameGlass(pcPicture->Get(x, y)) ? Lesser(psGlass->iTop, y * 2 - psGlass->iSlope * (x - psGlass->cGlass.GetLeft())) : psGlass->iTop;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's on a machine's screen, GAME_WIDTH by GAME_HEIGHT, on the glass of one frame of it.
//
//////////////////////////////////////////////////////////////////////////
static void PutOnGlass(CColourPicture* pcFrame, CColourPicture* pcPlain, SGameGlass* psGlass, CColourPicture* pcScreen)
{
	int32	iAcross;
	int32	iDown;
	int32	x;
	int32	y;

	for (y = psGlass->cGlass.GetTop(); y < psGlass->cGlass.GetBottom(); y++)
	{
		for (x = psGlass->cGlass.GetLeft(); x < psGlass->cGlass.GetRight(); x++)
		{
			if (IsGameGlass(pcPlain->Get(x, y)))
			{
				iAcross = Lesser(x - psGlass->cGlass.GetLeft(), GAME_WIDTH - 1);
				iDown = Lesser((y * 2 - psGlass->iSlope * (x - psGlass->cGlass.GetLeft()) - psGlass->iTop) / 2, GAME_HEIGHT - 1);
				pcFrame->Set(x, y, pcScreen->Get(iAcross, iDown));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the games, on the glass of a cabinet that's seen from the front.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeGames(CColourPicture* pacFrames)
{
	CColourPicture	cScreen;
	SGameGlass		sGlass;
	int32			iFrame;

	if (!FindGlass(&sGlass, &pacFrames[0]))
	{
		return;
	}
	cScreen.Init(GAME_WIDTH, GAME_HEIGHT);
	for (iFrame = 0; iFrame < AVG_Max * GAME_FRAMES; iFrame++)
	{
		DrawGame(&cScreen, iFrame / GAME_FRAMES, iFrame % GAME_FRAMES);
		PutOnGlass(&pacFrames[1 + iFrame], &pacFrames[0], &sGlass, &cScreen);
	}
	cScreen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a prop's flat part is in its picture, from where that's own corner is measured from: its corner, and the two sides from there.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::FindFlat(SFloat32Vec2* psCorner, SFloat32Vec2* psAcross, SFloat32Vec2* psAlong, SPropPicture* psProp, const SFlatPart* psPart)
{
	const SPropShape*	psShape;
	SFloat32Vec3		asFine[3];		//Its corner, and the two that are across and along from it.
	SFloat32Vec2		asScreen[3];
	int32				i;

	psShape = mpcProps->Get(psProp->uiProp);
	asFine[0] = psPart->sCorner;
	asFine[1].Init(psPart->sCorner.x + psPart->sAcross.x, psPart->sCorner.y + psPart->sAcross.y, psPart->sCorner.z + psPart->sAcross.z);
	asFine[2].Init(psPart->sCorner.x + psPart->sAlong.x, psPart->sCorner.y + psPart->sAlong.y, psPart->sCorner.z + psPart->sAlong.z);
	for (i = 0; i < 3; i++)
	{
		asFine[i] = GetTurnedPlace(asFine[i], psShape, psProp->uiTurn);
		asScreen[i].Init((asFine[i].x - asFine[i].y) * CELL_HALF_WIDTH / PATTERN_SIZE, (asFine[i].x + asFine[i].y) * CELL_HALF_HEIGHT / PATTERN_SIZE - asFine[i].z * FINE_HEIGHT);
	}
	*psCorner = asScreen[0];
	psAcross->Init(asScreen[1].x - asScreen[0].x, asScreen[1].y - asScreen[0].y);
	psAlong->Init(asScreen[2].x - asScreen[0].x, asScreen[2].y - asScreen[0].y);
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn on a prop's flat part, on one frame of it: each pixel of the part, which is plain, is the block of pcDrawn that it's
// over.  If IsPlain is NULL it's each that's over a block that isn't clear.  The part's as the model has it, so this finds where that is in
// the picture of the prop as it's turned.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::PutOnFlat(CColourPicture* pcFrame, CColourPicture* pcPlain, SPropPicture* psProp, const SFlatPart* psPart, IsPlainColour IsPlain, CColourPicture* pcDrawn)
{
	SFloat32Vec2		sCorner;
	SFloat32Vec2		sAcross;
	SFloat32Vec2		sAlong;
	SFloat32Vec2		sFrom;			//Its corner to the middle of a pixel.
	float32				fBoth;
	int32				iAcross;
	int32				iAlong;
	int32				x;
	int32				y;

	FindFlat(&sCorner, &sAcross, &sAlong, psProp, psPart);
	fBoth = sAcross.x * sAlong.y - sAlong.x * sAcross.y;
	for (y = 0; y < pcPlain->GetHeight(); y++)
	{
		for (x = 0; x < pcPlain->GetWidth(); x++)
		{
			if ((IsPlain == NULL) ? (pcPlain->Get(x, y) == COLOUR_CLEAR) : !IsPlain(pcPlain->Get(x, y)))
			{
				continue;
			}
			sFrom.Init((float32)(x + psProp->sCorner.x) + 0.5f - sCorner.x, (float32)(y + psProp->sCorner.y) + 0.5f - sCorner.y);
			iAcross = (int32)floorf((sFrom.x * sAlong.y - sAlong.x * sFrom.y) / fBoth * (float32)pcDrawn->GetWidth());
			iAlong = (int32)floorf((sAcross.x * sFrom.y - sFrom.x * sAcross.y) / fBoth * (float32)pcDrawn->GetHeight());
			if ((IsPlain == NULL) && ((iAcross < 0) || (iAlong < 0) || (iAcross >= pcDrawn->GetWidth()) || (iAlong >= pcDrawn->GetHeight()) || (pcDrawn->Get(iAcross, iAlong) == COLOUR_CLEAR)))
			{
				continue;
			}
			pcFrame->Set(x, y, pcDrawn->Get(Greater(0, Lesser(iAcross, pcDrawn->GetWidth() - 1)), Greater(0, Lesser(iAlong, pcDrawn->GetHeight() - 1))));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The table's game on its screen, which is its top, whichever way round it is.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeTableGame(CColourPicture* pacFrames, SPropPicture* psProp)
{
	static const SFlatPart	sScreen = {SFloat32Vec3(1.0f, 0.8f, 2.74f), SFloat32Vec3(2.6f, 0.0f, 0.0f), SFloat32Vec3(0.0f, 2.2f, 0.0f)};
	CColourPicture			cScreen;
	int32					iFrame;

	cScreen.Init(TABLE_GAME_WIDTH, TABLE_GAME_HEIGHT);
	for (iFrame = 0; iFrame < GAME_FRAMES; iFrame++)
	{
		DrawTableGame(&cScreen, iFrame);
		PutOnFlat(&pacFrames[1 + iFrame], &pacFrames[0], psProp, &sScreen, IsGameGlass, &cScreen);
	}
	cScreen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pinball machine's bed, which slopes up to its back, and the glass of its back where that's seen.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakePinball(CColourPicture* pacFrames, SPropPicture* psProp)
{
	static const SFlatPart	sBed = {SFloat32Vec3(0.2f, 1.4f, 4.3f), SFloat32Vec3(2.8f, 0.0f, 0.0f), SFloat32Vec3(0.0f, 5.0f, -0.46f)};
	CColourPicture			cBed;
	CColourPicture			cScreen;
	SGameGlass				sGlass;
	int32					iFrame;
	bool					bGlass;

	bGlass = FindGlass(&sGlass, &pacFrames[0]);
	cBed.Init(PINBALL_BED_WIDTH, PINBALL_BED_HEIGHT);
	cScreen.Init(GAME_WIDTH, GAME_HEIGHT);
	for (iFrame = 0; iFrame < PINBALL_FRAMES; iFrame++)
	{
		DrawPinballBed(&cBed, iFrame);
		PutOnFlat(&pacFrames[1 + iFrame], &pacFrames[0], psProp, &sBed, IsPinballBed, &cBed);
		if (bGlass)
		{
			DrawPinballGlass(&cScreen, iFrame);
			PutOnGlass(&pacFrames[1 + iFrame], &pacFrames[0], &sGlass, &cScreen);
		}
	}
	cScreen.Kill();
	cBed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All but what's at its edge a pixel to one side.
//
//////////////////////////////////////////////////////////////////////////
static void Shake(CColourPicture* pcFrame, CColourPicture* pcPlain)
{
	int32	x;
	int32	y;

	for (y = 0; y < pcPlain->GetHeight(); y++)
	{
		for (x = 1; x < pcPlain->GetWidth() - 1; x++)
		{
			if ((pcPlain->Get(x - 1, y) != COLOUR_CLEAR) && (pcPlain->Get(x, y) != COLOUR_CLEAR) && (pcPlain->Get(x + 1, y) != COLOUR_CLEAR))
			{
				pcFrame->Set(x, y, pcPlain->Get(x - 1, y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What goes round in those of its drums that have something in them.  They aren't seen from behind, where it only shakes.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeDrums(CColourPicture* pacFrames, SPropPicture* psProp)
{
	const SDrumKind*	psKind;
	SFlatPart			sGlass;
	CColourPicture		cDrum;
	int32				iDrum;
	int32				iGoing;
	int32				iTurn;
	bool				bGoes;

	psKind = GetDrumKind(psProp->uiProp);
	sGlass.sAcross.Init(psKind->fRadius * 2.0f, 0.0f, 0.0f);
	sGlass.sAlong.Init(0.0f, 0.0f, -psKind->fRadius * 2.0f);
	cDrum.Init(DRUM_SIZE, DRUM_SIZE);
	for (iGoing = 0; iGoing < (1 << DRUMS_MOST); iGoing++)
	{
		for (iTurn = 0; iTurn < ((iGoing == 0) ? 1 : DRUM_TURNS); iTurn++)
		{
			if ((psProp->uiTurn != CS_North) && (psProp->uiTurn != CS_West))
			{
				if ((iGoing != 0) && ((iTurn & 1) != 0))
				{
					Shake(&pacFrames[GetDrumFrame(iGoing, iTurn)], &pacFrames[0]);
				}
				continue;
			}
			for (iDrum = 0; iDrum < psKind->iDrums; iDrum++)
			{
				bGoes = (iGoing & (1 << iDrum)) != 0;
				sGlass.sCorner.Init(psKind->afAlong[iDrum] - psKind->fRadius, psKind->fFront, psKind->fHigh + psKind->fRadius);
				DrawDrum(&cDrum, psKind->bWater, bGoes ? (iTurn + iDrum * 2) % DRUM_TURNS : DRUM_STILL);
				PutOnFlat(&pacFrames[GetDrumFrame(iGoing, iTurn)], &pacFrames[0], psProp, &sGlass, NULL, &cDrum);
			}
		}
	}
	cDrum.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its door's two leaves slide apart behind the wall to either side, and it's dark inside but for the bowl.  The lamp by the door is red while
// there's somebody in there.  Its door's only seen on two of its turns.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeBooth(CColourPicture* pacFrames, SPropPicture* psProp)
{
	static const SFlatPart	sDoor = {SFloat32Vec3(2.1f, 6.0f, 10.3f), SFloat32Vec3(3.8f, 0.0f, 0.0f), SFloat32Vec3(0.0f, 0.0f, -9.5f)};
	CColourPicture			cShut;
	CColourPicture			cDoor;
	SFloat32Vec2			sCorner;
	SFloat32Vec2			sAcross;
	SFloat32Vec2			sAlong;
	ARGB32					sColour;
	int32					iApart;
	int32					iFrame;
	int32					iFrom;
	int32					x;
	int32					y;

	if ((psProp->uiTurn != CS_North) && (psProp->uiTurn != CS_West))
	{
		return;
	}
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			sColour = pacFrames[0].Get(x, y);
			if ((sColour != COLOUR_CLEAR) && (Get8BitGreenColour(sColour) > Get8BitRedColour(sColour) + BOOTH_LAMP_GREEN) && (Get8BitGreenColour(sColour) > Get8BitBlueColour(sColour) + BOOTH_LAMP_GREEN))
			{
				pacFrames[BD_Engaged].Set(x, y, Set32BitColour(Get8BitGreenColour(sColour), (uint8)(Get8BitRedColour(sColour) / 2), (uint8)(Get8BitBlueColour(sColour) / 2)));
			}
		}
	}

	FindFlat(&sCorner, &sAcross, &sAlong, psProp, &sDoor);
	cShut.Init(BOOTH_DOOR_WIDTH, BOOTH_DOOR_HEIGHT);
	cDoor.Init(BOOTH_DOOR_WIDTH, BOOTH_DOOR_HEIGHT);
	for (y = 0; y < BOOTH_DOOR_HEIGHT; y++)
	{
		for (x = 0; x < BOOTH_DOOR_WIDTH; x++)
		{
			cShut.Set(x, y, pacFrames[0].Get((int32)floorf(sCorner.x + (sAcross.x * ((float32)x + 0.5f)) / BOOTH_DOOR_WIDTH + (sAlong.x * ((float32)y + 0.5f)) / BOOTH_DOOR_HEIGHT) - psProp->sCorner.x,
				(int32)floorf(sCorner.y + (sAcross.y * ((float32)x + 0.5f)) / BOOTH_DOOR_WIDTH + (sAlong.y * ((float32)y + 0.5f)) / BOOTH_DOOR_HEIGHT) - psProp->sCorner.y));
		}
	}
	for (iFrame = BD_Half; iFrame <= BD_Open; iFrame++)
	{
		iApart = (iFrame == BD_Half) ? BOOTH_DOOR_WIDTH / 4 : BOOTH_DOOR_WIDTH / 2 - 1;
		for (y = 0; y < BOOTH_DOOR_HEIGHT; y++)
		{
			for (x = 0; x < BOOTH_DOOR_WIDTH; x++)
			{
				iFrom = (x < BOOTH_DOOR_WIDTH / 2) ? x + iApart : x - iApart;
				if ((iFrom < BOOTH_DOOR_WIDTH / 2) == (x < BOOTH_DOOR_WIDTH / 2))
				{
					sColour = cShut.Get(iFrom, y);
				}
				else
				{
					sColour = GetColour((y > BOOTH_DOOR_HEIGHT - BOOTH_FLOOR) ? 0x2c3436 : 0x12181b);
					if ((abs(x - BOOTH_DOOR_WIDTH / 2) < BOOTH_BOWL_WIDTH) && (y > BOOTH_DOOR_HEIGHT - BOOTH_BOWL_TOP) && (y <= BOOTH_DOOR_HEIGHT - BOOTH_FLOOR))
					{
						sColour = GetColour((y == BOOTH_DOOR_HEIGHT - BOOTH_BOWL_TOP + 1) ? 0x8e9a92 : 0x5a6662);
					}
				}
				cDoor.Set(x, y, sColour);
			}
		}
		PutOnFlat(&pacFrames[iFrame], &pacFrames[0], psProp, &sDoor, NULL, &cDoor);
	}
	cDoor.Kill();
	cShut.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeBeacon(CColourPicture* pacFrames)
{
	int32	x;
	int32	y;

	for (y = 0; y < pacFrames[1].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[1].GetWidth(); x++)
		{
			if (IsLitColour(pacFrames[1].Get(x, y), GLOW_BRIGHT, GLOW_LEAST))
			{
				pacFrames[1].Set(x, y, ScaleColour(pacFrames[1].Get(x, y), 30, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its glass is dull and a little blue by day.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeLamp(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	int32	iGrey;
	int32	x;
	int32	y;

	for (y = 0; y < pacFrames[1].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[1].GetWidth(); x++)
		{
			sColour = pacFrames[1].Get(x, y);
			if (IsLampLight(sColour))
			{
				iGrey = GetLightness(sColour) / 3 * LAMP_OUT_PERCENT / 100;
				pacFrames[1].Set(x, y, Set32BitColour((uint8)iGrey, (uint8)(iGrey + LAMP_OUT_BLUE / 2), (uint8)(iGrey + LAMP_OUT_BLUE)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both its lamps are lit as it's painted, in front and in the small holes at its back.  Only one of them is at a time.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeRailSignal(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	bool	bRed;
	int32	x;
	int32	y;

	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			sColour = pacFrames[0].Get(x, y);
			if (IsLitColour(sColour, GLOW_BRIGHT, GLOW_LEAST))
			{
				bRed = Get8BitRedColour(sColour) > Get8BitGreenColour(sColour);
				pacFrames[bRed ? 1 : 2].Set(x, y, ScaleColour(sColour, SIGNAL_DARK, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its upper lamp is red's and its lower one green's, and both are amber's.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeTrafficLight(CColourPicture* pacFrames)
{
	ARGB32	sLamp;
	bool	bUpper;
	bool	bOn;
	int32	iFirst;
	int32	iLast;
	int32	i;
	int32	x;
	int32	y;

	iFirst = pacFrames[0].GetHeight();
	iLast = 0;
	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			if (IsWindowLight(pacFrames[0].Get(x, y)))
			{
				iFirst = Lesser(iFirst, y);
				iLast = y;
			}
		}
	}
	for (i = 0; i <= TL_Red; i++)
	{
		sLamp = (i == TL_Red) ? GetColour(0xee4634) : ((i == TL_Amber) ? GetColour(0xf7b24a) : GetColour(0x68ecac));
		for (y = iFirst; y <= iLast; y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				if (IsWindowLight(pacFrames[0].Get(x, y)))
				{
					bUpper = 2 * y <= iFirst + iLast;
					bOn = (i == TL_Amber) || (bUpper == (i == TL_Red));
					pacFrames[1 + i].Set(x, y, bOn ? sLamp : GetColour(0x1e2022));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The greens of a picture of living moss, and not its frame, its back or
// the light over it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsMoss(ARGB32 sColour)
{
	return (sColour != COLOUR_CLEAR) && (Get8BitGreenColour(sColour) >= 40) && (Get8BitGreenColour(sColour) >= Get8BitRedColour(sColour)) && (Get8BitBlueColour(sColour) < 170) && (GetSpread(sColour) > 25);
}


//////////////////////////////////////////////////////////////////////////
//
// The rings that are on, the fire under a pot, a boiler's mouth and the light on a barrel, if it's painted as lit.
//
//////////////////////////////////////////////////////////////////////////
bool HasEmbers(uint16 uiProp)
{
	return (uiProp == PR_Cooker) || (uiProp == PR_Kitchenette) || (uiProp == PR_StockPots) || (uiProp == PR_Boiler) || (uiProp == PR_HotPlate) || (uiProp == PR_BarrelTable);
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever glows is redder as it's duller, and black when it's out.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeEmber(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iPercent;
	int32	i;
	int32	x;
	int32	y;

	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			sColour = pacFrames[0].Get(x, y);
			iRed = Get8BitRedColour(sColour);
			iGreen = Get8BitGreenColour(sColour);
			iBlue = Get8BitBlueColour(sColour);
			if ((sColour == COLOUR_CLEAR) || (iRed < EMBER_BRIGHT) || (iRed < iGreen + EMBER_RED) || (iRed < iBlue + EMBER_WARM))
			{
				continue;
			}
			for (i = 1; i < EMBER_FRAMES; i++)
			{
				iPercent = 100 - (100 - EMBER_LOW_PERCENT) * i / (EMBER_FRAMES - 1);
				pacFrames[i].Set(x, y, Set32BitColour((uint32)(iRed * iPercent / 100), (uint32)(iGreen * iPercent * iPercent / 10000), (uint32)(iBlue * iPercent * iPercent / 10000)));
			}
			pacFrames[EMBER_OUT].Set(x, y, GetColour(EMBER_OUT_COLOUR));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arc on a bench, or what's seen of one through a screen's glass: the only blue on them that's so bright.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeWeld(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	int32	x;
	int32	y;

	for (y = 0; y < pacFrames[0].GetHeight(); y++)
	{
		for (x = 0; x < pacFrames[0].GetWidth(); x++)
		{
			sColour = pacFrames[0].Get(x, y);
			if ((sColour != COLOUR_CLEAR) && (Get8BitBlueColour(sColour) >= ARC_BLUE) && (Get8BitGreenColour(sColour) >= ARC_GREEN) && (Get8BitBlueColour(sColour) >= Get8BitRedColour(sColour) + ARC_COLD))
			{
				pacFrames[WA_Out].Set(x, y, GetColour(ARC_OUT_COLOUR));
				pacFrames[WA_Bright].Set(x, y, GetColour(ARC_BRIGHT_COLOUR));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each pixel is what's a little way from it in the first frame, and which
// way that is goes round once.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::MakeMoss(CColourPicture* pacFrames)
{
	ARGB32	sColour;
	float	fRound;
	float	fUp;
	float	fAlong;
	int32	iAcross;
	int32	iDown;
	int32	i;
	int32	x;
	int32	y;

	for (i = 1; i < MOSS_FRAMES; i++)
	{
		fRound = (float)i * ONCE_ROUND / (float)MOSS_FRAMES;
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				if (!IsMoss(pacFrames[0].Get(x, y)))
				{
					continue;
				}
				fUp = (float)x * 0.45f;
				fAlong = (float)y * 0.6f;
				iAcross = x + (int32)floorf(0.5f + MOSS_ALONG * (sinf(fRound + fAlong) - sinf(fAlong)));
				iDown = y + (int32)floorf(0.5f + MOSS_UP * (sinf(fRound + fUp) - sinf(fUp)));
				sColour = pacFrames[0].Get(iAcross, iDown);
				if (IsMoss(sColour))
				{
					pacFrames[i].Set(x, y, sColour);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An air conditioner's fan lies flat in the middle of its top, half as
// deep on the screen as it's wide.
//
//////////////////////////////////////////////////////////////////////////
void CChangingPictures::TurnTopFan(CColourPicture* pacFrames, SPropPicture* psProp)
{
	SInt32Vec2			sMiddle;
	ARGB32				sColour;
	float				fCos;
	float				fSin;
	float				fX;
	float				fY;
	int32				i;
	int32				x;
	int32				y;

	sMiddle = GetPlaceOn(psProp, GetTop(mpcProps->Get(psProp->uiProp), psProp->uiTurn));
	for (i = 1; i < FAN_TURNS; i++)
	{
		fCos = cosf((float)i * ONCE_ROUND / (float)FAN_TURNS);
		fSin = sinf((float)i * ONCE_ROUND / (float)FAN_TURNS);
		for (y = 0; y < pacFrames[0].GetHeight(); y++)
		{
			for (x = 0; x < pacFrames[0].GetWidth(); x++)
			{
				fX = (float)(x - sMiddle.x) + 0.5f;
				fY = ((float)(y - sMiddle.y) + 0.5f) * 2.0f;
				if (fX * fX + fY * fY < TOP_FAN_RADIUS * TOP_FAN_RADIUS)
				{
					sColour = pacFrames[0].Get(sMiddle.x + (int32)floorf(fX * fCos + fY * fSin), sMiddle.y + (int32)floorf((fY * fCos - fX * fSin) / 2.0f));
					pacFrames[i].Set(x, y, (sColour != COLOUR_CLEAR) ? sColour : pacFrames[0].Get(x, y));
				}
			}
		}
	}
}
