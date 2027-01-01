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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "SiberCityLib/CityNumbers.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "PythonMath.h"
#include "WallDoors.h"


#define WALL_CANDIDATES		12		//For the plain wall: the upper row of both sheets.
#define WALL_SOURCES		4		//Where a piece could be from: this painting, the other two, and what was painted over.
#define WALL_TAKES			3
#define WALL_PIXELS			(WALL_CELL_WIDE * WALL_CELL_HIGH)
#define WALL_MIDDLE_X		20		//A pixel of the plain wall's guide that's only wall.
#define WALL_MIDDLE_Y		30
#define WALL_NEAR			9		//How far each way a wall's light is evened out over, looked at every so many pixels.
#define WALL_NEAR_STEP		3

#define CELL_OLD_FIRST		3		//Of a first sheet, what turns or goes from storey to storey.
#define CELL_OLD_LAST		4
#define CELL_BOARDED		5		//Of a sheet of more.
#define CELL_CABLES			3

#define BAND_TOP			30		//A cell's rows that its band of windows is in, frame and all.
#define BAND_END			60


struct SPaintCell
{
	SPaint	aasPaints[WALL_CELL_HIGH][WALL_CELL_WIDE];
};


//Some of a cell's pixels.
struct SWallMask
{
	bool	aabIn[WALL_CELL_HIGH][WALL_CELL_WIDE];
};


//What was painted in a cell, and where it isn't plain wall.
struct SWallPiece
{
	SPaintCell	sCell;
	SWallMask	sMask;
	float64		fClutter;
};


//One of a style's two sheets: what was painted, what it was painted over, and what's made of it.
struct SWallPainting
{
	CSheet	cGuide;
	CSheet	acSources[WALL_SOURCES];
	bool	abSources[WALL_SOURCES];
	CSheet	cFinished;
};


//Makes one plain wall for all of a style's storeys, and puts each piece on it, so that a sheet has one wall all over and a storey goes
//on into the next.
class CWallComposer
{
protected:
	const SWallStyle*	mpsStyle;
	int32				miTake;
	CSheet				mcBefore;		//The walls as they were.
	SWallPainting		msFirst;
	SWallPainting		msMore;
	SPaintCell			msPlainGuide;
	SPaintCell			msWas;			//The plain wall as it was.
	SWallPiece			masPieces[WALL_CANDIDATES];
	int32				miPieces;
	SPaintCell			msMiddle;		//What most of those have at each pixel.
	SPaintCell			msPlain;
	SFloat64Vec3		msMean;			//The plain wall's colour.
	SFloat64Vec3		msGain;			//What each of its colours is made more by.
	SPaintCell			msBase;			//The plain wall in the end.

public:
	bool	Init(const SWallStyle* psStyle, int32 iTake);
	void	Kill(void);

	void	Compose(void);
	bool	Save(const char* szFolder);

protected:
	bool	LoadPainting(SWallPainting* psDest, const char* szMore);
	void	KillPainting(SWallPainting* psPainting);
	bool	SavePainting(SWallPainting* psPainting, const char* szFolder, const char* szMore);

	void	GetMask(SWallMask* psDest, CSheet* pcGuide, int32 iCell, int32 iGrow);
	void	FindGlass(SWallMask* psDest, CSheet* pcGuide, int32 iCell);
	void	GetSource(SPaintCell* psDest, SWallPainting* psPainting, int32 iCell);

	void	AddPieces(SWallPainting* psPainting);
	void	FindMiddle(void);
	void	FindClutter(SWallPiece* psPiece);
	void	FindPlain(void);
	void	FindGain(void);
	SPaint	Level(SFloat64Vec3 sColour);
	float64	GetLightRound(int32 x, int32 y);
	void	MakeBase(void);

	void	Put(CSheet* pcDest, int32 iCell, const SPaintCell* psCell, const SWallMask* psMask);
	void	PutAll(SWallPainting* psPainting);
	void	KeepOld(int32 iCell);
	void	Soften(SWallPainting* psPainting, int32 iCell);
	void	Pair(SWallPainting* psPainting, int32 iLit, int32 iDark);
	SPaint	FindBoard(const SPaintCell* psCell);
	void	BoardUp(void);
	void	JoinCables(void);
	void	Tint(SWallPainting* psPainting);
	void	DrawBand(SWallPainting* psPainting, int32 iCell, bool bPair);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetMost(const SPaint& c) { return Greater(c.r, Greater(c.g, c.b)); }
static int32 GetStrength(const SPaint& c) { return GetMost(c) - Lesser(c.r, Lesser(c.g, c.b)); }
static float64 GetLight(const SFloat64Vec3& c) { return c.x * .3 + c.y * .59 + c.z * .11; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CutCell(SPaintCell* psDest, CSheet* pcSheet, int32 iCell)
{
	int32	xCell;
	int32	yCell;
	int32	x;
	int32	y;

	FindWallCell(&xCell, &yCell, iCell);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			psDest->aasPaints[y][x] = pcSheet->GetPaint(xCell + x, yCell + y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GrowMask(SWallMask* psMask)
{
	SWallMask	sOld;
	int32		x;
	int32		y;

	sOld = *psMask;
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			psMask->aabIn[y][x] = sOld.aabIn[y][x] || ((x > 0) && sOld.aabIn[y][x - 1]) || ((x < WALL_CELL_WIDE - 1) && sOld.aabIn[y][x + 1]) || ((y > 0) && sOld.aabIn[y - 1][x]) ||
				((y < WALL_CELL_HIGH - 1) && sOld.aabIn[y + 1][x]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts it after those that are no lighter.
//
//////////////////////////////////////////////////////////////////////////
static void InsertByLight(SPaint* asPaints, int32 iPaints, const SPaint& sPaint)
{
	float64	fLight;
	int32	i;

	fLight = GetLuminance(sPaint);
	for (i = iPaints; (i > 0) && (GetLuminance(asPaints[i - 1]) > fLight); i--)
	{
		asPaints[i] = asPaints[i - 1];
	}
	asPaints[i] = sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWallComposer::Init(const SWallStyle* psStyle, int32 iTake)
{
	bool	bResult;

	mpsStyle = psStyle;
	miTake = iTake;
	miPieces = 0;
	bResult = LoadWallSheet(&mcBefore, "before/", psStyle->szName, ".png");
	bResult = LoadPainting(&msFirst, "") && bResult;
	if (psStyle->bMore)
	{
		bResult = LoadPainting(&msMore, " more") && bResult;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::Kill(void)
{
	if (mpsStyle->bMore)
	{
		KillPainting(&msMore);
	}
	KillPainting(&msFirst);
	mcBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What it's made on is the walls as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CWallComposer::LoadPainting(SWallPainting* psDest, const char* szMore)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	bool		bResult;
	int32		iSource;
	int32		iTake;

	szFile.Init(mpsStyle->szName);
	szFile.Append(szMore);
	bResult = LoadWallSheet(&psDest->cGuide, "guides/", szFile.Text(), ".png");
	szFile.Kill();
	iTake = 0;
	for (iSource = 0; iSource < WALL_SOURCES; iSource++)
	{
		szFile.Init(WALL_SHEETS_FOLDER);
		if (iSource == WALL_SOURCES - 1)
		{
			szFile.Append("in/")->Append(mpsStyle->szName)->Append(szMore)->Append(".png");
		}
		else
		{
			if (iSource > 0)
			{
				iTake += (iTake + 1 == miTake) ? 2 : 1;
			}
			szFile.Append("painted/")->Append(mpsStyle->szName)->Append(szMore)->Append(" ")->Append((iSource == 0) ? miTake : iTake)->Append(".png");
		}
		psDest->abSources[iSource] = cFileUtil.Exists(szFile.Text());
		psDest->acSources[iSource].Init();
		if (psDest->abSources[iSource] || (iSource == 0))
		{
			bResult = psDest->acSources[iSource].LoadWhole(szFile.Text()) && bResult;
		}
		szFile.Kill();
	}
	psDest->cFinished.Init(mcBefore.GetWidth(), mcBefore.GetHeight());
	psDest->cFinished.Copy(&mcBefore);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::KillPainting(SWallPainting* psPainting)
{
	int32	i;

	for (i = 0; i < WALL_SOURCES; i++)
	{
		psPainting->acSources[i].Kill();
	}
	psPainting->cFinished.Kill();
	psPainting->cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a cell's guide isn't the plain wall's, and so many pixels round that.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::GetMask(SWallMask* psDest, CSheet* pcGuide, int32 iCell, int32 iGrow)
{
	SPaintCell	sCell;
	int32		x;
	int32		y;
	int32		i;

	CutCell(&sCell, pcGuide, iCell);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			psDest->aabIn[y][x] = !IsSame(sCell.aasPaints[y][x], msPlainGuide.aasPaints[y][x]);
		}
	}
	for (i = 0; i < iGrow; i++)
	{
		GrowMask(psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the light is in a lit window's guide, or the glass of its dark one.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::FindGlass(SWallMask* psDest, CSheet* pcGuide, int32 iCell)
{
	SPaintCell	sCell;
	int32		x;
	int32		y;

	CutCell(&sCell, pcGuide, iCell);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			psDest->aabIn[y][x] = (GetStrength(sCell.aasPaints[y][x]) > 70) && (GetMost(sCell.aasPaints[y][x]) > 120);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cell as it was painted, or as another of the style's sheets has it if this one's window isn't lit.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::GetSource(SPaintCell* psDest, SWallPainting* psPainting, int32 iCell)
{
	SWallMask	sGlass;
	int32		iGlass;
	int32		iLit;
	int32		iSource;
	int32		x;
	int32		y;

	FindGlass(&sGlass, &psPainting->cGuide, iCell);
	for (iSource = 0; iSource < WALL_SOURCES; iSource++)
	{
		if (!psPainting->abSources[iSource])
		{
			continue;
		}
		CutCell(psDest, &psPainting->acSources[iSource], iCell);
		iGlass = 0;
		iLit = 0;
		for (y = 0; y < WALL_CELL_HIGH; y++)
		{
			for (x = 0; x < WALL_CELL_WIDE; x++)
			{
				if (sGlass.aabIn[y][x])
				{
					iGlass++;
					iLit += ((GetStrength(psDest->aasPaints[y][x]) > 45) && (GetMost(psDest->aasPaints[y][x]) > 100)) ? 1 : 0;
				}
			}
		}
		if ((iGlass == 0) || (iLit > iGlass * .3))
		{
			return;
		}
	}
	CutCell(psDest, &psPainting->acSources[0], iCell);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::AddPieces(SWallPainting* psPainting)
{
	int32	i;

	for (i = 0; i < WALL_CELLS_ACROSS; i++)
	{
		CutCell(&masPieces[miPieces].sCell, &psPainting->acSources[0], i);
		GetMask(&masPieces[miPieces].sMask, &psPainting->cGuide, i, 3);
		miPieces++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the pieces that are plain wall at a pixel, or of all if none is, the middle one by how light it is.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::FindMiddle(void)
{
	SPaint	asPaints[WALL_CANDIDATES];
	int32	iPaints;
	int32	x;
	int32	y;
	int32	i;

	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			iPaints = 0;
			for (i = 0; i < miPieces; i++)
			{
				if (!masPieces[i].sMask.aabIn[y][x])
				{
					InsertByLight(asPaints, iPaints, masPieces[i].sCell.aasPaints[y][x]);
					iPaints++;
				}
			}
			for (i = 0; (i < miPieces) && (iPaints <= i); i++)
			{
				InsertByLight(asPaints, iPaints, masPieces[i].sCell.aasPaints[y][x]);
				iPaints++;
			}
			msMiddle.aasPaints[y][x] = asPaints[iPaints / 2];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far a piece's wall is from the middle one, and how little of it is wall.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::FindClutter(SWallPiece* psPiece)
{
	float64	fFar;
	int32	iWall;
	int32	x;
	int32	y;

	fFar = 0;
	iWall = 0;
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			if (!psPiece->sMask.aabIn[y][x])
			{
				iWall++;
				fFar += fabs(GetLuminance(psPiece->sCell.aasPaints[y][x]) - GetLuminance(msMiddle.aasPaints[y][x]));
			}
		}
	}
	psPiece->fClutter = fFar / Greater(iWall, 1) + (WALL_PIXELS - iWall) * .004;
}


//////////////////////////////////////////////////////////////////////////
//
// Each pixel from the least cluttered piece that has wall there like most have.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::FindPlain(void)
{
	SWallPiece*	apsOrder[WALL_CANDIDATES];
	SWallPiece*	psPiece;
	int32		x;
	int32		y;
	int32		i;
	int32		j;

	for (i = 0; i < miPieces; i++)
	{
		psPiece = &masPieces[i];
		FindClutter(psPiece);
		for (j = i; (j > 0) && (apsOrder[j - 1]->fClutter > psPiece->fClutter); j--)
		{
			apsOrder[j] = apsOrder[j - 1];
		}
		apsOrder[j] = psPiece;
	}
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			msPlain.aasPaints[y][x] = msMiddle.aasPaints[y][x];
			for (i = 0; i < miPieces; i++)
			{
				if (!apsOrder[i]->sMask.aabIn[y][x] && (fabs(GetLuminance(apsOrder[i]->sCell.aasPaints[y][x]) - GetLuminance(msMiddle.aasPaints[y][x])) < 26))
				{
					msPlain.aasPaints[y][x] = apsOrder[i]->sCell.aasPaints[y][x];
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetMean(const SPaintCell* psCell)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	x;
	int32	y;

	iRed = 0;
	iGreen = 0;
	iBlue = 0;
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			iRed += psCell->aasPaints[y][x].r;
			iGreen += psCell->aasPaints[y][x].g;
			iBlue += psCell->aasPaints[y][x].b;
		}
	}
	return SFloat64Vec3(iRed / (float64)WALL_PIXELS, iGreen / (float64)WALL_PIXELS, iBlue / (float64)WALL_PIXELS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 GetGain(float64 fMean, float64 fWas) { return PyGreater(.5, PyLesser(1.9, (.35 * fMean + .65 * fWas) / PyGreater(1, fMean))); }


//////////////////////////////////////////////////////////////////////////
//
// Brings its colour near what the style's was.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::FindGain(void)
{
	SFloat64Vec3	sWas;

	msMean = GetMean(&msPlain);
	sWas = GetMean(&msWas);
	msGain = SFloat64Vec3(GetGain(msMean.x, sWas.x), GetGain(msMean.y, sWas.y), GetGain(msMean.z, sWas.z));
}


//////////////////////////////////////////////////////////////////////////
//
// A painted colour as the style's. Rust is cold steel, by how light it is. What's lit is left.
//
//////////////////////////////////////////////////////////////////////////
SPaint CWallComposer::Level(SFloat64Vec3 sColour)
{
	SPaint	sPaint;
	float64	fMost;
	float64	fLight;

	fMost = PyGreater(sColour.x, PyGreater(sColour.y, sColour.z));
	if ((fMost - PyLesser(sColour.x, PyLesser(sColour.y, sColour.z)) > 58) && (fMost > 105))
	{
		return Truncate(sColour.x, sColour.y, sColour.z);
	}
	if (!mpsStyle->bWorn && (sColour.x - sColour.z > 20) && (sColour.x > sColour.y))
	{
		fLight = GetLight(sColour) / PyGreater(1, GetLight(msMean));
		sColour = SFloat64Vec3(fLight * msMean.x, fLight * msMean.y, fLight * msMean.z);
	}
	sPaint = Truncate(PyGreater(0, PyLesser(255, sColour.x * msGain.x)), PyGreater(0, PyLesser(255, sColour.y * msGain.y)), PyGreater(0, PyLesser(255, sColour.z * msGain.z)));
	sPaint.b = Lesser(sPaint.b, Greater(sPaint.g + 9, sPaint.r + 9));
	return sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
// The plain wall's goes on into the next, either side.
//
//////////////////////////////////////////////////////////////////////////
float64 CWallComposer::GetLightRound(int32 x, int32 y)
{
	float64	fLight;
	int32	iNear;
	int32	iAcross;
	int32	iDown;

	fLight = 0;
	iNear = 0;
	for (iDown = -WALL_NEAR; iDown <= WALL_NEAR; iDown += WALL_NEAR_STEP)
	{
		if ((y + iDown < 0) || (y + iDown >= WALL_CELL_HIGH))
		{
			continue;
		}
		for (iAcross = -WALL_NEAR; iAcross <= WALL_NEAR; iAcross += WALL_NEAR_STEP)
		{
			fLight += GetLuminance(msPlain.aasPaints[y + iDown][PyRemainder(x + iAcross, WALL_CELL_WIDE)]);
			iNear++;
		}
	}
	return fLight / iNear;
}


//////////////////////////////////////////////////////////////////////////
//
// The plain wall with its light evened out: a blotch that comes back every game cell is seen as one. Some of it's what it
// was, less in each take.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::MakeBase(void)
{
	const float64	afWas[] = {.6, .42, .34};
	SPaint			sPaint;
	SPaint			sWas;
	float64			fMean;
	float64			fLight;
	float64			fMore;
	float64			fWas;
	float64			f;
	int32			x;
	int32			y;

	fMean = GetLight(msMean);
	fWas = afWas[miTake - 1];
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			sPaint = msPlain.aasPaints[y][x];
			f = 1;
			if (IsSame(msPlainGuide.aasPaints[y][x], msPlainGuide.aasPaints[WALL_MIDDLE_Y][WALL_MIDDLE_X]))
			{
				fLight = GetLuminance(sPaint);
				fMore = fLight * pow(fMean / PyGreater(4, GetLightRound(x, y)), .8) - fMean;
				fMore = (fabs(fMore) > 9) ? PyGreater(-13, PyLesser(9, fMore)) : fMore;
				f = PyLesser(1.7, (fMean + fMore) / PyGreater(1, fLight));
			}
			sPaint = Level(SFloat64Vec3(sPaint.r * f, sPaint.g * f, sPaint.b * f));
			sWas = msWas.aasPaints[y][x];
			sPaint = Truncate(sWas.r * fWas + sPaint.r * (1 - fWas), sWas.g * fWas + sPaint.g * (1 - fWas), sWas.b * fWas + sPaint.b * (1 - fWas));
			sPaint.b = Lesser(sPaint.b, Greater(sPaint.r, sPaint.g) + 7);
			msBase.aasPaints[y][x] = sPaint;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The masked pixels of a piece on the plain wall.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::Put(CSheet* pcDest, int32 iCell, const SPaintCell* psCell, const SWallMask* psMask)
{
	SPaint	sPaint;
	int32	xCell;
	int32	yCell;
	int32	x;
	int32	y;

	FindWallCell(&xCell, &yCell, iCell);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			sPaint = psCell->aasPaints[y][x];
			pcDest->SetPaint(xCell + x, yCell + y, psMask->aabIn[y][x] ? Level(SFloat64Vec3(sPaint.r, sPaint.g, sPaint.b)) : msBase.aasPaints[y][x]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::PutAll(SWallPainting* psPainting)
{
	SPaintCell	sCell;
	SWallMask	sMask;
	int32		i;

	for (i = 0; i < WALL_CELLS; i++)
	{
		GetSource(&sCell, psPainting, i);
		if (mpsStyle->bWorn && (psPainting == &msMore) && (i == CELL_CABLES))
		{
			CutCell(&sCell, &psPainting->acSources[(miTake == 1) ? 0 : 1], i);		//The first take's, that has them straight.
		}
		GetMask(&sMask, &psPainting->cGuide, i, mpsStyle->bWorn ? 0 : 2);
		Put(&psPainting->cFinished, i, &sCell, &sMask);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What turns or goes from storey to storey is as it was.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::KeepOld(int32 iCell)
{
	SPaintCell	sOld;
	SWallMask	sMask;
	int32		xCell;
	int32		yCell;
	int32		x;
	int32		y;

	CutCell(&sOld, &mcBefore, iCell);
	GetMask(&sMask, &msFirst.cGuide, iCell, 1);
	FindWallCell(&xCell, &yCell, iCell);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			msFirst.cFinished.SetPaint(xCell + x, yCell + y, sMask.aabIn[y][x] ? sOld.aasPaints[y][x] : msBase.aasPaints[y][x]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the dark parts of a lit window's glass nearer its light.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::Soften(SWallPainting* psPainting, int32 iCell)
{
	SPaint*		asPaints;
	SWallMask	sGlass;
	SPaint		sLit;
	SPaint		sPaint;
	float64		fLight;
	float64		f;
	int32		iGlass;
	int32		xCell;
	int32		yCell;
	int32		x;
	int32		y;

	FindGlass(&sGlass, &psPainting->cGuide, iCell);
	FindWallCell(&xCell, &yCell, iCell);
	asPaints = (SPaint*)malloc(WALL_PIXELS * sizeof(SPaint));
	iGlass = 0;
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			if (sGlass.aabIn[y][x])
			{
				InsertByLight(asPaints, iGlass, psPainting->cFinished.GetPaint(xCell + x, yCell + y));
				iGlass++;
			}
		}
	}
	sLit = (iGlass > 0) ? asPaints[iGlass * 4 / 5] : Rgb(0, 0, 0);
	free(asPaints);
	if (GetLuminance(sLit) < 90)
	{
		return;
	}
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			sPaint = psPainting->cFinished.GetPaint(xCell + x, yCell + y);
			fLight = PyLesser(1, GetLuminance(sPaint) / GetLuminance(sLit));
			if (sGlass.aabIn[y][x] && (fLight < .75))
			{
				f = .4 + .45 * fLight;
				psPainting->cFinished.SetPaint(xCell + x, yCell + y, Truncate(.8 * sLit.r * f * 1.06 + .2 * sPaint.r, .8 * sLit.g * f + .2 * sPaint.g, .8 * sLit.b * f + .2 * sPaint.b));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dark window has the lit one's frame, and nothing's lit behind it.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::Pair(SWallPainting* psPainting, int32 iLit, int32 iDark)
{
	SPaintCell	sLit;
	SPaintCell	sDark;
	SWallMask	sGlass;
	SWallMask	sMask;
	SPaint		sPaint;
	float64		fLight;
	int32		xCell;
	int32		yCell;
	int32		x;
	int32		y;

	FindGlass(&sGlass, &psPainting->cGuide, iLit);
	GetMask(&sMask, &psPainting->cGuide, iLit, mpsStyle->bWorn ? 0 : 2);
	CutCell(&sLit, &psPainting->acSources[0], iLit);
	CutCell(&sDark, &psPainting->acSources[0], iDark);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			sLit.aasPaints[y][x] = sGlass.aabIn[y][x] ? sDark.aasPaints[y][x] : sLit.aasPaints[y][x];
		}
	}
	Put(&psPainting->cFinished, iDark, &sLit, &sMask);

	FindWallCell(&xCell, &yCell, iDark);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			sPaint = psPainting->cFinished.GetPaint(xCell + x, yCell + y);
			fLight = GetLuminance(sPaint);
			if (sMask.aabIn[y][x] && ((sGlass.aabIn[y][x] && (fLight > 62)) || ((GetStrength(sPaint) > 40) && (GetMost(sPaint) > 70))))
			{
				fLight = PyLesser(40, 10 + fLight * .18);
				psPainting->cFinished.SetPaint(xCell + x, yCell + y, Truncate(fLight * .62, fLight * .95, fLight * 1.12));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The colour that most of what's over a boarded window has in its guide.
//
//////////////////////////////////////////////////////////////////////////
SPaint CWallComposer::FindBoard(const SPaintCell* psCell)
{
	SPaint	sBest;
	SPaint	sPaint;
	int32	iBest;
	int32	iSame;
	int32	x;
	int32	y;
	int32	xOther;
	int32	yOther;

	sBest = Open();
	iBest = 0;
	for (y = 30; y < 64; y++)
	{
		for (x = 15; x < 26; x++)
		{
			sPaint = psCell->aasPaints[y][x];
			iSame = 0;
			for (yOther = 30; yOther < 64; yOther++)
			{
				for (xOther = 15; xOther < 26; xOther++)
				{
					iSame += (IsSame(psCell->aasPaints[yOther][xOther], sPaint) && !IsSame(sPaint, msPlainGuide.aasPaints[yOther][xOther])) ? 1 : 0;
				}
			}
			if (iSame > iBest)
			{
				iBest = iSame;
				sBest = sPaint;
			}
		}
	}
	return sBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Steel sheets over a window that's boarded.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::BoardUp(void)
{
	const SPaint	asSteel[] = {Rgb(46, 54, 56), Rgb(38, 48, 52), Rgb(54, 60, 60)};
	SPaintCell		sCell;
	SPaint			sBoard;
	SPaint			sPaint;
	float64			f;
	int32			iLeft;
	int32			iTop;
	int32			iRight;
	int32			iRow;
	int32			iDown;
	int32			xCell;
	int32			yCell;
	int32			x;
	int32			y;

	CutCell(&sCell, &msMore.cGuide, CELL_BOARDED);
	sBoard = FindBoard(&sCell);
	iLeft = WALL_CELL_WIDE;
	iTop = WALL_CELL_HIGH;
	iRight = 0;
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			if (IsSame(sCell.aasPaints[y][x], sBoard))
			{
				iLeft = Lesser(iLeft, x);
				iTop = Lesser(iTop, y);
				iRight = Greater(iRight, x);
			}
		}
	}
	FindWallCell(&xCell, &yCell, CELL_BOARDED);
	for (y = iTop; y < WALL_CELL_HIGH; y++)
	{
		for (x = iLeft; x <= iRight; x++)
		{
			if (!IsSame(sCell.aasPaints[y][x], sBoard))
			{
				continue;
			}
			iRow = (y - iTop + (x - iLeft) / 9) / 6;
			iDown = (y - iTop + (x - iLeft) / 9) % 6;
			f = 1 + .08 * ((x * 7 + iRow * 5) % 3 - 1);
			if (iDown == 0)
			{
				f = 1.35;
			}
			else if (iDown == 5)
			{
				f = .5;
			}
			else if ((iDown == 2) && ((x == iLeft + 1 + iRow % 2) || (x == iRight - 2)))
			{
				f = 1.9;
			}
			sPaint = asSteel[iRow % 3];
			msMore.cFinished.SetPaint(xCell + x, yCell + y, Truncate(sPaint.r * f, sPaint.g * f, sPaint.b * f));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They go on from storey to storey: their bottom rows are like the ones a little above.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::JoinCables(void)
{
	SWallMask	sMask;
	int32		xCell;
	int32		yCell;
	int32		x;
	int32		y;

	GetMask(&sMask, &msMore.cGuide, CELL_CABLES, 2);
	FindWallCell(&xCell, &yCell, CELL_CABLES);
	for (y = 0; y < 10; y++)
	{
		for (x = 0; x < WALL_CELL_WIDE; x++)
		{
			if (sMask.aabIn[y][x] || sMask.aabIn[WALL_CELL_HIGH - 1 - y][x])
			{
				msMore.cFinished.SetPaint(xCell + x, yCell + WALL_CELL_HIGH - 1 - y, msMore.cFinished.GetPaint(xCell + x, yCell + WALL_CELL_HIGH - 12 - y % 4));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A take's own colour, for all that's wall but its rust.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::Tint(SWallPainting* psPainting)
{
	SFloat64Vec3	sTint;
	SWallMask		sMask;
	SPaint			sPaint;
	float64			fLight;
	int32			iCell;
	int32			xCell;
	int32			yCell;
	int32			x;
	int32			y;

	if ((mpsStyle->pasTints == NULL) || (mpsStyle->pasTints[miTake - 1].x == 0))
	{
		return;
	}
	sTint = mpsStyle->pasTints[miTake - 1];
	for (iCell = 0; iCell < WALL_CELLS; iCell++)
	{
		GetMask(&sMask, &psPainting->cGuide, iCell, 0);
		FindWallCell(&xCell, &yCell, iCell);
		for (y = 0; y < WALL_CELL_HIGH; y++)
		{
			for (x = 0; x < WALL_CELL_WIDE; x++)
			{
				sPaint = psPainting->cFinished.GetPaint(xCell + x, yCell + y);
				if (!sMask.aabIn[y][x] && (sPaint.r < sPaint.b + 12) && (GetMost(sPaint) < 170))
				{
					fLight = GetLuminance(sPaint);
					psPainting->cFinished.SetPaint(xCell + x, yCell + y, Truncate(PyLesser(255, fLight * sTint.x), PyLesser(255, fLight * sTint.y), PyLesser(255, fLight * sTint.z)));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frame of a band of windows is drawn, like the wall that it's in, and there's only wall round that.
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::DrawBand(SWallPainting* psPainting, int32 iCell, bool bPair)
{
	int32	xCell;
	int32	yCell;
	int32	x;
	int32	y;

	FindWallCell(&xCell, &yCell, iCell);
	for (y = 0; y < WALL_CELL_HIGH; y++)
	{
		for (x = 0; (x < WALL_CELL_WIDE) && ((y < BAND_TOP) || (y >= BAND_END)); x++)
		{
			psPainting->cFinished.SetPaint(xCell + x, yCell + y, msBase.aasPaints[y][x]);
		}
	}
	DrawWallBand(&psPainting->cFinished, iCell, mpsStyle->eBand, bPair, GetMean(&msBase));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWallComposer::Compose(void)
{
	const int32	aiLit[] = {1, 2, 6, 7};
	const int32	aiMoreLit[] = {2, 7, 9, 11};
	int32		i;

	CutCell(&msPlainGuide, &msFirst.cGuide, WALL_PLAIN_CELL);
	CutCell(&msWas, &mcBefore, WALL_PLAIN_CELL);
	AddPieces(&msFirst);
	if (mpsStyle->bMore)
	{
		AddPieces(&msMore);
	}
	FindMiddle();
	FindPlain();
	FindGain();
	MakeBase();

	PutAll(&msFirst);
	KeepOld(CELL_OLD_FIRST);
	KeepOld(CELL_OLD_LAST);
	for (i = 0; i < 4; i++)
	{
		Soften(&msFirst, aiLit[i]);
	}
	if (mpsStyle->bMore)
	{
		Pair(&msFirst, 1, 0);
		PutAll(&msMore);
		BoardUp();
		for (i = 0; i < 4; i++)
		{
			Soften(&msMore, aiMoreLit[i]);
		}
		Pair(&msMore, 2, 1);
		Pair(&msMore, 7, 6);
		Pair(&msMore, 9, 8);
		JoinCables();
		Tint(&msMore);
	}
	Tint(&msFirst);
	if (mpsStyle->eBand != BF_None)
	{
		for (i = 0; i < 3; i++)
		{
			DrawBand(&msFirst, i, false);
		}
		DrawBand(&msMore, 6, true);
		DrawBand(&msMore, 7, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWallComposer::Save(const char* szFolder)
{
	return FinishDoors(&msFirst.cFinished, mpsStyle, miTake, szFolder) && SavePainting(&msFirst, szFolder, "") && (!mpsStyle->bMore || SavePainting(&msMore, szFolder, " more"));
}


//////////////////////////////////////////////////////////////////////////
//
// The first take has no number.
//
//////////////////////////////////////////////////////////////////////////
bool CWallComposer::SavePainting(SWallPainting* psPainting, const char* szFolder, const char* szMore)
{
	CChars	szFile;
	bool	bResult;

	szFile.Init(szFolder);
	szFile.Append(mpsStyle->szName)->Append(szMore);
	if (miTake > 1)
	{
		szFile.Append(" ")->Append(miTake);
	}
	szFile.Append(".png");
	bResult = psPainting->cFinished.SaveChanged(szFile.Text());
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunComposeJob(void* pvComposer)
{
	((CWallComposer*)pvComposer)->Compose();
}


//////////////////////////////////////////////////////////////////////////
//
// Pictures are read and written on this thread alone, as only one may have anything to do with objects.
//
//////////////////////////////////////////////////////////////////////////
bool ComposeWalls(const SWallWork* asWorks, int32 iWorks, const char* szFolder)
{
	CWorkerThreadJobs	cJobs;
	CWallComposer*		acComposers;
	bool				bResult;
	int32				i;

	acComposers = (CWallComposer*)calloc(iWorks, sizeof(CWallComposer));
	bResult = true;
	for (i = 0; i < iWorks; i++)
	{
		bResult = acComposers[i].Init(asWorks[i].psStyle, asWorks[i].iTake) && bResult;
	}
	if (bResult)
	{
		cJobs.Init(Greater(NumHardwareThreads(), 1));
		for (i = 0; i < iWorks; i++)
		{
			cJobs.Run(RunComposeJob, &acComposers[i]);
		}
		cJobs.Kill();
	}
	for (i = 0; i < iWorks; i++)
	{
		bResult = bResult && acComposers[i].Save(szFolder);
		acComposers[i].Kill();
	}
	free(acComposers);
	return bResult;
}

