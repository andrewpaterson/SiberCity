/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __FACED_VEHICLE_H__
#define __FACED_VEHICLE_H__
#include "BaseLib/ArrayTemplate.h"
#include "SiberCityLib/VehicleKinds.h"
#include "FigureMath.h"
#include "Model.h"
#include "Sheet.h"


#define FACED_POINTS		20			//Of a face at most.
#define FACED_ROADS			4
#define FACED_WAYS_A_ROAD	(VEHICLE_HEADINGS / FACED_ROADS)


//One of a vehicle's flat faces.  What's painted on a surface is only laid on the same one.
struct SVehicleFace
{
	SPaint			sPaint;
	int32			iSurface;
	float64			fNearer;		//Something on another face is put before it.
	bool			bSeam;			//Where two plates of one surface meet.
	SFloat64Vec3	asPoints[FACED_POINTS];
	int32			iPoints;
};


//What's seen of it at a pixel.
struct SVehicleSeen
{
	const SVehicleFace*	psFace;			//NULL for nothing.
	SFloat64Vec3		sPlace;
	float64				fNear;
};


//A vehicle that's a model of flat faces.  PixelLab paints over a guide of it from the four ways along the roads, and what it painted is laid on the
//model's faces for the ways between, so that all twelve have the same plates and bolts.  Until it has, it's as it's modelled.
class CFacedVehicle
{
protected:
	CArrayTemplate<SVehicleFace>	masFaces;
	CSheet							mcPainted;
	int32							miLastPlate;		//There's an edge between any two surfaces up to this,
	int32							miAsModelled;		//and those from this on aren't as they're painted.

public:
	void	Init(int32 iLastPlate, int32 iAsModelled);
	virtual void	Kill(void);

	bool	Load(const char* szPainted);
	bool	Save(uint8 uiKind, const char* szGuide);

protected:
	SVehicleFace*	Add(const SPaint& sPaint, int32 iSurface, float64 fNearer);
	void	AddFace(const SPaint& sPaint, int32 iSurface, float64 fNearer, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4);
	void	AddSeam(const SPaint& sPaint, int32 iSurface, SFloat64Vec3 s1, SFloat64Vec3 s2, SFloat64Vec3 s3, SFloat64Vec3 s4);
	void	AddRound(const SPaint& sPaint, int32 iSurface, float64 fNearer, float64 fAlong, float64 fAcross, float64 fHigh, float64 fRadius);

	void	DrawGuide(CSheet* pcSheet);
	void	Draw(CSheet* pcSheet, uint8 uiHeading);
	virtual void	DrawOver(CSheet* pcSheet, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading);		//What isn't painted, on all of it.
	virtual SPaint	Finish(const SPaint& sPaint, int32 iSurface);									//What's painted there, as it's to be.

	void	Look(CArrayTemplate<SVehicleSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading);
	void	LookAtFace(CArrayTemplate<SVehicleSeen>* pasSeen, int32 iBox, int32 iMiddleX, int32 iMiddleY, uint8 uiHeading, const SVehicleFace* psFace);
	SPaint	GetPainted(CArrayTemplate<SVehicleSeen>* apasRoads, const SVehicleSeen* psSeen, uint8 uiHeading);
	bool	FindPainted(CArrayTemplate<SVehicleSeen>* pasRoad, const SVehicleSeen* psSeen, uint8 uiRoad, SPaint* psPaint);
	void	DrawLines(CSheet* pcSheet, CArrayTemplate<SVehicleSeen>* pasSeen, int32 iLeft, int32 iTop, int32 iBox);
	bool	IsCrease(const SVehicleFace* psFace, const SVehicleFace* psBeside);
};


SFloat64Vec3	ProjectOnRoad(const SFloat64Vec3& sPlace, uint8 uiHeading);		//In fine cells along, across to the right and up, to pixels from its middle on the road.


#endif // __FACED_VEHICLE_H__

