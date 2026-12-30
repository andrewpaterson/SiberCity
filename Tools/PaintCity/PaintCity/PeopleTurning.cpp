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
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityFormat.h"
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/PropPictures.h"
#include "SiberCityLib/VehiclePictures.h"
#include "PaintingFiles.h"
#include "PeopleWork.h"
#include "Sheet.h"
#include "PeopleTurning.h"


#define TURNING_BACKDROP	0xff202a2c
#define TURNING_ACROSS		6
#define TURNING_POSES		2
#define GOING_STEPS			8
#define GOING_STANDING		4		//Rows of them standing.
#define FIRING_ACROSS		96		//Of each picture with a flash, which can go beyond the person's.


typedef bool (*ShowPeopleFunc)(CPeoplePictures* pcPeople, const SPersonWear* asWear, int32 iPeople);


//What somebody's drawn doing, and with what.
struct SArmedRow
{
	EPersonPose		ePose;
	EPersonThing	eWeapon;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PutPicture(CSheet* pcSheet, CColourPicture* pcPicture, int32 iLeft, int32 iTop)
{
	ARGB32	sColour;
	int32	x;
	int32	y;

	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			sColour = pcPicture->Get(x, y);
			if (sColour != COLOUR_CLEAR)
			{
				pcSheet->Set(iLeft + x, iTop + y, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawTwelve(CSheet* pcSheet, CPeoplePictures* pcPeople, const SPersonWear* psWear, EPersonPose ePose, uint32 uiFrame, EPersonThing eCarried, int32 iTop)
{
	const SCarrierPlace*	psPlace;
	SPersonPicture*			psPicture;
	uint8					uiHeading;

	psPlace = &GetCarrier(VK_Bus)->asPlaces[1];
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		pcPeople->Restart();
		psPicture = pcPeople->Draw(psWear, ePose, GetCarrierFacing(psPlace, uiHeading), uiFrame, eCarried, GetCarrierTwist(uiHeading));
		PutPicture(pcSheet, &psPicture->cColours, uiHeading * PERSON_PICTURE_WIDTH, iTop);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody's first row's them standing, then carrying a crate, holding a rail and with their hands in their pockets.  Then there's each
// step of a walk, of the same with a crate, and of a run.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowGoing(CPeoplePictures* pcPeople, const SPersonWear* asWear, int32 iPeople)
{
	static const EPersonPose	aePoses[] = {PO_Walking, PO_WalkingForward, PO_Running};
	const SPersonWear*			psWear;
	CSheet						cSheet;
	int32						iRows;
	int32						iTop;
	int32						i;
	uint32						uiStep;
	bool						bResult;

	iRows = GOING_STANDING + (int32)(sizeof(aePoses) / sizeof(EPersonPose)) * GOING_STEPS;
	cSheet.Init(VEHICLE_HEADINGS * PERSON_PICTURE_WIDTH, iPeople * iRows * PERSON_PICTURE_HEIGHT);
	cSheet.Fill(TURNING_BACKDROP);
	iTop = 0;
	for (i = 0; i < iPeople; i++)
	{
		psWear = &asWear[i];
		DrawTwelve(&cSheet, pcPeople, psWear, PO_Standing, 0, TH_None, iTop);
		DrawTwelve(&cSheet, pcPeople, psWear, PO_StandingForward, 0, TH_Crate, iTop + PERSON_PICTURE_HEIGHT);
		DrawTwelve(&cSheet, pcPeople, psWear, PO_StandingReaching, 0, TH_None, iTop + 2 * PERSON_PICTURE_HEIGHT);
		DrawTwelve(&cSheet, pcPeople, psWear, PO_StandingInPockets, 0, TH_None, iTop + 3 * PERSON_PICTURE_HEIGHT);
		iTop += GOING_STANDING * PERSON_PICTURE_HEIGHT;
		for (EPersonPose ePose : aePoses)
		{
			for (uiStep = 0; uiStep < GOING_STEPS; uiStep++)
			{
				DrawTwelve(&cSheet, pcPeople, psWear, ePose, uiStep, (ePose == PO_WalkingForward) ? TH_Crate : TH_None, iTop);
				iTop += PERSON_PICTURE_HEIGHT;
			}
		}
	}
	bResult = cSheet.SaveChanged(PEOPLE_PAINTED_FOLDER "made/going.png");
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of gasArmed for everybody.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowArmed(CPeoplePictures* pcPeople, const SPersonWear* asWear, int32 iPeople)
{
	static const SArmedRow	asRows[] =
	{
		{PO_StandingAiming, TH_Pistol}, {PO_StandingAiming, TH_Taser}, {PO_StandingAimingLong, TH_Shotgun}, {PO_StandingAimingLong, TH_Automatic}, {PO_StandingAimingLong, TH_RubberGun},
		{PO_StandingRaising, TH_Knife}, {PO_StandingRaising, TH_Pipe}, {PO_StandingGunLow, TH_AutomaticLow}, {PO_WalkingGunLow, TH_AutomaticLow}, {PO_StandingHandsUp, TH_None},
		{PO_CrouchingCovering, TH_None},
	};
	CSheet	cSheet;
	int32	iRows;
	int32	i;
	bool	bResult;

	iRows = (int32)(sizeof(asRows) / sizeof(SArmedRow));
	cSheet.Init(VEHICLE_HEADINGS * PERSON_PICTURE_WIDTH, iPeople * iRows * PERSON_PICTURE_HEIGHT);
	cSheet.Fill(TURNING_BACKDROP);
	for (i = 0; i < iPeople * iRows; i++)
	{
		DrawTwelve(&cSheet, pcPeople, &asWear[i / iRows], asRows[i % iRows].ePose, 0, asRows[i % iRows].eWeapon, i * PERSON_PICTURE_HEIGHT);
	}
	bResult = cSheet.SaveChanged(PEOPLE_PAINTED_FOLDER "made/armed.png");
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The four ways that somebody walks, one after another.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowFalling(CPeoplePictures* pcPeople, const SPersonWear* asWear, int32 iPeople)
{
	static const EPersonPose	aePoses[] = {PO_Standing, PO_FallingHit, PO_FallingKneeling, PO_FallingOnHands, PO_Fallen, PO_Lying};
	SPersonPicture*				psPicture;
	CSheet						cSheet;
	int32						iPoses;
	int32						i;
	int32						iPerson;
	bool						bResult;

	iPoses = (int32)(sizeof(aePoses) / sizeof(EPersonPose));
	cSheet.Init(CS_Max * iPoses * PERSON_PICTURE_WIDTH, iPeople * PERSON_PICTURE_HEIGHT);
	cSheet.Fill(TURNING_BACKDROP);
	for (iPerson = 0; iPerson < iPeople; iPerson++)
	{
		for (i = 0; i < CS_Max * iPoses; i++)
		{
			pcPeople->Restart();
			psPicture = pcPeople->Draw(&asWear[iPerson], aePoses[i % iPoses], (uint8)(i / iPoses), 0, TH_None);
			PutPicture(&cSheet, &psPicture->cColours, i * PERSON_PICTURE_WIDTH, iPerson * PERSON_PICTURE_HEIGHT);
		}
	}
	bResult = cSheet.SaveChanged(PEOPLE_PAINTED_FOLDER "made/falling.png");
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody with a gun, and its flash if bLit.
//
//////////////////////////////////////////////////////////////////////////
static void DrawFiring(CSheet* pcSheet, CPeoplePictures* pcPeople, const SPersonWear* psWear, const SArmedRow* psRow, uint8 uiHeading, int32 iTop, bool bLit)
{
	const SCarrierPlace*	psPlace;
	SPersonPicture*			psPicture;
	SFlashPicture*			psFlash;
	int32					iLeft;

	psPlace = &GetCarrier(VK_Bus)->asPlaces[1];
	pcPeople->Restart();
	psPicture = pcPeople->Draw(psWear, psRow->ePose, GetCarrierFacing(psPlace, uiHeading), 0, psRow->eWeapon, GetCarrierTwist(uiHeading));
	iLeft = uiHeading * FIRING_ACROSS + (FIRING_ACROSS - PERSON_PICTURE_WIDTH) / 2;
	PutPicture(pcSheet, &psPicture->cColours, iLeft, iTop);
	psFlash = bLit ? pcPeople->DrawFlash(psPicture, psRow->eWeapon) : NULL;
	if (psFlash != NULL)
	{
		PutPicture(pcSheet, &psFlash->cColours, iLeft + PERSON_FEET_X + psFlash->sCorner.x, iTop + PERSON_FEET_Y + psFlash->sCorner.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each gun that flashes, all twelve ways, before it does and as it does.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowFiring(CPeoplePictures* pcPeople, const SPersonWear* asWear, int32 iPeople)
{
	static const SArmedRow	asRows[] = {{PO_StandingAiming, TH_Pistol}, {PO_StandingAimingLong, TH_Shotgun}, {PO_StandingAimingLong, TH_Automatic}, {PO_StandingGunLow, TH_AutomaticLow}};
	CSheet					cSheet;
	char					szFile[256];
	int32					iRows;
	int32					iLit;
	int32					i;
	bool					bResult;

	iRows = (int32)(sizeof(asRows) / sizeof(SArmedRow));
	bResult = true;
	for (iLit = 0; bResult && (iLit < 2); iLit++)
	{
		cSheet.Init(VEHICLE_HEADINGS * FIRING_ACROSS, iPeople * iRows * PERSON_PICTURE_HEIGHT);
		cSheet.Fill(TURNING_BACKDROP);
		for (i = 0; i < iPeople * iRows * VEHICLE_HEADINGS; i++)
		{
			DrawFiring(&cSheet, pcPeople, &asWear[i / VEHICLE_HEADINGS / iRows], &asRows[i / VEHICLE_HEADINGS % iRows], (uint8)(i % VEHICLE_HEADINGS), i / VEHICLE_HEADINGS * PERSON_PICTURE_HEIGHT, iLit != 0);
		}
		snprintf(szFile, sizeof(szFile), PEOPLE_PAINTED_FOLDER "made/firing %i.png", (int)iLit);
		bResult = cSheet.SaveChanged(szFile);
		cSheet.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody's rows are as a passenger and as a driver, all twelve ways.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowAlone(CPeoplePictures* pcPeople, const SPersonWear* asWear, int32 iPeople)
{
	static const EPersonPose	aePoses[TURNING_POSES] = {PO_Sitting, PO_SittingForward};
	CSheet						cSheet;
	int32						i;
	bool						bResult;

	cSheet.Init(VEHICLE_HEADINGS * PERSON_PICTURE_WIDTH, iPeople * TURNING_POSES * PERSON_PICTURE_HEIGHT);
	cSheet.Fill(TURNING_BACKDROP);
	for (i = 0; i < iPeople * TURNING_POSES; i++)
	{
		DrawTwelve(&cSheet, pcPeople, &asWear[i / TURNING_POSES], aePoses[i % TURNING_POSES], 0, TH_None, i * PERSON_PICTURE_HEIGHT);
	}
	bResult = cSheet.SaveChanged(PEOPLE_PAINTED_FOLDER "made/turning.png");
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's furthest is drawn first.
//
//////////////////////////////////////////////////////////////////////////
static void SortPlaces(const SCarrier* psCarrier, uint8* auiDest, uint8 uiHeading)
{
	SInt32Vec3	sAt;
	int32		aiNear[CARRIER_PLACE_NONE];
	int32		iNear;
	uint8		ui;
	uint8		uiPlace;

	for (ui = 0; ui < psCarrier->uiPlaces; ui++)
	{
		sAt.Init(0, 0, 0);
		sAt = GetCarrierPlace(&psCarrier->asPlaces[ui], sAt, uiHeading);
		iNear = sAt.x + sAt.y;
		for (uiPlace = ui; (uiPlace > 0) && (aiNear[uiPlace - 1] > iNear); uiPlace--)
		{
			aiNear[uiPlace] = aiNear[uiPlace - 1];
			auiDest[uiPlace] = auiDest[uiPlace - 1];
		}
		aiNear[uiPlace] = iNear;
		auiDest[uiPlace] = ui;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As CAreaMovers draws them: within what's painted of the inside, and not where a seat or a pole is nearer than they are.  What they sit on and
// aren't in doesn't keep them within it.
//
//////////////////////////////////////////////////////////////////////////
static void PutInPlace(CSheet* pcSheet, SVehiclePicture* psInside, SPersonPicture* psPicture, SInt32Vec3 sAt, int32 iMiddleX, int32 iMiddleY, bool bOpen)
{
	SInt32Vec2	sWithin;
	ARGB32		sColour;
	bool		bWithin;
	int32		x;
	int32		y;

	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sColour = psPicture->cColours.Get(x, y);
			sWithin.Init(x - PERSON_FEET_X + (int32)floor(5.0 * (sAt.x - sAt.y) / WALK_UNITS + .5) - psInside->sCorner.x, y - PERSON_FEET_Y + (int32)floor((2.5 * (sAt.x + sAt.y) - 6.0 * sAt.z) / WALK_UNITS + .5) - psInside->sCorner.y);
			bWithin = psInside->cColours.Get(sWithin.x, sWithin.y) != COLOUR_CLEAR;		//It's clear past its edges.
			if ((sColour != COLOUR_CLEAR) && (bWithin ? (sAt.x + sAt.y + psPicture->cDepths.Get(x, y) >= psInside->cSeats.Get(sWithin.x, sWithin.y)) : bOpen))
			{
				pcSheet->Set(iMiddleX + psInside->sCorner.x + sWithin.x, iMiddleY + psInside->sCorner.y + sWithin.y, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody in each of its places, the first of them at the wheel.  Those pointing all twelve ways with their top off are above the same with it on.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowInVehicle(CPeoplePictures* pcPeople, CVehiclePictures* pcVehicles, const SPersonWear* asWear, int32 iPeople, uint8 uiKind)
{
	const SCarrier*			psCarrier;
	const SCarrierPlace*	psPlace;
	SVehiclePicture*		psInside;
	SVehiclePicture*		psOutside;
	SPersonPicture*			psPicture;
	CSheet					cSheet;
	SInt32Vec3				sAt;
	char					szFile[MOST_PATH];
	uint8					auiPlaces[CARRIER_PLACE_NONE];
	uint8					uiHeading;
	int32					iMiddleX;
	int32					iMiddleY;
	int32					iTop;
	int32					i;
	bool					bResult;

	psCarrier = GetCarrier(uiKind);
	cSheet.Init(TURNING_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_HEADINGS / TURNING_ACROSS * 2 * VEHICLE_WHOLE_BOX);
	cSheet.Fill(TURNING_BACKDROP);
	for (i = 0; i < VEHICLE_HEADINGS * 2; i++)
	{
		uiHeading = (uint8)(i % VEHICLE_HEADINGS);
		iMiddleX = i % TURNING_ACROSS * VEHICLE_WHOLE_BOX + VEHICLE_WHOLE_BOX_X;
		iMiddleY = i / TURNING_ACROSS * VEHICLE_WHOLE_BOX + VEHICLE_WHOLE_BOX_Y;
		psInside = psCarrier->bOpen ? pcVehicles->GetSatOn(uiKind, (uint8)(uiHeading % VEHICLE_COLOURS), uiHeading) : pcVehicles->GetInside(uiKind, uiHeading);
		PutPicture(&cSheet, &psInside->cColours, iMiddleX + psInside->sCorner.x, iMiddleY + psInside->sCorner.y);
		SortPlaces(psCarrier, auiPlaces, uiHeading);
		pcPeople->Restart();
		for (iTop = 0; iTop < psCarrier->uiPlaces; iTop++)
		{
			psPlace = &psCarrier->asPlaces[auiPlaces[iTop]];
			psPicture = pcPeople->Draw(&asWear[auiPlaces[iTop] % iPeople], (EPersonPose)psPlace->uiPose, GetCarrierFacing(psPlace, uiHeading), 0, TH_None, GetCarrierTwist(uiHeading));
			sAt.Init(0, 0, 0);
			PutInPlace(&cSheet, psInside, psPicture, GetCarrierPlace(psPlace, sAt, uiHeading), iMiddleX, iMiddleY, psCarrier->bOpen);
		}
		if ((i >= VEHICLE_HEADINGS) && !psCarrier->bOpen)
		{
			psOutside = pcVehicles->Get(uiKind, 0, uiHeading);
			PutPicture(&cSheet, &psOutside->cColours, iMiddleX + psOutside->sCorner.x, iMiddleY + psOutside->sCorner.y);
		}
	}
	snprintf(szFile, sizeof(szFile), PEOPLE_PAINTED_FOLDER "made/turning in %s.png", gasVehicleKinds[uiKind].szName);
	bResult = cSheet.SaveChanged(szFile);
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowTurning(int iArguments, char** aszArguments)
{
	static const uint8		auiKinds[] = {VK_Bus, VK_Saloon, VK_Scooter};
	CPeoplePictures			cPeople;
	CPropTable				cProps;
	CPropPictures			cPictures;
	CVehiclePictures		cVehicles;
	CListOf<SPersonWear>	cWear;
	SPersonWear				sWear;
	int32					i;
	bool					bResult;

	cPeople.Init("Pictures");
	cProps.Init();
	cPictures.Init(&cProps, "Pictures");
	cVehicles.Init(&cProps, &cPictures, "Pictures");
	bResult = cPeople.GetPaintingProblems()[0] == 0;
	for (i = 0; bResult && (i < iArguments); i++)
	{
		bResult = FindWear(cPeople.GetPaintings(), &sWear, aszArguments[i]);
		cWear.Add(sWear);
	}
	bResult = bResult && ShowAlone(&cPeople, &cWear[0], (int32)cWear.Num());
	for (uint8 uiKind : auiKinds)
	{
		bResult = bResult && ShowInVehicle(&cPeople, &cVehicles, &cWear[0], (int32)cWear.Num(), uiKind);
	}
	cVehicles.Kill();
	cPictures.Kill();
	cProps.Kill();
	cPeople.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ShowPeople(int iArguments, char** aszArguments, ShowPeopleFunc fShow)
{
	CPeoplePictures			cPeople;
	CListOf<SPersonWear>	cWear;
	SPersonWear				sWear;
	int32					i;
	bool					bResult;

	cPeople.Init("Pictures");
	bResult = cPeople.GetPaintingProblems()[0] == 0;
	for (i = 0; bResult && (i < iArguments); i++)
	{
		bResult = FindWear(cPeople.GetPaintings(), &sWear, aszArguments[i]);
		cWear.Add(sWear);
	}
	bResult = bResult && fShow(&cPeople, &cWear[0], (int32)cWear.Num());
	cPeople.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowPeopleGoing(int iArguments, char** aszArguments) { return ShowPeople(iArguments, aszArguments, ShowGoing); }
bool ShowPeopleArmed(int iArguments, char** aszArguments) { return ShowPeople(iArguments, aszArguments, ShowArmed); }
bool ShowPeopleFalling(int iArguments, char** aszArguments) { return ShowPeople(iArguments, aszArguments, ShowFalling); }
bool ShowPeopleFiring(int iArguments, char** aszArguments) { return ShowPeople(iArguments, aszArguments, ShowFiring); }

