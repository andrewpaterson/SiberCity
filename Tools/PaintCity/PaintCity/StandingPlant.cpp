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
#include "PlantPictures.h"
#include "PotPlants.h"
#include "StandingPlant.h"


#define ACROSS			5.0		//Pixels to a fine cell in the picture.
#define DOWN			2.5
#define UP				6.0
#define WHOLE_PIXEL		1e-6	//So that what's a whole number of pixels is never just under it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CStandingPlant::CStandingPlant(const SFloat64Vec3& sFoot, float64 fNear) : CSolid(Open(), FK_Air)
{
	msFoot = sFoot;
	mfNear = fNear;
	masPaints.Init();
}
CStandingPlant::~CStandingPlant() { masPaints.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlant::Load(const char* szPlant, bool bLit)
{
	CChars	szFile;
	CSheet	cSheet;
	SPaint	sPaint;
	bool	bResult;
	int32	x;
	int32	y;

	GetPotFile(&szFile, szPlant);
	bResult = cSheet.LoadWhole(szFile.Text());
	if (bResult && ((cSheet.GetWidth() != POT_WIDE * MODEL_TURNS) || (cSheet.GetHeight() != POT_HIGH)))
	{
		printf("%s: isn't %d by %d\n", szFile.Text(), POT_WIDE * MODEL_TURNS, POT_HIGH);
		cSheet.Kill();
		bResult = false;
	}
	szFile.Kill();
	if (!bResult)
	{
		return false;
	}
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < POT_WIDE * MODEL_TURNS; x++)
		{
			sPaint = Open();
			if (!cSheet.IsClear(x, y))
			{
				sPaint = bLit ? cSheet.GetPaint(x, y) : GetDusk(cSheet.GetPaint(x, y));
			}
			masPaints.Add(&sPaint);
		}
	}
	cSheet.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which turn it's seen in is told by the way to whoever's looking.  A pixel of its picture is one of the prop's, whichever plane it's on: that only says what's nearer.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlant::Cast(SSolidSeen* psSeen, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	const SPaint*	psPaint;
	float64			fWayX;
	float64			fWayY;
	float64			fAcross;
	float64			fFootAcross;
	float64			fDown;
	float64			fFootDown;
	int32			iTurn;
	int32			x;
	int32			y;

	fWayX = (d.x > 0) ? 1 : -1;
	fWayY = (d.y > 0) ? 1 : -1;
	iTurn = (d.x > 0) ? ((d.y > 0) ? 0 : 1) : ((d.y > 0) ? 3 : 2);
	fAcross = o.x * fWayY - o.y * fWayX;
	fFootAcross = msFoot.x * fWayY - msFoot.y * fWayX;
	fDown = o.x * fWayX + o.y * fWayY;
	fFootDown = msFoot.x * fWayX + msFoot.y * fWayY;
	x = (int32)(floor(fAcross * ACROSS + WHOLE_PIXEL) - floor(fFootAcross * ACROSS + WHOLE_PIXEL));
	y = (int32)(floor(fDown * DOWN - o.z * UP + WHOLE_PIXEL) - floor(fFootDown * DOWN - msFoot.z * UP + WHOLE_PIXEL));
	x += POT_WIDE / 2;
	y += POT_FOOT;
	if (masPaints.IsEmpty() || (x < 0) || (x >= POT_WIDE) || (y < 0) || (y >= POT_HIGH))
	{
		return false;
	}
	psPaint = &masPaints.GetData()[(size)y * POT_WIDE * MODEL_TURNS + iTurn * POT_WIDE + x];
	if (psPaint->bOpen)
	{
		return false;
	}
	psSeen->t = (fFootDown + mfNear - fDown) / (d.x * fWayX + d.y * fWayY);
	psSeen->p = SFloat64Vec3(o.x + d.x * psSeen->t, o.y + d.y * psSeen->t, o.z + d.z * psSeen->t);
	psSeen->n = SFloat64Vec3(0, 0, 1);		//As light as it's painted.
	psSeen->sPaint = *psPaint;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CStandingPlant::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const { return 0; }
bool CStandingPlant::IsInside(const SFloat64Vec3& p) const { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlant::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	float64	fReach;

	fReach = POT_WIDE / 2 / ACROSS / 2 + fabs(mfNear);
	*psLow = SFloat64Vec3(msFoot.x - fReach, msFoot.y - fReach, msFoot.z - (POT_HIGH - POT_FOOT) / UP - fabs(mfNear));
	*psHigh = SFloat64Vec3(msFoot.x + fReach, msFoot.y + fReach, msFoot.z + POT_FOOT / UP + fabs(mfNear));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AddStandingPlant(CSolids* pcParts, const char* szPlant, const SFloat64Vec3& sFoot, float64 fNear, bool bLit)
{
	CStandingPlant*	pcPlant;

	pcPlant = new(malloc(sizeof(CStandingPlant))) CStandingPlant(sFoot, fNear);
	pcPlant->Load(szPlant, bLit);
	pcPlant->Keep(bLit)->LeaveUnpainted()->LeaveEdge();
	pcParts->Add(pcPlant);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AddPot(CSolids* pcParts, const SFloat64Vec3& sFoot, float64 fRadius, float64 fHigh, const SPaint& sColour, uint16 uiKind)
{
	float64	fRim;

	fRim = sFoot.z + fHigh * .72;
	pcParts->Cone(2, sFoot.x, sFoot.y, fRadius * .68, fRadius * .88, sFoot.z, fRim, sColour, uiKind)->LeaveUnpainted();
	pcParts->Cylinder(2, sFoot.x, sFoot.y, fRadius, fRim, sFoot.z + fHigh, Times(sColour, 1.16), uiKind)->LeaveUnpainted();
	pcParts->Cylinder(2, sFoot.x, sFoot.y, fRadius * .8, fRim, sFoot.z + fHigh + .02, Rgb(50, 38, 34))->LeaveUnpainted();
}

