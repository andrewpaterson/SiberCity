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
#include "BaseLib/Noise.h"
#include "AreaGrass.h"
#include "CityAir.h"


#define GRASS_FELT_AT		3			//Fine cells over the ground that it feels the wind.
#define GRASS_FLAT_OUT		8.5f		//Metres a second that blow it as far as it goes.
#define GRASS_STEPS			6			//How far it leans is one of so many, or it would creep.
#define GRASS_BENT			.42f		//How far the top of the longest blade goes, of its length, and
#define GRASS_CURVE			1.25f		//how much more of that is at its top than all the way up.
#define GRASS_LOWER			.45f		//How far down it comes, of how far it goes.
#define GUST_LARGE			4.0f		//Metres from one of the small gusts to the next, and
#define GUST_SMALL			2.0f		//the smallest ones.
#define GUST_LARGE_PART		.65f
#define GUST_SLOWEST		2.0f		//Metres a second that they roll.
#define GUST_SETTLES		1.0f		//Seconds that they take to roll another way.
#define GUST_LONGEST_STEP	250			//Milliseconds.  After longer than this nobody's been looking.
#define GRASS_CALM			.25f		//How strong the wind is between them, of what it is,
#define GRASS_GUST			1.9f		//and how much more in the middle of one.
#define EDGE_LEAST_UP		3			//Rows over its foot that a blade has at least, to be one of those along an edge.
#define EDGE_ROWS			3			//Pixels that their feet are along.
#define CREST_GROUND		2			//Pixels down from the top of a bank to its grass, past its outline.
#define CREST_LEVEL			2			//Fine cells: ground that's less than so much higher or lower than a bank's top goes on from it.
#define LEAN_PARTS			256
#define BEND_PARTS			256
#define GRASS_SHARED		8			//Game cells that a thread takes at a time.


//How far each row of a blade goes when it's blown flat out, in BEND_PARTS of a pixel, for every length that the longest of a kind can have.
struct SBladeBends
{
	int32	aaiBends[BLADE_LONGEST + 1][BLADE_LONGEST];

	SBladeBends(void);
};
static const SBladeBends	gsBends;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SBladeBends::SBladeBends(void)
{
	int32	iLong;
	int32	iUp;

	for (iLong = 0; iLong <= BLADE_LONGEST; iLong++)
	{
		for (iUp = 0; iUp < BLADE_LONGEST; iUp++)
		{
			aaiBends[iLong][iUp] = (iLong == 0) ? 0 : (int32)(iLong * GRASS_BENT * powf(fminf((float32)iUp / iLong, 1.0f), GRASS_CURVE) * BEND_PARTS + .5f);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::Init(CCityGrid* pcGrid, CPictureStore* pcStore)
{
	mpcGrid = pcGrid;
	mpcStore = pcStore;
	mapsPictures.Init();
	masCells.Init();
	masLeans.Init();
	masWinds.Init();
	msWinds.Init(0, 0);
	miWindsAcross = 0;
	msRolled.Init(0.0f, 0.0f);
	msRolling.Init(0.0f, 0.0f);
	miRolled = -1;
	mpcAir = NULL;
	miMilliseconds = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::Kill(void)
{
	SGrassPicture*	psPicture;
	size			ui;

	for (ui = 0; ui < mapsPictures.NumElements(); ui++)
	{
		psPicture = mapsPictures.GetPtr(ui);
		if (psPicture != NULL)
		{
			psPicture->asPixels.Kill();
			psPicture->asBlades.Kill();
			free(psPicture);
		}
	}
	masWinds.Kill();
	masLeans.Kill();
	masCells.Kill();
	mapsPictures.Kill();
	mpcStore = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::Clear(void)
{
	masCells.ReInit();
	masLeans.ReInit();
	masWinds.ReInit();
}
size CAreaGrass::NumCells(void) const { return masCells.NumElements(); }
size CAreaGrass::NumBlades(void) const { return masLeans.NumElements(); }
SBladeLean* CAreaGrass::GetLean(size uiBlade) { return masLeans.Get(uiBlade); }


//////////////////////////////////////////////////////////////////////////
//
// One that's on the grass: something else can stand in the same game cell.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::AddBlade(SGrassPicture* psDest, size uiPicture, const SFinePattern* psTurned, const SGroundBlade* psFrom, bool bBlueFirst)
{
	SGrassBlade	sBlade;
	SFacadeLook	sLook;
	int32		iAcross;
	int32		iDown;
	int32		x;
	int32		y;
	int32		z;

	iAcross = 2 * psFrom->iX + 1 - GROUND_WIDTH;		//As CGroundBlades has it.
	iDown = 2 * (2 * psFrom->iY + 1);
	x = Lesser(Greater((iDown + iAcross) * PATTERN_SIZE / (2 * GROUND_WIDTH), 0), PATTERN_SIZE - 1);
	y = Lesser(Greater((iDown - iAcross) * PATTERN_SIZE / (2 * GROUND_WIDTH), 0), PATTERN_SIZE - 1);
	for (z = PATTERN_SIZE - 1; (z > 0) && (psTurned->auiKinds[GetFineIndex(x, y, z)] == FK_Air); z--)
	{
	}
	mpcStore->GetMadeLook(&sLook, uiPicture);
	if (psTurned->auiKinds[GetFineIndex(x, y, z)] != sLook.uiLaidKind)
	{
		return;
	}
	sBlade.iX = psFrom->iX;
	sBlade.iY = (int16)(mpcStore->GetSize(uiPicture).y - GROUND_HEIGHT - (z + 1) * FINE_HEIGHT + psFrom->iY);
	sBlade.iDepth = (2 * psFrom->iY + 1) * PATTERN_SIZE * DEPTH_UNITS / GROUND_HEIGHT + 1;
	sBlade.fX = fminf(fmaxf((float32)(iDown + iAcross) / (2 * GROUND_WIDTH), 0.0f), 1.0f);
	sBlade.fY = fminf(fmaxf((float32)(iDown - iAcross) / (2 * GROUND_WIDTH), 0.0f), 1.0f);
	AddPixels(psDest, mpcStore->GetBlades(), psFrom, &sBlade, bBlueFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// Its foot is as near as what the bank's picture shows there, which with how far across that is says where on the bank it is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::AddBankBlade(SGrassPicture* psDest, size uiPicture, CDepthPicture* pcDepths, const SGroundBlade* psFrom, bool bBlueFirst)
{
	SGrassBlade	sBlade;
	float32		fAcross;	//x less y in fine cells, and
	float32		fDown;		//x and y.

	sBlade.iDepth = pcDepths->Get(psFrom->iX, psFrom->iY);
	if (sBlade.iDepth == 0)
	{
		return;
	}
	fAcross = (float32)(psFrom->iX + mpcStore->GetProp(uiPicture)->sCorner.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
	fDown = (float32)(sBlade.iDepth - 1) / DEPTH_UNITS;
	sBlade.iX = psFrom->iX;
	sBlade.iY = psFrom->iY;
	sBlade.fX = fminf(fmaxf((fDown + fAcross) / (2 * PATTERN_SIZE), 0.0f), 1.0f);
	sBlade.fY = fminf(fmaxf((fDown - fAcross) / (2 * PATTERN_SIZE), 0.0f), 1.0f);
	AddPixels(psDest, mpcStore->GetPropBlades(), psFrom, &sBlade, bBlueFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// psBlade has its place already.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::AddPixels(SGrassPicture* psDest, CBlades* pcBlades, const SGroundBlade* psFrom, SGrassBlade* psBlade, bool bBlueFirst)
{
	const SBladePixel*	psPixels;
	SBladePixel			sPixel;
	int32				i;

	psBlade->uiPixels = psFrom->uiPixels;
	psBlade->uiUp = psFrom->uiUp;
	psBlade->uiLong = psFrom->uiLong;
	psBlade->uiFirst = (uint32)psDest->asPixels.NumElements();
	psDest->asBlades.Add(psBlade);
	psPixels = pcBlades->GetPixels(psFrom);
	for (i = 0; i < psFrom->uiPixels; i++)
	{
		sPixel = psPixels[i];
		sPixel.sColour = GetOrderedColour(sPixel.sColour, bBlueFirst);
		psDest->asPixels.Add(&sPixel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Than what's under it, all of it together.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLighter(CBlades* pcBlades, const SGroundBlade* psBlade, ARGB32 sGround)
{
	const SBladePixel*	psPixels;
	int32				iLight;
	int32				i;

	psPixels = pcBlades->GetPixels(psBlade);
	iLight = 0;
	for (i = 0; i < psBlade->uiPixels; i++)
	{
		iLight += GetLightness(psPixels[i].sColour);
	}
	return iLight > GetLightness(sGround) * psBlade->uiPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's another like it along the edge that it's in front of.  A blade that's darker than the ground is only the shade between others, and isn't seen over
// anything else.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaGrass::IsAtEdge(const SGroundBlade* psBlade, size uiPart, int32 iEdges)
{
	if (((iEdges & ((psBlade->iX < GROUND_WIDTH / 2) ? GRASS_EDGE_WEST : GRASS_EDGE_NORTH)) == 0) || (psBlade->uiUp < EDGE_LEAST_UP))
	{
		return false;
	}
	return IsLighter(mpcStore->GetBlades(), psBlade, mpcStore->GetSlabPart(uiPart)[psBlade->iY * GROUND_WIDTH + psBlade->iX]);
}


//////////////////////////////////////////////////////////////////////////
//
// The farthest blades first, which are those along its edges.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::MakePicture(SGrassPicture* psDest, size uiPicture, int32 iEdges, bool bBlueFirst)
{
	CGroundBlades*	pcBlades;
	SGroundBlade	sBlade;
	SFinePattern	sTurned;
	size			uiPart;
	int32			i;

	mpcStore->GetTurned(&sTurned, mpcStore->GetListed(uiPicture));
	pcBlades = mpcStore->GetBlades();
	uiPart = mpcStore->GetMade(uiPicture)->uiSlab - 1;
	for (i = 0; i < pcBlades->NumBlades(uiPart); i++)
	{
		sBlade = pcBlades->GetBlades(uiPart)[i];
		if (IsAtEdge(&sBlade, uiPart, iEdges))
		{
			sBlade.iY = (int16)(abs(2 * sBlade.iX + 1 - GROUND_WIDTH) / 4 + i % EDGE_ROWS);
			AddBlade(psDest, uiPicture, &sTurned, &sBlade, bBlueFirst);
		}
	}
	for (i = 0; i < pcBlades->NumBlades(uiPart); i++)
	{
		AddBlade(psDest, uiPicture, &sTurned, pcBlades->GetBlades(uiPart) + i, bBlueFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Moves it up to the top of the bank as it's seen, if there's to be another like it there.  That's where the bank ends at the back, or if it goes up towards whoever's looking
// it's the front, with nothing of the bank behind it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaGrass::FindCrest(SGroundBlade* psBlade, size uiPicture, CDepthPicture* pcDepths, int32 iEdges)
{
	CColourPicture*	pcColours;
	int32			y;

	if (psBlade->uiUp < EDGE_LEAST_UP)
	{
		return false;
	}
	pcColours = mpcStore->GetColours(uiPicture);
	for (y = 0; (y < psBlade->iY) && (pcColours->Get(psBlade->iX, y) == COLOUR_CLEAR); y++)
	{
	}
	y = Lesser(y + CREST_GROUND, pcColours->GetHeight() - 1);
	if ((pcDepths->Get(psBlade->iX, y) < (PATTERN_SIZE + 1) * DEPTH_UNITS) && ((iEdges & ((psBlade->iX < pcColours->GetWidth() / 2) ? GRASS_EDGE_WEST : GRASS_EDGE_NORTH)) == 0))
	{
		return false;
	}
	psBlade->iY = (int16)y;
	return (pcColours->Get(psBlade->iX, y) != COLOUR_CLEAR) && IsLighter(mpcStore->GetPropBlades(), psBlade, pcColours->Get(psBlade->iX, y));
}


//////////////////////////////////////////////////////////////////////////
//
// The farthest first here too: along its top, and then down it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::MakeBankPicture(SGrassPicture* psDest, size uiPicture, int32 iEdges, bool bBlueFirst)
{
	CPropBlades*	pcBlades;
	CDepthPicture	cDepths;
	SGroundBlade	sBlade;
	size			uiList;
	int32			i;

	cDepths.Init();
	mpcStore->DrawDepths(&cDepths, uiPicture);
	pcBlades = mpcStore->GetPropBlades();
	uiList = uiPicture - mpcStore->NumPatternPictures();
	for (i = 0; i < pcBlades->NumBlades(uiList); i++)
	{
		sBlade = pcBlades->GetBlades(uiList)[i];
		if (FindCrest(&sBlade, uiPicture, &cDepths, iEdges))
		{
			AddBankBlade(psDest, uiPicture, &cDepths, &sBlade, bBlueFirst);
		}
	}
	for (i = 0; i < pcBlades->NumBlades(uiList); i++)
	{
		AddBankBlade(psDest, uiPicture, &cDepths, pcBlades->GetBlades(uiList) + i, bBlueFirst);
	}
	cDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those of its two sides to the back that the same grass doesn't go on past.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaGrass::GetEdges(SInt32Vec2 sCell)
{
	uint16	uiKind;
	int32	iEdges;

	uiKind = mpcGrid->GetGroundKind(sCell.x, sCell.y);
	iEdges = (!mpcGrid->IsInside(sCell.x, sCell.y - 1) || (mpcGrid->GetGroundKind(sCell.x, sCell.y - 1) != uiKind)) ? GRASS_EDGE_NORTH : 0;
	iEdges |= (!mpcGrid->IsInside(sCell.x - 1, sCell.y) || (mpcGrid->GetGroundKind(sCell.x - 1, sCell.y) != uiKind)) ? GRASS_EDGE_WEST : 0;
	return iEdges;
}


//////////////////////////////////////////////////////////////////////////
//
// Of any kind, about that high, or a bank of it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaGrass::IsGrassAt(int32 x, int32 y, int32 iHeight)
{
	SCityProp*	psProp;
	size		uiProps;
	uint16		uiKind;

	if (!mpcGrid->IsInside(x, y))
	{
		return false;
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsBank(psProp->uiProp))
		{
			return IsGrassBank(psProp->uiProp);
		}
	}
	uiKind = mpcGrid->GetGroundKind(x, y);
	return ((uiKind == FK_Grass) || (uiKind == FK_PatchyGrass) || (uiKind == FK_DryGrass)) && (abs(mpcGrid->GetGroundHeight(x, y) - iHeight) < CREST_LEVEL);
}
int32 CAreaGrass::GetBankEdges(SInt32Vec2 sCell, size uiPicture)
{
	int32	iHeight;

	iHeight = mpcGrid->GetGroundHeight(sCell.x, sCell.y) + mpcGrid->GetPropTable()->Get(mpcStore->GetProp(uiPicture)->uiProp)->iHeight;
	return (IsGrassAt(sCell.x, sCell.y - 1, iHeight) ? 0 : GRASS_EDGE_NORTH) | (IsGrassAt(sCell.x - 1, sCell.y, iHeight) ? 0 : GRASS_EDGE_WEST);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SGrassPicture* CAreaGrass::GetPicture(size uiPicture, int32 iEdges, bool bBlueFirst)
{
	SGrassPicture*	psPicture;
	size			uiIndex;

	uiIndex = uiPicture * GRASS_EDGES + iEdges;
	while (mapsPictures.NumElements() <= uiIndex)
	{
		mapsPictures.Add(NULL);
	}
	psPicture = mapsPictures.GetPtr(uiIndex);
	if (psPicture == NULL)
	{
		psPicture = (SGrassPicture*)malloc(sizeof(SGrassPicture));
		psPicture->asBlades.Init();
		psPicture->asPixels.Init();
		if (mpcStore->IsProp(uiPicture))
		{
			MakeBankPicture(psPicture, uiPicture, iEdges, bBlueFirst);
		}
		else
		{
			MakePicture(psPicture, uiPicture, iEdges, bBlueFirst);
		}
		mapsPictures.SetPtr(uiIndex, psPicture);
	}
	return psPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// What's shown there grows, if there's grass on it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::Add(size uiPicture, size uiShown, SInt32Vec2 sCell, CAreaDrawer* pcDrawer)
{
	SGrassCell	sGrass;
	SBladeLean	sUpright;
	SAreaLook*	psLook;
	size		ui;

	if (!mpcStore->HasBlades(uiPicture))
	{
		return;
	}
	sGrass.psPicture = GetPicture(uiPicture, mpcStore->IsProp(uiPicture) ? GetBankEdges(sCell, uiPicture) : GetEdges(sCell), pcDrawer->IsBlueFirst());
	sGrass.sCell = sCell;
	sGrass.uiFirst = masLeans.NumElements();
	sUpright.iAcross = 0;
	sUpright.iDown = 0;
	for (ui = 0; ui < sGrass.psPicture->asBlades.NumElements(); ui++)
	{
		masLeans.Add(&sUpright);
	}
	psLook = pcDrawer->GetLook(uiShown);
	psLook->pcGrowing = this;
	psLook->uiGrowing = masCells.NumElements();
	masCells.Add(&sGrass);
}


//////////////////////////////////////////////////////////////////////////
//
// In the first of the four game cells round it with no building, as there's no wind in one.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CAreaGrass::GetWindPlace(SInt32Vec2 sWind)
{
	int32	x;
	int32	y;
	int32	i;

	x = Lesser(sWind.x * GRASS_WIND_CELLS, mpcGrid->GetWidth() - 1);
	y = Lesser(sWind.y * GRASS_WIND_CELLS, mpcGrid->GetDepth() - 1);
	for (i = 0; i < 4; i++)
	{
		if (mpcGrid->IsInside(x - i % 2, y - i / 2) && (mpcGrid->GetLevels(x - i % 2, y - i / 2) <= mpcGrid->GetGroundLevel(x - i % 2, y - i / 2) + 1))
		{
			x -= i % 2;
			y -= i / 2;
			break;
		}
	}
	return SInt32Vec3(x * PATTERN_SIZE + PATTERN_SIZE / 2, y * PATTERN_SIZE + PATTERN_SIZE / 2, mpcGrid->GetGroundHeight(x, y) + GRASS_FELT_AT);
}


//////////////////////////////////////////////////////////////////////////
//
// The places round all of the grass that the wind has to be asked for, once it's all been added.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::FindWinds(void)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SInt32Vec2	sWind;
	SGrassWind*	psWind;
	size		ui;
	int32		i;

	masWinds.ReInit();
	if (masCells.IsEmpty())
	{
		return;
	}
	sFrom.Init(masCells.Get(0)->sCell.x / GRASS_WIND_CELLS, masCells.Get(0)->sCell.y / GRASS_WIND_CELLS);
	sTo = sFrom;
	for (ui = 1; ui < masCells.NumElements(); ui++)
	{
		sWind.Init(masCells.Get(ui)->sCell.x / GRASS_WIND_CELLS, masCells.Get(ui)->sCell.y / GRASS_WIND_CELLS);
		sFrom.Init(Lesser(sFrom.x, sWind.x), Lesser(sFrom.y, sWind.y));
		sTo.Init(Greater(sTo.x, sWind.x), Greater(sTo.y, sWind.y));
	}
	msWinds = sFrom;
	miWindsAcross = sTo.x - sFrom.x + 2;
	masWinds.AddNum((size)miWindsAcross * (sTo.y - sFrom.y + 2));
	for (ui = 0; ui < masWinds.NumElements(); ui++)
	{
		masWinds.Get(ui)->bWanted = false;
		masWinds.Get(ui)->sWind.Init(0.0f, 0.0f);
	}
	for (ui = 0; ui < masCells.NumElements(); ui++)
	{
		for (i = 0; i < 4; i++)
		{
			sWind.Init(masCells.Get(ui)->sCell.x / GRASS_WIND_CELLS + i % 2, masCells.Get(ui)->sCell.y / GRASS_WIND_CELLS + i / 2);
			psWind = masWinds.Get((size)(sWind.y - msWinds.y) * miWindsAcross + (sWind.x - msWinds.x));
			if (!psWind->bWanted)
			{
				psWind->bWanted = true;
				psWind->sPlace = GetWindPlace(sWind);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::FeelWind(size uiWind)
{
	SGrassWind*	psWind;

	psWind = masWinds.Get(uiWind);
	if (psWind->bWanted)
	{
		psWind->sWind = mpcAir->GetWind(psWind->sPlace, miMilliseconds);
	}
}
static void FeelGrassWinds(void* pvGrass, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaGrass*)pvGrass)->FeelWind(ui);
	}
}
static void LeanGrassCells(void* pvGrass, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CAreaGrass*)pvGrass)->LeanCell(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The small gusts go the way that the wind does over all of the grass, and turn slowly when it does: where they've been stays as it was.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::Roll(int64 iMilliseconds)
{
	SFloat32Vec2	sMean;
	size			ui;
	float32			fSpeed;
	float32			fFaster;
	float32			fSeconds;
	float32			fTurned;
	int32			iWinds;

	sMean.Init(0.0f, 0.0f);
	iWinds = 0;
	for (ui = 0; ui < masWinds.NumElements(); ui++)
	{
		if (masWinds.Get(ui)->bWanted)
		{
			sMean.x += masWinds.Get(ui)->sWind.x;
			sMean.y += masWinds.Get(ui)->sWind.y;
			iWinds++;
		}
	}
	fSpeed = (iWinds == 0) ? 0.0f : sqrtf(sMean.x * sMean.x + sMean.y * sMean.y) / iWinds;
	if (fSpeed > 0.0f)
	{
		fFaster = fmaxf(fSpeed, GUST_SLOWEST) / (fSpeed * iWinds);
		sMean.Init(sMean.x * fFaster, sMean.y * fFaster);
	}
	else
	{
		sMean = msRolling;
	}
	if ((miRolled < 0) || (iMilliseconds < miRolled) || (iMilliseconds > miRolled + GUST_LONGEST_STEP))
	{
		msRolling = sMean;
	}
	else
	{
		fSeconds = (float32)(iMilliseconds - miRolled) / 1000.0f;
		fTurned = fminf(fSeconds / GUST_SETTLES, 1.0f);
		msRolling.Init(msRolling.x + (sMean.x - msRolling.x) * fTurned, msRolling.y + (sMean.y - msRolling.y) * fTurned);
		msRolled.Init(msRolled.x + msRolling.x * fSeconds, msRolled.y + msRolling.y * fSeconds);
	}
	miRolled = iMilliseconds;
}


//////////////////////////////////////////////////////////////////////////
//
// How the wind has it when the area's next drawn.  It's after the air's been moved to then.  pcThreads may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::Lean(CCityAir* pcAir, int64 iMilliseconds, CCityThreads* pcThreads)
{
	mpcAir = pcAir;
	miMilliseconds = iMilliseconds;
	ShareAmong(pcThreads, FeelGrassWinds, this, masWinds.NumElements(), GRASS_SHARED);
	Roll(iMilliseconds);
	ShareAmong(pcThreads, LeanGrassCells, this, masCells.NumElements(), GRASS_SHARED);
	mpcAir = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// 0 up to fFrom, 1 from fTo, and smoothly between.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetSmooth(float32 fFrom, float32 fTo, float32 f)
{
	f = fminf(fmaxf((f - fFrom) / (fTo - fFrom), 0.0f), 1.0f);
	return f * f * (3.0f - 2.0f * f);
}


//////////////////////////////////////////////////////////////////////////
//
// From one place a unit apart to the next, 0 to 1.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetPlaceNoise(float32 fX, float32 fY, int32 iSeed)
{
	float32	fLeft;
	float32	fRight;
	float32	fPart;
	int32	x;
	int32	y;

	x = (int32)floorf(fX);
	y = (int32)floorf(fY);
	fPart = GetSmooth(0.0f, 1.0f, fY - y);
	fLeft = NoiseHashUnit(NoiseHash(x, y, 0, (uint32)iSeed)) * (1.0f - fPart) + NoiseHashUnit(NoiseHash(x, y + 1, 0, (uint32)iSeed)) * fPart;
	fRight = NoiseHashUnit(NoiseHash(x + 1, y, 0, (uint32)iSeed)) * (1.0f - fPart) + NoiseHashUnit(NoiseHash(x + 1, y + 1, 0, (uint32)iSeed)) * fPart;
	fPart = GetSmooth(0.0f, 1.0f, fX - x);
	return fLeft * (1.0f - fPart) + fRight * fPart;
}


//////////////////////////////////////////////////////////////////////////
//
// How strong the small gusts have the wind at a place in the city, in metres, of what it is there.
//
//////////////////////////////////////////////////////////////////////////
float32 CAreaGrass::GetGust(float32 fX, float32 fY)
{
	float32	fGust;

	fX -= msRolled.x;
	fY -= msRolled.y;
	fGust = GetPlaceNoise(fX / GUST_LARGE, fY / GUST_LARGE, 1) * GUST_LARGE_PART + GetPlaceNoise(fX / GUST_SMALL, fY / GUST_SMALL, 2) * (1.0f - GUST_LARGE_PART);
	return GRASS_CALM + GRASS_GUST * GetSmooth(.3f, .8f, fGust);
}


//////////////////////////////////////////////////////////////////////////
//
// One thread's: each blade of one game cell.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::LeanCell(size uiCell)
{
	const SGrassCell*	psCell;
	const SGrassBlade*	psBlade;
	const SGrassWind*	psWind;		//The first of the four round it.
	SBladeLean*			psLean;
	SFloat32Vec2		sPlace;		//From there, in what's between them.
	SFloat32Vec2		sWind;
	size				ui;
	float32				fSpeed;
	float32				fLean;
	float32				fPart;
	int32				i;

	psCell = masCells.Get(uiCell);
	psWind = masWinds.Get((size)(psCell->sCell.y / GRASS_WIND_CELLS - msWinds.y) * miWindsAcross + (psCell->sCell.x / GRASS_WIND_CELLS - msWinds.x));
	for (ui = 0; ui < psCell->psPicture->asBlades.NumElements(); ui++)
	{
		psBlade = psCell->psPicture->asBlades.Get(ui);
		psLean = masLeans.Get(psCell->uiFirst + ui);
		sPlace.Init((psCell->sCell.x % GRASS_WIND_CELLS + psBlade->fX) / GRASS_WIND_CELLS, (psCell->sCell.y % GRASS_WIND_CELLS + psBlade->fY) / GRASS_WIND_CELLS);
		sWind.Init(0.0f, 0.0f);
		for (i = 0; i < 4; i++)
		{
			fPart = ((i % 2 == 0) ? (1.0f - sPlace.x) : sPlace.x) * ((i / 2 == 0) ? (1.0f - sPlace.y) : sPlace.y);
			sWind.x += psWind[i % 2 + i / 2 * miWindsAcross].sWind.x * fPart;
			sWind.y += psWind[i % 2 + i / 2 * miWindsAcross].sWind.y * fPart;
		}
		fSpeed = sqrtf(sWind.x * sWind.x + sWind.y * sWind.y);
		fLean = GetSmooth(0.0f, GRASS_FLAT_OUT, fSpeed) * GetGust((psCell->sCell.x + psBlade->fX) * CELL_METRES, (psCell->sCell.y + psBlade->fY) * CELL_METRES);
		fLean = floorf(fminf(fLean, 1.0f) * GRASS_STEPS + .5f) / GRASS_STEPS;
		if (fLean <= 0.0f)
		{
			psLean->iAcross = 0;
			psLean->iDown = 0;
			continue;
		}
		fPart = fLean * (float32)M_SQRT1_2 / fSpeed;
		psLean->iAcross = (int16)floorf((sWind.x - sWind.y) * fPart * LEAN_PARTS + .5f);
		psLean->iDown = (int16)floorf(((sWind.x + sWind.y) * fPart / 2 + fLean * fLean * GRASS_LOWER) * LEAN_PARTS + .5f);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where it isn't behind what's there.
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::DrawBlade(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, const SGrassPicture* psPicture, const SGrassBlade* psBlade, const SBladeLean* psLean)
{
	const SBladePixel*	psPixel;
	const SBladePixel*	psEnd;
	const int32*		piBends;
	size				uiAt;
	int32				x;
	int32				y;

	piBends = gsBends.aaiBends[psBlade->uiLong];
	psPixel = psPicture->asPixels.GetData() + psBlade->uiFirst;
	psEnd = psPixel + psBlade->uiPixels;
	for (; psPixel < psEnd; psPixel++)
	{
		x = sPlace.x + psPixel->iAcross + ((piBends[psPixel->uiUp] * psLean->iAcross + LEAN_PARTS * BEND_PARTS / 2) >> 16);
		y = sPlace.y - psPixel->uiUp + ((piBends[psPixel->uiUp] * psLean->iDown + LEAN_PARTS * BEND_PARTS / 2) >> 16);
		if ((x < 0) || (x >= psRows->iWidth) || (y < psRows->iTop) || (y >= psRows->iEnd))
		{
			continue;
		}
		uiAt = (size)y * psRows->iWidth + x;
		if (psRows->piDepths[uiAt] <= iDepth + DEPTH_UNITS / 2)
		{
			psRows->puiColours[uiAt] = psPixel->sColour;
			psRows->piDepths[uiAt] = iDepth;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaGrass::DrawRows(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, size uiGrowing)
{
	const SGrassCell*	psCell;
	const SGrassBlade*	psBlade;
	SInt32Vec2			sFoot;
	size				ui;

	psCell = masCells.Get(uiGrowing);
	for (ui = 0; ui < psCell->psPicture->asBlades.NumElements(); ui++)
	{
		psBlade = psCell->psPicture->asBlades.Get(ui);
		sFoot.Init(sPlace.x + psBlade->iX, sPlace.y + psBlade->iY);
		if ((sFoot.y >= psRows->iTop) && (sFoot.y - psBlade->uiUp - 2 < psRows->iEnd))		//Leaning away takes one a little farther up.
		{
			DrawBlade(psRows, sFoot, iDepth + psBlade->iDepth, psCell->psPicture, psBlade, masLeans.Get(psCell->uiFirst + ui));
		}
	}
}

