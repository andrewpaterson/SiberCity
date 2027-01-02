/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "PythonMath.h"
#include "PropSheets.h"


#define FIRST_WEIGHT		.62		//How much of a painting shows over its model, and of one that's been painted again.
#define TOP_ENDING			" top"
#define AGAIN_WEIGHT		.92
#define MOST_BRIGHTER		42		//How far from its model's a pixel's brightness goes, if the painting doesn't show wholly.
#define RUST				26		//As much redder than its model as this is rust that isn't the model's.
#define RUST_NEAR			3		//Pixels each way whose brightness a rusted one's is taken from.


struct SPropWeight
{
	const char*	szName;
	float64		fWeight;
};


//Those of which more or less than FIRST_WEIGHT shows.
static const SPropWeight	gasFirstWeights[] =
{
	{"big billboard", 1}, {"fish stall", .35}, {"dumpling bar", .45}, {"wall riser", .4}, {"food stall", .7}, {"noodle bar", .7}, {"newsstand", .7}, {"posters", .8}, {"radar dome", .4},
	{"fridge", .3}, {"kitchen counter", .3}, {"kitchen sink", .3}, {"shower", .3}, {"lockers", .4}, {"bath", .3}, {"toilet", .3}, {"washing machine", .3}, {"cooker", .4}, {"long table", .3},
	{"generator", .3}, {"television", .45}, {"television crate", .4}, {"home terminal", .5}, {"sleeping pods", .25}, {"boiler", .25},
	{"safe", .15}, {"water cooler", .2}, {"rolling shelves", .4}, {"chiller", .4}, {"switch rack", .4}, {"cable frame", .35}, {"tube station", .4}, {"left desk", .3}, {"lifted floor", .35},
	{"time clock", .3}, {"tapped cables", .3}, {"board table", .3}, {"pool terminal", .4},
	{"treatment couch", .35}, {"song table", .25}, {"booth table", .25}, {"repair bench", .4}, {"table game", .4}, {"bath pool", .45}, {"stock pots", .4}, {"bar counter", .45}, {"stacked sets", .5},
};


//And than AGAIN_WEIGHT.
static const SPropWeight	gasAgainWeights[] =
{
	{"hot plate", .3}, {"toilet", .3}, {"drinks cabinet", .3}, {"disk drives", .6}, {"billboard", .4}, {"prison cabin", .45},
};


//What's left as it was modelled in some of its turns, and which they are.
static const struct {const char* szName; const char* szTurns;}	gasUnpainted[] =
{
	{"roof hut", "03"}, {"whip aerials", "0"}, {"dipole ring", "0"}, {"home aerials", "03"}, {"comb aerial", "03"}, {"mesh dish", "0"}, {"bar scanner", "0"},
	{"kitchen island", "03"}, {"small fridge", "03"}, {"cupboard", "03"}, {"street bins", "03"}, {"full street bins", "03"},
};


//Those that have the outline they were painted with: what was left clear round them is cut off.
static const char* const	gaszCut[] =
{
	"glowing bonsai", "jellyfish column", "orchid case", "moss picture", "chrome figure", "neon sculpture", "brass rings", "big painting", "stone head", "samurai armour", "old swords", "grand piano",
	"crystal chandelier", "brass planetarium", "jewelled egg", "gold clock", "jade dragon", "porcelain vase", "silver tea set", "meteorite case",
};


static const int32	gaiBesideX[] = {1, -1, 0, 0};
static const int32	gaiBesideY[] = {0, 0, 1, -1};


struct SPixelPlace
{
	int32	x;
	int32	y;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetWeight(const SPropWeight* asWeights, size uiWeights, const char* szName, float64 fElse)
{
	size	ui;

	for (ui = 0; ui < uiWeights; ui++)
	{
		if (strcmp(asWeights[ui].szName, szName) == 0)
		{
			return asWeights[ui].fWeight;
		}
	}
	return fElse;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsUnpainted(const char* szName, int32 iTurn)
{
	size	ui;

	for (ui = 0; ui < sizeof(gasUnpainted) / sizeof(gasUnpainted[0]); ui++)
	{
		if (strcmp(gasUnpainted[ui].szName, szName) == 0)
		{
			return strchr(gasUnpainted[ui].szTurns, '0' + iTurn) != NULL;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCut(const char* szName)
{
	size	ui;

	for (ui = 0; ui < sizeof(gaszCut) / sizeof(char*); ui++)
	{
		if (strcmp(gaszCut[ui], szName) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What another's painted as: the poles at the ends of a street are its others, a table of electronics is the same one under its awning, and a
// full bin is an empty one.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetPaintedAs(const char* szName)
{
	if (strcmp(szName, "market electronics stall") == 0)
	{
		return "market electronics";
	}
	if ((strncmp(szName, "full ", 5) == 0) && (strstr(szName, " bin") != NULL))
	{
		return szName + 5;
	}
	return ((strcmp(szName, "wire pole first") == 0) || (strcmp(szName, "wire pole last") == 0)) ? "wire pole" : szName;
}


//////////////////////////////////////////////////////////////////////////
//
// What's on top of something that's painted without it, as the cloth over a market's table and the heap in a full bin are, has a painting of its own.
//
//////////////////////////////////////////////////////////////////////////
static SPropPainting* GetTopPainting(CPropPaintings* pcPaintings, const char* szName, int32 iTurn)
{
	SPropPainting*	psPainting;
	CChars			szTop;

	szTop.Init(szName);
	szTop.Append(TOP_ENDING);
	psPainting = pcPaintings->Get(szTop.Text(), iTurn);
	szTop.Kill();
	return psPainting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPainted(SPropPainting* psPainting, int32 x, int32 y)
{
	return (x >= psPainting->iLeft) && (y >= psPainting->iTop) && (x < psPainting->iLeft + psPainting->cPicture.GetWidth()) && (y < psPainting->iTop + psPainting->cPicture.GetHeight());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetPainted(SPropPainting* psPainting, int32 x, int32 y)
{
	return psPainting->cPicture.GetPaint(x - psPainting->iLeft, y - psPainting->iTop);
}


//////////////////////////////////////////////////////////////////////////
//
// Lit things and wires are never painted.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPaintable(const SViewPixel* psPixel) { return psPixel->bSeen && !psPixel->bKeep && !psPixel->bWire; }
static bool IsOutlined(CModelView* pcView, int32 x, int32 y) { return pcView->IsEdge(x, y) && !pcView->Get(x, y)->bPlainEdge; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a pixel goes if it's joined to the outside.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLeftClear(CModelView* pcView, SPropPainting* psPainting, int32 x, int32 y)
{
	SViewPixel*	psPixel;

	psPixel = pcView->Get(x, y);
	return (psPixel != NULL) && IsPaintable(psPixel) && IsPainted(psPainting, x, y) && psPainting->cPicture.IsClear(x - psPainting->iLeft, y - psPainting->iTop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RemovePixel(CArrayTemplate<SPixelPlace>* pasPlaces, CModelView* pcView, int32 x, int32 y)
{
	SPixelPlace*	psPlace;

	pcView->Get(x, y)->bSeen = false;
	psPlace = pasPlaces->Add();
	psPlace->x = x;
	psPlace->y = y;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes away what was left clear in its painting, from the outside in.
//
//////////////////////////////////////////////////////////////////////////
static void CutView(CModelView* pcView, SPropPainting* psPainting)
{
	CArrayTemplate<SPixelPlace>	asPlaces;		//Those on the edge first, and then what each of all of them let the outside in to.
	SPixelPlace					sPlace;
	int32						x;
	int32						y;
	int32						i;
	size						ui;

	asPlaces.Init();
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			if (IsLeftClear(pcView, psPainting, x, y) && pcView->IsEdge(x, y))
			{
				RemovePixel(&asPlaces, pcView, x, y);
			}
		}
	}
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		sPlace = *asPlaces.Get(ui);
		for (i = 0; i < 4; i++)
		{
			x = sPlace.x + gaiBesideX[i];
			y = sPlace.y + gaiBesideY[i];
			if (IsLeftClear(pcView, psPainting, x, y))
			{
				RemovePixel(&asPlaces, pcView, x, y);
			}
		}
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetOutline(const SPaint& c) { return Truncate(c.r * .45 + 4, c.g * .45 + 4, c.b * .45 + 4); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void OutlineView(CModelView* pcView)
{
	SViewPixel*	psPixel;
	int32		x;
	int32		y;

	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			psPixel = pcView->Get(x, y);
			if (IsPaintable(psPixel) && IsOutlined(pcView, x, y))
			{
				psPixel->sColour = GetOutline(psPixel->sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint Mix(const SPaint& sOver, const SPaint& sUnder, float64 fOver)
{
	return Truncate(sOver.r * fOver + sUnder.r * (1 - fOver), sOver.g * fOver + sUnder.g * (1 - fOver), sOver.b * fOver + sUnder.b * (1 - fOver));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetDarker(const SPaint& a, const SPaint& b)
{
	return Rgb((a.r < b.r) ? a.r : b.r, (a.g < b.g) ? a.g : b.g, (a.b < b.b) ? a.b : b.b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 Move(int32 iFrom, float64 fBack, float64 fOn) { return ClampByte((int32)(iFrom - fBack + fOn)); }


//////////////////////////////////////////////////////////////////////////
//
// A pixel of a prop's first painting over its model's: no more than so much lighter or darker, and dark still at its edge.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintFirst(const SPaint& sPainted, const SPaint& sModel, float64 fWeight, bool bEdge)
{
	SPaint	sPaint;
	float64	fBrighter;
	float64	fMost;

	sPaint = sPainted;
	fBrighter = GetLuminance(sPaint) - GetLuminance(sModel);
	fMost = (fWeight < 1) ? MOST_BRIGHTER : 999;
	if (fabs(fBrighter) > fMost)
	{
		fMost = (fBrighter > 0) ? fMost : -fMost;
		sPaint = Rgb(Move(sPaint.r, fBrighter, fMost), Move(sPaint.g, fBrighter, fMost), Move(sPaint.b, fBrighter, fMost));
	}
	sPaint = Mix(sPaint, sModel, fWeight);
	return bEdge ? GetDarker(sPaint, Truncate(sModel.r * .5 + 5, sModel.g * .5 + 5, sModel.b * .5 + 5)) : sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsRust(const SPaint& sPainted, const SPaint& sModel)
{
	return ((sPainted.r - sPainted.b) - (sModel.r - sModel.b) > RUST) && (sPainted.r > sPainted.g);
}


//////////////////////////////////////////////////////////////////////////
//
// How much lighter what's round a pixel was painted than it's modelled: the middle one of all that aren't rust.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetLighterRound(CModelView* pcView, SPropPainting* psPainting, int32 x, int32 y)
{
	float64		afLighter[(2 * RUST_NEAR + 1) * (2 * RUST_NEAR + 1)];
	SPaint		sPainted;
	SPaint		sModel;
	float64		fLighter;
	int32		iNum;
	int32		xNear;
	int32		yNear;
	int32		i;

	iNum = 0;
	for (yNear = y - RUST_NEAR; yNear <= y + RUST_NEAR; yNear++)
	{
		for (xNear = x - RUST_NEAR; xNear <= x + RUST_NEAR; xNear++)
		{
			if (!pcView->IsSeen(xNear, yNear) || !IsPainted(psPainting, xNear, yNear))
			{
				continue;
			}
			sPainted = GetPainted(psPainting, xNear, yNear);
			sModel = pcView->Get(xNear, yNear)->sColour;
			if (!IsRust(sPainted, sModel))
			{
				fLighter = GetLuminance(sPainted) / PyGreater(8, GetLuminance(sModel));
				for (i = iNum; (i > 0) && (afLighter[i - 1] > fLighter); i--)
				{
					afLighter[i] = afLighter[i - 1];
				}
				afLighter[i] = fLighter;
				iNum++;
			}
		}
	}
	return (iNum > 0) ? PyGreater(.6, PyLesser(1.3, afLighter[iNum / 2])) : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of what's been painted again. Rust that isn't the model's goes back to its colour, as light as what's round it was
// made.
//
//////////////////////////////////////////////////////////////////////////
static SPaint PaintAgain(CModelView* pcView, SPropPainting* psPainting, int32 x, int32 y, const SPaint& sOutlined, float64 fWeight)
{
	SPaint	sPaint;
	SPaint	sModel;
	float64	fLighter;

	sPaint = GetPainted(psPainting, x, y);
	sModel = pcView->Get(x, y)->sColour;
	if (IsRust(sPaint, sModel))
	{
		fLighter = GetLighterRound(pcView, psPainting, x, y);
		sPaint = Rgb(ClampByte((int32)(sModel.r * fLighter)), ClampByte((int32)(sModel.g * fLighter)), ClampByte((int32)(sModel.b * fLighter)));
	}
	if (IsOutlined(pcView, x, y))
	{
		sPaint = GetDarker(sPaint, Rgb(sOutlined.r + 8, sOutlined.g + 8, sOutlined.b + 8));
	}
	return Mix(sPaint, sOutlined, fWeight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PaintView(CModelView* pcView, const char* szName, int32 iTurn, CPropPaintings* pcPaintings)
{
	SPropPainting*			psPainting;
	SPropPainting*			psOwn;
	SPropPainting*			psTop;
	SViewPixel*				psPixel;
	CArrayTemplate<SPaint>	asPaints;		//As they're to be: each is worked out from how others were.
	SPaint					sPaint;
	float64					fWeight;
	size					ui;
	int32					x;
	int32					y;

	psTop = GetTopPainting(pcPaintings, szName, iTurn);
	psOwn = pcPaintings->Get(szName, iTurn);
	if ((psOwn != NULL) && IsCut(szName))
	{
		CutView(pcView, psOwn);
	}
	psPainting = pcPaintings->Get(GetPaintedAs(szName), iTurn);
	if ((psPainting != NULL) && !psPainting->bAgain && IsUnpainted(szName, iTurn))
	{
		psPainting = NULL;
	}
	if ((psPainting != NULL) && psPainting->bAgain)
	{
		fWeight = GetWeight(gasAgainWeights, sizeof(gasAgainWeights) / sizeof(SPropWeight), szName, AGAIN_WEIGHT);
	}
	else
	{
		fWeight = GetWeight(gasFirstWeights, sizeof(gasFirstWeights) / sizeof(SPropWeight), szName, FIRST_WEIGHT);
	}

	asPaints.Init();
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			psPixel = pcView->Get(x, y);
			sPaint = psPixel->sColour;
			if (IsPaintable(psPixel))
			{
				sPaint = IsOutlined(pcView, x, y) ? GetOutline(sPaint) : sPaint;
				if (psPixel->bUnpainted)
				{
					sPaint = ((psTop != NULL) && IsPainted(psTop, x, y)) ? PaintAgain(pcView, psTop, x, y, sPaint, AGAIN_WEIGHT) : sPaint;
				}
				else if ((psPainting != NULL) && IsPainted(psPainting, x, y))
				{
					sPaint = psPainting->bAgain ? PaintAgain(pcView, psPainting, x, y, sPaint, fWeight) : PaintFirst(GetPainted(psPainting, x, y), psPixel->sColour, fWeight, IsOutlined(pcView, x, y));
				}
			}
			asPaints.Add(&sPaint);
		}
	}
	ui = 0;
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			pcView->Get(x, y)->sColour = *asPaints.Get(ui);
			ui++;
		}
	}
	asPaints.Kill();
}

