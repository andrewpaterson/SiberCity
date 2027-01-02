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
#include "BaseLib/FileUtil.h"
#include "AreaMovers.h"
#include "CardText.h"
#include "City.h"
#include "CityPlaces.h"
#include "CitySimulation.h"
#include "DebugCard.h"
#include "GroundSlabs.h"
#include "PersonCard.h"
#include "PersonDescription.h"
#include "SubjectCard.h"
#include "TableRows.h"
#include "WayPoints.h"


//In the order of EPersonPose.
static const char* const	gaszPoses[] =
{
	"standing",
	"standing forward",
	"standing to head",
	"standing reaching",
	"standing in pockets",
	"leaning",
	"leaning to head",
	"leaning in pockets",
	"walking",
	"walking forward",
	"walking to head",
	"walking in pockets",
	"dawdling",
	"dawdling to head",
	"dawdling in pockets",
	"running",
	"running forward",
	"sitting",
	"sitting forward",
	"sitting to head",
	"sitting reaching",
	"crouching forward",
	"crouching reaching",
	"sitting typing right",
	"sitting typing left",
	"standing holding",
	"standing offering",
	"standing pan low",
	"standing pan high",
	"standing hammer high",
	"standing hammer half",
	"standing hammer low",
	"standing pulling",
	"standing writing in",
	"standing writing out",
	"stooping wiping near",
	"stooping wiping out",
	"stooping wiping far",
	"stooping wiping in",
	"standing lifting",
	"bending tending",
	"bending tending out",
	"bending tending up",
	"stooping welding",
	"standing bowed",
	"walking bowed",
	"standing embracing",
	"crouching covering",
	"standing hands up",
	"standing aiming",
	"standing aiming long",
	"standing gun low",
	"walking gun low",
	"standing raising",
	"falling hit",
	"falling kneeling",
	"falling on hands",
	"fallen",
	"lying",
};
static_assert(NUM_ROWS(gaszPoses) == PO_Max, "A row for each.");


//In the order of EPersonThing.
static const char* const	gaszThings[] =
{
	"baby held",
	"baby lying",
	"food",
	"meal",
	"bag",
	"rubbish",
	"sack",
	"washing",
	"drink",
	"crate",
	"hammer up",
	"hammer half",
	"hammer down",
	"pan",
	"pan tossed",
	"board",
	"cloth",
	"parcel",
	"torch",
	"torch lit",
	"bottle",
	"medic bag",
	"cash bag",
	"torch bright",
	"torch dim",
	"torch ready",
	"mask down",
	"mask up",
	"ball",
	"food box",
	"toy ball",
	"doll",
	"clockwork robot",
	"toy car",
	"handheld game",
	"cue",
	"cue up",
	"pistol",
	"shotgun",
	"automatic",
	"automatic low",
	"taser",
	"rubber gun",
	"knife",
	"pipe",
};
static_assert(NUM_ROWS(gaszThings) == TH_Max, "A row for each.");


static const char* const	gaszBuilds[PB_Max] = { "man", "woman", "child" };
static const char* const	gaszSides[CS_Max] = { "north", "east", "south", "west" };
static const char* const	gaszSmokes[] = { "no", "at the mouth", "in the hand" };
static const char* const	gaszSlots[PS_Max] = { "Legs", "Middle", "Top", "Pack", "Head" };
static const char* const	gaszSlotFiles[PS_Max] = { "Legs' file", "Middle's file", "Top's file", "Pack's file", "Head's file" };
static const char* const	gaszPaintingFiles[PP_Max] = { "Legs' file", "Top's file", "Pack's file", "Head's file" };


//In the order of ERoomPart, and all of it.
static const char* const	gaszParts[] =
{
	"near walls",
	"cut off low",
	"near walls cut off low",
	"far walls",
	"far walls with the rest of a flight",
	"a flight's last step",
	"near doors",
	"without its water",
	"all of it",
};
static_assert(NUM_ROWS(gaszParts) == RP_Max + 1, "A row for each.");


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::Init(void)
{
	aszWhat.Init();
	aszValues.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::Kill(void)
{
	aszValues.Kill();
	aszWhat.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's pressed comes before where in the city it was, as that's what's read first.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::Make(const SDebugAsked* psAsked)
{
	SAreaPicture*	psShown;
	size			uiBefore;
	int32			i;
	bool			bPast;		//What's told of last is a thing, with more to be seen behind it.

	Kill();
	Init();
	if (psAsked->uiWho != BEHAVIOUR_NONE)
	{
		AddPerson(psAsked);
	}
	AddVehicle(psAsked);
	AddWay(psAsked);
	uiBefore = psAsked->pcArea->NumShown();
	bPast = psAsked->bPressed;
	for (i = 0; bPast && (i < DEBUG_PICTURES); i++)
	{
		psShown = psAsked->pcArea->FindShownAt(psAsked->sPoint, &uiBefore);
		if (psShown == NULL)
		{
			break;
		}
		AddPicture(psAsked, psShown);
		bPast = psAsked->pcMovers->GetStore()->IsProp(psShown->uiPicture);
	}
	AddView(psAsked);
}


//////////////////////////////////////////////////////////////////////////
//
// To be pasted into what says what's wrong.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AppendText(CChars* pszDest)
{
	size	ui;

	for (ui = 0; ui < aszWhat.NumElements(); ui++)
	{
		if (aszValues.Get(ui)->Empty())
		{
			pszDest->Append((ui == 0) ? "" : "\n")->Append(aszWhat.Get(ui))->Append("\n");
		}
		else
		{
			pszDest->Append("  ")->Append(aszWhat.Get(ui))->Append(": ")->Append(aszValues.Get(ui))->Append("\n");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddHeading(const char* szHeading)
{
	aszWhat.Add(szHeading);
	aszValues.Add("");
}
void CDebugCard::Add(const char* szWhat, CChars* pszValue)
{
	aszWhat.Add(szWhat);
	aszValues.Add(pszValue->Empty() ? "none" : pszValue->Text());
	pszValue->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the store's folder by its place in the repository, which is where that folder's Pictures.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddFile(const char* szWhat, CPictureStore* pcStore, CChars* pszFileName)
{
	CChars	szFile;

	szFile.Init("Pictures");
	szFile.Append(pszFileName->Text() + strlen(pcStore->GetDirectory()));
	pszFileName->Kill();
	Add(szWhat, &szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "120, 88".
//
//////////////////////////////////////////////////////////////////////////
static void AppendCell(CChars* pszDest, int32 x, int32 y) { pszDest->Append(x)->Append(", ")->Append(y); }
static void AppendPlace(CChars* pszDest, SInt32Vec3 sPlace)
{
	AppendCell(pszDest, sPlace.x, sPlace.y);
	pszDest->Append(", ")->Append(sPlace.z);
}
static void AppendNumbered(CChars* pszDest, const char* szName, int32 iNumber) { pszDest->Append(szName)->Append(" (")->Append(iNumber)->Append(")"); }


//////////////////////////////////////////////////////////////////////////
//
// The game cell that somebody goes by, and its storey if that isn't the ground's.  A game cell is 1.75 m.
//
//////////////////////////////////////////////////////////////////////////
static void AppendWayPoint(CChars* pszDest, SWayPoint* psPoint)
{
	AppendCell(pszDest, psPoint->sPlace.x / TRAFFIC_CELL, psPoint->sPlace.y / TRAFFIC_CELL);
	if (psPoint->iStorey != 0)
	{
		pszDest->Append(", storey ")->Append((int32)psPoint->iStorey);
	}
}
static int32 GetWayMetres(int32 iLength) { return (int32)((int64)iLength * 7 / (4 * TRAFFIC_CELL)); }


//////////////////////////////////////////////////////////////////////////
//
// Where in the city, when, and what to start the program with to have it there again: a city goes the same way each time.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddView(const SDebugAsked* psAsked)
{
	CCityArea*	pcArea;
	CChars		szValue;
	int32		iPassed;
	int32		iStart;

	pcArea = psAsked->pcArea;
	iPassed = psAsked->pcSimulation->GetTicks() / TICKS_IN_MINUTE;
	iStart = (psAsked->pcSimulation->GetMinute() - iPassed % MINUTES_IN_DAY + MINUTES_IN_DAY) % MINUTES_IN_DAY;

	AddHeading("Where and when");
	szValue.Init();
	szValue.Append(psAsked->pcSimulation->GetRecipe()->uiSeed);
	Add("City", &szValue);
	szValue.Init("day ");
	szValue.Append(psAsked->pcSimulation->GetDay())->Append(", ");
	AppendMinuteOfDay(&szValue, psAsked->pcSimulation->GetMinute());
	szValue.Append(", tick ")->Append(psAsked->pcSimulation->GetTicks());
	Add("Time", &szValue);
	szValue.Init();
	AppendCell(&szValue, pcArea->GetMiddle().x, pcArea->GetMiddle().y);
	szValue.Append(" and ");
	AppendCell(&szValue, pcArea->GetOffset().x, pcArea->GetOffset().y);
	szValue.Append(" pixels, ");
	AppendLevelsShown(&szValue, pcArea->GetLevels());
	Add("View", &szValue);
	if (psAsked->bPressed)
	{
		szValue.Init();
		AppendCell(&szValue, psAsked->sPoint.x, psAsked->sPoint.y);
		szValue.Append(" of ");
		AppendCell(&szValue, pcArea->GetWidth(), pcArea->GetHeight());
		Add("Pixel", &szValue);
	}
	szValue.Init("SiberCity --seed ");
	szValue.Append(psAsked->pcSimulation->GetRecipe()->uiSeed)->Append(" --time ");
	AppendMinuteOfDay(&szValue, iStart);
	szValue.Append(" --pass ")->Append(iPassed)->Append(" --place ")->Append(pcArea->GetMiddle().x)->Append(",")->Append(pcArea->GetMiddle().y)->Append(",")->Append(pcArea->GetLevels());
	if (psAsked->uiWho != BEHAVIOUR_NONE)
	{
		szValue.Append(" --who ")->Append((int32)psAsked->uiWho);
	}
	Add("Again", &szValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddPerson(const SDebugAsked* psAsked)
{
	CCityBehaviour*	pcPeople;
	CPersonCard		cCard;
	SPersonShown	sShown;
	CChars			szValue;

	pcPeople = psAsked->pcSimulation->GetBehaviour();
	szValue.Init("Person ");
	szValue.Append((int32)psAsked->uiWho)->Append(": ");
	AppendPersonName(&szValue, pcPeople, psAsked->uiWho);
	AddHeading(szValue.Text());
	szValue.Kill();

	cCard.Init();
	cCard.Make(pcPeople, psAsked->uiWho);
	szValue.Init();
	szValue.Append(cCard.iAge);
	Add("Age", &szValue);
	szValue.Init(cCard.cDoing.szText.Text());
	szValue.Append(cCard.cReason.Empty() ? "" : ". ")->Append(cCard.cReason.szText.Text());
	szValue.Replace("\n", ". ");
	Add("Doing", &szValue);
	cCard.Kill();

	if (pcPeople->GetPeopleShown()->GetShown(psAsked->uiWho, &sShown))
	{
		AddShown(psAsked, &sShown);
	}
	else
	{
		szValue.Init("no, they're in something, or in somebody's arms, or nowhere near");
		Add("Drawn", &szValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they are, and how they stand and what they've on as they're drawn.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddShown(const SDebugAsked* psAsked, SPersonShown* psShown)
{
	CPeoplePictures*	pcPictures;
	SPaintedFrames		sFrames;
	SPaintedWear		sPainted;
	SInt32Vec3			sFine;
	CChars				szValue;

	sFine.Init(psShown->sPlace.x / WALK_UNITS, psShown->sPlace.y / WALK_UNITS, psShown->sPlace.z / WALK_UNITS);
	szValue.Init();
	AppendCell(&szValue, sFine.x / PATTERN_SIZE, sFine.y / PATTERN_SIZE);
	szValue.Append(", storey ")->Append(psShown->iStorey);
	Add("Game cell", &szValue);
	szValue.Init();
	AppendPlace(&szValue, sFine);
	szValue.Append(" (");
	AppendPlace(&szValue, psShown->sPlace);
	szValue.Append(" in walk units)");
	Add("Fine cell", &szValue);
	AddBuilding(psAsked, SInt32Vec2(sFine.x / PATTERN_SIZE, sFine.y / PATTERN_SIZE), psShown->iStorey);

	szValue.Init();
	if (psShown->bBaby)
	{
		szValue.Append("a baby, lying");
	}
	else
	{
		AppendNumbered(&szValue, gaszPoses[psShown->ePose], psShown->ePose);
	}
	Add("Pose", &szValue);
	szValue.Init(gaszSides[psShown->uiFacing]);
	if (psShown->iTwist != 0)
	{
		szValue.Append(", turned ")->Append((int32)psShown->iTwist * 360 / VEHICLE_HEADINGS)->Append(" degrees to the right");
	}
	Add("Facing", &szValue);
	if (psShown->eCarried != TH_None)
	{
		szValue.Init();
		AppendNumbered(&szValue, gaszThings[psShown->eCarried], psShown->eCarried);
		Add("In their hands", &szValue);
	}
	if (psShown->uiSmoke != SK_None)
	{
		szValue.Init(gaszSmokes[psShown->uiSmoke]);
		Add("Cigarette", &szValue);
	}
	if (psShown->bOn && (psShown->uiOn < PR_Max))
	{
		szValue.Init();
		AppendNumbered(&szValue, psAsked->pcMovers->GetGrid()->GetPropTable()->Get(psShown->uiOn)->szName, psShown->uiOn);
		Add("On the prop", &szValue);
	}
	if (psShown->uiAboard != CITY_NONE)
	{
		AddRidden(psAsked, psShown->uiAboard);
	}
	if (psShown->uiLiftCar != LIFT_CAR_NONE)
	{
		szValue.Init();
		szValue.Append((int32)psShown->uiLiftCar);
		Add("In lift car", &szValue);
	}
	if (!psShown->bBaby)
	{
		AddWorn(psShown->psWear);
		pcPictures = psAsked->pcMovers->GetPeople()->GetPictures();
		if (pcPictures->GetPaintings()->Find(psShown->psWear, &sPainted))
		{
			sFrames = pcPictures->FindFrames(&sPainted, psShown->ePose, psShown->uiFacing, psShown->uiWalked / GetFrameUnits(psShown->ePose), psShown->iTwist);
			AddPainted(psShown, &sPainted, &sFrames);
		}
		else
		{
			AddModelled(psShown);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each slot's style, as its file's called, and its cloth.
//
//////////////////////////////////////////////////////////////////////////
static void AppendColour(CChars* pszDest, uint32 uiColour)
{
	pszDest->Append(" #")->AppendHexLower(uiColour & 0xffffff, 6);
}
void CDebugCard::AddWorn(const SPersonWear* psWear)
{
	CChars	szValue;
	int32	i;

	szValue.Init(gaszBuilds[psWear->uiBuild]);
	szValue.Append(", skin ")->Append((int32)psWear->uiSkin);
	AppendColour(&szValue, GetWearColour(psWear, PS_Head, PT_Skin));
	szValue.Append(", hair ")->Append((int32)psWear->uiHair);
	AppendColour(&szValue, GetWearColour(psWear, PS_Head, PT_Hair));
	Add("Build", &szValue);
	for (i = 0; i < PS_Max; i++)
	{
		if ((i == PS_Pack) && (psWear->auiStyles[i] == PERSON_NO_PACK))
		{
			continue;
		}
		szValue.Init();
		AppendNumbered(&szValue, gasPersonSlots[i].paszStyles[psWear->auiStyles[i]], psWear->auiStyles[i]);
		szValue.Append(", cloth ")->Append((int32)psWear->auiCloths[i]);
		AppendColour(&szValue, GetWearColour(psWear, (EPersonSlot)i, PT_Cloth));
		Add(gaszSlots[i], &szValue);
	}
	szValue.Init();
	szValue.Append((int32)psWear->uiTrim);
	AppendColour(&szValue, GetWearColour(psWear, PS_Top, PT_Trim));
	szValue.Append(", light ")->Append((int32)psWear->uiLight);
	AppendColour(&szValue, GetWearColour(psWear, PS_Top, PT_Light));
	Add("Trim", &szValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendFrames(CChars* pszDest, int32 iLegs, int32 iTop, uint8 uiFacing)
{
	pszDest->Append("legs ")->Append(iLegs)->Append(", top ")->Append(iTop)->Append(((uiFacing == CS_East) || (uiFacing == CS_South)) ? ", from in front" : ", from behind");
}


//////////////////////////////////////////////////////////////////////////
//
// The sheets that their parts are cut from, and which frames of those.  A pack that nobody's painted with is the modelled one.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddPainted(const SPersonShown* psShown, const SPaintedWear* psPainted, const SPaintedFrames* psFrames)
{
	CChars	szValue;
	int32	i;

	szValue.Init();
	AppendFrames(&szValue, psFrames->uiLegs, psFrames->uiTop, psShown->uiFacing);
	szValue.Append((psFrames->uiTurned != TURNED_NONE) ? ", turned" : "");
	Add("Frames", &szValue);
	for (i = 0; i < PP_Max; i++)
	{
		if (psPainted->auiPaintings[i] != PAINTING_NONE)
		{
			GetPaintingFileName(&szValue, "Pictures", psPainted->auiPaintings[i], (i == PP_Pack) ? psFrames->bPackTurned : (psFrames->uiTurned != TURNED_NONE));
			Add(gaszPaintingFiles[i], &szValue);
		}
		else if (psShown->psWear->auiStyles[PS_Pack] != PERSON_NO_PACK)
		{
			GetPartFileName(&szValue, "Pictures", PS_Pack, psShown->psWear->auiStyles[PS_Pack]);
			Add(gaszPaintingFiles[i], &szValue);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody's painted in what they've on, so they're put together from the modelled parts.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddModelled(const SPersonShown* psShown)
{
	const SPersonPose*	psPose;
	CChars				szValue;
	uint32				uiFrame;
	int32				i;

	psPose = &gasPersonPoses[psShown->ePose];
	uiFrame = psShown->uiWalked / GetFrameUnits(psShown->ePose);
	szValue.Init();
	AppendFrames(&szValue, psPose->uiLegs + uiFrame % psPose->uiLegFrames, psPose->uiArms + uiFrame % psPose->uiArmFrames, psShown->uiFacing);
	szValue.Append(", modelled");
	Add("Frames", &szValue);
	for (i = 0; i < PS_Max; i++)
	{
		if ((i != PS_Pack) || (psShown->psWear->auiStyles[i] != PERSON_NO_PACK))
		{
			GetPartFileName(&szValue, "Pictures", (EPersonSlot)i, psShown->psWear->auiStyles[i]);
			Add(gaszSlotFiles[i], &szValue);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that stands or is driven by somebody from here, or an outsider's or a bus.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddVehicle(const SDebugAsked* psAsked)
{
	SOwnedVehicle*	psVehicle;
	SParkingPlace*	psPlace;
	CCityBehaviour*	pcPeople;
	CChars			szValue;

	pcPeople = psAsked->pcSimulation->GetBehaviour();
	if (psAsked->uiVehicle != BEHAVIOUR_NONE)
	{
		psVehicle = pcPeople->GetVehicles()->Get(psAsked->uiVehicle);
		szValue.Init("Vehicle ");
		szValue.Append((int32)psAsked->uiVehicle)->Append(": ");
		AppendVehicleName(&szValue, pcPeople, psAsked->uiVehicle);
		AddHeading(szValue.Text());
		szValue.Kill();
		szValue.Init();
		AppendNumbered(&szValue, gasVehicleKinds[psVehicle->uiKind].szName, psVehicle->uiKind);
		szValue.Append(", colour ")->Append((int32)psVehicle->uiColour);
		Add("Kind", &szValue);
		if (psVehicle->uiPlace != BEHAVIOUR_NONE)
		{
			psPlace = pcPeople->GetVehicles()->GetPlace(psVehicle->uiPlace);
			szValue.Init();
			AppendCell(&szValue, psPlace->uiX, psPlace->uiY);
			szValue.Append(", facing ")->Append(gaszSides[psPlace->uiFacing])->Append(", parking place ")->Append((int32)psVehicle->uiPlace);
			Add("Game cell", &szValue);
		}
		GetPaintedFileName(&szValue, "Pictures", "Vehicles", gasVehicleKinds[psVehicle->uiKind].szName);
		Add("File", &szValue);
	}
	if (psAsked->uiDriver != BEHAVIOUR_NONE)
	{
		szValue.Init("Outsider ");
		szValue.Append((int32)psAsked->uiDriver);
		AddHeading(szValue.Text());
		szValue.Kill();
		if (psAsked->uiDriver < OUTSIDER_WORK_FIRST)
		{
			AddRidden(psAsked, psAsked->uiDriver);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they've still to go, as P shows it: each part of the trip, the first being the one that they're on.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddWay(const SDebugAsked* psAsked)
{
	CWayPoints		cPoints;
	SCityWalker*	psWalker;
	SWayPart*		psPart;
	CChars			szWhat;
	CChars			szValue;
	size			ui;

	cPoints.Init(psAsked->pcSimulation);
	if (psAsked->uiWho != BEHAVIOUR_NONE)
	{
		cPoints.FindPerson(psAsked->uiWho);
	}
	else if (psAsked->uiVehicle != BEHAVIOUR_NONE)
	{
		cPoints.FindOwned(psAsked->uiVehicle);
	}
	else if (psAsked->uiDriver < psAsked->pcSimulation->GetTraffic()->NumVehicles())
	{
		cPoints.FindVehicle(psAsked->uiDriver);
	}
	if (cPoints.NumPoints() < 2)
	{
		cPoints.Kill();
		return;
	}

	AddHeading("Way");
	szValue.Init();
	szValue.Append(GetWayMetres(cPoints.GetLength()))->Append(" m, in ")->Append((int32)cPoints.NumParts())->Append((cPoints.NumParts() == 1) ? " part" : " parts");
	Add("Left", &szValue);
	if (psAsked->uiWho != BEHAVIOUR_NONE)
	{
		psWalker = psAsked->pcSimulation->GetBehaviour()->GetWalkers()->Get(psAsked->uiWho);
		szValue.Init();
		szValue.Append((int32)psWalker->uiStood)->Append(" ticks, and waited ")->Append((int32)psWalker->uiWaited)->Append(" for others on this way");
		Add("Stood still", &szValue);
	}
	szValue.Init();
	AppendWayPoint(&szValue, cPoints.GetPoint(1));
	Add("Going to now", &szValue);
	for (ui = 0; ui < cPoints.NumParts(); ui++)
	{
		psPart = cPoints.GetPart(ui);
		szWhat.Init("Part ");
		szWhat.Append((int32)ui + 1)->Append((ui == 0) ? ", now" : "");
		szValue.Init(GetWayKindName(psPart->uiKind));
		szValue.Append(", ")->Append(GetWayMetres(psPart->iLength))->Append(" m, from ");
		AppendWayPoint(&szValue, cPoints.GetPoint(psPart->uiFrom));
		szValue.Append(" to ");
		AppendWayPoint(&szValue, cPoints.GetPoint(psPart->uiTo));
		szValue.Append(psPart->bStraight ? ", with no way found" : "");
		Add(szWhat.Text(), &szValue);
		szWhat.Kill();
	}
	cPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As the CCityRides number them: the traffic's and then the trains.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddRidden(const SDebugAsked* psAsked, uint16 uiVehicle)
{
	SCityVehicle*	psVehicle;
	CChars			szValue;

	szValue.Init();
	if (uiVehicle >= psAsked->pcSimulation->GetTraffic()->NumVehicles())
	{
		szValue.Append("train ")->Append((uint64)(uiVehicle - psAsked->pcSimulation->GetTraffic()->NumVehicles()));
		Add("Vehicle", &szValue);
		return;
	}
	psVehicle = psAsked->pcSimulation->GetTraffic()->GetVehicle(uiVehicle);
	AppendNumbered(&szValue, gasVehicleKinds[psVehicle->uiKind].szName, psVehicle->uiKind);
	szValue.Append(", number ")->Append((int32)uiVehicle)->Append(" of the traffic, colour ")->Append((int32)psVehicle->uiColour);
	szValue.Append(", pointing ")->Append((int32)psVehicle->uiHeading * 360 / VEHICLE_HEADINGS)->Append(" degrees");
	Add("Vehicle", &szValue);
	GetPaintedFileName(&szValue, "Pictures", "Vehicles", gasVehicleKinds[psVehicle->uiKind].szName);
	Add("Vehicle's file", &szValue);
}


//////////////////////////////////////////////////////////////////////////
//
// One picture of the area's: a thing, or a wall, a floor or the ground.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddPicture(const SDebugAsked* psAsked, SAreaPicture* psShown)
{
	if (psAsked->pcMovers->GetStore()->IsProp(psShown->uiPicture))
	{
		AddProp(psAsked, psShown);
	}
	else
	{
		AddPattern(psAsked, psShown);
	}
	AddBuilding(psAsked, SInt32Vec2(psShown->uiX, psShown->uiY), GetStoreyShown(psAsked->pcMovers->GetGrid(), psShown));
}


//////////////////////////////////////////////////////////////////////////
//
// Where a prop's picture is painted: its own, or the one it's half of or another colour of.  SIZE_MAX if it isn't any's.
//
//////////////////////////////////////////////////////////////////////////
static size FindThingOf(CPropPictures* pcPictures, uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < pcPictures->NumThings(); ui++)
	{
		if ((pcPictures->GetThing(ui)->uiProp == uiProp) || (pcPictures->GetThing(ui)->uiBehind == uiProp))
		{
			return ui;
		}
	}
	return SIZE_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn can be another prop than what stands there, as a broken one is.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddProp(const SDebugAsked* psAsked, SAreaPicture* psShown)
{
	CPictureStore*	pcStore;
	CCityGrid*		pcGrid;
	SPropPicture*	psPicture;
	SCityProp*		psProp;
	CChars			szValue;
	size			uiThing;

	pcStore = psAsked->pcMovers->GetStore();
	pcGrid = psAsked->pcMovers->GetGrid();
	psPicture = pcStore->GetProp(psShown->uiPicture);
	psProp = psAsked->pcArea->FindPropOf(psShown);

	szValue.Init("Prop ");
	szValue.Append((int32)psPicture->uiProp)->Append(": ")->Append(pcGrid->GetPropTable()->Get(psPicture->uiProp)->szName);
	AddHeading(szValue.Text());
	szValue.Kill();
	szValue.Init();
	AppendCell(&szValue, psShown->uiX, psShown->uiY);
	szValue.Append(", storey ")->Append(GetStoreyShown(pcGrid, psShown));
	Add("Game cell", &szValue);
	if (psProp != NULL)
	{
		szValue.Init();
		AppendPlace(&szValue, pcGrid->GetPropPlace(psShown->uiX, psShown->uiY, psProp));
		szValue.Append(", level ")->Append((int32)psProp->uiLevel);
		Add("Fine cell", &szValue);
		szValue.Init();
		szValue.Append((int32)(psProp->uiPlace >> PROP_TURN_SHIFT))->Append(", to the ")->Append(gaszSides[psProp->uiPlace >> PROP_TURN_SHIFT]);
		Add("Turn", &szValue);
		if (psProp->uiProp != psPicture->uiProp)
		{
			szValue.Init();
			AppendNumbered(&szValue, pcGrid->GetPropTable()->Get(psProp->uiProp)->szName, psProp->uiProp);
			Add("In place of", &szValue);
		}
		if ((psProp->uiState & PROP_BROKEN) != 0)
		{
			szValue.Init("broken, or full if it's a bin");
			Add("State", &szValue);
		}
		if ((psProp->uiHeight & PROP_HEIGHT_LINKED) != 0)
		{
			szValue.Init("in the next game cell to the ");
			szValue.Append(gaszSides[(psProp->uiHeight >> PROP_LINK_SHIFT) & (CS_Max - 1)]);
			Add("Other half", &szValue);
		}
	}
	if (!psPicture->bFinished)
	{
		szValue.Init("none: it's a guide, from its fine cells");
		Add("File", &szValue);
		return;
	}
	uiThing = FindThingOf(pcStore->GetPropPictures(), psPicture->uiProp);
	if (uiThing == SIZE_MAX)
	{
		uiThing = FindThingOf(pcStore->GetPropPictures(), GetVehicleInColour(psPicture->uiProp, 0));
	}
	if (uiThing != SIZE_MAX)
	{
		if (IsOwnVehicle(psPicture->uiProp))
		{
			GetPaintedFileName(&szValue, pcStore->GetDirectory(), "Vehicles", pcStore->GetPropPictures()->GetThing(uiThing)->szName);
		}
		else
		{
			pcStore->GetPropPictures()->GetFileName(&szValue, "Props", uiThing);
		}
		AddFile("File", pcStore, &szValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its column's levels a picture is.  An area has what's under the ground as the ground's own level.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLevelShown(CCityGrid* pcGrid, CPictureStore* pcStore, const SAreaPicture* psShown)
{
	SInt32Vec2	sPlace;
	size		uiPicture;
	int32		iGround;
	int32		iLevel;

	iGround = pcGrid->GetGroundLevel(psShown->uiX, psShown->uiY);
	for (iLevel = (psShown->uiLevel == 0) ? iGround : 0; iLevel > 0; iLevel--)
	{
		if (pcStore->FindCell(psShown->uiX, psShown->uiY, iLevel, &uiPicture, &sPlace) && (uiPicture == pcStore->GetListed(psShown->uiPicture)))
		{
			break;
		}
	}
	return (psShown->uiLevel == 0) ? iLevel : iGround + psShown->uiLevel;
}


//////////////////////////////////////////////////////////////////////////
//
// The fine cell there, which of its faces it is, the pattern that it's in and how that's drawn.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddPattern(const SDebugAsked* psAsked, SAreaPicture* psShown)
{
	CPictureStore*	pcStore;
	CCityGrid*		pcGrid;
	SCityPicture*	psPicture;
	STurnedPattern	sPattern;
	SSeenCell		sSeen;
	CChars			szValue;
	uint8			uiLook;
	int32			iLevel;
	bool			bSeen;

	pcStore = psAsked->pcMovers->GetStore();
	pcGrid = psAsked->pcMovers->GetGrid();
	psPicture = pcStore->GetList()->Get(pcStore->GetListed(psShown->uiPicture));
	iLevel = GetLevelShown(pcGrid, pcStore, psShown);
	sPattern = pcGrid->GetPattern(psShown->uiX, psShown->uiY, iLevel);
	bSeen = pcStore->FindSeenCell(&sSeen, psShown->uiPicture, SInt32Vec2(psAsked->sPoint.x - psShown->sPlace.x, psAsked->sPoint.y - psShown->sPlace.y));

	szValue.Init((bSeen && !sSeen.bTop) ? "Wall: " : (pcStore->IsGround(psShown->uiPicture) ? "Ground: " : "Floor or top: "));
	szValue.Append(bSeen ? GetFineKind(sSeen.uiKind)->szWords : "past its guide");
	AddHeading(szValue.Text());
	szValue.Kill();
	if (bSeen)
	{
		szValue.Init(sSeen.bTop ? "its top" : ((sSeen.eFace == CS_East) ? "east, to the lower right" : "south, to the lower left"));
		szValue.Append(sSeen.bCut ? ", where it's cut off" : "")->Append(sSeen.bGlass ? ", through glass" : "");
		Add("Face", &szValue);
		szValue.Init();
		AppendNumbered(&szValue, GetFineKind(sSeen.uiKind)->szWords, sSeen.uiKind);
		Add("Kind", &szValue);
	}
	szValue.Init();
	AppendCell(&szValue, psShown->uiX, psShown->uiY);
	szValue.Append(", level ")->Append(iLevel)->Append(", storey ")->Append(GetStoreyShown(pcGrid, psShown))->Append((psShown->uiLevel % LEVELS_IN_STOREY == 0) ? ", lower half" : ", upper half");
	Add("Game cell", &szValue);
	if (bSeen)
	{
		szValue.Init();
		AppendPlace(&szValue, SInt32Vec3(psShown->uiX * PATTERN_SIZE + sSeen.sCell.x, psShown->uiY * PATTERN_SIZE + sSeen.sCell.y, pcGrid->GetBase(psShown->uiX, psShown->uiY) + iLevel * PATTERN_SIZE + sSeen.sCell.z));
		szValue.Append(", ");
		AppendPlace(&szValue, sSeen.sCell);
		szValue.Append(" in the pattern");
		Add("Fine cell", &szValue);
	}
	szValue.Init();
	szValue.Append((int32)sPattern.uiPattern)->Append(", turn ")->Append((int32)sPattern.uiTurn)->Append(", slope ")->Append((int32)psPicture->uiSlope);
	Add("Pattern", &szValue);
	szValue.Init();
	szValue.Append((uint64)psShown->uiPicture)->Append(", of pattern ")->Append((int32)psPicture->uiPattern)->Append(" turned ")->Append((int32)psPicture->uiTurn)->Append(", ");
	pcStore->GetPainting()->AppendName(&szValue, pcStore->GetListed(psShown->uiPicture));
	Add("Picture", &szValue);
	uiLook = pcStore->GetLook(psShown->uiPicture);
	if (uiLook != LOOK_NONE)
	{
		szValue.Init("sheet ");
		szValue.Append(GetLookSheet(uiLook) + 1);
		if (GetLookTint(uiLook) >= 0)
		{
			szValue.Append(", tint ");
			AppendNumbered(&szValue, gasWallTints[GetLookTint(uiLook)].szName, GetLookTint(uiLook));
		}
		Add("Look", &szValue);
	}
	szValue.Init(gaszParts[pcStore->IsPart(psShown->uiPicture) ? pcStore->GetMade(psShown->uiPicture)->uiPart : (uint8)RP_Max]);
	Add("Part drawn", &szValue);
	AddPaintedFrom(pcStore, psShown->uiPicture, bSeen ? &sSeen : NULL);
	AddGround(pcGrid, SInt32Vec2(psShown->uiX, psShown->uiY));
}


//////////////////////////////////////////////////////////////////////////
//
// To the nearest tenth of a metre.
//
//////////////////////////////////////////////////////////////////////////
static void AppendDeep(CChars* pszDest, int32 iFine)
{
	int32	iTenths;

	iTenths = (iFine * 175 + 40) / 80;
	pszDest->Append(iTenths / 10)->Append(".")->Append(iTenths % 10)->Append(" m");
}


//////////////////////////////////////////////////////////////////////////
//
// What's under the middle of a game cell, from the bottom of its column down to the last of the layers, and how far under its ground the
// water stands.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddGround(CCityGrid* pcGrid, SInt32Vec2 sCell)
{
	CChars	szValue;
	int32	x;
	int32	y;
	int32	z;
	int32	iFrom;
	uint16	uiKind;
	uint16	uiLast;

	if (!pcGrid->GetLayers()->IsMade())
	{
		return;
	}
	x = sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2;
	y = sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2;
	uiLast = pcGrid->GetLayers()->GetTable()->Tail()->uiKind;
	iFrom = pcGrid->GetBase(sCell.x, sCell.y) - 1;
	szValue.Init();
	for (;;)
	{
		uiKind = pcGrid->GetPatternKind(x, y, iFrom);
		if ((uiKind == uiLast) || (iFrom < 0))
		{
			break;
		}
		for (z = iFrom; (z >= 0) && (pcGrid->GetPatternKind(x, y, z) == uiKind); z--)
		{
		}
		AppendDeep(&szValue, iFrom - z);
		szValue.Append(" of ")->Append(GetFineKind(uiKind)->szWords)->Append(", ");
		iFrom = z;
	}
	szValue.Append("then ")->Append(GetFineKind(uiLast)->szWords);
	Add("Under it", &szValue);
	szValue.Init();
	AppendDeep(&szValue, Greater(pcGrid->GetGroundHeight(sCell.x, sCell.y) - pcGrid->GetLayers()->GetWater(x, y), 0));
	szValue.Append(" down");
	Add("Water", &szValue);
}


//////////////////////////////////////////////////////////////////////////
//
// A finished picture's own file, if it has one, and otherwise the sheet that the guide was painted from there.  psSeen is NULL where there's no guide.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddPaintedFrom(CPictureStore* pcStore, size uiPicture, const SSeenCell* psSeen)
{
	SFacadeLook	sLook;
	CFileUtil	cFileUtil;
	CChars		szFileName;
	CChars		szName;
	size		uiSource;
	size		uiSlab;
	int32		iSheet;

	uiSource = pcStore->GetSource(uiPicture);
	pcStore->GetMadeLook(&sLook, uiPicture);
	if ((uiSource < pcStore->GetFirstMade()) && pcStore->IsFinished(uiSource))
	{
		pcStore->GetPainting()->GetFileName(&szFileName, "Finished", uiSource, ".png");
		AddFile("File", pcStore, &szFileName);
		return;
	}
	if ((psSeen != NULL) && (psSeen->sPainted.psWall != NULL))
	{
		szName.Init(psSeen->sPainted.psWall->szSheet);
		szName.Append(psSeen->sPainted.psWall->szEnd);
		iSheet = GetLookSheet(sLook.uiLook);
		if (iSheet > 0)
		{
			szName.Append(" ")->Append(iSheet + 1);
		}
		GetPaintedFileName(&szFileName, pcStore->GetDirectory(), "Facades", szName.Text());
		if (!cFileUtil.Exists(szFileName.Text()))		//It's as the first sheet has it then.
		{
			szName.Set(psSeen->sPainted.psWall->szSheet);
			szName.Append(psSeen->sPainted.psWall->szEnd);
			szFileName.Kill();
			GetPaintedFileName(&szFileName, pcStore->GetDirectory(), "Facades", szName.Text());
		}
		szName.Kill();
		AddFile("File", pcStore, &szFileName);
		szName.Init();
		AppendCell(&szName, psSeen->sPainted.psWall->sPlace.x, psSeen->sPainted.psWall->sPlace.y);
		szName.Append(", ")->Append(FACADE_WIDTH)->Append(" by ")->Append(FACADE_HEIGHT);
		Add("Place on it", &szName);
	}
	else if ((psSeen != NULL) && (psSeen->sPainted.uiInside != FK_Air))
	{
		GetPaintedFileName(&szFileName, pcStore->GetDirectory(), "Insides", GetFineKind(psSeen->sPainted.uiInside)->szWords);
		AddFile("File", pcStore, &szFileName);
	}
	else if ((psSeen != NULL) && psSeen->sPainted.bGround)
	{
		if ((sLook.pasLaid != NULL) && (sLook.uiLaidKind == psSeen->uiKind))
		{
			uiSlab = pcStore->GetMade(uiPicture)->uiSlab - 1;
			GetPaintedFileName(&szFileName, pcStore->GetDirectory(), "Grounds", gasGroundSlabs[uiSlab / (2 * SLAB_PARTS)].szName);
			AddFile("File", pcStore, &szFileName);
			szName.Init();
			AppendCell(&szName, (int32)(uiSlab % SLAB_PARTS) % SLAB_CELLS, (int32)(uiSlab % SLAB_PARTS) / SLAB_CELLS);
			szName.Append(" of its game cells")->Append((uiSlab / SLAB_PARTS % 2 == 1) ? ", mirrored" : "");
			Add("Place on it", &szName);
		}
		else
		{
			GetPaintedFileName(&szFileName, pcStore->GetDirectory(), "Grounds", GetFineKind(psSeen->uiKind)->szWords);
			AddFile("File", pcStore, &szFileName);
		}
	}
	else
	{
		szFileName.Init("none: its colour's the kind's own, in FineKind.cpp");
		Add("File", &szFileName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which lot it's on, and the room there if it's in one.
//
//////////////////////////////////////////////////////////////////////////
void CDebugCard::AddBuilding(const SDebugAsked* psAsked, SInt32Vec2 sCell, int32 iStorey)
{
	CCity*		pcCity;
	SCityRoom*	psRoom;
	SCityLot*	psLot;
	CChars		szValue;
	uint16		uiLot;
	uint16		uiRoom;

	pcCity = psAsked->pcSimulation->GetBehaviour()->GetParts()->pcCity;
	uiLot = pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y);
	szValue.Init();
	if (uiLot == CITY_NONE)
	{
		szValue.Append("none, the street");
		Add("Lot", &szValue);
		return;
	}
	psLot = pcCity->GetRecords()->GetLot(uiLot);
	AppendNumbered(&szValue, gaszLotUseNames[psLot->uiUse], uiLot);
	szValue.Append(", ")->Append((int32)psLot->uiStoreys)->Append(" storeys, its front to the ")->Append(gaszSides[psLot->uiFront]);
	Add("Lot", &szValue);
	uiRoom = pcCity->GetRooms()->GetRoomAt(sCell.x, sCell.y, iStorey);
	if (uiRoom != CITY_NONE)
	{
		psRoom = pcCity->GetRooms()->GetRoom(uiRoom);
		szValue.Init();
		AppendNumbered(&szValue, gasRoomKinds[psRoom->uiKind].szName, uiRoom);
		Add("Room", &szValue);
	}
}

