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
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "PropBoxes.h"
#include "PropPictures.h"
#include "VehiclePictures.h"
#include "VehicleColours.h"


#define PROP_PARTS			2
#define GUIDE_THREADS		8
#define PROP_HASH_START		0x811c9dc5u		//32 bit FNV-1a's.
#define PROP_HASH_PRIME		0x01000193u
#define CUP_WIDTH			4				//Pixels: a mug on a desk.
#define CUP_HEIGHT			5
#define PIECE_FAR			10				//Pixels: further than anything's painted outside its guide.


//A thread's share of the guides that are drawn at once.
struct SGuideJob
{
	CPropPictures*	pcPictures;
	size			uiFirst;	//Of those, and every uiEvery after it.
	size			uiEvery;
};


//////////////////////////////////////////////////////////////////////////
//
// Where on a prop's picture that is, in fine cells from the prop's corner.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPlaceOn(const SPropPicture* psPicture, SInt32Vec3 sFine)
{
	SInt32Vec2	sPlace;

	sPlace = GetFineScreenPlace(sFine);
	sPlace.Init(sPlace.x - psPicture->sCorner.x, sPlace.y - psPicture->sCorner.y);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the top of a prop, in fine cells from its corner.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetTop(const SPropShape* psShape, uint8 uiTurn)
{
	return SInt32Vec3(psShape->asSizes[uiTurn].x / 2, psShape->asSizes[uiTurn].y / 2, psShape->iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// Something without any fine cells, in the middle of the one it's in.
//
//////////////////////////////////////////////////////////////////////////
static void DrawCup(CColourPicture* pcDest, int32 iLeft, int32 iTop)
{
	uint32	uiGrey;
	int32	x;
	int32	y;

	for (y = 0; y < CUP_HEIGHT; y++)
	{
		for (x = 0; x < CUP_WIDTH; x++)
		{
			uiGrey = (y == 0) ? 90 : ((x < CUP_WIDTH - 1) ? 190 : 120);
			pcDest->Set(iLeft + x, iTop + y, Set32BitColour(uiGrey, uiGrey, uiGrey));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A prop's fine cells as blocks of their colours, on nothing, with clear
// pixels round them.  psCorner is where the picture's upper left is from
// the prop's own corner.  The depths, which may be NULL, are from there
// too.
//
//////////////////////////////////////////////////////////////////////////
void DrawPropGuide(CColourPicture* pcDest, SInt32Vec2* psCorner, const SPropShape* psShape, uint8 uiTurn, CDepthPicture* pcDepths)
{
	CColourPicture	cLevel;
	CDepthPicture	cLevelDepths;
	SInt32Vec3		sHome;
	SInt32Vec2		sPlace;
	SInt32Vec2		sSize;
	uint16			uiDepth;
	int32			iWidth;
	int32			iHeight;
	int32			iLevel;
	int32			x;
	int32			y;

	sSize = psShape->asSizes[uiTurn];
	iWidth = (sSize.x + sSize.y) * CELL_HALF_WIDTH / PATTERN_SIZE + 2 * PROP_PICTURE_SIDE;
	iHeight = psShape->iHeight * FINE_HEIGHT + ((sSize.x + sSize.y) * CELL_HALF_HEIGHT + PATTERN_SIZE - 1) / PATTERN_SIZE + PROP_PICTURE_TOP + PROP_PICTURE_BOTTOM;
	psCorner->Init(-sSize.y * CELL_HALF_WIDTH / PATTERN_SIZE - PROP_PICTURE_SIDE, -psShape->iHeight * FINE_HEIGHT - PROP_PICTURE_TOP);
	pcDest->Kill();
	pcDest->Init(iWidth, iHeight);
	if (pcDepths != NULL)
	{
		pcDepths->Kill();
		pcDepths->Init(iWidth, iHeight);
	}

	sHome.Init(psShape->asHomes[uiTurn].x, psShape->asHomes[uiTurn].y, 0);
	cLevel.Init();
	cLevelDepths.Init();
	for (iLevel = 0; iLevel < psShape->iLevels; iLevel++)
	{
		DrawGuide(&cLevel, &psShape->asCells[iLevel], uiTurn, SLOPE_FLAT, NULL, &cLevelDepths);
		sPlace = GetFineScreenPlace(sHome);
		sPlace.Init(-CELL_HALF_WIDTH - sPlace.x - psCorner->x, 2 * CELL_HALF_HEIGHT - PICTURE_HEIGHT - iLevel * LEVEL_HEIGHT - sPlace.y - psCorner->y);
		pcDest->Draw(&cLevel, sPlace.x, sPlace.y);
		for (y = 0; (pcDepths != NULL) && (y < cLevelDepths.GetHeight()); y++)
		{
			for (x = 0; x < cLevelDepths.GetWidth(); x++)
			{
				uiDepth = cLevelDepths.Get(x, y);
				if (uiDepth != 0)
				{
					pcDepths->Set(sPlace.x + x, sPlace.y + y, (uint16)(uiDepth - (sHome.x + sHome.y) * DEPTH_UNITS));
				}
			}
		}
	}
	cLevelDepths.Kill();
	cLevel.Kill();
	if (pcDest->NumDrawn() == 0)
	{
		DrawCup(pcDest, (iWidth - CUP_WIDTH) / 2, PROP_PICTURE_TOP + FINE_HEIGHT - 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The table outlives it.  szDirectory may be NULL, and then everything is
// a guide.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::Init(CPropTable* pcProps, const char* szDirectory)
{
	uint16				ui;

	mpcProps = pcProps;
	mszDirectory.Init((szDirectory != NULL) ? szDirectory : "");
	mszProblems.Init();
	masPictures.Init();
	masThings.Init();
	masSplits.Init();
	for (ui = 0; ui < PR_Max; ui++)
	{
		AddProp(ui);
		if (IsVehicle(ui))
		{
			if ((GetVehicleColour(ui) == 0) && !IsTail(ui))
			{
				AddThing(ui, GetOtherHalf(ui), gasVehicleKinds[GetVehicleKind(ui)].szName);
			}
		}
		else
		{
			AddThing(ui, PR_Max, mpcProps->Get(ui)->szName);
		}
	}
	DrawGuides();
	if (szDirectory != NULL)
	{
		LoadPainted();
	}
	for (ui = PR_OtherColours; ui < PR_PoliceCarNose; ui++)
	{
		ColourProp(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->cColours.Kill();
	}
	for (ui = 0; ui < masSplits.NumElements(); ui++)
	{
		masSplits.Get(ui)->cPieces.Kill();
	}
	masSplits.Kill();
	masThings.Kill();
	masPictures.Kill();
	mszProblems.Kill();
	mszDirectory.Kill();
	mpcProps = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A picture for each of its turns that doesn't look like one before it,
// and is ever seen.  Its cells don't tell what's painted on its front.
// None's drawn yet.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::AddProp(uint16 uiProp)
{
	const SPropShape*	psShape;
	SPropPicture*		psPicture;
	uint8				uiTurn;
	uint8				uiSame;
	int32				i;
	bool				bSame;

	psShape = mpcProps->Get(uiProp);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		if (IsHung(uiProp) && ((uiTurn == CS_East) || (uiTurn == CS_South)))
		{
			maauiPictures[uiProp][uiTurn] = maauiPictures[uiProp][CS_North];	//The wall would be in front of it.
			continue;
		}
		bSame = false;
		for (uiSame = 0; !bSame && !IsSided(uiProp) && (uiSame < uiTurn); uiSame++)
		{
			bSame = !IsHung(uiProp) || (uiSame == CS_North);
			for (i = 0; bSame && (i < (int32)PATTERN_CELLS * psShape->iLevels); i++)
			{
				bSame = mpcProps->GetKind(uiProp, uiTurn, i & (PATTERN_SIZE - 1), (i >> PATTERN_SHIFT) & (PATTERN_SIZE - 1), i >> (2 * PATTERN_SHIFT)) ==
					mpcProps->GetKind(uiProp, uiSame, i & (PATTERN_SIZE - 1), (i >> PATTERN_SHIFT) & (PATTERN_SIZE - 1), i >> (2 * PATTERN_SHIFT));
			}
			if (bSame)
			{
				maauiPictures[uiProp][uiTurn] = maauiPictures[uiProp][uiSame];
			}
		}
		if (!bSame)
		{
			maauiPictures[uiProp][uiTurn] = (uint16)masPictures.NumElements();
			psPicture = masPictures.Add();
			psPicture->uiProp = uiProp;
			psPicture->uiTurn = uiTurn;
			psPicture->bFinished = false;
			psPicture->cColours.Init();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every picture's, on several threads: each is by itself, and only the props are looked at.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::DrawGuides(void)
{
	CWorkerThreadJobs	cJobs;
	SGuideJob			asJobs[GUIDE_THREADS];
	int32				iJobs;
	int32				i;

	iJobs = Greater(Lesser(NumHardwareThreads(), GUIDE_THREADS), 1);
	cJobs.Init(iJobs);
	for (i = 0; i < iJobs; i++)
	{
		asJobs[i].pcPictures = this;
		asJobs[i].uiFirst = (size)i;
		asJobs[i].uiEvery = (size)iJobs;
		cJobs.Run(RunGuideJob, &asJobs[i]);
	}
	cJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::RunGuideJob(void* pvJob)
{
	SGuideJob*		psJob;
	SPropPicture*	psPicture;
	size			ui;

	psJob = (SGuideJob*)pvJob;
	for (ui = psJob->uiFirst; ui < psJob->pcPictures->masPictures.NumElements(); ui += psJob->uiEvery)
	{
		psPicture = psJob->pcPictures->masPictures.Get(ui);
		DrawPropGuide(&psPicture->cColours, &psPicture->sCorner, psJob->pcPictures->mpcProps->Get(psPicture->uiProp), psPicture->uiTurn, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Half a vehicle in one of its other colours, from how it's painted.  A
// taxi's sign is on its tail.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::ColourProp(uint16 uiProp)
{
	const SPropShape*	psShape;
	SPropPicture*		psPicture;
	SPropPicture*		psPainted;
	SInt32Vec3			sFine;
	SInt32Vec2			sFoot;
	SInt32Vec2			sForward;
	uint8				uiTurn;

	psShape = mpcProps->Get(uiProp);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		psPicture = Get(Find(uiProp, uiTurn));
		psPainted = Get(Find(GetVehicleInColour(uiProp, 0), uiTurn));
		if (!psPainted->bFinished || (psPicture->uiTurn != uiTurn))
		{
			continue;
		}
		psPicture->bFinished = true;
		psPicture->cColours.Copy(&psPainted->cColours);
		ColourVehicle(&psPicture->cColours, GetVehicleKind(uiProp), GetVehicleColour(uiProp));
		if (uiProp == GetOtherHalf(GetVehicleProp(0, TAXI_COLOUR)))
		{
			//Its end is to the side it's turned to.
			sForward = GetSideStep(GetOppositeSide(uiTurn));
			sFine.Init(PATTERN_SIZE / 2 - psShape->asHomes[uiTurn].x + sForward.x * TAXI_SIGN_PLACE, PATTERN_SIZE / 2 - psShape->asHomes[uiTurn].y + sForward.y * TAXI_SIGN_PLACE, 0);
			sFoot = GetPlaceOn(psPicture, sFine);
			sFoot.y -= TAXI_ROOF;
			DrawTaxiSign(&psPicture->cColours, sFoot, (float)sForward.x, (float)sForward.y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::AddThing(uint16 uiProp, uint16 uiBehind, const char* szName)
{
	SPropThing*	psThing;

	psThing = masThings.Add();
	psThing->uiProp = uiProp;
	psThing->uiBehind = uiBehind;
	psThing->szName = szName;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPropPictures::NumPictures(void) const { return masPictures.NumElements(); }
SPropPicture* CPropPictures::Get(size uiPicture) { return masPictures.Get(uiPicture); }
size CPropPictures::Find(uint16 uiProp, uint8 uiTurn) { return maauiPictures[uiProp][uiTurn]; }
const char* CPropPictures::GetProblems(void) { return mszProblems.Text(); }
size CPropPictures::NumThings(void) const { return masThings.NumElements(); }
SPropThing* CPropPictures::GetThing(size uiThing) { return masThings.Get(uiThing); }


//////////////////////////////////////////////////////////////////////////
//
// How near what a picture shows is, from the prop's corner.  What's
// painted outside the guide is as near as the middle of the prop, and
// where the guide was and nothing is painted there's nothing.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::DrawDepths(CDepthPicture* pcDest, size uiPicture)
{
	SPropPicture*		psPicture;
	const SPropShape*	psShape;
	CColourPicture		cGuide;
	SInt32Vec2			sCorner;
	uint16				uiMiddle;
	int32				x;
	int32				y;

	psPicture = Get(uiPicture);
	psShape = mpcProps->Get(psPicture->uiProp);
	uiMiddle = (uint16)((psShape->asSizes[psPicture->uiTurn].x + psShape->asSizes[psPicture->uiTurn].y) * DEPTH_UNITS / 2 + 1);
	cGuide.Init();
	DrawPropGuide(&cGuide, &sCorner, psShape, psPicture->uiTurn, pcDest);
	cGuide.Kill();
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if (psPicture->cColours.Get(x, y) == COLOUR_CLEAR)
			{
				pcDest->Set(x, y, 0);
			}
			else if (pcDest->Get(x, y) == 0)
			{
				pcDest->Set(x, y, uiMiddle);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which piece each pixel is of.  What's painted outside the guide goes with
// what's nearest to it.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::DrawPieces(CDepthPicture* pcDest, size uiPicture, int32 iUp)
{
	SPropPicture*		psPicture;
	SPropShape			sHigher;
	CColourPicture		cGuide;
	CDepthPicture		cWhole;
	CDepthPicture		cHigher;
	SInt32Vec2			sCorner;
	uint16				uiNear;
	int32				iPiece;
	int32				iNear;
	int32				iFar;
	int32				x;
	int32				y;
	int32				i;
	int32				j;

	psPicture = Get(uiPicture);
	sHigher = *mpcProps->Get(psPicture->uiProp);
	cGuide.Init();
	cWhole.Init();
	cHigher.Init();
	DrawPropGuide(&cGuide, &sCorner, &sHigher, psPicture->uiTurn, &cWhole);
	pcDest->Init(cWhole.GetWidth(), cWhole.GetHeight());
	pcDest->Fill((uint16)((iUp >> PATTERN_SHIFT) + 1));
	for (iPiece = (iUp >> PATTERN_SHIFT) + 1; iPiece <= (iUp + sHigher.iHeight - 1) >> PATTERN_SHIFT; iPiece++)
	{
		//Of what's from this level up, what's still seen when all of it is there.
		for (i = 0; i < iPiece * PATTERN_SIZE - iUp; i++)
		{
			memset(&sHigher.asCells[i >> PATTERN_SHIFT].auiKinds[GetFineIndex(0, 0, i & (PATTERN_SIZE - 1))], 0, PATTERN_SIZE * PATTERN_SIZE * sizeof(uint16));
		}
		DrawPropGuide(&cGuide, &sCorner, &sHigher, psPicture->uiTurn, &cHigher);
		for (y = 0; y < pcDest->GetHeight(); y++)
		{
			for (x = 0; x < pcDest->GetWidth(); x++)
			{
				if ((cHigher.Get(x, y) != 0) && (cHigher.Get(x, y) == cWhole.Get(x, y)))
				{
					pcDest->Set(x, y, (uint16)(iPiece + 1));
				}
			}
		}
	}

	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if ((cWhole.Get(x, y) != 0) || (psPicture->cColours.Get(x, y) == COLOUR_CLEAR))
			{
				continue;
			}
			uiNear = pcDest->Get(x, y);
			iNear = 2 * PIECE_FAR * PIECE_FAR + 1;
			for (j = -PIECE_FAR; j <= PIECE_FAR; j++)
			{
				for (i = -PIECE_FAR; i <= PIECE_FAR; i++)
				{
					iFar = i * i + j * j;
					if ((iFar < iNear) && (cWhole.Get(x + i, y + j) != 0))
					{
						iNear = iFar;
						uiNear = pcDest->Get(x + i, y + j);
					}
				}
			}
			pcDest->Set(x, y, uiNear);
		}
	}
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if (psPicture->cColours.Get(x, y) == COLOUR_CLEAR)
			{
				pcDest->Set(x, y, 0);
			}
		}
	}
	cHigher.Kill();
	cWhole.Kill();
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture split where the levels end for one that's put that high in its
// own, made the first time.
//
//////////////////////////////////////////////////////////////////////////
size CPropPictures::FindSplit(size uiPicture, uint8 uiUp)
{
	SPropSplit*	psSplit;
	size		ui;

	for (ui = 0; ui < masSplits.NumElements(); ui++)
	{
		psSplit = masSplits.Get(ui);
		if ((psSplit->uiPicture == uiPicture) && (psSplit->uiUp == uiUp))
		{
			return ui;
		}
	}
	psSplit = masSplits.Add();
	psSplit->uiPicture = (uint16)uiPicture;
	psSplit->uiUp = uiUp;
	psSplit->cPieces.Init();
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CDepthPicture* CPropPictures::GetPieces(size uiSplit)
{
	SPropSplit*	psSplit;

	psSplit = masSplits.Get(uiSplit);
	if (psSplit->cPieces.GetWidth() == 0)
	{
		DrawPieces(&psSplit->cPieces, psSplit->uiPicture, psSplit->uiUp);
	}
	return &psSplit->cPieces;
}
size CPropPictures::GetSplitPicture(size uiSplit) { return masSplits.Get(uiSplit)->uiPicture; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::GetFileName(CChars* pszDest, const char* szFolder, size uiThing)
{
	SPropThing*			psThing;
	const SPropShape*	psShape;
	const char*			sz;
	uint32				uiHash;
	uint16				uiKind;
	int32				iPart;
	int32				iLevel;
	size				ui;

	psThing = masThings.Get(uiThing);
	uiHash = PROP_HASH_START;
	for (sz = psThing->szName; *sz != 0; sz++)
	{
		uiHash = (uiHash ^ (uint8)*sz) * PROP_HASH_PRIME;
	}
	for (iPart = 0; iPart < ((psThing->uiBehind != PR_Max) ? 2 : 1); iPart++)
	{
		psShape = mpcProps->Get((iPart == 0) ? psThing->uiProp : psThing->uiBehind);
		for (iLevel = 0; iLevel < psShape->iLevels; iLevel++)
		{
			for (ui = 0; ui < PATTERN_CELLS; ui++)
			{
				uiKind = psShape->asCells[iLevel].auiKinds[ui];
				uiHash = (uiHash ^ (uiKind & 0xff)) * PROP_HASH_PRIME;
				uiHash = (uiHash ^ (uiKind >> 8)) * PROP_HASH_PRIME;
			}
		}
	}

	pszDest->Init(mszDirectory.Text());
	pszDest->Append(_FS_)->Append(szFolder)->Append(_FS_)->Append(psThing->szName)->Append(" ");
	pszDest->AppendHexLower(uiHash, 8);
	pszDest->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
// The pictures of a thing in one turn, the farther first, and where each
// one's upper left is from the first prop's corner.
//
//////////////////////////////////////////////////////////////////////////
int32 CPropPictures::GetParts(size uiThing, uint8 uiTurn, SPropPicture** apsParts, SInt32Vec2* asPlaces)
{
	SPropThing*		psThing;
	SPropPicture*	psBehind;
	SInt32Vec2		sStep;
	SInt32Vec3		sFine;
	int32			iFirst;

	psThing = masThings.Get(uiThing);
	if (psThing->uiBehind == PR_Max)
	{
		apsParts[0] = Get(Find(psThing->uiProp, uiTurn));
		asPlaces[0] = apsParts[0]->sCorner;
		return 1;
	}

	sStep = GetSideStep(GetOppositeSide(uiTurn));
	iFirst = (sStep.x + sStep.y > 0) ? 0 : 1;
	apsParts[iFirst] = Get(Find(psThing->uiProp, uiTurn));
	asPlaces[iFirst] = apsParts[iFirst]->sCorner;
	psBehind = Get(Find(psThing->uiBehind, (uint8)GetOppositeSide(uiTurn)));
	sFine.Init(sStep.x * PATTERN_SIZE, sStep.y * PATTERN_SIZE, 0);
	apsParts[1 - iFirst] = psBehind;
	asPlaces[1 - iFirst] = GetFineScreenPlace(sFine);
	asPlaces[1 - iFirst].x += psBehind->sCorner.x;
	asPlaces[1 - iFirst].y += psBehind->sCorner.y;
	return 2;
}


//////////////////////////////////////////////////////////////////////////
//
// The turns in rows of as many as fit, each in as much room as the
// largest needs.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::PlanSheet(SPropSheet* psDest, size uiThing)
{
	SPropPicture*	apsParts[PROP_PARTS];
	SInt32Vec2		asPlaces[PROP_PARTS];
	SInt32Vec2		asLows[PATTERN_TURNS];
	SInt32Vec2		sHigh;
	SInt32Vec2		sRoom;
	uint8			uiTurn;
	int32			iAcross;
	int32			iParts;
	int32			i;

	psDest->iTurns = 0;
	sRoom.Init(0, 0);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		if (Get(Find(masThings.Get(uiThing)->uiProp, uiTurn))->uiTurn != uiTurn)
		{
			continue;
		}
		iParts = GetParts(uiThing, uiTurn, apsParts, asPlaces);
		asLows[psDest->iTurns] = asPlaces[0];
		sHigh = asPlaces[0];
		for (i = 0; i < iParts; i++)
		{
			asLows[psDest->iTurns].Init(Lesser(asLows[psDest->iTurns].x, asPlaces[i].x), Lesser(asLows[psDest->iTurns].y, asPlaces[i].y));
			sHigh.Init(Greater(sHigh.x, asPlaces[i].x + apsParts[i]->cColours.GetWidth()), Greater(sHigh.y, asPlaces[i].y + apsParts[i]->cColours.GetHeight()));
		}
		sRoom.Init(Greater(sRoom.x, sHigh.x - asLows[psDest->iTurns].x), Greater(sRoom.y, sHigh.y - asLows[psDest->iTurns].y));
		psDest->auiTurns[psDest->iTurns] = uiTurn;
		psDest->iTurns++;
	}

	iAcross = Greater(Lesser(psDest->iTurns, PROP_SHEET_MOST / sRoom.x), 1);
	for (i = 0; i < psDest->iTurns; i++)
	{
		psDest->asCorners[i].Init((i % iAcross) * sRoom.x - asLows[i].x, (i / iAcross) * sRoom.y - asLows[i].y);
	}
	psDest->sSize.Init((iAcross * sRoom.x + 3) & ~3, ((psDest->iTurns + iAcross - 1) / iAcross * sRoom.y + 3) & ~3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::DrawSheet(CColourPicture* pcDest, size uiThing)
{
	SPropSheet		sSheet;
	SPropPicture*	apsParts[PROP_PARTS];
	SInt32Vec2		asPlaces[PROP_PARTS];
	int32			iParts;
	int32			iTurn;
	int32			i;

	PlanSheet(&sSheet, uiThing);
	pcDest->Kill();
	pcDest->Init(sSheet.sSize.x, sSheet.sSize.y);
	for (iTurn = 0; iTurn < sSheet.iTurns; iTurn++)
	{
		iParts = GetParts(uiThing, sSheet.auiTurns[iTurn], apsParts, asPlaces);
		for (i = 0; i < iParts; i++)
		{
			pcDest->Draw(&apsParts[i]->cColours, sSheet.asCorners[iTurn].x + asPlaces[i].x, sSheet.asCorners[iTurn].y + asPlaces[i].y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the guides of everything that's painted.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::LoadPainted(void)
{
	CPictureReader	cReader;	//In the things' order.
	CChars			szFileName;
	size			ui;

	cReader.Init();
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		if (IsOwnVehicle(masThings.Get(ui)->uiProp))
		{
			GetPaintedFileName(&szFileName, mszDirectory.Text(), "Vehicles", masThings.Get(ui)->szName);
		}
		else
		{
			GetFileName(&szFileName, "Props", ui);
		}
		cReader.Add(szFileName.Text());
		szFileName.Kill();
	}
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		if (IsOwnVehicle(masThings.Get(ui)->uiProp))
		{
			CutDriven(&cReader, ui);
		}
		else
		{
			CutFinished(&cReader, ui);
		}
	}
	cReader.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces a thing's guides with its finished sheet, if there is one of
// the right size.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::CutFinished(CPictureReader* pcReader, size uiThing)
{
	CFileUtil		cFileUtil;
	CColourPicture*	pcSheet;
	SPropSheet		sSheet;

	if (cFileUtil.Exists(pcReader->GetFileName(uiThing)))
	{
		PlanSheet(&sSheet, uiThing);
		pcSheet = pcReader->GetSized(uiThing, sSheet.sSize.x, sSheet.sSize.y, &mszProblems);
		if (pcSheet != NULL)
		{
			CutSheet(pcSheet, &sSheet, uiThing);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's own vehicles are painted whole, for when they're driving, with all twelve ways on a sheet.  The four along the
// roads are laid where a parked one's would be, and cut into its halves like any other's.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::CutDriven(CPictureReader* pcReader, size uiThing)
{
	const SPropShape*	psShape;
	CColourPicture*		pcDriven;
	CColourPicture		cSheet;
	CInt32Rect			cBox;
	SPropSheet			sSheet;
	SInt32Vec3			sFine;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sStep;
	uint8				uiTurn;
	int32				iTurn;

	pcDriven = pcReader->GetSized(uiThing, VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX, NULL);
	if (pcDriven != NULL)
	{
		psShape = mpcProps->Get(masThings.Get(uiThing)->uiProp);
		PlanSheet(&sSheet, uiThing);
		cSheet.Init(sSheet.sSize.x, sSheet.sSize.y);
		for (iTurn = 0; iTurn < sSheet.iTurns; iTurn++)
		{
			//Its middle on the road, where its halves meet, from its nose's corner.
			uiTurn = sSheet.auiTurns[iTurn];
			sStep = GetSideStep((ECitySide)uiTurn);
			sFine.Init(PATTERN_SIZE / 2 - psShape->asHomes[uiTurn].x - sStep.x * PATTERN_SIZE / 2, PATTERN_SIZE / 2 - psShape->asHomes[uiTurn].y - sStep.y * PATTERN_SIZE / 2, 0);
			sMiddle = GetFineScreenPlace(sFine);
			sMiddle.Init(sMiddle.x + sSheet.asCorners[iTurn].x, sMiddle.y + sSheet.asCorners[iTurn].y);
			GetSheetBox(&cBox, uiTurn * VEHICLE_HEADINGS_A_SIDE, VEHICLE_SHEET_ACROSS, VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_BOX);
			cSheet.Draw(pcDriven, &cBox, sMiddle.x - VEHICLE_WHOLE_BOX_X, sMiddle.y - VEHICLE_WHOLE_BOX_Y);
		}
		CutSheet(&cSheet, &sSheet, uiThing);
		cSheet.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A thing's pictures, from a sheet of all its turns.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::CutSheet(CColourPicture* pcSheet, SPropSheet* psSheet, size uiThing)
{
	SPropPicture*	apsParts[PROP_PARTS];
	SInt32Vec2		asPlaces[PROP_PARTS];
	int32			iParts;
	int32			iTurn;
	int32			i;

	for (iTurn = 0; iTurn < psSheet->iTurns; iTurn++)
	{
		iParts = GetParts(uiThing, psSheet->auiTurns[iTurn], apsParts, asPlaces);
		for (i = 0; i < iParts; i++)
		{
			asPlaces[i].Init(asPlaces[i].x + psSheet->asCorners[iTurn].x, asPlaces[i].y + psSheet->asCorners[iTurn].y);
		}
		CutOut(pcSheet, apsParts, asPlaces, iParts);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pictures of one turn from where they are on the sheet.  A pixel is
// the nearer part's where its guide is, or else the farther one's; one
// outside both guides is the part's whose guide is beside it.  What the
// nearer part hides of the other stays as its guide has it.
//
//////////////////////////////////////////////////////////////////////////
void CPropPictures::CutOut(CColourPicture* pcSheet, SPropPicture** apsParts, SInt32Vec2* asPlaces, int32 iParts)
{
	CDepthPicture	acOwners[2];	//The part each pixel is of, counted from 1.
	CDepthPicture*	pcFrom;
	CDepthPicture*	pcTo;
	CColourPicture*	pcColours;
	uint16			uiOwner;
	int32			iPasses;
	int32			iPass;
	int32			i;
	int32			x;
	int32			y;

	acOwners[0].Init(pcSheet->GetWidth(), pcSheet->GetHeight());
	acOwners[1].Init(pcSheet->GetWidth(), pcSheet->GetHeight());
	for (i = 0; i < iParts; i++)
	{
		pcColours = &apsParts[i]->cColours;
		for (y = 0; y < pcColours->GetHeight(); y++)
		{
			for (x = 0; x < pcColours->GetWidth(); x++)
			{
				if (pcColours->Get(x, y) != COLOUR_CLEAR)
				{
					acOwners[0].Set(asPlaces[i].x + x, asPlaces[i].y + y, (uint16)(i + 1));
				}
			}
		}
	}
	iPasses = (iParts > 1) ? PROP_PICTURE_SIDE + PROP_PICTURE_TOP : 0;
	for (iPass = 0; iPass < iPasses; iPass++)
	{
		pcFrom = &acOwners[iPass & 1];
		pcTo = &acOwners[1 - (iPass & 1)];
		for (y = 0; y < pcSheet->GetHeight(); y++)
		{
			for (x = 0; x < pcSheet->GetWidth(); x++)
			{
				uiOwner = pcFrom->Get(x, y);
				uiOwner = (uiOwner != 0) ? uiOwner : pcFrom->Get(x, y + 1);
				uiOwner = (uiOwner != 0) ? uiOwner : pcFrom->Get(x - 1, y);
				uiOwner = (uiOwner != 0) ? uiOwner : pcFrom->Get(x + 1, y);
				uiOwner = (uiOwner != 0) ? uiOwner : pcFrom->Get(x, y - 1);
				pcTo->Set(x, y, uiOwner);
			}
		}
	}

	for (i = 0; i < iParts; i++)
	{
		pcColours = &apsParts[i]->cColours;
		for (y = 0; y < pcColours->GetHeight(); y++)
		{
			for (x = 0; x < pcColours->GetWidth(); x++)
			{
				uiOwner = acOwners[iPasses & 1].Get(asPlaces[i].x + x, asPlaces[i].y + y);
				if ((iParts == 1) || (uiOwner == i + 1))
				{
					pcColours->Set(x, y, pcSheet->Get(asPlaces[i].x + x, asPlaces[i].y + y));
				}
			}
		}
		apsParts[i]->bFinished = true;
	}
	acOwners[1].Kill();
	acOwners[0].Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The sheets of guides of what isn't finished, into the folder PropGuides,
// and a line for everything.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPictures::WriteForPainting(CCityGrid* pcGrid, CChars* pszList)
{
	CFileUtil		cFileUtil;
	CColourPicture	cSheet;
	CChars			szFileName;
	SPropThing*		psThing;
	SCityRegion*	psRegion;
	uint32			auiUses[PR_Max];
	bool			bFinished;
	bool			bResult;
	size			uiPlaced;
	size			ui;

	memset(auiUses, 0, sizeof(auiUses));
	for (ui = 0; ui < pcGrid->NumRegions(); ui++)
	{
		psRegion = pcGrid->GetRegion(ui);
		for (uiPlaced = 0; uiPlaced < psRegion->asProps.NumElements(); uiPlaced++)
		{
			auiUses[psRegion->asProps.Get(uiPlaced)->uiProp]++;
		}
	}

	szFileName.Init(mszDirectory.Text());
	szFileName.Append(_FS_ "PropGuides");
	cFileUtil.TouchDir(szFileName.Text());
	bResult = cFileUtil.IsDirectory(szFileName.Text());
	szFileName.Kill();
	cSheet.Init();
	for (ui = 0; bResult && (ui < masThings.NumElements()); ui++)
	{
		psThing = masThings.Get(ui);
		bFinished = Get(Find(psThing->uiProp, 0))->bFinished;
		pszList->Append(psThing->szName)->Append(bFinished ? " finished " : " to make ")->Append(auiUses[psThing->uiProp])->Append(" times\n");
		GetFileName(&szFileName, "PropGuides", ui);
		if (!bFinished)
		{
			DrawSheet(&cSheet, ui);
			bResult = cSheet.Save(szFileName.Text());
		}
		else if (cFileUtil.Exists(szFileName.Text()))
		{
			bResult = cFileUtil.Delete(szFileName.Text());
		}
		szFileName.Kill();
	}
	cSheet.Kill();
	return bResult;
}

