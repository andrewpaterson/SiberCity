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
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "SiberCityLib/CityLayout.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "PeoplePaint.h"
#include "PeopleSheets.h"
#include "PythonMath.h"


#define PEOPLE_THREADS	32
#define PEOPLE_FACES	2		//Seen from in front, and from behind.


//A sheet's columns are a slot's frames.  Its rows are, for each build, seen from the front and from behind.  Its left half is the parts
//in set colours, and its right half how near each pixel is.
struct SPeopleSheet
{
	EWardrobeSlot	eSlot;
	int32			iStyle;
	CSheet			cSheet;
};


struct SPosePicture
{
	SPeopleSheet*	psSheet;
	int32			iBuild;
	int32			iFrame;
	bool			bBack;
	bool			bAtEdge;
};


//One thread's share of them: every iEvery'th from iFirst.
struct SPeopleJob
{
	CPeoplePaint*					pcPaint;
	CArrayTemplate<SPosePicture>*	pasPictures;
	size							uiFirst;
	size							uiEvery;
};


const SArmFrames	gasArmFrames[] =
{
	{"Down", AP_Down, 1, 0, 0, 0},
	{"Swinging", AP_Swinging, FIGURE_STEPS, 3, 0, 0},
	{"Pumping", AP_Pumping, FIGURE_STEPS, 13, 0, 1},
	{"Forward", AP_Forward, 1, 0, 0, 0},
	{"ToHead", AP_ToHead, 1, 0, 0, 0},
	{"Reaching", AP_Reaching, 1, 0, 0, 0},
	{"InPockets", AP_InPockets, 1, 0, 0, 0},
	{"RunForward", AP_Forward, 1, 13, 0, 1},
	{"CrouchForward", AP_Forward, 1, 24, 0, 2},
	{"CrouchReaching", AP_Reaching, 1, 24, 0, 2},
	{"Lying", AP_Down, 1, LYING_LEAN, 1, 3},
	{"TypingRight", AP_TypingRight, 1, 0, 0, 0},
	{"TypingLeft", AP_TypingLeft, 1, 0, 0, 0},
	{"Holding", AP_Holding, 1, 0, 0, 0},
	{"Offering", AP_Offering, 1, 0, 0, 0},
	{"PanLow", AP_PanLow, 1, 0, 0, 0},
	{"PanHigh", AP_PanHigh, 1, 0, 0, 0},
	{"HammerHigh", AP_HammerHigh, 1, 0, 0, 0},
	{"HammerHalf", AP_HammerHalf, 1, 0, 0, 0},
	{"HammerLow", AP_HammerLow, 1, 0, 0, 0},
	{"Pulling", AP_Pulling, 1, 0, 0, 0},
	{"WritingIn", AP_WritingIn, 1, 0, 0, 0},
	{"WritingOut", AP_WritingOut, 1, 0, 0, 0},
	{"WipingNear", AP_WipingNear, 1, 24, 0, 2},
	{"WipingOut", AP_WipingOut, 1, 24, 0, 2},
	{"WipingFar", AP_WipingFar, 1, 24, 0, 2},
	{"WipingIn", AP_WipingIn, 1, 24, 0, 2},
	{"Lifting", AP_Lifting, 1, 0, 0, 0},
	{"Tending", AP_Tending, 1, 40, 0, 2},
	{"TendingOut", AP_TendingOut, 1, 40, 0, 2},
	{"TendingUp", AP_TendingUp, 1, 40, 0, 2},
	{"Welding", AP_Welding, 1, 24, 0, 2},
	{"Folded", AP_Folded, 1, 0, 0, 0},
	{"Embracing", AP_Embracing, 1, 0, 0, 0},
	{"Covering", AP_Covering, 1, 24, 0, 2},
	{"HandsUp", AP_HandsUp, 1, 0, 0, 0},
	{"Aiming", AP_Aiming, 1, 0, 0, 0},
	{"AimingLong", AP_AimingLong, 1, 0, 0, 0},
	{"GunLow", AP_GunLow, 1, 0, 0, 0},
	{"Raising", AP_Raising, 1, 0, 0, 0},
	{"FallingHit", AP_FallingHit, 1, 52, 0, 4},
	{"FallingKneeling", AP_FallingKneeling, 1, 48, 0, 4},
	{"FallingOnHands", AP_FallingOnHands, 1, 68, 0, 4},
	{"Fallen", AP_Fallen, 1, FALLEN_LEAN, 0, 5},
};
const int32			giArmFrames = sizeof(gasArmFrames) / sizeof(SArmFrames);
const SSlotReach	gasSlotReaches[WS_Max] = {{24, 30, 30, 14}, {22, 36, 28, 8}, {32, 29, 34, 26}, {26, 26, 26, 20}, {12, 14, 12, 14}};


const SPosePair	gasPosePairs[FP_Max] =
{
	{"Standing", LP_Standing, "Down"},
	{"StandingForward", LP_Standing, "Forward"},
	{"StandingToHead", LP_Standing, "ToHead"},
	{"StandingReaching", LP_Standing, "Reaching"},
	{"StandingInPockets", LP_Standing, "InPockets"},
	{"Leaning", LP_Leaning, "Down"},
	{"LeaningToHead", LP_Leaning, "ToHead"},
	{"LeaningInPockets", LP_Leaning, "InPockets"},
	{"Walking", LP_Walking, "Swinging"},
	{"WalkingForward", LP_Walking, "Forward"},
	{"WalkingToHead", LP_Walking, "ToHead"},
	{"WalkingInPockets", LP_Walking, "InPockets"},
	{"Dawdling", LP_Dawdling, "Down"},
	{"DawdlingToHead", LP_Dawdling, "ToHead"},
	{"DawdlingInPockets", LP_Dawdling, "InPockets"},
	{"Running", LP_Running, "Pumping"},
	{"RunningForward", LP_Running, "RunForward"},
	{"Sitting", LP_Sitting, "Down"},
	{"SittingForward", LP_Sitting, "Forward"},
	{"SittingToHead", LP_Sitting, "ToHead"},
	{"SittingReaching", LP_Sitting, "Reaching"},
	{"CrouchingForward", LP_Crouching, "CrouchForward"},
	{"CrouchingReaching", LP_Crouching, "CrouchReaching"},
	{"SittingTypingRight", LP_Sitting, "TypingRight"},
	{"SittingTypingLeft", LP_Sitting, "TypingLeft"},
	{"StandingHolding", LP_Standing, "Holding"},
	{"StandingOffering", LP_Standing, "Offering"},
	{"StandingPanLow", LP_Standing, "PanLow"},
	{"StandingPanHigh", LP_Standing, "PanHigh"},
	{"StandingHammerHigh", LP_Standing, "HammerHigh"},
	{"StandingHammerHalf", LP_Standing, "HammerHalf"},
	{"StandingHammerLow", LP_Standing, "HammerLow"},
	{"StandingPulling", LP_Standing, "Pulling"},
	{"StandingWritingIn", LP_Standing, "WritingIn"},
	{"StandingWritingOut", LP_Standing, "WritingOut"},
	{"StoopingWipingNear", LP_Stooping, "WipingNear"},
	{"StoopingWipingOut", LP_Stooping, "WipingOut"},
	{"StoopingWipingFar", LP_Stooping, "WipingFar"},
	{"StoopingWipingIn", LP_Stooping, "WipingIn"},
	{"StandingLifting", LP_Standing, "Lifting"},
	{"BendingTending", LP_Bending, "Tending"},
	{"BendingTendingOut", LP_Bending, "TendingOut"},
	{"BendingTendingUp", LP_Bending, "TendingUp"},
	{"StoopingWelding", LP_Stooping, "Welding"},
	{"StandingBowed", LP_Standing, "Folded"},
	{"WalkingBowed", LP_Dawdling, "Folded"},
	{"StandingEmbracing", LP_Standing, "Embracing"},
	{"CrouchingCovering", LP_Crouching, "Covering"},
	{"StandingHandsUp", LP_Standing, "HandsUp"},
	{"StandingAiming", LP_Standing, "Aiming"},
	{"StandingAimingLong", LP_Standing, "AimingLong"},
	{"StandingGunLow", LP_Standing, "GunLow"},
	{"WalkingGunLow", LP_Walking, "GunLow"},
	{"StandingRaising", LP_Standing, "Raising"},
	{"FallingHit", LP_FallingHit, "FallingHit"},
	{"FallingKneeling", LP_FallingKneeling, "FallingKneeling"},
	{"FallingOnHands", LP_FallingOnHands, "FallingOnHands"},
	{"Fallen", LP_Fallen, "Fallen"},
	{"Lying", LP_Lying, "Lying"},
};


static const float64	gafPackLeans[PERSON_PACK_LEANS] = {0, 13, 24, LYING_LEAN, 68, FALLEN_LEAN};


//What of red, green and blue a tag's saved as, by EBodyTag.
static const SPaint		gasSetColours[BT_MaxInSheets] = {{}, {2, 1, 0}, {2, 0, 0}, {0, 2, 0}, {0, 2, 2}, {2, 2, 2}, {0, 0, 2}, {2, 0, 2}, {0, 1, 2}, {2, 2, 0}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindArmFrames(const char* szArms)
{
	int32	i;

	for (i = 0; strcmp(gasArmFrames[i].szName, szArms) != 0; i++)
	{
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonFrame GetArmFrame(int32 iFrame)
{
	int32	i;

	for (i = 0; iFrame >= gasArmFrames[i].iFrames; i++)
	{
		iFrame -= gasArmFrames[i].iFrames;
	}
	return {i, iFrame};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonFrame GetLegFrame(int32 iFrame)
{
	int32	i;

	for (i = 0; iFrame >= gaiLegFrames[i]; i++)
	{
		iFrame -= gaiLegFrames[i];
	}
	return {i, iFrame};
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumSlotFrames(EWardrobeSlot eSlot)
{
	int32	iFrames;
	int32	i;

	iFrames = 0;
	switch (eSlot)
	{
	case WS_Pack:	return PERSON_PACK_LEANS;
	case WS_Head:	return PERSON_HEAD_FRAMES;
	case WS_Top:
		for (i = 0; i < giArmFrames; i++)
		{
			iFrames += gasArmFrames[i].iFrames;
		}
		return iFrames;
	default:
		for (i = 0; i < LP_Max; i++)
		{
			iFrames += gaiLegFrames[i];
		}
		return iFrames;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything's from its own joint, so the arms are on hips at 0, 0, 0.
//
//////////////////////////////////////////////////////////////////////////
static void Pose(SWearer* psWearer, SFigureLegs* psLegs, SFigureArms* psArms, SPosePicture* psPicture)
{
	const SArmFrames*	psRow;
	SPersonFrame		sFrame;

	*psWearer = {&gasFigureBuilds[psPicture->iBuild], psLegs, psArms, false};
	switch (psPicture->psSheet->eSlot)
	{
	case WS_Head:
		psWearer->bLaid = psPicture->iFrame == 1;
		break;

	case WS_Top:
		sFrame = GetArmFrame(psPicture->iFrame);
		psRow = &gasArmFrames[sFrame.iPose];
		PoseArms(psArms, psWearer->psBuild, psRow->ePose, sFrame.iFrame, psRow->fLean, Vec(0, 0, 0));
		break;

	case WS_Pack:
		PoseArms(psArms, psWearer->psBuild, AP_Down, 0, gafPackLeans[psPicture->iFrame], Vec(0, 0, 0));
		break;

	default:
		sFrame = GetLegFrame(psPicture->iFrame);
		PoseLegs(psLegs, psWearer->psBuild, (ELegPose)sFrame.iPose, sFrame.iFrame);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetSetColour(uint8 uiTag, float64 fShade)
{
	const SPaint*	psSet;

	psSet = &gasSetColours[uiTag];
	return Truncate(psSet->r * fShade * PERSON_SET_COLOUR + .5, psSet->g * fShade * PERSON_SET_COLOUR + .5, psSet->b * fShade * PERSON_SET_COLOUR + .5);
}


//////////////////////////////////////////////////////////////////////////
//
// Both halves of it on its sheet.
//
//////////////////////////////////////////////////////////////////////////
static void PutOnSheet(SPosePicture* psPicture, CFigurePicture* pcPicture)
{
	const SSlotReach*	psReach;
	SPeopleSheet*		psSheet;
	SFigurePixel*		psPixel;
	int32				iWide;
	int32				iHigh;
	int32				iNear;
	int32				xSheet;
	int32				ySheet;
	int32				x;
	int32				y;
	size				ui;

	psSheet = psPicture->psSheet;
	psReach = &gasSlotReaches[psSheet->eSlot];
	iWide = psReach->iLeft + psReach->iRight;
	iHigh = psReach->iUp + psReach->iDown;
	for (ui = 0; ui < pcPicture->NumSeen(); ui++)
	{
		psPixel = pcPicture->GetSeen(ui, &x, &y);
		xSheet = psPicture->iFrame * iWide + x;
		ySheet = (psPicture->iBuild * PEOPLE_FACES + (psPicture->bBack ? 1 : 0)) * iHigh + y;
		iNear = Greater(1, Lesser(255, (int32)(PERSON_NEAR_AT_JOINT + GetSouthEast(psPixel, y, psReach->iUp) * PERSON_NEAR + .5)));
		psSheet->cSheet.SetPaint(xSheet, ySheet, GetSetColour(psPixel->uiTag, PyLesser(1.32, PyGreater(.15, psPixel->fShade))));
		psSheet->cSheet.SetPaint(iWide * NumSlotFrames(psSheet->eSlot) + xSheet, ySheet, Rgb(iNear, iNear, iNear));
		psPicture->bAtEdge = psPicture->bAtEdge || (x == 0) || (y == 0) || (x == iWide - 1) || (y == iHigh - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunPeopleJob(void* pvJob)
{
	SPeopleJob*			psJob;
	SPosePicture*		psPicture;
	SPeopleSheet*		psSheet;
	const SSlotReach*	psReach;
	CFigurePicture		cPicture;
	SFigureView			sView;
	SFigureLegs			sLegs;
	SFigureArms			sArms;
	SWearer				sWearer;
	size				ui;

	psJob = (SPeopleJob*)pvJob;
	for (ui = psJob->uiFirst; ui < psJob->pasPictures->NumElements(); ui += psJob->uiEvery)
	{
		psPicture = psJob->pasPictures->Get(ui);
		psSheet = psPicture->psSheet;
		psReach = &gasSlotReaches[psSheet->eSlot];
		Pose(&sWearer, &sLegs, &sArms, psPicture);
		sView = {psPicture->bBack, psReach->iLeft + psReach->iRight, psReach->iUp + psReach->iDown, psReach->iLeft, psReach->iUp, Vec(0, 0, 0)};
		DrawGarment(&cPicture, &sView, &GetWardrobe(psSheet->eSlot)->asGarments[psSheet->iStyle], &sWearer);
		cPicture.Shade();
		psJob->pcPaint->Carry(&cPicture, psSheet->eSlot, psSheet->iStyle, psPicture->bBack);
		PutOnSheet(psPicture, &cPicture);
		cPicture.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAsked(const char* szName, int iArguments, char** aszArguments)
{
	int	i;

	for (i = 0; i < iArguments; i++)
	{
		if (strcmp(szName, aszArguments[i]) == 0)
		{
			return true;
		}
	}
	return iArguments == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void StartSheets(CArrayTemplate<SPeopleSheet*>* papsSheets, int iArguments, char** aszArguments)
{
	const SWardrobe*	psWardrobe;
	const SSlotReach*	psReach;
	SPeopleSheet*		psSheet;
	int32				iSlot;
	int32				i;

	for (iSlot = 0; iSlot < WS_Max; iSlot++)
	{
		psWardrobe = GetWardrobe((EWardrobeSlot)iSlot);
		psReach = &gasSlotReaches[iSlot];
		for (i = 0; i < psWardrobe->iStyles; i++)
		{
			if (IsAsked(psWardrobe->asGarments[i].szName, iArguments, aszArguments))
			{
				psSheet = new SPeopleSheet;
				psSheet->eSlot = (EWardrobeSlot)iSlot;
				psSheet->iStyle = i;
				psSheet->cSheet.Init((psReach->iLeft + psReach->iRight) * NumSlotFrames(psSheet->eSlot) * 2, (psReach->iUp + psReach->iDown) * FB_Max * PEOPLE_FACES);
				psSheet->cSheet.Fill(COLOUR_CLEAR);
				papsSheets->Add(&psSheet);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ListPictures(CArrayTemplate<SPosePicture>* pasDest, CArrayTemplate<SPeopleSheet*>* papsSheets)
{
	SPosePicture	sPicture;
	int32			iFrames;
	int32			i;
	size			ui;

	for (ui = 0; ui < papsSheets->NumElements(); ui++)
	{
		sPicture.psSheet = *papsSheets->Get(ui);
		sPicture.bAtEdge = false;
		iFrames = NumSlotFrames(sPicture.psSheet->eSlot);
		for (i = 0; i < iFrames * FB_Max * PEOPLE_FACES; i++)
		{
			sPicture.iBuild = i / (iFrames * PEOPLE_FACES);
			sPicture.iFrame = i / PEOPLE_FACES % iFrames;
			sPicture.bBack = i % PEOPLE_FACES == 1;
			pasDest->Add(&sPicture);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawPictures(CArrayTemplate<SPosePicture>* pasPictures, CPeoplePaint* pcPaint)
{
	CWorkerThreadJobs	cJobs;
	SPeopleJob			asJobs[PEOPLE_THREADS];
	int32				iJobs;
	int32				i;

	iJobs = Greater(Lesser(NumHardwareThreads(), PEOPLE_THREADS), 1);
	cJobs.Init(iJobs);
	for (i = 0; i < iJobs; i++)
	{
		asJobs[i] = {pcPaint, pasPictures, (size)i, (size)iJobs};
		cJobs.Run(RunPeopleJob, &asJobs[i]);
	}
	cJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void WarnOfEdges(CArrayTemplate<SPosePicture>* pasPictures)
{
	SPosePicture*		psPicture;
	const SWardrobe*	psWardrobe;
	size				ui;

	for (ui = 0; ui < pasPictures->NumElements(); ui++)
	{
		psPicture = pasPictures->Get(ui);
		if (psPicture->bAtEdge)
		{
			psWardrobe = GetWardrobe(psPicture->psSheet->eSlot);
			printf("%s %s: a %s's frame %d goes to the edge from %s\n", psWardrobe->szName, psWardrobe->asGarments[psPicture->psSheet->iStyle].szName, gasFigureBuilds[psPicture->iBuild].szName,
				(int)psPicture->iFrame, psPicture->bBack ? "behind" : "in front");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And frees them.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveSheets(CArrayTemplate<SPeopleSheet*>* papsSheets)
{
	const SWardrobe*	psWardrobe;
	SPeopleSheet*		psSheet;
	CFileUtil			cFileUtil;
	CChars				szFile;
	bool				bResult;
	size				ui;

	bResult = true;
	for (ui = 0; ui < papsSheets->NumElements(); ui++)
	{
		psSheet = *papsSheets->Get(ui);
		psWardrobe = GetWardrobe(psSheet->eSlot);
		szFile.Init(PICTURES_FOLDER "People/");
		szFile.Append(psWardrobe->szName);
		cFileUtil.MakeDir(szFile.Text());
		szFile.Append("/")->Append(psWardrobe->asGarments[psSheet->iStyle].szName)->Append(".png");
		bResult = psSheet->cSheet.SaveChanged(szFile.Text()) && bResult;
		szFile.Kill();
		psSheet->cSheet.Kill();
		delete psSheet;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakePeopleSheets(int iArguments, char** aszArguments)
{
	CPeoplePaint*					pcPaint;
	CArrayTemplate<SPeopleSheet*>	apsSheets;
	CArrayTemplate<SPosePicture>	asPictures;
	bool							bResult;

	pcPaint = new CPeoplePaint;
	apsSheets.Init();
	asPictures.Init();
	bResult = pcPaint->Init();
	if (bResult)
	{
		StartSheets(&apsSheets, iArguments, aszArguments);
		ListPictures(&asPictures, &apsSheets);
		DrawPictures(&asPictures, pcPaint);
		WarnOfEdges(&asPictures);
		bResult = SaveSheets(&apsSheets) && (apsSheets.NumElements() > 0);
		printf("%d pictures of %d styles\n", (int)asPictures.NumElements(), (int)apsSheets.NumElements());
	}
	if (bResult && (iArguments == 0))
	{
		bResult = WritePeopleTables();
	}
	asPictures.Kill();
	apsSheets.Kill();
	pcPaint->Kill();
	delete pcPaint;
	return bResult;
}

