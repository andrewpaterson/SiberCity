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
#include "PythonMath.h"
#include "Solid.h"


#define SOLID_FAR			1e9
#define SOLID_LEVEL			1e-9	//A line that's along a face to within this doesn't meet it.
#define CAP_SLACK			1e-6
#define CAP_THICKNESS		.45		//Either side of a dish or a dome, for its fine cells.
#define QUAD_THICKNESS		.4


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 GetAxis(const SFloat64Vec3& v, int32 iAxis)
{
	return (iAxis == 0) ? v.x : ((iAxis == 1) ? v.y : v.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SetAxis(SFloat64Vec3* pv, int32 iAxis, float64 f)
{
	if (iAxis == 0)
	{
		pv->x = f;
	}
	else if (iAxis == 1)
	{
		pv->y = f;
	}
	else
	{
		pv->z = f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 Dot(const SFloat64Vec3& a, const SFloat64Vec3& b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 Along(const SFloat64Vec3& o, float64 t, const SFloat64Vec3& d)
{
	return SFloat64Vec3(o.x + t * d.x, o.y + t * d.y, o.z + t * d.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid::CSolid(const CPaint& cPaint, uint16 uiKind) : mcPaint(cPaint)
{
	muiKind = uiKind;
	mbKeep = false;
	mbUnpainted = false;
	mbPlainEdge = false;
	mbSoft = false;
	mbTurned = false;
	mfTurnX = 0;
	mfTurnY = 0;
	mafCos[0] = 1;
	mafCos[1] = 1;
	mafSin[0] = 0;
	mafSin[1] = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid::~CSolid()
{
}


//////////////////////////////////////////////////////////////////////////
//
// No degrees is still turned: what turns is told from the rest of its prop by it.
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolid::Turn(float64 fDegrees, float64 x, float64 y)
{
	mbTurned = true;
	mfTurnX = x;
	mfTurnY = y;
	mafCos[0] = cos(PyRadians(-fDegrees));
	mafSin[0] = sin(PyRadians(-fDegrees));
	mafCos[1] = cos(PyRadians(fDegrees));
	mafSin[1] = sin(PyRadians(fDegrees));
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolid::Keep(bool bKeepIt)
{
	mbKeep = bKeepIt;
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolid::LeaveUnpainted(void)
{
	mbUnpainted = true;
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolid::LeaveEdge(void)
{
	mbPlainEdge = true;
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* CSolid::Soften(void)
{
	mbSoft = true;
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 CSolid::GetTurned(const SFloat64Vec3& p, bool bBack, bool bDirection) const
{
	float64	x;
	float64	y;
	float64	fCos;
	float64	fSin;

	if (!mbTurned)
	{
		return p;
	}
	fCos = mafCos[bBack ? 1 : 0];
	fSin = mafSin[bBack ? 1 : 0];
	if (bDirection)
	{
		return SFloat64Vec3(p.x * fCos - p.y * fSin, p.x * fSin + p.y * fCos, p.z);
	}
	x = p.x - mfTurnX;
	y = p.y - mfTurnY;
	return SFloat64Vec3((x * fCos - y * fSin) + mfTurnX, (x * fSin + y * fCos) + mfTurnY, p.z);
}


//////////////////////////////////////////////////////////////////////////
//
// The farthest along the line that it's met and isn't open: d goes towards whoever is looking.
//
//////////////////////////////////////////////////////////////////////////
bool CSolid::Cast(SSolidSeen* psSeen, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	SSolidHit		asHits[SOLID_HITS];
	SFloat64Vec3	sFrom;
	SFloat64Vec3	sWay;
	SFloat64Vec3	p;
	SPaint			sPaint;
	int32			iHits;
	int32			i;
	bool			bSeen;

	sFrom = GetTurned(o, false, false);
	sWay = GetTurned(d, false, true);
	iHits = Hits(asHits, sFrom, sWay);
	bSeen = false;
	for (i = 0; i < iHits; i++)
	{
		if (bSeen && (asHits[i].t <= psSeen->t))
		{
			continue;
		}
		p = Along(sFrom, asHits[i].t, sWay);
		sPaint = GetPaint(p, asHits[i].n);
		if (sPaint.bOpen)
		{
			continue;
		}
		psSeen->t = asHits[i].t;
		psSeen->p = GetTurned(p, true, false);
		psSeen->n = GetTurned(asHits[i].n, true, true);
		psSeen->sPaint = sPaint;
		bSeen = true;
	}
	return bSeen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSolid::Has(const SFloat64Vec3& p) const
{
	return IsInside(GetTurned(p, false, false));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolid::GetCorners(SFloat64Vec3* asCorners) const
{
	SFloat64Vec3	sLow;
	SFloat64Vec3	sHigh;
	int32			i;

	GetBounds(&sLow, &sHigh);
	for (i = 0; i < 8; i++)
	{
		asCorners[i] = GetTurned(SFloat64Vec3((i & 4) ? sHigh.x : sLow.x, (i & 2) ? sHigh.y : sLow.y, (i & 1) ? sHigh.z : sLow.z), true, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSolid::IsWire(void) const
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CSolid::GetPaint(const SFloat64Vec3& p, const SFloat64Vec3& n) const
{
	return mcPaint.Get(p, n);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBox::CBox(const SFloat64Vec3& sLow, const SFloat64Vec3& sHigh, const CPaint& cPaint, uint16 uiKind) : CSolid(cPaint, uiKind)
{
	msLow = sLow;
	msHigh = sHigh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBox::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	float64			fLow;
	float64			fHigh;
	SFloat64Vec3	sLowNormal;
	SFloat64Vec3	sHighNormal;
	float64			fFrom;
	float64			fTo;
	float64			fWay;
	float64			fSwap;
	int32			i;

	fLow = -SOLID_FAR;
	fHigh = SOLID_FAR;
	sLowNormal.Init(0, 0, 0);
	sHighNormal.Init(0, 0, 0);
	for (i = 0; i < 3; i++)
	{
		if (fabs(GetAxis(d, i)) < SOLID_LEVEL)
		{
			if (!((GetAxis(msLow, i) <= GetAxis(o, i)) && (GetAxis(o, i) <= GetAxis(msHigh, i))))
			{
				return 0;
			}
			continue;
		}
		fFrom = (GetAxis(msLow, i) - GetAxis(o, i)) / GetAxis(d, i);
		fTo = (GetAxis(msHigh, i) - GetAxis(o, i)) / GetAxis(d, i);
		fWay = 1;
		if (fFrom > fTo)
		{
			fSwap = fFrom;
			fFrom = fTo;
			fTo = fSwap;
			fWay = -1;
		}
		if (fFrom > fLow)
		{
			fLow = fFrom;
			sLowNormal.Init(0, 0, 0);
			SetAxis(&sLowNormal, i, -fWay);
		}
		if (fTo < fHigh)
		{
			fHigh = fTo;
			sHighNormal.Init(0, 0, 0);
			SetAxis(&sHighNormal, i, fWay);
		}
	}
	if (!(fLow <= fHigh))
	{
		return 0;
	}
	asHits[0].t = fHigh;
	asHits[0].n = sHighNormal;
	asHits[1].t = fLow;
	asHits[1].n = sLowNormal;
	return 2;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBox::IsInside(const SFloat64Vec3& p) const
{
	return (msLow.x <= p.x) && (p.x <= msHigh.x) && (msLow.y <= p.y) && (p.y <= msHigh.y) && (msLow.z <= p.z) && (p.z <= msHigh.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBox::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	*psLow = msLow;
	*psHigh = msHigh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCylinder::CCylinder(int32 iAxis, float64 fFirst, float64 fSecond, float64 fRadiusFrom, float64 fRadiusTo, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind) : CSolid(cPaint, uiKind)
{
	miAxis = iAxis;
	miFirst = (iAxis == 0) ? 1 : 0;
	miSecond = (iAxis == 2) ? 1 : 2;
	mfFirst = fFirst;
	mfSecond = fSecond;
	mfRadiusFrom = fRadiusFrom;
	mfRadiusTo = fRadiusTo;
	mfFrom = fFrom;
	mfTo = fTo;
}


//////////////////////////////////////////////////////////////////////////
//
// Its side, and then its two ends.
//
//////////////////////////////////////////////////////////////////////////
int32 CCylinder::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	float64	fSlope;
	float64	fRadius;
	float64	di;
	float64	dj;
	float64	dk;
	float64	ok;
	float64	x;
	float64	y;
	float64	a;
	float64	b;
	float64	c;
	float64	e;
	float64	t;
	float64	r;
	int32	iHits;
	int32	i;

	iHits = 0;
	di = GetAxis(d, miFirst);
	dj = GetAxis(d, miSecond);
	dk = GetAxis(d, miAxis);
	ok = GetAxis(o, miAxis);
	fSlope = (mfRadiusTo - mfRadiusFrom) / (mfTo - mfFrom);
	fRadius = mfRadiusFrom + fSlope * (ok - mfFrom);
	a = PySquare(di) + PySquare(dj) - PySquare(fSlope * dk);
	x = GetAxis(o, miFirst) - mfFirst;
	y = GetAxis(o, miSecond) - mfSecond;
	b = 2 * (x * di + y * dj - fRadius * fSlope * dk);
	c = x * x + y * y - fRadius * fRadius;
	e = b * b - 4 * a * c;
	if ((e >= 0) && (fabs(a) > SOLID_LEVEL))
	{
		for (i = 1; i >= -1; i -= 2)
		{
			t = (-b + i * sqrt(e)) / (2 * a);
			if ((mfFrom <= ok + t * dk) && (ok + t * dk <= mfTo))
			{
				r = mfRadiusFrom + fSlope * (ok + t * dk - mfFrom);
				if (r > 0)
				{
					asHits[iHits].t = t;
					SetAxis(&asHits[iHits].n, miFirst, (x + t * di) / r);
					SetAxis(&asHits[iHits].n, miSecond, (y + t * dj) / r);
					SetAxis(&asHits[iHits].n, miAxis, -fSlope);
					iHits++;
				}
			}
		}
	}
	for (i = 1; i >= -1; i -= 2)
	{
		if (fabs(dk) > SOLID_LEVEL)
		{
			r = (i == 1) ? mfRadiusTo : mfRadiusFrom;
			t = (((i == 1) ? mfTo : mfFrom) - ok) / dk;
			if (PySquare(x + t * di) + PySquare(y + t * dj) <= r * r)
			{
				asHits[iHits].t = t;
				asHits[iHits].n.Init(0, 0, 0);
				SetAxis(&asHits[iHits].n, miAxis, i);
				iHits++;
			}
		}
	}
	return iHits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCylinder::IsInside(const SFloat64Vec3& p) const
{
	float64	f;

	f = GetAxis(p, miAxis);
	if (!((mfFrom <= f) && (f <= mfTo)))
	{
		return false;
	}
	return PyHypot(GetAxis(p, miFirst) - mfFirst, GetAxis(p, miSecond) - mfSecond) <= mfRadiusFrom + (mfRadiusTo - mfRadiusFrom) * (f - mfFrom) / (mfTo - mfFrom);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCylinder::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	float64	fMost;

	fMost = PyGreater(mfRadiusFrom, mfRadiusTo);
	SetAxis(psLow, miAxis, PyLesser(mfFrom, mfTo));
	SetAxis(psHigh, miAxis, PyGreater(mfFrom, mfTo));
	SetAxis(psLow, miFirst, mfFirst - fMost);
	SetAxis(psHigh, miFirst, mfFirst + fMost);
	SetAxis(psLow, miSecond, mfSecond - fMost);
	SetAxis(psHigh, miSecond, mfSecond + fMost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBall::CBall(const SFloat64Vec3& sMiddle, float64 fRadius, const CPaint& cPaint, uint16 uiKind) : CSolid(cPaint, uiKind)
{
	msMiddle = sMiddle;
	mfRadius = fRadius;
	mbCap = false;
	msWay.Init(0, 0, 0);
	mfCapCos = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBall::Cap(const SFloat64Vec3& sWay, float64 fDegrees)
{
	float64	fLength;

	fLength = sqrt(Dot(sWay, sWay));
	mbCap = true;
	msWay.Init(sWay.x / fLength, sWay.y / fLength, sWay.z / fLength);
	mfCapCos = cos(PyRadians(fDegrees));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBall::IsInCap(const SFloat64Vec3& p) const
{
	return !mbCap || (((p.x - msMiddle.x) * msWay.x + (p.y - msMiddle.y) * msWay.y + (p.z - msMiddle.z) * msWay.z) >= mfCapCos * mfRadius - CAP_SLACK);
}


//////////////////////////////////////////////////////////////////////////
//
// It faces whoever is looking, inside as well as out.
//
//////////////////////////////////////////////////////////////////////////
int32 CBall::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	SFloat64Vec3	q;
	SFloat64Vec3	p;
	SFloat64Vec3	n;
	float64			a;
	float64			b;
	float64			c;
	float64			e;
	float64			t;
	int32			iHits;
	int32			i;

	q.Init(o.x - msMiddle.x, o.y - msMiddle.y, o.z - msMiddle.z);
	a = Dot(d, d);
	b = 2 * Dot(q, d);
	c = Dot(q, q) - PySquare(mfRadius);
	e = b * b - 4 * a * c;
	if (!(e >= 0))
	{
		return 0;
	}
	iHits = 0;
	for (i = 1; i >= -1; i -= 2)
	{
		t = (-b + i * sqrt(e)) / (2 * a);
		p = Along(o, t, d);
		if (IsInCap(p))
		{
			n.Init((p.x - msMiddle.x) / mfRadius, (p.y - msMiddle.y) / mfRadius, (p.z - msMiddle.z) / mfRadius);
			if (Dot(n, d) < 0)
			{
				n.Init(-n.x, -n.y, -n.z);
			}
			asHits[iHits].t = t;
			asHits[iHits].n = n;
			iHits++;
		}
	}
	return iHits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBall::IsInside(const SFloat64Vec3& p) const
{
	float64	r;

	r = PyDist(p, msMiddle);
	if (!mbCap)
	{
		return r <= mfRadius;
	}
	return (fabs(r - mfRadius) < CAP_THICKNESS) && IsInCap(p);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBall::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	psLow->Init(msMiddle.x - mfRadius, msMiddle.y - mfRadius, msMiddle.z - mfRadius);
	psHigh->Init(msMiddle.x + mfRadius, msMiddle.y + mfRadius, msMiddle.z + mfRadius);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CQuad::CQuad(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const CPaint& cPaint, uint16 uiKind) : CSolid(cPaint, uiKind)
{
	SFloat64Vec3	u;
	SFloat64Vec3	v;
	SFloat64Vec3	n;
	float64			fLength;

	msCorner = a;
	u.Init(b.x - a.x, b.y - a.y, b.z - a.z);
	v.Init(c.x - a.x, c.y - a.y, c.z - a.z);
	n.Init(u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x);
	fLength = sqrt(Dot(n, n));
	msAlong = u;
	msUp = v;
	msNormal.Init(n.x / fLength, n.y / fLength, n.z / fLength);
	mfAlongSquared = Dot(u, u);
	mfUpSquared = Dot(v, v);
	mfAlongUp = Dot(u, v);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CQuad::Where(const SFloat64Vec3& p, float64* pfAlong, float64* pfUp) const
{
	SFloat64Vec3	q;
	float64			x;
	float64			y;
	float64			k;

	q.Init(p.x - msCorner.x, p.y - msCorner.y, p.z - msCorner.z);
	x = Dot(q, msAlong);
	y = Dot(q, msUp);
	k = mfAlongSquared * mfUpSquared - PySquare(mfAlongUp);
	*pfAlong = (x * mfUpSquared - y * mfAlongUp) / k;
	*pfUp = (y * mfAlongSquared - x * mfAlongUp) / k;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CQuad::GetPlace(const SFloat64Vec3& p, float64* pfAlong, float64* pfUp) const
{
	Where(p, pfAlong, pfUp);
	*pfAlong = *pfAlong * sqrt(mfAlongSquared);
	*pfUp = *pfUp * sqrt(mfUpSquared);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CQuad::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	float64	k;
	float64	t;
	float64	fAlong;
	float64	fUp;

	k = Dot(msNormal, d);
	if (fabs(k) < SOLID_LEVEL)
	{
		return 0;
	}
	t = (msNormal.x * (msCorner.x - o.x) + msNormal.y * (msCorner.y - o.y) + msNormal.z * (msCorner.z - o.z)) / k;
	Where(Along(o, t, d), &fAlong, &fUp);
	if (!((0 <= fAlong) && (fAlong <= 1) && (0 <= fUp) && (fUp <= 1)))
	{
		return 0;
	}
	asHits[0].t = t;
	asHits[0].n = msNormal;
	if (!(k > 0))
	{
		asHits[0].n.Init(-msNormal.x, -msNormal.y, -msNormal.z);
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CQuad::IsInside(const SFloat64Vec3& p) const
{
	float64	fAlong;
	float64	fUp;

	if (fabs(msNormal.x * (p.x - msCorner.x) + msNormal.y * (p.y - msCorner.y) + msNormal.z * (p.z - msCorner.z)) > QUAD_THICKNESS)
	{
		return false;
	}
	Where(p, &fAlong, &fUp);
	return (0 <= fAlong) && (fAlong <= 1) && (0 <= fUp) && (fUp <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CQuad::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	float64	f;
	int32	iAxis;
	int32	i;

	for (iAxis = 0; iAxis < 3; iAxis++)
	{
		for (i = 0; i < 4; i++)
		{
			f = GetAxis(msCorner, iAxis) + (i >> 1) * GetAxis(msAlong, iAxis) + (i & 1) * GetAxis(msUp, iAxis);
			SetAxis(psLow, iAxis, (i == 0) ? f : PyLesser(f, GetAxis(*psLow, iAxis)));
			SetAxis(psHigh, iAxis, (i == 0) ? f : PyGreater(f, GetAxis(*psHigh, iAxis)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWire::CWire(const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, const SPaint& sColour, uint16 uiKind, int32 iWide, bool bThin) : CSolid(sColour, uiKind)
{
	msFrom = sFrom;
	msTo = sTo;
	msColour = sColour;
	miWide = iWide;
	mbThin = bThin;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWire::IsWire(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CWire::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWire::IsInside(const SFloat64Vec3& p) const
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWire::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	psLow->Init(PyLesser(msFrom.x, msTo.x), PyLesser(msFrom.y, msTo.y), PyLesser(msFrom.z, msTo.z));
	psHigh->Init(PyGreater(msFrom.x, msTo.x), PyGreater(msFrom.y, msTo.y), PyGreater(msFrom.z, msTo.z));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 ShrinkPoint(const SFloat64Vec3& p, float64 fAcross, float64 fUp, float64 fHigh)
{
	return SFloat64Vec3(4 + (p.x - 8) * fAcross, 4 + (p.y - 8) * fAcross, fUp + p.z * fHigh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolid::Shrink(float64 fAcross, float64 fUp, float64 fHigh)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Only one that stands upright.
//
//////////////////////////////////////////////////////////////////////////
void CCylinder::Shrink(float64 fAcross, float64 fUp, float64 fHigh)
{
	SFloat64Vec3	p;

	if (miAxis != 2)
	{
		return;
	}
	p = ShrinkPoint(SFloat64Vec3(mfFirst, mfSecond, 0), fAcross, fUp, fHigh);
	mfFirst = p.x;
	mfSecond = p.y;
	mfFrom = fUp + mfFrom * fHigh;
	mfTo = fUp + mfTo * fHigh;
	mfRadiusFrom = mfRadiusFrom * fAcross * 1.1;
	mfRadiusTo = mfRadiusTo * fAcross * 1.1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBall::Shrink(float64 fAcross, float64 fUp, float64 fHigh)
{
	msMiddle = ShrinkPoint(msMiddle, fAcross, fUp, fHigh);
	mfRadius = PyGreater(.3, mfRadius * fAcross * 1.1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWire::Shrink(float64 fAcross, float64 fUp, float64 fHigh)
{
	msFrom = ShrinkPoint(msFrom, fAcross, fUp, fHigh);
	msTo = ShrinkPoint(msTo, fAcross, fUp, fHigh);
}

