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
#include <string.h>
#include "SiberCityLib/CandleFlames.h"
#include "SiberCityLib/CityFires.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_PICTURES		".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_CANDLE_CELLS	64
#define TEST_CANDLE_OWN		4321
#define TEST_CANDLE_TICKS	400
#define TEST_CANDLES_MOST	40


//What a prop's candles did over many ticks.
struct STestCandles
{
	int32	iCandles;
	int32	iFar;			//Pixels that aren't by a candle.
	int32	iOut;			//Times that one had no flame.
	int32	iChanges;		//Ticks in which any of them changed.
	int32	iAlike;			//And in which all of them did.
	float32	fAside;			//Of their tips from their middles, in the mean.
	float32	fHigh;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static size FindPicture(CPictureStore* pcStore, uint16 uiProp, uint8 uiTurn)
{
	return pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtCandles(STestCandles* psDest, CPictureStore* pcStore, uint16 uiProp, uint8 uiTurn, float32 fWind)
{
	CCandleFlames	cCandles;
	SCandleProp*	psProp;
	SCandlePicture*	psPicture;
	SCandleProp		sOne;
	SCandle*		psCandle;
	uint32			auiBefore[TEST_CANDLES_MOST];
	uint32			uiShape;
	int32			iDrawn;
	int32			iBy;
	int32			iTop;
	int32			iTopAt;
	int32			iChanged;
	int32			i;
	int32			iCandle;
	int32			x;
	int32			y;
	int32			iX;
	int32			iY;

	memset(psDest, 0, sizeof(STestCandles));
	cCandles.Init(pcStore);
	psProp = cCandles.Find(FindPicture(pcStore, uiProp, uiTurn));
	AssertTrue(cCandles.Find(FindPicture(pcStore, uiProp, uiTurn)) == psProp);
	psDest->iCandles = (int32)psProp->asCandles.NumElements();
	AssertTrue(psDest->iCandles < TEST_CANDLES_MOST);
	sOne = *psProp;
	sOne.asCandles.Init();
	sOne.asCandles.Copy(&psProp->asCandles);
	for (i = 0; i < TEST_CANDLE_TICKS; i++)
	{
		cCandles.Restart();
		iChanged = 0;
		for (iCandle = 0; iCandle < psDest->iCandles; iCandle++)
		{
			//By itself, as those beside it are as near as its own flame goes.
			psCandle = psProp->asCandles.Get(iCandle);
			for (y = 0; y < psDest->iCandles; y++)
			{
				sOne.asCandles.Get(y)->sTop.x = (y == iCandle) ? psCandle->sTop.x : -1000;
			}
			psPicture = cCandles.Draw(&sOne, TEST_CANDLE_OWN, i, fWind);
			iBy = 0;
			iTop = 0;
			iTopAt = 0;
			uiShape = 0;
			for (y = -CANDLE_OVER; y < 1; y++)
			{
				for (x = -CANDLE_ASIDE; x < psCandle->iWidth + CANDLE_ASIDE; x++)
				{
					iX = CANDLE_ASIDE + psCandle->sTop.x + x;
					iY = CANDLE_OVER + psCandle->sTop.y + y;
					if (psPicture->cColours.Get(iX, iY) != COLOUR_CLEAR)
					{
						iBy++;
						uiShape = uiShape * 31 + (uint32)(x * 16 + y + 1000);
						if (iTop == 0)
						{
							iTop = -y;
							iTopAt = x;
						}
					}
				}
			}
			psDest->iOut += (iBy == 0) ? 1 : 0;
			psDest->fHigh += (float32)iTop;
			psDest->fAside += (float32)iTopAt + 0.5f - (float32)psCandle->iWidth * 0.5f;
			iChanged += ((i > 0) && (auiBefore[iCandle] != uiShape)) ? 1 : 0;
			auiBefore[iCandle] = uiShape;
		}
		psDest->iChanges += (iChanged > 0) ? 1 : 0;
		psDest->iAlike += (iChanged == psDest->iCandles) ? 1 : 0;

		//Nothing's drawn that isn't by one.
		psPicture = cCandles.Draw(psProp, TEST_CANDLE_OWN, i, fWind);
		iDrawn = (int32)psPicture->cColours.NumDrawn();
		AssertInt(iDrawn, (int32)psPicture->cDepths.NumDrawn());
		for (y = 0; y < psPicture->cColours.GetHeight(); y++)
		{
			for (x = 0; x < psPicture->cColours.GetWidth(); x++)
			{
				if (psPicture->cColours.Get(x, y) == COLOUR_CLEAR)
				{
					continue;
				}
				iBy = 0;
				for (iCandle = 0; iCandle < psDest->iCandles; iCandle++)
				{
					psCandle = psProp->asCandles.Get(iCandle);
					iX = x - CANDLE_ASIDE - psCandle->sTop.x;
					iY = y - CANDLE_OVER - psCandle->sTop.y;
					iBy += ((iX >= -CANDLE_ASIDE) && (iX < psCandle->iWidth + CANDLE_ASIDE) && (iY >= -3) && (iY <= 0)) ? 1 : 0;
				}
				psDest->iFar += (iBy == 0) ? 1 : 0;
			}
		}
	}
	if (psDest->iCandles > 0)
	{
		psDest->fAside /= (float32)(psDest->iCandles * TEST_CANDLE_TICKS);
		psDest->fHigh /= (float32)(psDest->iCandles * TEST_CANDLE_TICKS);
	}
	sOne.asCandles.Kill();
	cCandles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As many as are painted on each, from the sides that show all of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestCandlesFound(CPictureStore* pcStore)
{
	STestCandles	sLook;
	uint8			uiTurn;

	AssertTrue(HasCandles(PR_Shrine) && HasCandles(PR_Altar) && HasCandles(PR_CandleRack) && HasCandles(PR_GroundCandles));
	AssertFalse(HasCandles(PR_FireDrum) || HasCandles(PR_WallOfLights));
	AssertTrue(IsFlameIndoors(PR_Altar) && IsFlameIndoors(PR_CandleRack));
	AssertFalse(IsFlameIndoors(PR_Shrine) || IsFlameIndoors(PR_GroundCandles));

	LookAtCandles(&sLook, pcStore, PR_Altar, CS_North, 0.0f);
	AssertInt(4, sLook.iCandles);
	LookAtCandles(&sLook, pcStore, PR_Altar, CS_West, 0.0f);
	AssertInt(4, sLook.iCandles);
	LookAtCandles(&sLook, pcStore, PR_Shrine, CS_North, 0.0f);
	AssertInt(4, sLook.iCandles);
	LookAtCandles(&sLook, pcStore, PR_Shrine, CS_West, 0.0f);
	AssertInt(4, sLook.iCandles);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		LookAtCandles(&sLook, pcStore, PR_GroundCandles, uiTurn, 0.0f);
		AssertTrue((sLook.iCandles >= 5) && (sLook.iCandles <= 6));		//One of them may be behind another.
		LookAtCandles(&sLook, pcStore, PR_CandleRack, uiTurn, 0.0f);
		AssertTrue(((uiTurn == CS_North) || (uiTurn == CS_West)) ? ((sLook.iCandles >= 13) && (sLook.iCandles <= 16)) : (sLook.iCandles >= 3));
	}
	LookAtCandles(&sLook, pcStore, PR_Bin, CS_North, 0.0f);
	AssertInt(0, sLook.iCandles);
}


//////////////////////////////////////////////////////////////////////////
//
// They change in their own time, they're always lit, and they lean the way that the wind goes.
//
//////////////////////////////////////////////////////////////////////////
static void TestCandlesFlicker(CPictureStore* pcStore, uint16 uiProp)
{
	STestCandles	sStill;
	STestCandles	sRight;
	STestCandles	sLeft;
	STestCandles	sStorm;

	LookAtCandles(&sStill, pcStore, uiProp, CS_North, 0.0f);
	LookAtCandles(&sRight, pcStore, uiProp, CS_North, 40.0f);
	LookAtCandles(&sLeft, pcStore, uiProp, CS_North, -40.0f);
	LookAtCandles(&sStorm, pcStore, uiProp, CS_North, 1000.0f);
	AssertInt(0, sStill.iOut + sRight.iOut + sLeft.iOut + sStorm.iOut);
	AssertInt(0, sStill.iFar + sRight.iFar + sLeft.iFar + sStorm.iFar);
	AssertTrue((sStill.iChanges > TEST_CANDLE_TICKS / 10) && (sStill.iChanges < TEST_CANDLE_TICKS));
	AssertInt(0, sStill.iAlike);
	AssertInt(0, sRight.iAlike);
	AssertTrue(fabsf(sStill.fAside) < 0.7f);
	AssertTrue(sRight.fAside > sStill.fAside + 0.7f);
	AssertTrue(sLeft.fAside < sStill.fAside - 0.7f);
	AssertTrue(sStorm.fAside < 5.0f);
	AssertTrue((sStill.fHigh > 1.0f) && (sStill.fHigh < 3.0f));
	AssertTrue(sStorm.fHigh >= 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Each that's drawn has a picture of its own until they're started again, and a prop's look the same whenever a tick is drawn.
//
//////////////////////////////////////////////////////////////////////////
static void TestCandlePictures(CPictureStore* pcStore)
{
	CCandleFlames	cCandles;
	SCandleProp*	psAltar;
	SCandleProp*	psRack;
	SCandlePicture*	psFirst;
	SCandlePicture*	psSecond;
	CColourPicture	cKept;
	int32			iUnlike;
	int32			x;
	int32			y;

	cCandles.Init(pcStore);
	psAltar = cCandles.Find(FindPicture(pcStore, PR_Altar, CS_North));
	psRack = cCandles.Find(FindPicture(pcStore, PR_CandleRack, CS_North));
	psFirst = cCandles.Draw(psAltar, 1, 50, 10.0f);
	psSecond = cCandles.Draw(psRack, 2, 50, 10.0f);
	AssertTrue(psFirst != psSecond);
	AssertTrue(psFirst->cColours.GetWidth() != psSecond->cColours.GetWidth());
	cKept.Init();
	cKept.Copy(&psSecond->cColours);
	cCandles.Restart();
	psFirst = cCandles.Draw(psRack, 2, 50, 10.0f);
	AssertInt(cKept.GetWidth(), psFirst->cColours.GetWidth());
	iUnlike = 0;
	for (y = 0; y < cKept.GetHeight(); y++)
	{
		for (x = 0; x < cKept.GetWidth(); x++)
		{
			iUnlike += (cKept.Get(x, y) != psFirst->cColours.Get(x, y)) ? 1 : 0;
		}
	}
	AssertInt(0, iUnlike);
	cKept.Kill();
	cCandles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCandleFlames(void)
{
	CCityMaker		cMaker;
	CPictureStore	cStore;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	cMaker.Init();
	cMaker.Make(1, TEST_CANDLE_CELLS, TEST_CANDLE_CELLS, 20);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, TEST_PICTURES);

	TestCandlesFound(&cStore);
	TestCandlesFlicker(&cStore, PR_CandleRack);
	TestCandlesFlicker(&cStore, PR_GroundCandles);
	TestCandlesFlicker(&cStore, PR_Shrine);
	TestCandlePictures(&cStore);

	cStore.Kill();
	cMaker.Kill();
	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

