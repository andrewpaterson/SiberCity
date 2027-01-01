/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "AreaMovers.h"
#include "CityBehaviour.h"
#include "CityChance.h"
#include "CitySimulation.h"
#include "TableRows.h"
#include "WindLitter.h"


#define LITTER_AREA			5500		//Pixels of the area for each scrap,
#define LITTER_MOST			200			//up to so many.
#define LITTER_TRIES		24			//At dropping another in each tick,
#define LITTER_TRIES_FIRST	4000		//and when it's somewhere that hasn't been looked at.
#define LITTER_TIDY			25			//How untidy it is just after the bins have been emptied, in percent of when they're full.
#define LITTER_ROAD			40			//Of a hundred that could be dropped in a road, how many are.
#define LITTER_BIN_FAR		20			//Game cells from a bin that it says how untidy it is.
#define LITTER_SECONDS		0.2f		//That they're moved for at a time, at most.
#define LITTER_FELT_AT		2			//Fine cells over the ground that the wind's felt.
#define LITTER_LIFTS		0.9f		//How likely it's lifted in a second, for each metre a second that the wind's stronger than it takes.
#define LITTER_RISES		0.45f		//Metres a second up for each of those,
#define LITTER_RISES_MOST	1.6f		//at most.
#define LITTER_TAKEN		4.0f		//How soon what's in the air goes as the wind does, and
#define LITTER_STOPS		5.0f		//what's on the ground stands still, a second.
#define LITTER_BOUNCE		0.25f		//Of how fast it came down.
#define LITTER_STEP			0.6f		//Fine cells up that don't stop it: a slope, but no kerb.
#define LITTER_HIGH			2			//Fine cells that have to be free over where one is.


struct SLitterLook
{
	int32		iParts;			//In a hundred, of what's blown about.
	float32		fGrip;			//Metres a second of wind that it takes to move it.
	float32		fSail;			//How much of the wind's speed it gets to.
	float32		fFalls;			//Metres a second, at most.
	float32		fRoll;			//Fine cells for each of its frames.
	uint32		auiColours[4];	//Of the numbers in its pictures.
	const char*	aszFrames[LITTER_FRAMES];	//Its rows, one after another with a bar between them.
};


static const SLitterLook	gasLooks[] =
{
	{26,	2.2f,	0.75f,	0.7f,	1.1f,	{0x8a8578, 0x6c685e, 0x4a4843, 0xa39d8d},
		{" 1411|11231|3222 ",		"  141| 1131|1223 |32   ",	" 11141| 32211",	"41  |1311| 1231|  223"}},
	{20,	1.9f,	0.8f,	0.6f,	0.9f,	{0x9a9488, 0x8c3a64, 0x55524c, 0x7c786e},
		{"111|122|343",				" 11|112|24 |3  ",			"1111|3223",		"1  |21 |121| 43"}},
	{18,	2.0f,	0.7f,	0.9f,	0.7f,	{0x2f8f96, 0x1c5f66, 0xa9a292, 0x3a3f42},
		{"13|22",					" 1|32|4 ",					"31|22",			"1 |23| 4"}},
	{14,	2.8f,	0.6f,	2.2f,	0.6f,	{0x9c9688, 0x716c62, 0x5a2f33, 0x35332f},
		{"1133|1132|2224",			" 11|133|332|24 ",			"3311|2311|4222",	"42 |233|331| 11"}},
	{14,	1.6f,	0.95f,	0.45f,	1.6f,	{0x7f8686, 0x5f6768, 0x454c4e, 0x9aa09e},
		{" 4 1 | 141 |11221|12231| 232 ",	"  11 | 1414|11221|2232 | 33  ",	" 222 |12231|14121| 141 | 1 4 ",	" 11  |4121 |12221| 1232|  33 "}},
	{8,		4.3f,	0.5f,	4.0f,	2.2f,	{0x24282b, 0x171a1c, 0x3c4347, 0x5a6468},
		{"     33     |    1331    |   113311   |  11341111  | 1134111112 | 1341111122 |113111111222|111111111222|111111112222| 1111122222 |  22222222  ",
		 "    1111    |  11133311  | 1113411111 | 1134111112 |113411111122|1111111111233|111111112233| 1111122221 | 1112222222 |  22222222  ",
		 "   11111    | 113331111  | 1341111111 |11411111112 |111111111122|111111111222| 1111112222 |  1111222   |   223322   |     33     ",
		 "    1111    |  11133111  | 1113411111 |31134111111 |33111111112 |3111111112222| 1111111222 | 1111122222 |  22222222  "}},
};


static_assert(NUM_ROWS(gasLooks) == LIT_Max, "A row for each kind of litter.");


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::Init(CAreaMovers* pcMovers)
{
	mpcMovers = pcMovers;
	masScraps.Init();
	mcRandom.Init(0);
	miMilliseconds = -1;
	MakePictures();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::Kill(void)
{
	int32	iKind;
	int32	i;

	for (iKind = 0; iKind < LIT_Max; iKind++)
	{
		for (i = 0; i < LITTER_FRAMES; i++)
		{
			maacPictures[iKind][i].Kill();
		}
	}
	mcRandom.Kill();
	masScraps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// They're too small to be painted: each is a few pixels.
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::MakePictures(void)
{
	const char*	szRow;
	SInt32Vec2	sSize;
	int32		iKind;
	int32		iAcross;
	int32		i;

	for (iKind = 0; iKind < LIT_Max; iKind++)
	{
		for (i = 0; i < LITTER_FRAMES; i++)
		{
			sSize.Init(0, 1);
			iAcross = 0;
			for (szRow = gasLooks[iKind].aszFrames[i]; *szRow != 0; szRow++)
			{
				iAcross = (*szRow == '|') ? 0 : iAcross + 1;
				sSize.Init(Greater(sSize.x, iAcross), sSize.y + ((*szRow == '|') ? 1 : 0));
			}
			maacPictures[iKind][i].Init(sSize.x, sSize.y);
			sSize.Init(0, 0);
			for (szRow = gasLooks[iKind].aszFrames[i]; *szRow != 0; szRow++)
			{
				if (*szRow == '|')
				{
					sSize.Init(0, sSize.y + 1);
					continue;
				}
				if (*szRow != ' ')
				{
					maacPictures[iKind][i].Set(sSize.x, sSize.y, GetColour(gasLooks[iKind].auiColours[*szRow - '1']));
				}
				sSize.x++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From 0 up to 1.
//
//////////////////////////////////////////////////////////////////////////
float32 CWindLitter::GetChance(void)
{
	return (float32)mcRandom.Next(0, 0xffff) / 65536.0f;
}


size CWindLitter::NumScraps(void) { return masScraps.NumElements(); }
SLitterScrap* CWindLitter::Get(size uiScrap) { return masScraps.Get(uiScrap); }


//////////////////////////////////////////////////////////////////////////
//
// How many an area as large as that has when everything's untidy.
//
//////////////////////////////////////////////////////////////////////////
int32 CWindLitter::GetMost(Ptr<CCityArea> pArea) { return Lesser(pArea->GetWidth() * pArea->GetHeight() / LITTER_AREA, LITTER_MOST); }


//////////////////////////////////////////////////////////////////////////
//
// How high the ground is there, in fine cells: a pavement's over its road, by its kerb.
//
//////////////////////////////////////////////////////////////////////////
float32 CWindLitter::GetFloor(CCitySimulation* pcSimulation, float32 fX, float32 fY)
{
	return (float32)pcSimulation->GetBehaviour()->GetParts()->pcPaths->GetRoom()->GetSurface((int32)floorf(fX), (int32)floorf(fY)) / WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// On a street, in an alley or on a pavement, where there's nothing else and the ground doesn't go up so much that it's in its way.
//
//////////////////////////////////////////////////////////////////////////
bool CWindLitter::CanBeAt(CCitySimulation* pcSimulation, float32 fX, float32 fY, float32 fZ)
{
	CCityLayout*	pcLayout;
	SInt32Vec2		sCell;
	float32			fFloor;

	pcLayout = pcSimulation->GetBehaviour()->GetParts()->pcCity->GetLayout();
	sCell.Init((int32)floorf(fX) >> PATTERN_SHIFT, (int32)floorf(fY) >> PATTERN_SHIFT);
	if (!pcLayout->IsInside(sCell.x, sCell.y) || (pcLayout->GetGround(sCell.x, sCell.y) > CG_Pavement))
	{
		return false;
	}
	fFloor = GetFloor(pcSimulation, fX, fY);
	return (fFloor <= fZ + LITTER_STEP) && !mpcMovers->GetGrid()->HasSolid((int32)floorf(fX), (int32)floorf(fY), (int32)floorf(fmaxf(fZ, fFloor) + 0.5f) + 1, LITTER_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
// Where there are bins it's by how full the nearest is, so there's less once they've been emptied.
//
//////////////////////////////////////////////////////////////////////////
int32 CWindLitter::GetUntidiness(CCitySimulation* pcSimulation, SInt32Vec2 sCell)
{
	CCityBehaviour*	pcPeople;
	size			uiBest;
	size			ui;
	int32			iBest;
	int32			iFar;

	pcPeople = pcSimulation->GetBehaviour();
	uiBest = BIN_NONE;
	iBest = LITTER_BIN_FAR + 1;
	for (ui = 0; ui < pcPeople->GetBins()->NumBins(); ui++)
	{
		iFar = GetCellsApart(GetPlaceCell(pcPeople->GetSpot(pcPeople->GetBins()->Get(ui)->uiSpot)->sPlace), sCell);
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return (uiBest == BIN_NONE) ? (LITTER_TIDY + 100) / 2 : LITTER_TIDY + (100 - LITTER_TIDY) * Lesser(pcPeople->GetBins()->GetPercent(uiBest), 100) / 100;
}


//////////////////////////////////////////////////////////////////////////
//
// One more somewhere on the area or just past its edges, if a place that's tried has room for it and isn't tidy.
//
//////////////////////////////////////////////////////////////////////////
bool CWindLitter::Drop(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	SLitterScrap	sScrap;
	SInt32Vec2		sAt;
	SInt32Vec2		sPlace;
	float32			fReach;
	float32			fPick;
	int32			i;

	fReach = (float32)(pArea->GetReach() * PATTERN_SIZE);
	sScrap.fX = (float32)(pArea->GetMiddle().x * PATTERN_SIZE) + (GetChance() * 2.0f - 1.0f) * fReach;
	sScrap.fY = (float32)(pArea->GetMiddle().y * PATTERN_SIZE) + (GetChance() * 2.0f - 1.0f) * fReach;
	sAt.Init((int32)floorf(sScrap.fX) >> PATTERN_SHIFT, (int32)floorf(sScrap.fY) >> PATTERN_SHIFT);
	if (!pcSimulation->GetBehaviour()->GetParts()->pcCity->GetLayout()->IsInside(sAt.x, sAt.y))
	{
		return false;
	}
	sScrap.fZ = GetFloor(pcSimulation, sScrap.fX, sScrap.fY);
	sPlace = GetMoverPlace(pArea, SInt32Vec3((int32)(sScrap.fX * WALK_UNITS), (int32)(sScrap.fY * WALK_UNITS), (int32)(sScrap.fZ * WALK_UNITS)));
	if ((sPlace.x < -MOVER_PAST) || (sPlace.x >= pArea->GetWidth() + MOVER_PAST) || (sPlace.y < -MOVER_PAST) || (sPlace.y >= pArea->GetHeight() + MOVER_PAST) || !CanBeAt(pcSimulation, sScrap.fX, sScrap.fY, sScrap.fZ))
	{
		return false;
	}
	if ((pcSimulation->GetBehaviour()->GetParts()->pcCity->GetLayout()->GetGround(sAt.x, sAt.y) <= CG_Street) && (GetChance() * 100.0f >= LITTER_ROAD))
	{
		return false;
	}
	if (GetChance() * 100.0f >= (float32)GetUntidiness(pcSimulation, sAt))
	{
		return false;
	}
	fPick = GetChance() * 100.0f;
	for (i = 0; (i < LIT_Max - 1) && (fPick >= (float32)gasLooks[i].iParts); i++)
	{
		fPick -= (float32)gasLooks[i].iParts;
	}
	sScrap.uiKind = (uint8)i;
	sScrap.fAcross = 0.0f;
	sScrap.fAlong = 0.0f;
	sScrap.fUp = 0.0f;
	sScrap.fRolled = GetChance() * gasLooks[i].fRoll * LITTER_FRAMES;
	masScraps.Add(&sScrap);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that have been blown off the area or that it isn't near any more, and a few of those that lie just past its edges.
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::ForgetFar(Ptr<CCityArea> pArea)
{
	SLitterScrap*	psScrap;
	SInt32Vec2		sPlace;
	size			ui;

	for (ui = masScraps.NumElements(); ui > 0; ui--)
	{
		psScrap = masScraps.Get(ui - 1);
		sPlace = GetMoverPlace(pArea, SInt32Vec3((int32)(psScrap->fX * WALK_UNITS), (int32)(psScrap->fY * WALK_UNITS), (int32)(psScrap->fZ * WALK_UNITS)));
		if ((sPlace.x < -2 * MOVER_PAST) || (sPlace.x >= pArea->GetWidth() + 2 * MOVER_PAST) || (sPlace.y < -2 * MOVER_PAST) || (sPlace.y >= pArea->GetHeight() + 2 * MOVER_PAST))
		{
			*psScrap = *masScraps.Tail();
			masScraps.RemoveTail();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It lies there until the wind's strong enough for it, slides and rolls, and is lifted now and then.  Whatever's in its way stops it.
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::Blow(SLitterScrap* psScrap, CCitySimulation* pcSimulation, CCityAir* pcAir, int64 iMilliseconds, float32 fSeconds)
{
	const SLitterLook*	psLook;
	SFloat32Vec2		sWind;
	float32				fStrong;
	float32				fOver;
	float32				fFloor;
	float32				fPart;
	float32				fX;
	float32				fY;
	bool				bUp;

	psLook = &gasLooks[psScrap->uiKind];
	sWind = pcAir->GetAir(SInt32Vec3((int32)floorf(psScrap->fX), (int32)floorf(psScrap->fY), (int32)floorf(psScrap->fZ) + LITTER_FELT_AT), iMilliseconds);
	fStrong = sqrtf(sWind.x * sWind.x + sWind.y * sWind.y) * (0.6f + 0.8f * GetChance());		//It comes in puffs.
	fOver = fStrong - psLook->fGrip;
	fFloor = GetFloor(pcSimulation, psScrap->fX, psScrap->fY);
	bUp = psScrap->fZ > fFloor + 0.01f;
	if (bUp || (fOver > 0.0f))
	{
		fPart = fminf(LITTER_TAKEN * fSeconds, 1.0f);
		psScrap->fAcross += (sWind.x * psLook->fSail / FINE_CELL_METRES - psScrap->fAcross) * fPart;
		psScrap->fAlong += (sWind.y * psLook->fSail / FINE_CELL_METRES - psScrap->fAlong) * fPart;
	}
	if (!bUp)
	{
		if ((fOver > 0.0f) && (GetChance() < fOver * LITTER_LIFTS * fSeconds))
		{
			psScrap->fUp = fminf(fOver * LITTER_RISES, LITTER_RISES_MOST) * psLook->fSail / FINE_CELL_METRES;
		}
		else if (fOver <= 0.0f)
		{
			fPart = fmaxf(1.0f - LITTER_STOPS * fSeconds, 0.0f);
			psScrap->fAcross *= fPart;
			psScrap->fAlong *= fPart;
		}
	}
	else
	{
		psScrap->fUp = fmaxf(psScrap->fUp - 9.8f * fSeconds * psLook->fFalls / (psLook->fFalls + 1.5f) / FINE_CELL_METRES, -psLook->fFalls / FINE_CELL_METRES);
	}

	fX = psScrap->fX + psScrap->fAcross * fSeconds;
	fY = psScrap->fY + psScrap->fAlong * fSeconds;
	fPart = fmaxf(psScrap->fZ + psScrap->fUp * fSeconds, fFloor);
	if (CanBeAt(pcSimulation, psScrap->fX, psScrap->fY, fPart))
	{
		psScrap->fUp = ((fPart == fFloor) && (psScrap->fUp < 0.0f)) ? ((psScrap->fUp < -1.0f) ? -psScrap->fUp * LITTER_BOUNCE : 0.0f) : psScrap->fUp;
		psScrap->fZ = fPart;
	}
	else
	{
		psScrap->fUp = 0.0f;		//It came down on something, and lies there until it's blown off.
	}
	if (!CanBeAt(pcSimulation, fX, psScrap->fY, psScrap->fZ))
	{
		fX = psScrap->fX;
		psScrap->fAcross = 0.0f;
	}
	if (!CanBeAt(pcSimulation, fX, fY, psScrap->fZ))
	{
		fY = psScrap->fY;
		psScrap->fAlong = 0.0f;
	}
	psScrap->fRolled += fabsf(fX - psScrap->fX) + fabsf(fY - psScrap->fY);
	psScrap->fX = fX;
	psScrap->fY = fY;
	psScrap->fZ = fmaxf(psScrap->fZ, GetFloor(pcSimulation, fX, fY));
}


//////////////////////////////////////////////////////////////////////////
//
// It's as near as where it lies, and goes smoothly from where it was a tick ago.
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::Add(Ptr<CCityArea> pArea, SLitterScrap* psScrap, SInt32Vec3 sBefore)
{
	CColourPicture*	pcPicture;
	SAreaMover		sMover;
	SInt32Vec3		sAt;
	SInt32Vec2		sFoot;

	pcPicture = &maacPictures[psScrap->uiKind][(int32)(psScrap->fRolled / gasLooks[psScrap->uiKind].fRoll) % LITTER_FRAMES];
	sAt.Init((int32)(psScrap->fX * WALK_UNITS), (int32)(psScrap->fY * WALK_UNITS), (int32)(psScrap->fZ * WALK_UNITS));
	sFoot = GetMoverPlace(pArea, sAt);
	sMover.Init(pcPicture, NULL, SInt32Vec2(sFoot.x - pcPicture->GetWidth() / 2, sFoot.y - pcPicture->GetHeight() + 1), sAt);
	sMover.sBack.Init(sBefore.x - sAt.x, sBefore.y - sAt.y, sBefore.z - sAt.z);
	sMover.sBox.Init(sAt, MOVER_HALF / 2, WALK_UNITS);
	mpcMovers->AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Once for each tick.  pcAir may be NULL, and then there's none.
//
//////////////////////////////////////////////////////////////////////////
void CWindLitter::Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CCityAir* pcAir, int64 iMilliseconds)
{
	SLitterScrap*	psScrap;
	SInt32Vec3		sBefore;
	float32			fSeconds;
	size			ui;
	int32			iMost;
	int32			i;

	if (pcAir == NULL)
	{
		return;
	}
	ForgetFar(pArea);
	iMost = GetMost(pArea) * GetUntidiness(pcSimulation, pArea->GetMiddle()) / 100;
	for (i = ((int32)masScraps.NumElements() * 4 < iMost) ? LITTER_TRIES_FIRST : LITTER_TRIES; (i > 0) && ((int32)masScraps.NumElements() < iMost); i--)
	{
		Drop(pArea, pcSimulation);
	}
	fSeconds = (miMilliseconds >= 0) ? fminf(fmaxf((float32)(iMilliseconds - miMilliseconds) / 1000.0f, 0.0f), LITTER_SECONDS) : 0.0f;
	miMilliseconds = iMilliseconds;
	for (ui = 0; ui < masScraps.NumElements(); ui++)
	{
		psScrap = masScraps.Get(ui);
		sBefore.Init((int32)(psScrap->fX * WALK_UNITS), (int32)(psScrap->fY * WALK_UNITS), (int32)(psScrap->fZ * WALK_UNITS));
		Blow(psScrap, pcSimulation, pcAir, iMilliseconds, fSeconds);
		Add(pArea, psScrap, sBefore);
	}
}

