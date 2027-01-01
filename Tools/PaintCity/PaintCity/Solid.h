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
#ifndef __SOLID_H__
#define __SOLID_H__
#include "SiberCityLib/FineKind.h"
#include "Paint.h"


#define SOLID_HITS		4		//The most times a line goes in or out of one.


//Where a line from o along d meets a solid: o + t d, and the way the solid faces there.
struct SSolidHit
{
	float64			t;
	SFloat64Vec3	n;
};


//What's seen of a solid.
struct SSolidSeen
{
	float64			t;
	SFloat64Vec3	p;
	SFloat64Vec3	n;
	SPaint			sPaint;
};


//One of the small shapes a prop is made of, in fine cells: x east, y south, z up, and a prop's front is to its south.
class CSolid
{
public:
	CPaint	mcPaint;
	uint16	muiKind;	//EFineKind its fine cells are of, or FK_Air if it has none.
	bool	mbKeep;		//Lit, and never painted over.
	bool	mbUnpainted;	//Put in since its model was painted, so that what's painted there isn't of it.
	bool	mbPlainEdge;	//Has no outline, as more of it goes on from there in the next game cell.
	bool	mbSoft;		//Somebody sits or stands on it, and none of them is to sink into it.
	bool	mbTurned;	//Round an upright line through mfTurnX and mfTurnY.

protected:
	float64	mfTurnX;
	float64	mfTurnY;
	float64	mafCos[2];	//Into the solid as it's modelled, and back again.
	float64	mafSin[2];

public:
					CSolid(const CPaint& cPaint, uint16 uiKind);
	virtual			~CSolid();

	CSolid*			Turn(float64 fDegrees, float64 x, float64 y);
	CSolid*			Keep(bool bKeepIt = true);
	CSolid*			LeaveUnpainted(void);
	CSolid*			LeaveEdge(void);
	CSolid*			Soften(void);
	SFloat64Vec3	GetTurned(const SFloat64Vec3& p, bool bBack, bool bDirection) const;
	virtual bool	Cast(SSolidSeen* psSeen, const SFloat64Vec3& o, const SFloat64Vec3& d) const;
	bool			Has(const SFloat64Vec3& p) const;
	void			GetCorners(SFloat64Vec3* asCorners) const;		//Eight, of a box it's in.

	virtual bool	IsWire(void) const;
	virtual void	Shrink(float64 fAcross, float64 fUp, float64 fHigh);		//As ShrinkPoint does.

protected:
	virtual int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const = 0;
	virtual bool	IsInside(const SFloat64Vec3& p) const = 0;
	virtual void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const = 0;
	virtual SPaint	GetPaint(const SFloat64Vec3& p, const SFloat64Vec3& n) const;
};


class CBox : public CSolid
{
protected:
	SFloat64Vec3	msLow;
	SFloat64Vec3	msHigh;

public:
			CBox(const SFloat64Vec3& sLow, const SFloat64Vec3& sHigh, const CPaint& cPaint, uint16 uiKind);

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


//Along an axis, 0 to 2, with its middle given in the other two.  It may be wider at one end.
class CCylinder : public CSolid
{
protected:
	int32	miAxis;
	int32	miFirst;	//The other two axes.
	int32	miSecond;
	float64	mfFirst;
	float64	mfSecond;
	float64	mfRadiusFrom;
	float64	mfRadiusTo;
	float64	mfFrom;
	float64	mfTo;

public:
			CCylinder(int32 iAxis, float64 fFirst, float64 fSecond, float64 fRadiusFrom, float64 fRadiusTo, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind);
	void	Shrink(float64 fAcross, float64 fUp, float64 fHigh) override;

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


//A sphere, or the cap of it that's within so many degrees of a way: a dome or a dish.
class CBall : public CSolid
{
protected:
	SFloat64Vec3	msMiddle;
	float64			mfRadius;
	bool			mbCap;
	SFloat64Vec3	msWay;
	float64			mfCapCos;

public:
			CBall(const SFloat64Vec3& sMiddle, float64 fRadius, const CPaint& cPaint, uint16 uiKind);
	void	Shrink(float64 fAcross, float64 fUp, float64 fHigh) override;
	void	Cap(const SFloat64Vec3& sWay, float64 fDegrees);

protected:
	bool	IsInCap(const SFloat64Vec3& p) const;
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


//The parallelogram from a corner with edges to two others.
class CQuad : public CSolid
{
protected:
	SFloat64Vec3	msCorner;
	SFloat64Vec3	msAlong;
	SFloat64Vec3	msUp;
	SFloat64Vec3	msNormal;
	float64			mfAlongSquared;
	float64			mfUpSquared;
	float64			mfAlongUp;

public:
			CQuad(const SFloat64Vec3& a, const SFloat64Vec3& b, const SFloat64Vec3& c, const CPaint& cPaint, uint16 uiKind);
	void	GetPlace(const SFloat64Vec3& p, float64* pfAlong, float64* pfUp) const;		//In fine cells along each edge.

protected:
	void	Where(const SFloat64Vec3& p, float64* pfAlong, float64* pfUp) const;		//0 to 1 along each.
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


//A line a pixel or two thick, drawn on the picture and lit the same everywhere.
class CWire : public CSolid
{
public:
	SFloat64Vec3	msFrom;
	SFloat64Vec3	msTo;
	SPaint			msColour;
	int32			miWide;
	bool			mbThin;		//It makes no fine cells.

			CWire(const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, const SPaint& sColour, uint16 uiKind, int32 iWide, bool bThin);
	bool	IsWire(void) const override;
	void	Shrink(float64 fAcross, float64 fUp, float64 fHigh) override;

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


float64	GetAxis(const SFloat64Vec3& v, int32 iAxis);
void	SetAxis(SFloat64Vec3* pv, int32 iAxis, float64 f);

//From 2 by 2 game cells to the middle of one: fAcross as wide, fHigh as high and then fUp from the ground.
SFloat64Vec3	ShrinkPoint(const SFloat64Vec3& p, float64 fAcross, float64 fUp, float64 fHigh);


#endif // __SOLID_H__
