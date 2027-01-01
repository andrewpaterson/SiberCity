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
#include <stdlib.h>
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehicleColours.h"
#include "SiberCityLib/VehiclePictures.h"
#include "ArmouredVan.h"
#include "Bakkie.h"
#include "CarrierSheets.h"
#include "Commands.h"
#include "LawStar.h"
#include "Scooter.h"
#include "Sheet.h"
#include "VehicleDoors.h"


//A vehicle that's parked is seen from behind or from in front, and one of its sides with it.  A door is only given for the two of the
//four ways that go to the right, as the others are the same seen in a mirror.
#define DOOR_VIEWS			2
#define DOOR_POINTS			8
#define DOOR_NO_POINT		{0, 0}
#define DOOR_STAGES			2		//Half open, and open.

#define DOOR_ALONG			5.0		//Pixels across that a fine cell is, along the vehicle or across it.
#define DOOR_DOWN			2.5		//Pixels down, for the same.
#define DOOR_HIGH			6.0		//And up.
#define DOOR_DEEPER			(5.0 / 6.0)	//Fine cells lower that a line of sight is for each one it goes in.
#define DOOR_DEEPEST		9.0
#define DOOR_STEP			0.05

#define DOOR_WHEELS			2
#define DOOR_WHEEL_WIDE		6.6		//From its middle.
#define DOOR_WHEEL_HIGH		8.2

//A wing is bent where its window ends: out and down from the roof to there, and then straight down.  In fine cells.
#define WING_WINDOW_OUT		0.8
#define WING_WINDOW_DOWN	1.55
#define WING_DOOR_DOWN		1.8
#define WING_THICK			0.45		//From its outside to its lining,
#define WING_LAYERS			12			//in so many steps.
#define WING_LONG			5.0			//Farther than it goes along the vehicle.
#define WING_STEP			0.04
#define WING_LIGHT			0.45		//How much lighter its outside is when it faces the sky, as the roof does.
#define WING_EDGE			0.72		//How light the edge between its outside and its lining is.
#define WING_NEARER			0.04		//Its outside and its lining are put before its edge where they meet.
#define WING_SEAM			3			//Pixels from its front or its back that the seam can be.
#define WING_RIM			2			//Pixels round its lining that are painted.
#define WING_GLASS			22			//Darker than this is glass.
#define WING_REST			0.35		//How far down its lining the armrest is,
#define WING_REST_TO		0.52

#define DOOR_RIB			0.8		//From one rib of the floor to the next, in fine cells.

#define DOOR_OUT_X			2.0		//How far out a door comes before it slides.
#define DOOR_OUT_Y			1.0


enum EDoorWay
{
	DW_Slide,		//Back along the side.
	DW_Wing,		//Up and out, on a hinge along the edge of the roof.
	DW_Part,		//A pair at the back, that go into the sides.
};


struct SDoorPoint
{
	float64		x;
	float64		y;
};


//Something inside, in fine cells: along from the back of the way in, deep from the side, and high from its sill.
struct SInside
{
	float64		fAlong;
	float64		fAlongTo;
	float64		fDeep;
	float64		fDeepTo;
	float64		fHigh;
	float64		fHighTo;
	SPaint		sColour;
	bool		bLit;
};


#define DOOR_INSIDES	10


struct SPaintedDoor
{
	uint8		uiKind;
	EDoorWay	eWay;
	SDoorPoint	aasEdges[DOOR_VIEWS][DOOR_POINTS];		//Of what opens, in a box of VEHICLE_BOX_WIDTH by VEHICLE_BOX_HEIGHT, from behind and from in front.
	SDoorPoint	asSills[DOOR_VIEWS];					//The lowest of the way in, at the end that's nearer the vehicle's back, or at the left of a pair.
	SDoorPoint	asHinges[DOOR_VIEWS];					//Where a wing's is, at the end that's nearer the vehicle's back, or the middle of a pair.
	float64		afMoved[DOOR_STAGES];					//Fine cells it's slid, or how far round it's turned.
	SDoorPoint	aasWheels[DOOR_VIEWS][DOOR_WHEELS];		//What it slides behind.
	SInside		asInsides[DOOR_INSIDES];
};


#define LOOK_STAGES			(DOOR_STAGES + 1)	//Shut too.
#define LOOK_ACROSS			6


//The vehicles as they're painted, with nothing to be seen through their glass.
class CParkedPictures
{
protected:
	CPropTable			mcProps;
	CPropPictures		mcPictures;
	CVehiclePictures	mcVehicles;

public:
	void	Init(void);
	void	Kill(void);

	void	Draw(CSheet* pcDest, int32 x, int32 y, uint8 uiKind, uint8 uiColour, int32 iHeading);
};


//A door that's a wing, as something solid: bent as the vehicle's side is, and as thick as WING_THICK.  Its outside is taken from the
//picture of the vehicle with it shut.
class CWing
{
protected:
	CSheet*					mpcShut;
	const SPaintedDoor*		mpsDoor;
	int32					miView;
	bool					mbMirror;
	float64					mfCos;
	float64					mfSin;
	SPaint					msBody;
	CArrayTemplate<float64>	mafNear;		//How near what's in each pixel is.

public:
	void	Init(CSheet* pcShut, const SPaintedDoor* psDoor, int32 iView, bool bMirror, float64 fDegrees);
	void	Kill(void);

	void	Draw(CSheet* pcDest);

protected:
	bool	IsOnDoor(float64 x, float64 y) const;
	SPaint	GetShut(int32 x, int32 y) const;
	SPaint	FindBody(void) const;
	SPaint	GetOutside(const SDoorPoint& sShut, bool bWindow) const;
	SPaint	GetInside(const SDoorPoint& sShut, bool bWindow, float64 fPart) const;
	void	Put(CSheet* pcDest, float64 fAlong, float64 fOut, float64 fDown, float64 fNearer, const SPaint& sPaint);
	void	DrawThrough(CSheet* pcDest, float64 fAlong, bool bWindow, float64 fPart);
};


static const SPaint	gsDoorEdge = {9, 12, 14};
static const SPaint	gsWingLining = {108, 94, 72};		//The inside of a wing, that's seen when it's up,
static const SPaint	gsWingRest = {62, 55, 46};			//its armrest,
static const SPaint	gsWingGlass = {38, 52, 60};		//and its window, with the sky behind it.
static const SPaint	gsDoorDark = {13, 16, 19};


static const SPaintedDoor	gasDoors[] =
{
	{VK_Car, DW_Slide,
		{{{82, 71}, {99, 61.5}, {101.5, 71}, {104.5, 76}, {104.5, 87}, {85, 97}, {85, 84}, {82, 82}}, {{49, 65.5}, {65, 74}, {68, 84}, {68, 103.5}, {47, 93}, {47, 80}, {49, 79}, DOOR_NO_POINT}},
		{{85, 96}, {47, 92}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.7, 3.5}, {{{67, 105.5}, DOOR_NO_POINT}, {{31, 86}, DOOR_NO_POINT}},
		{
			{-1, 6, 0, 9, -3, 0, {40, 38, 40}},
			{-.6, .5, .5, 3.1, 0, 3.9, {112, 56, 48}}, {-.6, 2.5, .5, 3.1, 0, 1.5, {112, 56, 48}},
			{-.6, .5, 3.7, 6.3, 0, 3.9, {92, 46, 40}}, {-.6, 2.5, 3.7, 6.3, 0, 1.5, {92, 46, 40}},
			{3.3, 3.5, .8, 1.6, 1.9, 2.3, {104, 206, 200}, true}, {3.4, 5, .2, 6.5, 1.2, 2.7, {48, 50, 52}},
			{-1, 6, 6.8, 9, 0, 9, {30, 38, 40}},
		}},
	{VK_Saloon, DW_Wing,
		{{{75.5, 75.5}, {82, 71.5}, {89, 71.5}, {99, 77}, {99, 86}, {80, 95.5}, {79.5, 86}, DOOR_NO_POINT}, {{46, 69}, {56, 70.5}, {64, 89.5}, {61, 91}, {61, 98.5}, {42, 89}, {42, 81}, DOOR_NO_POINT}},
		{{80, 95.5}, {42, 89}}, {{76, 75}, {47, 68}},
		{58, 88}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-1, 6, 0, 9, -3, 0, {34, 36, 40}},
			{-.8, .3, .5, 3, 0, 3.2, {126, 110, 84}}, {-.8, 2.6, .5, 3, 0, 1, {126, 110, 84}},
			{-.8, .3, 3.6, 6, 0, 3.2, {104, 91, 70}}, {-.8, 2.6, 3.6, 6, 0, 1, {104, 91, 70}},
			{3.1, 3.3, .8, 1.8, 1.3, 1.7, {240, 160, 80}, true}, {3.2, 5, .2, 6, .6, 2, {44, 46, 50}},
			{-1, 6, 6.4, 9, 0, 9, {26, 30, 34}},
		}},
	{VK_Van, DW_Slide,
		{{{75, 68.5}, {95.5, 58}, {97, 60}, {97, 91.5}, {79, 100.5}, {78.5, 94}, {75, 90}, DOOR_NO_POINT}, {{39.5, 58}, {59.5, 69}, {59, 101}, {41, 92}, {40, 88}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{76, 101.5}, {40, 91.5}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.9, 3.9}, {{{59, 108}, {72.5, 101.5}}, {{21.8, 81}, {34.5, 88}}},
		{
			{-3, 9, 0, 9, -3, 0, {54, 62, 68}},
			{-.6, 1.2, 1.6, 3.6, 0, 2.2, {66, 88, 92}}, {2, 3.8, 2.6, 4.6, 0, 1.5, {96, 62, 56}}, {4.4, 6.4, 1.1, 3.4, 0, 1.9, {66, 88, 92}},
			{-3, 9, 5.9, 6.1, 3.6, 3.9, {122, 200, 196}, true}, {-3, 9, 6, 9, 0, 9, {50, 58, 64}},
		}},
	{VK_Van, DW_Part,
		{{{16.5, 67.5}, {42, 79.5}, {42, 108.5}, {16.5, 96.5}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{16.5, 96.5}}, {{28.8, 0}},
		{1.1, 2.3}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 6, 0, 9, -3, 0, {54, 62, 68}},
			{.2, 1.9, 1.2, 3.4, 0, 2.4, {66, 88, 92}}, {.2, 1.5, 3.6, 5.6, 0, 1.5, {96, 62, 56}}, {3.4, 4.8, 2, 4.4, 0, 1.9, {74, 82, 86}},
			{4.95, 5.2, 0, 9, 3.6, 3.9, {122, 200, 196}, true},
			{5.1, 7, 0, 9, 0, 9, {50, 58, 64}}, {-2, 0, 0, 9, 0, 9, {42, 50, 56}},
		}},
	{VK_Truck, DW_Slide,
		{{{104, 53}, {123.5, 43}, {124.5, 66}, {104, 76}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}, {{68, 68.5}, {87, 78}, {87.5, 99.5}, {68, 90}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{104, 76}, {68, 90}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.7, 3.6}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {44, 46, 50}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {116, 58, 48}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {116, 58, 48}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {95, 47, 39}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {95, 47, 39}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {236, 164, 88}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {50, 54, 58}},
			{-3, 9, 6.2, 9, 0, 9, {34, 40, 44}}, {-3, -0.5, 0, 9, 0, 9, {38, 42, 46}},
		}},
	{VK_Truck, DW_Part,
		{{{12, 53}, {45, 69}, {45, 104.5}, {12, 90}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{12, 90}, DOOR_NO_POINT}, {{29.7, 0}, DOOR_NO_POINT},
		{1.5, 3}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 6.6, 0, 9, -3, 0, {58, 64, 68}},
			{0.3, 2.6, 1, 3.4, 0, 2.6, {108, 66, 54}}, {0.4, 2.2, 3.6, 5.6, 0, 3.4, {64, 90, 96}}, {3.8, 6, 1.8, 4.4, 0, 2.2, {70, 86, 90}},
			{2.8, 3.6, 2, 3, 0, 1, {124, 104, 74}}, {6.5, 9, 0, 9, 0, 9, {56, 62, 64}}, {-2, 0, 0, 9, 0, 9, {46, 52, 54}},
		}},
	{VK_Police, DW_Slide,
		{{{79, 69.5}, {88, 64.5}, {93, 64.5}, {97, 70}, {104, 74}, {104.5, 87}, {81, 98.5}, {81, 84}}, {{46.5, 64}, {60, 69}, {62, 81}, {66.5, 87}, {66, 103}, {43.5, 91.5}, {43.5, 80}, {46, 79}}},
		{{81, 98.5}, {43.5, 91.5}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{2, 4.1}, {{{72.5, 102.5}, {59, 108.5}}, {{34, 87.5}, {21.5, 81.5}}},
		{
			{-3, 9, 0, 9, -3, 0, {40, 42, 48}},
			{-0.4, 0.7, 0.5, 2.9, 0, 3.2, {66, 74, 92}}, {-0.4, 2.7, 0.5, 2.9, 0, 1.2, {66, 74, 92}},
			{-0.4, 0.7, 3.5, 5.9, 0, 3.2, {54, 61, 76}}, {-0.4, 2.7, 3.5, 5.9, 0, 1.2, {54, 61, 76}},
			{3.6, 3.8, 0.8, 1.6, 1.3, 1.7, {104, 206, 200}, true}, {3.7, 3.9, 2.4, 2.8, 1.4, 1.8, {236, 120, 70}, true}, {3.7, 6, 0.2, 6.2, 0.6, 2, {48, 52, 56}},
			{-3, 9, 6.4, 9, 0, 9, {30, 34, 42}},
		}},
	{VK_Ambulance, DW_Slide,
		{{{103, 48}, {109, 46.5}, {119, 59}, {119, 70}, {103, 78}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}, {{65, 66}, {73, 69}, {83, 92}, {83, 99}, {65, 90}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{103, 78}, {65, 90}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.5, 3.1}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {44, 46, 50}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {62, 104, 108}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {62, 104, 108}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {50, 85, 88}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {50, 85, 88}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {236, 164, 88}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {50, 54, 58}},
			{-3, 9, 6.2, 9, 0, 9, {34, 40, 44}}, {-3, -0.5, 0, 9, 0, 9, {38, 42, 46}},
		}},
	{VK_Ambulance, DW_Part,
		{{{14.5, 54}, {41, 66.5}, {41, 108}, {14.5, 95}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{14.5, 95}, DOOR_NO_POINT}, {{28.5, 0}, DOOR_NO_POINT},
		{1.2, 2.4}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 5.3, 0, 9, -3, 0, {112, 120, 120}},
			{1.4, 3.6, 0.6, 7, 1.6, 2.2, {196, 204, 200}}, {1.4, 3.6, 2.4, 7, 2.2, 2.5, {168, 58, 52}}, {1.6, 3.4, 0.8, 7, 1.2, 1.6, {70, 78, 82}},
			{0, 1, 2, 9, 0, 2.6, {120, 150, 152}}, {4.4, 5.3, 1.4, 9, 0, 3, {120, 150, 152}},
			{0, 5.3, 3.2, 3.8, 5.2, 5.5, {232, 244, 236}, true}, {5.3, 9, 0, 9, 0, 9, {150, 158, 154}}, {-2, 0, 0, 9, 0, 9, {120, 128, 126}},
		}},
	{VK_RubbishTruck, DW_Slide,
		{{{105, 50}, {123.5, 41}, {124, 65}, {105, 74.5}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}, {{67.5, 66}, {87, 76}, {87, 98.5}, {67.5, 89}, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{105, 74.5}, {67.5, 89}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.7, 3.5}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {44, 46, 50}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {96, 82, 60}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {96, 82, 60}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {78, 67, 49}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {78, 67, 49}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {236, 164, 88}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {50, 54, 58}},
			{-3, 9, 6.2, 9, 0, 9, {34, 40, 44}}, {-3, -0.5, 0, 9, 0, 9, {38, 42, 46}},
		}},
	{VK_ArmouredVan, DW_Slide,
		{{{90.9, 53.0}, {102.2, 47.4}, {112.2, 60.5}, {112.2, 71.6}, {107.0, 74.2}, {105.2, 82.6}, {95.2, 87.6}, {95.2, 69.0}}, {{59.6, 60.3}, {70.8, 65.9}, {72.2, 84.7}, {72.2, 95.8}, {67.0, 93.2}, {65.2, 99.8}, {55.2, 94.8}, {55.2, 76.2}}},
		{{95.2, 87.6}, {55.2, 94.8}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.5, 3.1}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {40, 42, 48}},
			{-0.4, 0.8, 0.5, 2.6, 0, 3.6, {72, 78, 92}}, {-0.4, 2.4, 0.5, 2.6, 0, 1.4, {72, 78, 92}},
			{-0.4, 0.8, 3.6, 5.8, 0, 3.6, {58, 64, 76}}, {-0.4, 2.4, 3.6, 5.8, 0, 1.4, {58, 64, 76}},
			{2.9, 3.1, 0.8, 1.8, 1.5, 1.9, {90, 176, 232}, true}, {3, 6, 0.2, 6, 0.7, 2.2, {46, 50, 58}},
			{-3, 9, 6.2, 9, 0, 9, {32, 36, 42}}, {-3, -0.5, 0, 9, 0, 9, {36, 40, 46}},
		}},
	{VK_ArmouredVan, DW_Part,
		{{{16.3, 59.2}, {45.3, 73.7}, {48.2, 91.2}, {48.2, 108.9}, {10.8, 90.2}, {10.8, 72.5}, DOOR_NO_POINT, DOOR_NO_POINT}},
		{{10.8, 90.2}, DOOR_NO_POINT}, {{29.5, 0}, DOOR_NO_POINT},
		{1.6, 3.2}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{0, 7.5, 0, 9, -3, 0, {62, 66, 74}},
			{0, 1.7, 0.6, 7.4, 0.9, 1.4, {84, 92, 110}}, {5.8, 7.5, 0.6, 7.4, 0.9, 1.4, {84, 92, 110}},
			{0, 0.5, 0.6, 7.4, 1.4, 3.4, {66, 72, 86}}, {7, 7.5, 0.6, 7.4, 1.4, 3.4, {66, 72, 86}},
			{2.6, 4.9, 6.4, 7.4, 0.3, 3.2, {48, 52, 60}},
			{0, 7.5, 3.2, 3.7, 5, 5.3, {126, 200, 246}, true}, {0, 7.5, 7.5, 9, 0, 9, {76, 82, 94}}, {7.5, 9, 0, 9, 0, 9, {70, 76, 88}}, {-2, 0, 0, 9, 0, 9, {60, 66, 76}},
		}},
	{VK_Bakkie, DW_Slide,
		{{{81.2, 57.3}, {92.7, 51.8}, {104.7, 66.2}, {104.7, 72.8}, {102.5, 83.5}, {86.2, 91.6}, {86.2, 75.4}, DOOR_NO_POINT}, {{51.2, 55.3}, {62.2, 61.0}, {64.7, 82.7}, {64.7, 89.2}, {62.5, 97.7}, {46.2, 89.6}, {46.2, 73.4}, DOOR_NO_POINT}},
		{{86.2, 91.6}, {46.2, 89.6}}, {DOOR_NO_POINT, DOOR_NO_POINT},
		{1.5, 3.1}, {{DOOR_NO_POINT, DOOR_NO_POINT}, {DOOR_NO_POINT, DOOR_NO_POINT}},
		{
			{-3, 9, 0, 9, -3, 0, {40, 42, 46}},
			{0, 1.1, 0.5, 2.6, 0, 3.4, {104, 74, 48}}, {0, 2.5, 0.5, 2.6, 0, 1.2, {104, 74, 48}},
			{0, 1.1, 3.6, 5.8, 0, 3.4, {85, 61, 39}}, {0, 2.5, 3.6, 5.8, 0, 1.2, {85, 61, 39}},
			{3.1, 3.3, 0.8, 1.8, 1.4, 1.8, {104, 206, 200}, true}, {3.2, 6, 0.2, 6, 0.7, 2.1, {46, 48, 52}},
			{-3, 9, 6.4, 9, 0, 9, {32, 36, 40}}, {-3, 0, 0, 9, 0, 9, {36, 39, 43}},
		}},
};


//////////////////////////////////////////////////////////////////////////
//
// The list ends at a point that's nowhere, or when it's full.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInEdges(const SDoorPoint* asEdges, float64 x, float64 y)
{
	int32	iPoints;

	for (iPoints = 0; (iPoints < DOOR_POINTS) && (asEdges[iPoints].x != 0); iPoints++);
	return IsInOutline(asEdges, iPoints, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// What's seen through a door that's open, on the pixel's line of sight.  iView is 0 from behind and 1 from in front.
//
//////////////////////////////////////////////////////////////////////////
static SPaint LookInside(const SPaintedDoor* psDoor, int32 iView, float64 x, float64 y)
{
	const SInside*	psInside;
	float64			fAlong;
	float64			fDeep;
	float64			fHigh;
	float64			fSlope;
	float64			fLight;
	int32			i;

	//From behind, the side goes up to the right, and from in front it goes down.  The back goes down.
	fSlope = ((iView == 1) || (psDoor->eWay == DW_Part)) ? DOOR_DOWN : -DOOR_DOWN;
	fAlong = (x - psDoor->asSills[iView].x) / DOOR_ALONG;
	fHigh = (psDoor->asSills[iView].y + fAlong * fSlope - y) / DOOR_HIGH;
	for (fDeep = 0; fDeep < DOOR_DEEPEST; fDeep += DOOR_STEP)
	{
		for (i = 0; i < DOOR_INSIDES; i++)
		{
			psInside = &psDoor->asInsides[i];
			if ((fAlong >= psInside->fAlong) && (fAlong < psInside->fAlongTo) && (fDeep >= psInside->fDeep) && (fDeep < psInside->fDeepTo) && (fHigh >= psInside->fHigh) && (fHigh < psInside->fHighTo))
			{
				if (psInside->bLit)
				{
					return psInside->sColour;
				}

				//Its top is the lightest, then what faces the way in.
				fLight = (psInside->fHighTo - fHigh < DOOR_STEP * 1.5) ? 1 : ((fDeep - psInside->fDeep < DOOR_STEP * 1.5) ? .72 : .5);
				if ((psInside->fHighTo <= 0) && (fmod(fDeep, DOOR_RIB) < DOOR_RIB / 4))
				{
					fLight = .8;
				}
				fLight *= 1 - fDeep * .075;
				return Truncate(psInside->sColour.r * fLight, psInside->sColour.g * fLight, psInside->sColour.b * fLight);
			}
		}
		fAlong += (fSlope < 0) ? DOOR_STEP : -DOOR_STEP;
		fHigh -= DOOR_STEP * DOOR_DEEPER;
	}
	return gsDoorDark;
}


//////////////////////////////////////////////////////////////////////////
//
// Where on the shut door what's at that pixel was, or nowhere.
//
//////////////////////////////////////////////////////////////////////////
static SDoorPoint FindShut(const SPaintedDoor* psDoor, int32 iView, int32 iStage, float64 x, float64 y)
{
	SDoorPoint	sPoint;
	float64		fMoved;

	fMoved = psDoor->afMoved[iStage];
	if (psDoor->eWay == DW_Part)
	{
		fMoved = (x < psDoor->asHinges[0].x) ? fMoved : -fMoved;
		sPoint.x = x + fMoved * DOOR_ALONG;
		sPoint.y = y + fMoved * DOOR_DOWN;
		if ((x < psDoor->asHinges[0].x) != (sPoint.x < psDoor->asHinges[0].x))
		{
			sPoint.x = 0;
		}
		return sPoint;
	}
	sPoint.x = x - ((iView == 1) ? -DOOR_OUT_X : DOOR_OUT_X) + fMoved * DOOR_ALONG;
	sPoint.y = y - DOOR_OUT_Y + fMoved * ((iView == 1) ? DOOR_DOWN : -DOOR_DOWN);
	return sPoint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBehindWheel(const SDoorPoint* asWheels, float64 x, float64 y)
{
	float64		fX;
	float64		fY;
	int32		i;

	for (i = 0; (i < DOOR_WHEELS) && (asWheels[i].x != 0); i++)
	{
		fX = (x - asWheels[i].x) / DOOR_WHEEL_WIDE;
		fY = (y - asWheels[i].y) / DOOR_WHEEL_HIGH;
		if (fX * fX + fY * fY < 1)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The door itself, wherever it's got to.
//
//////////////////////////////////////////////////////////////////////////
static void DrawMovedDoor(CSheet* pcDest, CSheet* pcShut, const SPaintedDoor* psDoor, int32 iView, bool bMirror, int32 iStage)
{
	SDoorPoint	sShut;
	SPaint		sPaint;
	int32		iFrom;
	int32		x;
	int32		y;

	for (y = 0; y < VEHICLE_BOX_HEIGHT; y++)
	{
		for (x = 0; x < VEHICLE_BOX_WIDTH; x++)
		{
			sShut = FindShut(psDoor, iView, iStage, x, y);
			sShut.x = floor(sShut.x + .5);
			sShut.y = floor(sShut.y + .5);
			if ((sShut.x == 0) || !IsInEdges(psDoor->aasEdges[iView], sShut.x, sShut.y))
			{
				continue;
			}
			iFrom = bMirror ? (VEHICLE_BOX_WIDTH - 1 - (int32)sShut.x) : (int32)sShut.x;
			sPaint = pcShut->IsClear(iFrom, (int32)sShut.y) ? gsDoorEdge : pcShut->GetPaint(iFrom, (int32)sShut.y);
			pcDest->SetPaint(x, y, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint Lighten(const SPaint& sPaint, float64 fLight)
{
	return Truncate(Lesser((int32)(sPaint.r * fLight), 255), Lesser((int32)(sPaint.g * fLight), 255), Lesser((int32)(sPaint.b * fLight), 255));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWing::Init(CSheet* pcShut, const SPaintedDoor* psDoor, int32 iView, bool bMirror, float64 fDegrees)
{
	mpcShut = pcShut;
	mpsDoor = psDoor;
	miView = iView;
	mbMirror = bMirror;
	mfCos = cos(fDegrees * ONCE_ROUND / 360);
	mfSin = sin(fDegrees * ONCE_ROUND / 360);
	mafNear.Init();
	mafNear.Resize(VEHICLE_BOX_WIDTH * VEHICLE_BOX_HEIGHT);
	msBody = FindBody();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWing::Kill(void)
{
	mafNear.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWing::IsOnDoor(float64 x, float64 y) const
{
	return IsInEdges(mpsDoor->aasEdges[miView], x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CWing::GetShut(int32 x, int32 y) const
{
	x = mbMirror ? (VEHICLE_BOX_WIDTH - 1 - x) : x;
	return mpcShut->IsClear(x, y) ? gsDoorEdge : mpcShut->GetPaint(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// The door's colour, without its window or the dark line round it.
//
//////////////////////////////////////////////////////////////////////////
SPaint CWing::FindBody(void) const
{
	SPaint	sPaint;
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iPixels;
	int32	x;
	int32	y;

	iRed = 0;
	iGreen = 0;
	iBlue = 0;
	iPixels = 0;
	for (y = 0; y < VEHICLE_BOX_HEIGHT; y++)
	{
		for (x = 0; x < VEHICLE_BOX_WIDTH; x++)
		{
			sPaint = GetShut(x, y);
			if (IsOnDoor(x, y) && (GetLuminance(sPaint) >= WING_GLASS))
			{
				iRed += sPaint.r;
				iGreen += sPaint.g;
				iBlue += sPaint.b;
				iPixels++;
			}
		}
	}
	return (iPixels == 0) ? gsDoorEdge : Truncate(iRed / iPixels, iGreen / iPixels, iBlue / iPixels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CWing::GetOutside(const SDoorPoint& sShut, bool bWindow) const
{
	SPaint	sPaint;
	float64	fUp;

	//The seam round it is on what's painted, and it's only there while it's shut.
	sPaint = GetShut((int32)sShut.x, (int32)sShut.y);
	if (!bWindow && ((GetLuminance(sPaint) < WING_GLASS) || !IsOnDoor(sShut.x - WING_SEAM, sShut.y) || !IsOnDoor(sShut.x + WING_SEAM, sShut.y)))
	{
		sPaint = msBody;
	}
	if (GetLuminance(sPaint) < WING_GLASS)
	{
		return sPaint;
	}
	//The window leans in already, and faces the sky sooner than what's below it.
	fUp = bWindow ? ((WING_WINDOW_OUT * mfCos + WING_WINDOW_DOWN * mfSin) / hypot(WING_WINDOW_OUT, WING_WINDOW_DOWN)) : mfSin;
	return Lighten(sPaint, 1 + ((fUp > 0) ? fUp : 0) * WING_LIGHT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CWing::GetInside(const SDoorPoint& sShut, bool bWindow, float64 fPart) const
{
	if (!IsOnDoor(sShut.x - WING_RIM, sShut.y) || !IsOnDoor(sShut.x + WING_RIM, sShut.y) || !IsOnDoor(sShut.x, sShut.y + WING_RIM))
	{
		return Lighten(msBody, WING_EDGE);
	}
	if (bWindow)
	{
		return gsWingGlass;
	}
	return ((fPart > WING_REST) && (fPart < WING_REST_TO)) ? gsWingRest : gsWingLining;
}


//////////////////////////////////////////////////////////////////////////
//
// A place on it, given as it is on the shut door, once it's turned.  It's drawn if nothing nearer has been.
//
//////////////////////////////////////////////////////////////////////////
void CWing::Put(CSheet* pcDest, float64 fAlong, float64 fOut, float64 fDown, float64 fNearer, const SPaint& sPaint)
{
	float64*	pfNear;
	float64		fTurnedOut;
	float64		fTurnedDown;
	float64		fNear;
	int32		x;
	int32		y;

	fTurnedOut = fOut * mfCos + fDown * mfSin;
	fTurnedDown = fDown * mfCos - fOut * mfSin;
	x = (int32)floor(mpsDoor->asHinges[miView].x + (fAlong + ((miView == 1) ? -fTurnedOut : fTurnedOut)) * DOOR_ALONG + .5);
	y = (int32)floor(mpsDoor->asHinges[miView].y + (((miView == 1) ? fAlong : -fAlong) + fTurnedOut) * DOOR_DOWN + fTurnedDown * DOOR_HIGH + .5);
	if ((x < 0) || (y < 0) || (x >= VEHICLE_BOX_WIDTH) || (y >= VEHICLE_BOX_HEIGHT))
	{
		return;
	}
	fNear = ((miView == 1) ? fAlong : -fAlong) + fTurnedOut - fTurnedDown * DOOR_DEEPER + fNearer;
	pfNear = mafNear.Get(y * VEHICLE_BOX_WIDTH + x);
	if (pcDest->IsClear(x, y) || (fNear > *pfNear))
	{
		*pfNear = fNear;
		pcDest->SetPaint(x, y, sPaint);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From its outside through to its lining, at one place.
//
//////////////////////////////////////////////////////////////////////////
void CWing::DrawThrough(CSheet* pcDest, float64 fAlong, bool bWindow, float64 fPart)
{
	SDoorPoint	sShut;
	float64		fOut;
	float64		fDown;
	int32		i;

	fOut = bWindow ? (fPart * WING_WINDOW_OUT) : WING_WINDOW_OUT;
	fDown = bWindow ? (fPart * WING_WINDOW_DOWN) : (WING_WINDOW_DOWN + fPart * WING_DOOR_DOWN);
	sShut.x = floor(mpsDoor->asHinges[miView].x + (fAlong + ((miView == 1) ? -fOut : fOut)) * DOOR_ALONG + .5);
	sShut.y = floor(mpsDoor->asHinges[miView].y + (((miView == 1) ? fAlong : -fAlong) + fOut) * DOOR_DOWN + fDown * DOOR_HIGH + .5);
	if (!IsOnDoor(sShut.x, sShut.y))
	{
		return;
	}
	Put(pcDest, fAlong, fOut, fDown, WING_NEARER, GetOutside(sShut, bWindow));
	for (i = 1; i < WING_LAYERS; i++)
	{
		Put(pcDest, fAlong, fOut - WING_THICK * i / WING_LAYERS, fDown, 0, Lighten(msBody, WING_EDGE));
	}
	Put(pcDest, fAlong, fOut - WING_THICK, fDown, WING_NEARER, GetInside(sShut, bWindow, fPart));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWing::Draw(CSheet* pcDest)
{
	float64	fAlong;
	float64	fPart;

	for (fAlong = -1; fAlong < WING_LONG; fAlong += WING_STEP)
	{
		for (fPart = 0; fPart < 1; fPart += WING_STEP / WING_DOOR_DOWN)
		{
			DrawThrough(pcDest, fAlong, true, fPart);
			DrawThrough(pcDest, fAlong, false, fPart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBeside(CSheet* pcSheet, int32 x, int32 y)
{
	return ((x > 0) && !pcSheet->IsClear(x - 1, y)) || ((x < pcSheet->GetWidth() - 1) && !pcSheet->IsClear(x + 1, y)) ||
		((y > 0) && !pcSheet->IsClear(x, y - 1)) || ((y < pcSheet->GetHeight() - 1) && !pcSheet->IsClear(x, y + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Only what the open door changes, in a box of its own: what's seen inside, and the door over that with a dark line round it.  pcShut
// has the vehicle in the same place.
//
//////////////////////////////////////////////////////////////////////////
static void DrawDoor(CSheet* pcDest, CSheet* pcShut, const SPaintedDoor* psDoor, int32 iView, bool bMirror, int32 iStage)
{
	CSheet	cMoved;
	CWing	cWing;
	int32	iTo;
	int32	x;
	int32	y;
	bool	bWayIn;

	cMoved.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
	if (psDoor->eWay == DW_Wing)
	{
		cWing.Init(pcShut, psDoor, iView, bMirror, psDoor->afMoved[iStage]);
		cWing.Draw(&cMoved);
		cWing.Kill();
	}
	else
	{
		DrawMovedDoor(&cMoved, pcShut, psDoor, iView, bMirror, iStage);
	}
	for (y = 0; y < VEHICLE_BOX_HEIGHT; y++)
	{
		for (x = 0; x < VEHICLE_BOX_WIDTH; x++)
		{
			iTo = bMirror ? (VEHICLE_BOX_WIDTH - 1 - x) : x;
			bWayIn = IsInEdges(psDoor->aasEdges[iView], x, y);
			if (bWayIn)
			{
				pcDest->SetPaint(iTo, y, LookInside(psDoor, iView, x, y));
			}
			if ((!bWayIn && (psDoor->eWay == DW_Part)) || IsBehindWheel(psDoor->aasWheels[iView], x, y))
			{
				continue;
			}
			if (!cMoved.IsClear(x, y))
			{
				pcDest->SetPaint(iTo, y, cMoved.GetPaint(x, y));
			}
			else if (IsBeside(&cMoved, x, y))
			{
				pcDest->SetPaint(iTo, y, gsDoorEdge);
			}
		}
	}
	cMoved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One stage of a door that's seen from that side.  Nothing, if it isn't, or if it's shut.
//
//////////////////////////////////////////////////////////////////////////
static void DrawStage(CSheet* pcDest, CSheet* pcShut, const SPaintedDoor* psDoor, int32 iSide, int32 iStage)
{
	int32	iView;

	iView = ((iSide == CS_East) || (iSide == CS_South)) ? 1 : 0;
	if ((iStage >= 0) && (psDoor->aasEdges[iView][0].x != 0))
	{
		DrawDoor(pcDest, pcShut, psDoor, iView, iSide >= CS_South, iStage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Init(void)
{
	mcProps.Init();
	mcPictures.Init(&mcProps, "Pictures");
	mcVehicles.Init(&mcProps, &mcPictures, "Pictures", false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Kill(void)
{
	mcVehicles.Kill();
	mcPictures.Kill();
	mcProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a box of the sheet, with its middle where it is in all of them.
//
//////////////////////////////////////////////////////////////////////////
void CParkedPictures::Draw(CSheet* pcDest, int32 x, int32 y, uint8 uiKind, uint8 uiColour, int32 iHeading)
{
	SVehiclePicture*	psPicture;

	psPicture = mcVehicles.Get(uiKind, uiColour, (uint8)iHeading);
	pcDest->Draw(&psPicture->cColours, x + VEHICLE_BOX_X + psPicture->sCorner.x, y + VEHICLE_BOX_Y + psPicture->sCorner.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Two rows for each door: shut, half open and open, from each of the four sides.  A number after the file's name is which of the
// vehicle's colours they're in.
//
//////////////////////////////////////////////////////////////////////////
static bool LookAtDoors(int iArguments, char** aszArguments)
{
	CParkedPictures		cParked;
	CSheet				cSheet;
	CSheet				cShut;
	CSheet				cDoor;
	const SPaintedDoor*	psDoor;
	uint8				uiColour;
	bool				bResult;
	int32				iDoor;
	int32				i;
	int32				x;
	int32				y;

	uiColour = (iArguments > 1) ? (uint8)(atoi(aszArguments[1]) % VEHICLE_COLOURS) : 0;
	cParked.Init();
	cSheet.Init(LOOK_ACROSS * VEHICLE_BOX_WIDTH, (int32)NUM_ROWS(gasDoors) * CS_Max * LOOK_STAGES / LOOK_ACROSS * VEHICLE_BOX_HEIGHT);
	for (iDoor = 0; iDoor < (int32)NUM_ROWS(gasDoors); iDoor++)
	{
		psDoor = &gasDoors[iDoor];
		for (i = 0; i < CS_Max * LOOK_STAGES; i++)
		{
			x = i % LOOK_ACROSS * VEHICLE_BOX_WIDTH;
			y = (iDoor * CS_Max * LOOK_STAGES + i) / LOOK_ACROSS * VEHICLE_BOX_HEIGHT;
			cShut.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			cDoor.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			cParked.Draw(&cShut, 0, 0, psDoor->uiKind, 0, i / LOOK_STAGES * VEHICLE_HEADINGS_A_SIDE);
			DrawStage(&cDoor, &cShut, psDoor, i / LOOK_STAGES, i % LOOK_STAGES - 1);
			ColourVehicle(&cDoor, psDoor->uiKind, uiColour);
			cParked.Draw(&cSheet, x, y, psDoor->uiKind, uiColour, i / LOOK_STAGES * VEHICLE_HEADINGS_A_SIDE);
			cSheet.Draw(&cDoor, x, y);
			cDoor.Kill();
			cShut.Kill();
		}
	}
	bResult = cSheet.SaveChanged(aszArguments[0]);
	cSheet.Kill();
	cParked.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind of vehicle pointing every way it can, clockwise from north.
//
//////////////////////////////////////////////////////////////////////////
static bool LookAtHeadings(int iArguments, char** aszArguments)
{
	CParkedPictures		cParked;
	CSheet				cSheet;
	uint8				uiColour;
	bool				bResult;
	int32				iKind;
	int32				i;

	uiColour = (iArguments > 1) ? (uint8)(atoi(aszArguments[1]) % VEHICLE_COLOURS) : 0;
	cParked.Init();
	cSheet.Init(VEHICLE_HEADINGS * VEHICLE_BOX_WIDTH, VK_Max * VEHICLE_BOX_HEIGHT);
	for (iKind = 0; iKind < VK_Max; iKind++)
	{
		for (i = 0; i < VEHICLE_HEADINGS; i++)
		{
			cParked.Draw(&cSheet, i * VEHICLE_BOX_WIDTH, iKind * VEHICLE_BOX_HEIGHT, (uint8)iKind, uiColour, i);
		}
	}
	bResult = cSheet.SaveChanged(aszArguments[0]);
	cSheet.Kill();
	cParked.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The doors of one vehicle, which are one after another.  The four ways it parks are across, from north, and there's a row for each
// stage of its side's door and then of its back's.  Only what a door changes is on it, to be drawn over the vehicle.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawDoorSheet(CParkedPictures* pcParked, const SPaintedDoor* asDoors, int32 iDoors)
{
	CSheet		cSheet;
	CSheet		cShut;
	CSheet		cDoor;
	CChars		szFileName;
	int32		iRow;
	int32		iSide;
	bool		bResult;

	cSheet.Init(CS_Max * VEHICLE_BOX_WIDTH, iDoors * DOOR_STAGES * VEHICLE_BOX_HEIGHT);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		cShut.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
		pcParked->Draw(&cShut, 0, 0, asDoors[0].uiKind, 0, iSide * VEHICLE_HEADINGS_A_SIDE);
		for (iRow = 0; iRow < iDoors * DOOR_STAGES; iRow++)
		{
			cDoor.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
			DrawStage(&cDoor, &cShut, &asDoors[iRow / DOOR_STAGES], iSide, iRow % DOOR_STAGES);
			cSheet.Draw(&cDoor, iSide * VEHICLE_BOX_WIDTH, iRow * VEHICLE_BOX_HEIGHT);
			cDoor.Kill();
		}
		cShut.Kill();
	}
	szFileName.Init(PICTURES_FOLDER "Vehicles/");
	szFileName.Append(gasVehicleKinds[asDoors[0].uiKind].szName);
	szFileName.Append(" doors.png");
	bResult = cSheet.SaveChanged(szFileName.Text());
	szFileName.Kill();
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool DrawDoorSheets(int iArguments, char** aszArguments)
{
	CParkedPictures		cParked;
	int32				iDoor;
	int32				iDoors;
	bool				bResult;

	bResult = true;
	cParked.Init();
	for (iDoor = 0; bResult && (iDoor < (int32)NUM_ROWS(gasDoors)); iDoor += iDoors)
	{
		iDoors = 1;
		while ((iDoor + iDoors < (int32)NUM_ROWS(gasDoors)) && (gasDoors[iDoor + iDoors].uiKind == gasDoors[iDoor].uiKind))
		{
			iDoors++;
		}
		bResult = DrawDoorSheet(&cParked, &gasDoors[iDoor], iDoors);
	}
	cParked.Kill();
	return bResult;
}


static const SCommand	gasVehicleCommands[] =
{
	{"van",	0,	DrawArmouredVan,	"[guide.png]",			"the enforcers' van all twelve ways, from what's painted of it, or a guide of it to paint"},
	{"bakkie",	0,	DrawBakkie,		"[guide.png]",			"the bakkie all twelve ways, or a guide of it to paint"},
	{"police",	0,	DrawPoliceCar,	"",						"the police car as it was painted, with a star on each of its front doors"},
	{"doors",	0,	DrawDoorSheets,	"",						"the sheets of their doors, half open and open, that are drawn over them"},
	{"carriers",	0,	DrawCarrierSheets,	"",					"the insides of what people ride in, and its outsides with the windows cut out of what's painted"},
	{"scooter",	0,	DrawScooter,	"",						"the scooter, all twelve ways, how near it is, and the guide that it's painted over"},
	{"look",	1,	LookAtDoors,	"<out.png> [colour]",	"each door shut, half open and open"},
	{"headings",	1,	LookAtHeadings,	"<out.png> [colour]",	"each vehicle pointing every way it can"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunVehicleCommand(int iArguments, char** aszArguments) { return RunCommand(gasVehicleCommands, sizeof(gasVehicleCommands) / sizeof(SCommand), "vehicles ", iArguments, aszArguments); }

