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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/TextFile.h"
#include "AreaSways.h"
#include "PropBoxes.h"


#define SWAY_FELT_AT	0.6f	//How high up it something feels the wind, of how high it is.
#define HEDGE_FELT_AT	3		//The same for a hedge, in fine cells.
#define SWAY_STIRRED_AT	8		//How far from its middle it feels what goes by, in fine cells.


//The city's air, as what sways asks for it.
class CAirSwayWind : public CSwayWind
{
public:
	CCityAir*	mpcAir;		//May be NULL, for none.

	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CAirSwayWind::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds) { return (mpcAir != NULL) ? mpcAir->GetWind(sPlace, iMilliseconds) : SFloat32Vec2(0.0f, 0.0f); }


//////////////////////////////////////////////////////////////////////////
//
// Everything that has its layers in a file sways.  None of them's read yet.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::Init(CCityGrid* pcGrid, CPictureStore* pcStore, const char* szPictures)
{
	CArrayChars	aszNames;
	CFileUtil	cFileUtil;
	CChars		szName;
	int32		iNone;
	size		ui;

	mpcGrid = pcGrid;
	mpcStore = pcStore;
	mpcAir = NULL;
	miMilliseconds = 0;
	mbBlueFirst = false;
	mapsKinds.Init();
	maiKinds.Init();
	mapsSways.Init();
	mcPlaces.Init();
	mcNothing.Init();
	mszFolder.Init(szPictures);
	mszFolder.Append(_FS_ SWAY_FOLDER);
	iNone = -1;
	for (ui = 0; ui < PR_Max; ui++)
	{
		maiKinds.Add(&iNone);
	}
	aszNames.Init();
	cFileUtil.FindFilesWithExtension(mszFolder.Text(), "txt", &aszNames);
	for (ui = 0; ui < aszNames.NumElements(); ui++)
	{
		szName.Init(aszNames.GetText(ui));
		szName.RemoveFromEnd(4);
		AddKind((FindLastPathSeparator(szName.Text()) != NULL) ? FindLastPathSeparator(szName.Text()) + 1 : szName.Text());
		szName.Kill();
	}
	aszNames.Kill();
	for (ui = 0; ui < NumHangingParts(); ui++)
	{
		if (*maiKinds.Get(GetHangingPart(ui)->uiProp) == -1)
		{
			AddKind(GetHangingPart(ui)->uiProp, false, SWF_Hanging, 0, 1);
		}
	}
	for (ui = 0; ui < NumSmallPlants(); ui++)
	{
		AddKind(GetSmallPlant(ui)->uiProp, GetSmallPlant(ui)->bBare, SWF_Plant, ui, 1);
	}
	for (ui = 0; ui < PR_Max; ui++)
	{
		if (IsHedge((uint16)ui) || IsFlowerBed((uint16)ui))
		{
			AddKind((uint16)ui, false, IsHedge((uint16)ui) ? SWF_Hedge : SWF_Bed, 0, 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::Kill(void)
{
	SSwayKind*	psKind;
	size		ui;
	int32		i;

	for (ui = 0; ui < mapsSways.NumElements(); ui++)
	{
		KillSway(mapsSways.GetPtr(ui));
	}
	for (ui = 0; ui < mapsKinds.NumElements(); ui++)
	{
		psKind = mapsKinds.GetPtr(ui);
		for (i = 0; (psKind->eMade == SKM_Made) && (i < SWAY_TURNS); i++)
		{
			psKind->acViews[i].Kill();
		}
		SafeFree(psKind);
	}
	mcNothing.Kill();
	mcPlaces.Kill();
	mapsSways.Kill();
	maiKinds.Kill();
	mapsKinds.Kill();
	mszFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every prop that's a part of what has that name.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::AddKind(const char* szName)
{
	const SBoxedThing*	psThing;
	uint16				uiProp;

	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		psThing = GetBoxedThing(uiProp);
		if ((psThing != NULL) && (psThing->uiProp == uiProp) && (psThing->iWide * psThing->iDeep <= SWAY_PARTS) && (strcmp(psThing->szName, szName) == 0))
		{
			AddKind(uiProp, strstr(szName, " dead") != NULL, SWF_Files, 0, psThing->iWide * psThing->iDeep);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::AddKind(uint16 uiProp, bool bBare, ESwayFrom eFrom, size uiPlant, int32 iParts)
{
	SSwayKind*	psKind;
	int32		i;

	psKind = NewMalloc<SSwayKind>();
	psKind->uiProp = uiProp;
	psKind->bBare = bBare;
	psKind->eFrom = eFrom;
	psKind->uiPlant = uiPlant;
	psKind->eMade = SKM_No;
	for (i = 0; i < iParts; i++)
	{
		*maiKinds.Get((size)uiProp + i) = (int32)mapsKinds.NumElements();
	}
	mapsKinds.Add(psKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaSways::NumKinds(void) const { return mapsKinds.NumElements(); }
size CAreaSways::NumSways(void) const { return mapsSways.NumElements(); }
SAreaSway* CAreaSways::GetSway(size uiSway) { return mapsSways.GetPtr(uiSway); }


//////////////////////////////////////////////////////////////////////////
//
// Which of its thing's game cells a prop is in.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CAreaSways::GetPart(uint16 uiProp, uint8 uiTurn)
{
	const SBoxedThing*	psThing;
	SInt32Vec2			sSize;
	int32				x;
	int32				y;

	psThing = GetBoxedThing(uiProp);
	if (psThing == NULL)
	{
		return SInt32Vec2(0, 0);		//The oldest have no boxes, and are in one game cell.
	}
	sSize = GetThingSize(uiProp, uiTurn);
	for (y = 0; y < sSize.y; y++)
	{
		for (x = 0; x < sSize.x; x++)
		{
			if (GetThingPart(psThing->uiProp, uiTurn, x, y) == uiProp)
			{
				return SInt32Vec2(x, y);
			}
		}
	}
	return SInt32Vec2(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::CutOwn(SSwayKind* psKind, uint8 uiTurn)
{
	CHangingCutter		cHanging;
	CPlantCutter		cPlant;
	CFlowerBedCutter	cBed;
	CHedgeCutter		cHedge;
	const SPropShape*	psShape;
	CDepthPicture		cDepths;
	CPropPictures*		pcPictures;
	SInt32Vec2			sHome;
	size				uiPicture;

	pcPictures = mpcStore->GetPropPictures();
	uiPicture = pcPictures->Find(psKind->uiProp, uiTurn);
	cDepths.Init();
	pcPictures->DrawDepths(&cDepths, uiPicture);
	psShape = mpcGrid->GetPropTable()->Get(psKind->uiProp);
	sHome = psShape->asHomes[uiTurn];
	if (psKind->eFrom == SWF_Hanging)
	{
		cHanging.Cut(&psKind->acViews[uiTurn], pcPictures->Get(uiPicture), &cDepths, sHome);
	}
	else if (psKind->eFrom == SWF_Hedge)
	{
		cHedge.Cut(&psKind->acViews[uiTurn], psShape, uiTurn, IsDeadHedge(psKind->uiProp), pcPictures->Get(uiPicture), &cDepths);
	}
	else if (psKind->eFrom == SWF_Bed)
	{
		cBed.Cut(&psKind->acViews[uiTurn], psShape, uiTurn, pcPictures->Get(uiPicture), &cDepths);
	}
	else
	{
		cPlant.Cut(&psKind->acViews[uiTurn], GetSmallPlant(psKind->uiPlant), pcPictures->Get(uiPicture), &cDepths, sHome);
	}
	cDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's still in it is as near as it is in its props' own pictures.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::SetDepths(SSwayKind* psKind, uint8 uiTurn)
{
	const SPropShape*	psShape;
	SPropPicture*		psPicture;
	CDepthPicture		cDepths;
	CSwayView*			pcView;
	SSwayLayer*			psLayer;
	SInt32Vec2			sSize;
	SInt32Vec2			sAt;		//The part's corner from the thing's, in fine cells, and then
	SInt32Vec2			sFrom;		//where the part's picture is on the thing's.
	uint16				uiProp;
	int32				i;
	int32				iPart;
	int32				x;
	int32				y;

	pcView = &psKind->acViews[uiTurn];
	sSize = GetThingSize(psKind->uiProp, uiTurn);
	for (iPart = 0; iPart < sSize.x * sSize.y; iPart++)
	{
		uiProp = GetThingPart(psKind->uiProp, uiTurn, iPart % sSize.x, iPart / sSize.x);
		psPicture = mpcStore->GetPropPictures()->Get(mpcStore->GetPropPictures()->Find(uiProp, uiTurn));
		psShape = mpcGrid->GetPropTable()->Get(uiProp);
		sAt.Init(iPart % sSize.x * PATTERN_SIZE + psShape->asHomes[uiTurn].x, iPart / sSize.x * PATTERN_SIZE + psShape->asHomes[uiTurn].y);
		sFrom = GetFineScreenPlace(SInt32Vec3(sAt.x, sAt.y, 0));
		sFrom.Init(sFrom.x + psPicture->sCorner.x - pcView->GetCorner().x, sFrom.y + psPicture->sCorner.y - pcView->GetCorner().y);
		cDepths.Init();
		mpcStore->GetPropPictures()->DrawDepths(&cDepths, mpcStore->GetPropPictures()->Find(uiProp, uiTurn));
		for (i = 0; i < pcView->NumLayers(); i++)
		{
			psLayer = pcView->Get(i);
			for (y = psLayer->sCard.y; (psLayer->sPlace.iLayer == SWAY_STILL) && (y < psLayer->sCard.y + psLayer->sSize.y); y++)
			{
				for (x = psLayer->sCard.x; x < psLayer->sCard.x + psLayer->sSize.x; x++)
				{
					if (cDepths.Get(x - sFrom.x, y - sFrom.y) != 0)
					{
						pcView->SetDepth(i, x, y, cDepths.Get(x - sFrom.x, y - sFrom.y) - 1 + (sAt.x + sAt.y) * DEPTH_UNITS);
					}
				}
			}
		}
		cDepths.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One whose file's wrong has no layers, and is drawn as its props are.  Reading a picture makes objects, which only the objects' own thread may.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::ReadKind(SSwayKind* psKind)
{
	CTextFile	cText;
	CChars		szFile;
	bool		bRead;

	if (psKind->eMade != SKM_No)
	{
		return;
	}
	if (psKind->eFrom != SWF_Files)
	{
		psKind->cPlaces.Init();
		psKind->cSheet.Init();
		psKind->eMade = SKM_Read;
		return;
	}
	szFile.Init(mszFolder.Text());
	szFile.Append(_FS_)->Append(GetBoxedThing(psKind->uiProp)->szName)->Append(".txt");
	cText.Init();
	psKind->cPlaces.Init();
	psKind->cSheet.Init();
	bRead = cText.Read(szFile.Text()) && psKind->cPlaces.Read(cText.Text());
	szFile.RemoveFromEnd(4);
	szFile.Append(".png");
	bRead = bRead && psKind->cSheet.LoadSized(szFile.Text(), psKind->cPlaces.GetSheetWide() * SWAY_TURNS, SWAY_SHEET);
	if (!bRead)
	{
		psKind->cPlaces.Kill();
		psKind->cPlaces.Init();
	}
	psKind->eMade = SKM_Read;
	cText.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's, of one that's been read.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::MakeKind(size uiKind)
{
	SSwayKind*	psKind;
	uint8		ui;

	psKind = mapsKinds.GetPtr(uiKind);
	if (psKind->eMade != SKM_Read)
	{
		return;
	}
	for (ui = 0; ui < SWAY_TURNS; ui++)
	{
		if (psKind->eFrom != SWF_Files)
		{
			CutOwn(psKind, ui);
		}
		else
		{
			psKind->acViews[ui].Init(&psKind->cPlaces, &psKind->cSheet, ui);
			SetDepths(psKind, ui);
		}
	}
	psKind->cSheet.Kill();
	psKind->cPlaces.Kill();
	psKind->eMade = SKM_Made;
}


//////////////////////////////////////////////////////////////////////////
//
// One number for what it is and where.  A game cell can be just outside the city, where a tree's first part would be.
//
//////////////////////////////////////////////////////////////////////////
static uint64 GetSwayKey(uint16 uiProp, SInt32Vec3 sCell, uint8 uiTurn)
{
	return (uint64)uiProp << 48 | (uint64)uiTurn << 46 | (uint64)(sCell.z & 0x3fff) << 32 | (uint64)(sCell.y & 0xffff) << 16 | (uint64)(sCell.x & 0xffff);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SAreaSway* CAreaSways::FindSway(SSwayKind* psKind, SInt32Vec3 sCell, uint8 uiTurn)
{
	SAreaSway*	psSway;
	uint32*		puiSway;
	bool		bNew;

	puiSway = mcPlaces.FindOrAdd(GetSwayKey(psKind->uiProp, sCell, uiTurn), &bNew);
	if (!bNew)
	{
		return mapsSways.GetPtr(*puiSway);
	}
	*puiSway = (uint32)mapsSways.NumElements();
	psSway = NewMalloc<SAreaSway>();
	psSway->psKind = psKind;
	psSway->sCell = sCell;
	psSway->uiTurn = uiTurn;
	psSway->iShown = 0;
	psSway->bBegun = false;
	mapsSways.Add(psSway);
	return psSway;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the area's pictures, if it's of something that sways.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::AddShown(CCityArea* pcArea, size uiShown)
{
	SAreaPicture*	psShown;
	SPropPicture*	psProp;
	SAreaSway*		psSway;
	SInt32Vec2		sPart;

	psShown = pcArea->GetShown(uiShown);
	psProp = mpcStore->IsProp(psShown->uiPicture) ? mpcStore->GetProp(psShown->uiPicture) : NULL;
	if ((psProp == NULL) || (*maiKinds.Get(psProp->uiProp) == -1))
	{
		return;
	}
	sPart = GetPart(psProp->uiProp, psProp->uiTurn);
	psSway = FindSway(mapsKinds.GetPtr((size)*maiKinds.Get(psProp->uiProp)), SInt32Vec3(psShown->uiX - sPart.x, psShown->uiY - sPart.y, psShown->uiLevel), psProp->uiTurn);
	if (psSway->iShown < SWAY_PARTS)
	{
		psSway->auiShown[psSway->iShown] = uiShown;
		psSway->iShown++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::KillSway(SAreaSway* psSway)
{
	if (psSway->bBegun)
	{
		psSway->cRuns.Kill();
		psSway->cPicture.Kill();
		psSway->cSprings.Kill();
	}
	SafeFree(psSway);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::DropUnseen(void)
{
	SAreaSway*	psSway;
	uint32		uiAt;
	size		uiKept;
	size		ui;

	uiKept = 0;
	mcPlaces.ReInit();
	for (ui = 0; ui < mapsSways.NumElements(); ui++)
	{
		if (mapsSways.GetPtr(ui)->iShown == 0)
		{
			KillSway(mapsSways.GetPtr(ui));
		}
		else
		{
			psSway = mapsSways.GetPtr(ui);
			uiAt = (uint32)uiKept;
			mapsSways.SetPtr(uiKept, psSway);
			mcPlaces.Put(GetSwayKey(psSway->psKind->uiProp, psSway->sCell, psSway->uiTurn), &uiAt);
			uiKept++;
		}
	}
	mapsSways.Resize(uiKept);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSwayKinds(void* pvSways, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaSways*)pvSways)->MakeKind(ui);
	}
}
static void DrawSways(void* pvSways, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaSways*)pvSways)->DrawSway(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whenever the area's pictures are chosen.  Those that were there and still are go on as they were.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::Find(Ptr<CCityArea> pArea, CCityThreads* pcThreads)
{
	size	ui;

	for (ui = 0; ui < mapsSways.NumElements(); ui++)
	{
		mapsSways.GetPtr(ui)->iShown = 0;
	}
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		AddShown(&pArea, ui);
	}
	DropUnseen();
	for (ui = 0; ui < mapsSways.NumElements(); ui++)
	{
		ReadKind(mapsSways.GetPtr(ui)->psKind);
	}
	ShareAmong(pcThreads, MakeSwayKinds, this, mapsKinds.NumElements(), 1);
	for (ui = 0; ui < mapsSways.NumElements(); ui++)
	{
		Place(&pArea, mapsSways.GetPtr(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where it feels the wind, iHigh over its cell's floor.  A roof's a level of its building, and there's no wind inside one, so what's on it feels what's over
// that.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaSways::GetFeltHeight(SInt32Vec3 sCell, int32 iHigh)
{
	int32	iFelt;
	int32	iOver;

	iFelt = mpcGrid->GetGroundHeight(sCell.x, sCell.y) + sCell.z * PATTERN_SIZE + iHigh;
	iOver = mpcGrid->GetBase(sCell.x, sCell.y) + mpcGrid->GetLevels(sCell.x, sCell.y) * PATTERN_SIZE;
	return ((sCell.z > 0) && (iFelt >= iOver - PATTERN_SIZE)) ? Greater(iFelt, iOver) : iFelt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a piece of a hedge feels the wind at one of its ends, which is a corner of its game cell.  It's in the first of the four cells round there with no
// building, so it's the same for every piece that has an end there.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CAreaSways::GetHedgeEnd(SInt32Vec3 sCell, SInt32Vec2 sEnd)
{
	SInt32Vec2	sCorner;
	SInt32Vec2	sOpen;
	int32		i;

	sCorner.Init(sCell.x + sEnd.x / PATTERN_SIZE, sCell.y + sEnd.y / PATTERN_SIZE);
	for (i = 0; i < 4; i++)
	{
		sOpen.Init(sCorner.x - i % 2, sCorner.y - i / 2);
		if (mpcGrid->IsInside(sOpen.x, sOpen.y) && (mpcGrid->GetLevels(sOpen.x, sOpen.y) <= mpcGrid->GetGroundLevel(sOpen.x, sOpen.y) + 1))
		{
			return SInt32Vec3(sCorner.x * PATTERN_SIZE - i % 2, sCorner.y * PATTERN_SIZE - i / 2, mpcGrid->GetGroundHeight(sOpen.x, sOpen.y) + HEDGE_FELT_AT);
		}
	}
	return SInt32Vec3(sCell.x * PATTERN_SIZE, sCell.y * PATTERN_SIZE, GetFeltHeight(sCell, HEDGE_FELT_AT));
}


//////////////////////////////////////////////////////////////////////////
//
// Where it goes on the area, and its springs if it's new.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::Place(CCityArea* pcArea, SAreaSway* psSway)
{
	SAreaPicture*	psShown;
	SPropPicture*	psProp;
	CSwayView*		pcView;
	SInt32Vec2		sPart;
	SInt32Vec2		sAt;		//The last prop's corner from the thing's, in fine cells.
	SInt32Vec2		sBack;
	SInt32Vec3		sFoot;
	SInt32Vec2		sFirst;		//A hedge's ends.
	SInt32Vec2		sSecond;

	psShown = pcArea->GetShown(psSway->auiShown[psSway->iShown - 1]);
	psProp = mpcStore->GetProp(psShown->uiPicture);
	pcView = &psSway->psKind->acViews[psSway->uiTurn];
	sPart = GetPart(psProp->uiProp, psProp->uiTurn);
	sAt = mpcGrid->GetPropTable()->Get(psProp->uiProp)->asHomes[psProp->uiTurn];
	sAt.Init(sAt.x + sPart.x * PATTERN_SIZE, sAt.y + sPart.y * PATTERN_SIZE);
	sBack = GetFineScreenPlace(SInt32Vec3(sAt.x, sAt.y, 0));
	psSway->sFrom.Init(pcView->GetCorner().x - psProp->sCorner.x - sBack.x - SWAY_BESIDE, pcView->GetCorner().y - psProp->sCorner.y - sBack.y - SWAY_ABOVE);
	psSway->iNear = -(sAt.x + sAt.y) * DEPTH_UNITS - SWAY_BEHIND;
	if (psSway->bBegun)
	{
		return;
	}
	if (psSway->psKind->eFrom == SWF_Hedge)
	{
		GetHedgeEnds(mpcGrid->GetPropTable()->Get(psProp->uiProp), psSway->uiTurn, &sFirst, &sSecond);
		psSway->cSprings.Init(pcView, GetHedgeEnd(psSway->sCell, sFirst), GetHedgeEnd(psSway->sCell, sSecond));
	}
	else
	{
		sFoot.Init(psSway->sCell.x * PATTERN_SIZE + pcView->GetFootDepth() / (DEPTH_UNITS * 2), psSway->sCell.y * PATTERN_SIZE + pcView->GetFootDepth() / (DEPTH_UNITS * 2),
			GetFeltHeight(psSway->sCell, (int32)(pcView->GetHigh() * SWAY_FELT_AT)));
		psSway->cSprings.Init(pcView, sFoot, psSway->psKind->bBare);
	}
	psSway->cPicture.Init();
	psSway->cRuns.Init();
	psSway->bBegun = true;
}


//////////////////////////////////////////////////////////////////////////
//
// How much harder than the wind it blows because of what goes by.  It's felt round it, as the street's air goes round what stands there and is still where it
// does.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CAreaSways::GetStir(SInt32Vec3 sPlace)
{
	SFloat32Vec2	sWind;
	SFloat32Vec2	sAir;
	SFloat32Vec2	sMost;
	SInt32Vec2		sStep;
	uint8			ui;

	sMost.Init(0.0f, 0.0f);
	if (mpcAir == NULL)
	{
		return sMost;
	}
	sWind = mpcAir->GetWind(sPlace, miMilliseconds);
	for (ui = 0; ui < CS_Max; ui++)
	{
		sStep = GetSideStep((ECitySide)ui);
		sAir = mpcAir->GetAir(SInt32Vec3(sPlace.x + sStep.x * SWAY_STIRRED_AT, sPlace.y + sStep.y * SWAY_STIRRED_AT, sPlace.z), miMilliseconds);
		if (sAir.SquareMagnitude() > fmaxf((float32)sMost.SquareMagnitude(), (float32)sWind.SquareMagnitude()))
		{
			sMost = sAir;
		}
	}
	return (sMost.SquareMagnitude() > 0.0f) ? SFloat32Vec2(sMost.x - sWind.x, sMost.y - sWind.y) : sMost;
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::DrawSway(size uiSway)
{
	CAirSwayWind	cWind;
	SFloat32Vec2	asStirs[SWAY_FELT];
	SAreaSway*		psSway;
	int32			i;

	psSway = mapsSways.GetPtr(uiSway);
	for (i = 0; i < psSway->cSprings.NumPlaces(); i++)
	{
		asStirs[i] = GetStir(psSway->cSprings.GetPlace(i));
	}
	cWind.mpcAir = mpcAir;
	psSway->cSprings.MoveTo(&cWind, miMilliseconds, asStirs);
	psSway->cPicture.Draw(&psSway->psKind->acViews[psSway->uiTurn], &psSway->cSprings);
	psSway->cPicture.Make(&psSway->cRuns, mbBlueFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// How the wind has them when the area's next drawn.  It's after the air's been moved to then.
//
//////////////////////////////////////////////////////////////////////////
void CAreaSways::Choose(Ptr<CCityArea> pArea, CCityAir* pcAir, int64 iMilliseconds, CCityThreads* pcThreads)
{
	SAreaSway*	psSway;
	SAreaLook*	psLook;
	size		ui;
	int32		i;

	mpcAir = pcAir;
	miMilliseconds = iMilliseconds;
	mbBlueFirst = pArea->GetDrawer()->IsBlueFirst();
	ShareAmong(pcThreads, DrawSways, this, mapsSways.NumElements(), 1);
	mpcAir = NULL;
	for (ui = 0; ui < mapsSways.NumElements(); ui++)
	{
		psSway = mapsSways.GetPtr(ui);
		for (i = 0; (i < psSway->iShown) && (psSway->psKind->acViews[psSway->uiTurn].NumLayers() > 0); i++)
		{
			psLook = pArea->GetDrawer()->GetLook(psSway->auiShown[i]);
			psLook->pcInstead = &mcNothing;
			if (i == psSway->iShown - 1)
			{
				psLook->pcInstead = &psSway->cRuns;
				psLook->sInstead = psSway->sFrom;
				psLook->iInstead = psSway->iNear;
				psLook->bNearer = (psSway->psKind->eFrom == SWF_Files) && (GetBoxedThing(psSway->psKind->uiProp)->iWide > 1);
			}
		}
	}
}

