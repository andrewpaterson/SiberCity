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
#include <string.h>
#include "BaseLib/Chars.h"
#include "SiberCityLib/CityTraffic.h"
#include "Commands.h"
#include "FigurePoses.h"
#include "GridOf.h"
#include "PaintingFiles.h"
#include "PersonView.h"
#include "PythonMath.h"
#include "Sheet.h"
#include "TextFiles.h"
#include "RiderSticks.h"


#define RIDER_FINER		4				//How much bigger than in the game they're drawn to look at.
#define RIDER_ACROSS	6				//Headings to a row: the ones that face us are on the first.
#define RIDER_FIRST		2				//The heading that's drawn first.
#define RIDER_TURN		30				//Degrees to a heading.
#define RIDER_AS_IS		3				//The heading that everybody's figure faces from in front.
#define RIDER_JOINTS	64				//As many as PixelLab takes.
#define RIDER_NAME		40
#define RIDER_ROOT		-1
#define RIDER_FAR_OFF	-1e9
#define MOUNTED_SIZE	160				//Of a picture each way, and where their feet are down it.
#define MOUNTED_FEET_Y	124
#define ON_FOOT_SIZE	96
#define ON_FOOT_FEET_Y	82

#define RIDER_BACKDROP	0xff544c4a
#define RIDER_RIGHT		0xffff6c3c		//Their own right.
#define RIDER_LEFT		0xff3050ff
#define RIDER_SPINE		0xffe8e8e8
#define RIDER_FACE		0xffb0d8f0
#define RIDER_NOSE		0xff00e0ff
#define RIDER_GROUND	0xff90c830
#define HORSE_RIGHT		0xffe8c890		//Paler than a rider's, whose legs are over its.
#define HORSE_LEFT		0xff90b0f0
#define HORSE_SPINE		0xffa09890
#define HORSE_BARREL	0xff706864

#define HORSE_HIGH			9.2			//Its withers, in fine cells.  The rest of it's in parts of that.
#define HORSE_GIRTH			.13			//Half how wide and how deep its barrel is.
#define HORSE_BARREL_LOW	.17			//How far under its back the middle of its barrel is.
#define SEAT_HIGH			9.5
#define SEAT_ALONE			.3			//Where somebody sits along its back.
#define SEAT_FRONT			.9
#define SEAT_BEHIND			-1.3

#define MOUNT_STEPS		10				//From beside the horse to riding it.  Dismounting's the same, the last first.
#define MOUNT_FINER		3
#define MOUNT_TOE		1.1
#define MOUNT_REACH		.99				//How straight an arm or a leg can be.

#define GAIT_STEPS		8				//Of a horse's walk or gallop.
#define GAIT_SLIP		.12				//The furthest a hoof that's on the ground may slide from one to the next, in fine cells.
#define GAIT_FINER		2
#define STILL_STEPS		6				//The most that there are of something they do standing still.
#define STILL_TENS		10				//In their rig the first of those is 10 and on, the second 20, and 0 is them standing.
#define STILL_SHOWN		2				//Of the four ways, on the sheets.
#define STANDING_STEP	8				//In the rigs of those who move, as they stand in their own: a run starts from that picture.

#define STOOP_STEPS		FIGURE_STEPS	//A walk's, and in step with one: the first is the walk's own, and after the last comes the walk's first.
#define STOOP_IN_DOOR	6				//The step that the middle of them is in the doorway at.
#define STOOP_LEAN		40.0			//Degrees forward, as low as they go,
#define STOOP_BOW		55.0			//and their head.
#define STOOP_DROP		.3				//How far their hips come down, in fine cells.
#define STOOP_ROOM		.25				//The least there has to be between their head and the top of the frame.
#define STOOP_BETWEEN	8				//How many places between two steps that's looked at in.
#define STOOP_CELL		128				//Of the sheet, with room for the frame.
#define STOOP_CELL_X	16
#define STOOP_CELL_Y	22
#define DOOR_HIGH		9.0				//A building's doors and a lift's, in fine cells: see BuildingPatterns.cpp.
#define DOOR_WIDE		4.0
#define DOOR_THICK		1.0
#define DOOR_FRAME		0xff50a8c8


//Their own side.  Which of them is PixelLab's near one depends on the way that they face.
enum ERigSide
{
	RS_Middle,
	RS_Right,
	RS_Left,
};


struct SRigJoint
{
	const char*	szName;
	int32		iParent;			//In the same table, or RIDER_ROOT.
	const char*	szEstimate;			//PixelLab's own joint that's most like it, or NULL.
	ERigSide	eSide;
	ARGB32		sColour;
	float64		fThick;				//Of the stick from its parent, in pixels of the game.
};


enum EHorseJoint
{
	HJ_Withers,
	HJ_Croup,
	HJ_Neck,
	HJ_Poll,
	HJ_Muzzle,
	HJ_TailBase,
	HJ_TailMiddle,
	HJ_TailTip,
	HJ_Elbow,						//These eight are its right's, and its left's come after.
	HJ_ForeKnee,
	HJ_ForeFetlock,
	HJ_ForeHoof,
	HJ_Stifle,
	HJ_Hock,
	HJ_HindFetlock,
	HJ_HindHoof,

	HJ_Given,
	HJ_Side = HJ_Given - HJ_Elbow,
	HJ_Max = HJ_Given + HJ_Side,
};


enum ERiderJoint
{
	RJ_Pelvis,
	RJ_Neck,
	RJ_Nose,
	RJ_Shoulder,					//These eight are their right's, and their left's come after.
	RJ_Elbow,
	RJ_Hand,
	RJ_Hip,
	RJ_Knee,
	RJ_Ankle,
	RJ_Toe,
	RJ_Ear,

	RJ_Given,
	RJ_Side = RJ_Given - RJ_Shoulder,
	RJ_Max = RJ_Given + RJ_Side,
};


enum EHorseLeg
{
	HL_RightFore,
	HL_RightHind,
	HL_LeftFore,
	HL_LeftHind,

	HL_Max,
};


//What they do with their hands.
enum ERiderHold
{
	RH_Down,						//On foot.
	RH_OneRein,						//The reins in their left, and their right on their thigh.
	RH_BothReins,
	RH_Waist,						//Of whoever's in front.
};


//Somebody getting on, always from the side that's nearest us.  Here that's y > 0, and the leg and arm on that side are their near ones.
struct SMountStep
{
	SFloat64Vec3	sPelvis;
	float64			fTurned;		//Degrees towards the horse from the way that it faces.
	float64			fLean;
	SFloat64Vec3	sNearAnkle;		//The one that's put in the stirrup.
	SFloat64Vec3	sFarAnkle;		//The one that's swung over.
	SFloat64Vec3	sFarToe;		//From its ankle, if it's off the ground.
	SFloat64Vec3	sFarHand;		//The near one's on its mane.
	float64			fRiding;		//How much of the way their hands are to where they ride with them.
};


struct SMounting
{
	const char*			szName;
	const char*			szWho;
	const SFigureBuild*	psBuild;
	ERiderHold			eHold;
};


//One stride of a horse.  Times are in parts of it, and lengths in parts of how high the horse is.
struct SHorseGait
{
	float64		afDown[HL_Max];	//When each comes down.
	float64		fDuty;			//How long it's on the ground.
	float64		fReach;			//How far before and behind where it stands a hoof goes.
	float64		fSwing;			//How much of that its elbow or its stifle goes with it.
	float64		fLift;
	float64		fFold;			//Degrees back, of a hoof that's in the air.
	float64		fLower;			//How much lower its back is than when it's standing.
	float64		fBob;			//How far that goes up and down,
	int32		iBobs;			//how often,
	float64		fHighest;		//and when.
	float64		fPitch;			//Degrees that its front goes up and down.
	float64		fNeck;			//Degrees forward, and how far it nods.
	float64		fNod;
	float64		fTail;			//Degrees up behind it.
	float64		fTailWave;
	float64		fTailSway;
	float64		fSeatRise;		//How far its rider's out of the saddle, in fine cells,
	float64		fSeatLean;		//and degrees forward.
};


//Of a horse that's standing.  Lengths are in parts of how high it is.
struct SHorseStill
{
	float64		fNeck;			//Degrees forward,
	float64		fNeckTurn;		//and round towards us.
	float64		fHead;			//Degrees down, as well as its neck.
	float64		fTailSway;
	float64		fRest;			//How much of the way up on its tip the hind hoof that's nearest is.
	float64		fPaw;			//How far forward and up the fore one is.
	float64		fPawUp;
};


//Of whoever's on it, or on foot.
struct SRiderStill
{
	float64			fLean;		//Degrees forward.
	float64			fTrunkTurn;	//Towards us,
	float64			fLook;		//and their head more than that.
	float64			fChin;		//Degrees down.
	SFloat64Vec3	sRight;		//Where their right hand goes, and how much of the way there.
	float64			fRight;
	SFloat64Vec3	sLeft;
	float64			fLeft;
};


enum EStillFor
{
	SF_Horse = 1,
	SF_Mounted = 2,
	SF_LordOnFoot = 4,
	SF_LadyOnFoot = 8,
	SF_OnFoot = SF_LordOnFoot | SF_LadyOnFoot,
};


struct SStill
{
	const char*	szName;
	int32		iFor;
	int32		iSteps;
	SHorseStill	asHorse[STILL_STEPS];
	SRiderStill	asRider[STILL_STEPS];
};


struct SStanding
{
	const char*			szName;
	const char*			szWho;
	const SFigureBuild*	psBuild;	//NULL for the horse alone.
	ERiderHold			eHold;
	EStillFor			eFor;
};


struct SRiding
{
	const char*			szName;
	const char*			szWho;
	const SFigureBuild*	psBuild;
	ERiderHold			eHold;
	const SHorseGait*	psGait;			//NULL for walking on their own feet.
};


struct SStooping
{
	const char*			szName;
	const char*			szWho;
	const SFigureBuild*	psBuild;
};


struct SPlacedJoint
{
	char			szName[RIDER_NAME];
	SRigJoint		sJoint;
	SFloat64Vec3	sAt;			//In fine cells, and then on the picture, with how near it is.
};


struct SRiderHead
{
	int32			iJoints;		//Where the first of their joints is.
	SFloat64Vec3	sAt;
	float64			fRadius;
};


//Everybody on one picture, and where each joint is.
struct SRiderRig
{
	SPlacedJoint	asJoints[RIDER_JOINTS];
	SRiderHead		asHeads[FIGURE_SIDES];
	int32			iJoints;
	int32			iHeads;
	int32			iSize;			//Of its picture, each way.
	int32			iFeetY;
	bool			bHorse;
	bool			bRightNear;
	bool			bMounting;
	SFloat64Vec3	asBarrel[2];	//The middle of it, before and behind.
	float64			fSeatUp;		//Where the horse has taken whoever's on it.
	float64			fSeatRise;
	float64			fSeatLean;

	void			Init(bool bMounted);

	void			AddHorse(const SHorseGait* psGait = NULL, int32 iStep = 0);
	void			AddStillHorse(const SHorseStill* psStill, bool bRight);		//bRight if that's the side that's nearest us.
	void			AddRider(const char* szWho, const SFigureBuild* psBuild, ERiderHold eHold, float64 xSeat, const SRiderStill* psStill = NULL, bool bRight = true);		//On the horse if there's one already.
	void			AddMounting(const SMounting* psMounting, int32 iStep, bool bFromRight);
	void			AddWalking(const char* szWho, const SFigureBuild* psBuild, int32 iStep, float64 fStoop);		//fStoop is how much of the way down they are.
	void			Turn(int32 iHeading);		//Puts every joint on a pixel of its own.
	SFloat64Vec3	GetTurned(const SFloat64Vec3& sAt, int32 iHeading) const;

protected:
	void			AddHorseAt(SFloat64Vec3* asAt);
	int32			Add(const char* szWho, const SRigJoint* asFrom, const SFloat64Vec3* asAt, int32 iCount, int32 iParent);
	void			AddPerson(const char* szWho, const SFigureBuild* psBuild, const SFloat64Vec3* asAt, const SFloat64Vec3& sHead);
};


struct SRiders
{
	const char*	szName;
	void		(*fMake)(SRiderRig* psDest);
};


//A picture that whatever's nearest is on top of.
class CStickPage
{
protected:
	CSheet				mcSheet;
	CGridOf<float64>	mcNearest;
	int32				miFiner;

public:
	void	Init(int32 iWide, int32 iHigh, int32 iFiner);		//In pixels of the game.
	void	Kill(void);

	void	DrawRig(int32 x, int32 y, const SRiderRig* psRig, int32 iHeading);		//It's turned already.
	void	DrawDoor(int32 x, int32 y, const SRiderRig* psRig, int32 iHeading, float64 fAhead);
	bool	Save(const char* szName);

protected:
	void	DrawBall(const SInt32Vec2& sCorner, const SFloat64Vec3& sAt, float64 fThick, ARGB32 sColour);
	void	DrawStick(const SInt32Vec2& sCorner, const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, float64 fThick, ARGB32 sColour);
	void	DrawArrow(const SInt32Vec2& sCorner, const SRiderRig* psRig, int32 iHeading);
};


//1.3 times as tall as a grown man and a grown woman, with a smaller head for it and longer legs.
static const SFigureBuild	gsElfLord = {"Lord", 2.45, 2.347, .45, .46, 1.34, 2.85, .42, 1.68, 1.56, .76, false};
static const SFigureBuild	gsElfLady = {"Lady", 2.40, 2.301, .43, .50, 1.12, 2.68, .42, 1.56, 1.42, .73, true};


static const SRigJoint	gasHorse[HJ_Max] =
{
	{"withers", RIDER_ROOT, "NECK", RS_Middle, HORSE_SPINE, 0},
	{"croup", HJ_Withers, NULL, RS_Middle, HORSE_SPINE, 3},
	{"neck", HJ_Withers, NULL, RS_Middle, HORSE_SPINE, 6},
	{"poll", HJ_Neck, NULL, RS_Middle, HORSE_SPINE, 5},
	{"muzzle", HJ_Poll, "NOSE", RS_Middle, RIDER_FACE, 4},
	{"tail_base", HJ_Croup, NULL, RS_Middle, HORSE_SPINE, 3},
	{"tail_middle", HJ_TailBase, NULL, RS_Middle, RIDER_SPINE, 2},
	{"tail_tip", HJ_TailMiddle, NULL, RS_Middle, RIDER_SPINE, 2},
	{"right_fore_elbow", HJ_Withers, "RIGHT SHOULDER", RS_Right, HORSE_RIGHT, 3},
	{"right_fore_knee", HJ_Elbow, "RIGHT ELBOW", RS_Right, HORSE_RIGHT, 2.5},
	{"right_fore_fetlock", HJ_ForeKnee, NULL, RS_Right, HORSE_RIGHT, 2},
	{"right_fore_hoof", HJ_ForeFetlock, "RIGHT ARM", RS_Right, HORSE_RIGHT, 3},
	{"right_hind_stifle", HJ_Croup, "RIGHT HIP", RS_Right, HORSE_RIGHT, 3},
	{"right_hind_hock", HJ_Stifle, "RIGHT KNEE", RS_Right, HORSE_RIGHT, 2.5},
	{"right_hind_fetlock", HJ_Hock, NULL, RS_Right, HORSE_RIGHT, 2},
	{"right_hind_hoof", HJ_HindFetlock, "RIGHT LEG", RS_Right, HORSE_RIGHT, 3},
	{"left_fore_elbow", HJ_Withers, "LEFT SHOULDER", RS_Left, HORSE_LEFT, 3},
	{"left_fore_knee", HJ_Elbow + HJ_Side, "LEFT ELBOW", RS_Left, HORSE_LEFT, 2.5},
	{"left_fore_fetlock", HJ_ForeKnee + HJ_Side, NULL, RS_Left, HORSE_LEFT, 2},
	{"left_fore_hoof", HJ_ForeFetlock + HJ_Side, "LEFT ARM", RS_Left, HORSE_LEFT, 3},
	{"left_hind_stifle", HJ_Croup, "LEFT HIP", RS_Left, HORSE_LEFT, 3},
	{"left_hind_hock", HJ_Stifle + HJ_Side, "LEFT KNEE", RS_Left, HORSE_LEFT, 2.5},
	{"left_hind_fetlock", HJ_Hock + HJ_Side, NULL, RS_Left, HORSE_LEFT, 2},
	{"left_hind_hoof", HJ_HindFetlock + HJ_Side, "LEFT LEG", RS_Left, HORSE_LEFT, 3},
};


//Down its middle and then its right legs, in parts of how high it is.
static const SFloat64Vec3	gasHorseAt[HJ_Given] =
{
	{.27, 0, 1.00},
	{-.33, 0, .99},
	{.43, 0, 1.26},
	{.53, 0, 1.51},
	{.78, 0, 1.25},
	{-.47, 0, .92},
	{-.62, 0, .62},
	{-.62, 0, .20},
	{.27, .10, .57},
	{.30, .10, .32},
	{.29, .09, .11},
	{.32, .09, .02},
	{-.28, .11, .57},
	{-.47, .10, .34},
	{-.43, .10, .11},
	{-.40, .10, .02},
};


static const SRigJoint	gasRider[RJ_Max] =
{
	{"pelvis", RIDER_ROOT, NULL, RS_Middle, RIDER_SPINE, 0},
	{"neck", RJ_Pelvis, "NECK", RS_Middle, RIDER_SPINE, 3},
	{"nose", RJ_Neck, "NOSE", RS_Middle, RIDER_NOSE, 0},
	{"right_shoulder", RJ_Neck, "RIGHT SHOULDER", RS_Right, RIDER_SPINE, 2},
	{"right_elbow", RJ_Shoulder, "RIGHT ELBOW", RS_Right, RIDER_RIGHT, 2},
	{"right_hand", RJ_Elbow, "RIGHT ARM", RS_Right, RIDER_RIGHT, 2},
	{"right_hip", RJ_Pelvis, "RIGHT HIP", RS_Right, RIDER_SPINE, 2},
	{"right_knee", RJ_Hip, "RIGHT KNEE", RS_Right, RIDER_RIGHT, 2.5},
	{"right_ankle", RJ_Knee, "RIGHT LEG", RS_Right, RIDER_RIGHT, 2.5},
	{"right_toe", RJ_Ankle, NULL, RS_Right, RIDER_RIGHT, 2.5},
	{"right_ear", RJ_Neck, "RIGHT EAR", RS_Right, RIDER_RIGHT, 0},
	{"left_shoulder", RJ_Neck, "LEFT SHOULDER", RS_Left, RIDER_SPINE, 2},
	{"left_elbow", RJ_Shoulder + RJ_Side, "LEFT ELBOW", RS_Left, RIDER_LEFT, 2},
	{"left_hand", RJ_Elbow + RJ_Side, "LEFT ARM", RS_Left, RIDER_LEFT, 2},
	{"left_hip", RJ_Pelvis, "LEFT HIP", RS_Left, RIDER_SPINE, 2},
	{"left_knee", RJ_Hip + RJ_Side, "LEFT KNEE", RS_Left, RIDER_LEFT, 2.5},
	{"left_ankle", RJ_Knee + RJ_Side, "LEFT LEG", RS_Left, RIDER_LEFT, 2.5},
	{"left_toe", RJ_Ankle + RJ_Side, NULL, RS_Left, RIDER_LEFT, 2.5},
	{"left_ear", RJ_Neck, "LEFT EAR", RS_Left, RIDER_LEFT, 0},
};


//Standing, holding on, a foot in the stirrup, pushing off, standing in the stirrup, their leg going back, up over its
//croup, across and down.  Then they're riding.
static const SMountStep	gasMountSteps[MOUNT_STEPS - 1] =
{
	{{.2, 2.6, 5.2}, 25, 0, {.39, 3.02, .45}, {.01, 2.18, .45}, {0, 0, 0}, {0, 0, 0}, 0},
	{{.2, 2.5, 5.2}, 60, 4, {.6, 2.73, .45}, {-.2, 2.27, .45}, {0, 0, 0}, {-.9, .5, 9.5}, 0},
	{{.1, 2.45, 5.15}, 55, 0, {.7, 1.65, 4.5}, {-.3, 2.3, .45}, {0, 0, 0}, {-.9, .5, 9.5}, 0},
	{{.15, 2.2, 6.9}, 50, 12, {.6, 1.65, 4.6}, {-.5, 2.6, 2.7}, {.3, 0, -.9}, {-.9, .5, 9.5}, 0},
	{{.15, 1.85, 8.9}, 35, 16, {.4, 1.7, 4.7}, {-.3, 2.2, 4.4}, {.5, 0, -.8}, {-.9, .5, 9.5}, 0},
	{{.15, 1.6, 9.4}, 25, 26, {.38, 1.7, 4.85}, {-3, 1.9, 6.7}, {-.5, 0, -.9}, {-.9, .5, 9.5}, 0},
	{{.15, 1.2, 9.7}, 12, 32, {.38, 1.7, 5}, {-4.2, .4, 10.1}, {-1, 0, -.3}, {1.3, -.1, 9.9}, 0},
	{{.2, .65, 9.9}, 0, 22, {.4, 1.7, 5.2}, {-3.3, -2.6, 9}, {-.7, -.3, -.7}, {1.3, -.1, 9.9}, 0},
	{{.3, .15, 9.7}, 0, 8, {.55, 1.7, 5.4}, {-.5, -1.9, 6.8}, {.6, -.2, -.7}, {1.3, -.1, 9.9}, .5},
};


//Four beats, each hind hoof before the fore one on its own side, and two or three of them always on the ground.
static const SHorseGait	gsHorseWalk = {{.75, .5, .25, 0}, .625, .25, .42, .10, 50, .03, .008, 2, .1, 1, 4, 3, 6, 4, .03, 0, 1};
//Both hind hooves, then both fore ones, and then none.
static const SHorseGait	gsHorseGallop = {{.52, .14, .38, 0}, .25, .27, .45, .24, 85, .035, .03, 1, .88, 5, 17, 3, 50, 8, .02, .35, 20};


//How much of the way down they are at each step.  Their head goes through well before the rest of them.
static const float64	gafStoops[STOOP_STEPS] = {0, .4, .8, 1, 1, 1, .7, .3};


//The four ways that the city's four sides are, the ones that face us first.
static const int32	gaiMountHeadings[] = {3, 6, 9, 0};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::Init(bool bMounted)
{
	iJoints = 0;
	iHeads = 0;
	iSize = bMounted ? MOUNTED_SIZE : ON_FOOT_SIZE;
	iFeetY = bMounted ? MOUNTED_FEET_Y : ON_FOOT_FEET_Y;
	bHorse = false;
	bRightNear = false;
	bMounting = false;
	fSeatUp = 0;
	fSeatRise = 0;
	fSeatLean = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns where its first joint is.  That one hangs from iParent, which is RIDER_ROOT if nobody's under them.
//
//////////////////////////////////////////////////////////////////////////
int32 SRiderRig::Add(const char* szWho, const SRigJoint* asFrom, const SFloat64Vec3* asAt, int32 iCount, int32 iParent)
{
	SPlacedJoint*	psJoint;
	int32			iFirst;
	int32			i;

	iFirst = iJoints;
	for (i = 0; i < iCount; i++)
	{
		psJoint = &asJoints[iJoints];
		iJoints++;
		psJoint->sJoint = asFrom[i];
		psJoint->sJoint.iParent = (asFrom[i].iParent == RIDER_ROOT) ? iParent : iFirst + asFrom[i].iParent;
		psJoint->sAt = asAt[i];
		snprintf(psJoint->szName, RIDER_NAME, "%s_%s", szWho, asFrom[i].szName);
	}
	return iFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// As far that way as its bones go.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetReached(const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, float64 fBones)
{
	SFloat64Vec3	sWay;
	float64			fLength;

	sWay = Less(sTo, sFrom);
	fLength = Length(sWay);
	return (fLength > fBones * MOUNT_REACH) ? Sum(sFrom, Scale(sWay, fBones * MOUNT_REACH / fLength)) : sTo;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 BowDown(const SFloat64Vec3& v, float64 fDegrees)
{
	float64	a;

	a = PyRadians(fDegrees);
	return Vec(v.x * cos(a) + v.z * sin(a), v.y, v.z * cos(a) - v.x * sin(a));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 BowRound(const SFloat64Vec3& v, const SFloat64Vec3& sRound, float64 fDegrees)
{
	return Sum(sRound, BowDown(Less(v, sRound), fDegrees));
}


//////////////////////////////////////////////////////////////////////////
//
// Everything from its knee or its hock down, from where its fetlock is to be and how many degrees back its hoof's folded.
// asAt is its elbow or its stifle and the three joints below that.
//
//////////////////////////////////////////////////////////////////////////
static void PlaceHorseLeg(SFloat64Vec3* asAt, bool bFore, const SFloat64Vec3& sTo, float64 fFold)
{
	const SFloat64Vec3*	asStill;
	SFloat64Vec3		sFetlock;
	float64				fUpper;
	float64				fLower;

	asStill = &gasHorseAt[bFore ? HJ_Elbow : HJ_Stifle];
	fUpper = Length(Less(asStill[1], asStill[0]));
	fLower = Length(Less(asStill[2], asStill[1]));
	sFetlock = Vec(sTo.x, asAt[2].y, sTo.z);
	asAt[2] = GetReached(asAt[0], sFetlock, fUpper + fLower);
	asAt[1] = BendBones(asAt[0], asAt[2], fUpper, fLower, Vec(bFore ? 1 : -1, 0, 0));
	asAt[3] = Sum(asAt[2], BowDown(Less(asStill[3], asStill[2]), fFold));
	asAt[3].y = asAt[2].y;
}


//////////////////////////////////////////////////////////////////////////
//
// How far through its own stride a leg is, from when it came down.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetLegPhase(const SHorseGait* psGait, EHorseLeg eLeg, int32 iStep)
{
	float64	t;

	t = (float64)iStep / GAIT_STEPS - psGait->afDown[eLeg];
	return t - floor(t);
}


//////////////////////////////////////////////////////////////////////////
//
// The hoof goes straight back while it's on the ground, and then is lifted, folded and brought forward.
//
//////////////////////////////////////////////////////////////////////////
static void PoseHorseLeg(SFloat64Vec3* asAt, const SHorseGait* psGait, EHorseLeg eLeg, int32 iStep)
{
	SFloat64Vec3	sFetlock;
	float64			fPhase;
	float64			fForward;
	float64			fFold;
	float64			t;
	bool			bFore;

	bFore = (eLeg == HL_RightFore) || (eLeg == HL_LeftFore);
	fPhase = GetLegPhase(psGait, eLeg, iStep);
	sFetlock = gasHorseAt[bFore ? HJ_ForeFetlock : HJ_HindFetlock];
	fFold = 0;
	if (fPhase < psGait->fDuty)
	{
		fForward = psGait->fReach * (1 - 2 * fPhase / psGait->fDuty);
	}
	else
	{
		t = (fPhase - psGait->fDuty) / (1 - psGait->fDuty);
		fForward = psGait->fReach * (2 * t * t * (3 - 2 * t) - 1);
		sFetlock.z += psGait->fLift * sin(FIGURE_PI * pow(t, .8));
		fFold = psGait->fFold * sin(FIGURE_PI * pow(t, .7));
	}
	sFetlock.x += fForward;
	asAt[0].x += fForward * psGait->fSwing;
	PlaceHorseLeg(asAt, bFore, sFetlock, fFold);
}


//////////////////////////////////////////////////////////////////////////
//
// Standing as it always does, in parts of how high it is.
//
//////////////////////////////////////////////////////////////////////////
static void StandHorse(SFloat64Vec3* asAt)
{
	int32	i;

	for (i = 0; i < HJ_Given; i++)
	{
		asAt[i] = gasHorseAt[i];
		if (i >= HJ_Elbow)
		{
			asAt[i + HJ_Side] = Vec(asAt[i].x, -asAt[i].y, asAt[i].z);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn as its barrel is where it was put, or else where it is when the horse is standing.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddHorseAt(SFloat64Vec3* asAt)
{
	int32	i;

	for (i = 0; i < HJ_Max; i++)
	{
		asAt[i] = Scale(asAt[i], HORSE_HIGH);
	}
	for (SFloat64Vec3& s : asBarrel)
	{
		s = Scale(s, HORSE_HIGH);
	}
	Add("horse", gasHorse, asAt, HJ_Max, RIDER_ROOT);
	bHorse = true;
}


//////////////////////////////////////////////////////////////////////////
//
// It looks towards us, and uses the legs that are nearest.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddStillHorse(const SHorseStill* psStill, bool bRight)
{
	SFloat64Vec3	asAt[HJ_Max];
	SFloat64Vec3	sNeck;
	SFloat64Vec3	sPoll;
	SFloat64Vec3	sMuzzle;
	SFloat64Vec3	sFetlock;
	float64			fTurn;
	int32			iNear;

	StandHorse(asAt);
	iNear = bRight ? 0 : (int32)HJ_Side;
	fTurn = bRight ? psStill->fNeckTurn : -psStill->fNeckTurn;
	sNeck = BowDown(Less(asAt[HJ_Neck], asAt[HJ_Withers]), psStill->fNeck);
	sPoll = BowDown(Less(asAt[HJ_Poll], asAt[HJ_Neck]), psStill->fNeck);
	sMuzzle = BowDown(Less(asAt[HJ_Muzzle], asAt[HJ_Poll]), psStill->fHead);
	asAt[HJ_Neck] = Sum(asAt[HJ_Withers], TurnRound(sNeck, fTurn * .5));
	asAt[HJ_Poll] = Sum(asAt[HJ_Neck], TurnRound(sPoll, fTurn));
	asAt[HJ_Muzzle] = Sum(asAt[HJ_Poll], TurnRound(sMuzzle, fTurn * 1.3));
	asAt[HJ_TailMiddle].y += psStill->fTailSway;
	asAt[HJ_TailTip].y += psStill->fTailSway * 2;
	if (psStill->fRest > 0)
	{
		asAt[HJ_Croup].z -= .012 * psStill->fRest;
		asAt[HJ_Stifle + iNear] = Sum(asAt[HJ_Stifle + iNear], Vec(.03 * psStill->fRest, 0, -.02 * psStill->fRest));
		sFetlock = Sum(gasHorseAt[HJ_HindFetlock], Vec(.09 * psStill->fRest, 0, .015 * psStill->fRest));
		PlaceHorseLeg(&asAt[HJ_Stifle + iNear], false, sFetlock, 42 * psStill->fRest);
	}
	if ((psStill->fPaw != 0) || (psStill->fPawUp != 0))
	{
		sFetlock = Sum(gasHorseAt[HJ_ForeFetlock], Vec(psStill->fPaw, 0, psStill->fPawUp));
		asAt[HJ_Elbow + iNear].x += psStill->fPaw * .3;
		PlaceHorseLeg(&asAt[HJ_Elbow + iNear], true, sFetlock, 300 * psStill->fPawUp);
	}
	asBarrel[0] = Sum(asAt[HJ_Withers], Vec(0, 0, -HORSE_BARREL_LOW));
	asBarrel[1] = Sum(asAt[HJ_Croup], Vec(0, 0, -HORSE_BARREL_LOW));
	AddHorseAt(asAt);
}


//////////////////////////////////////////////////////////////////////////
//
// Standing, or at a step of a gait.  Whoever's on it goes up and down as their seat does.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddHorse(const SHorseGait* psGait, int32 iStep)
{
	SFloat64Vec3	asAt[HJ_Max];
	SFloat64Vec3	sSeat;
	float64			fTime;
	float64			fPitch;
	float64			fUp;
	float64			fNod;
	int32			i;

	StandHorse(asAt);
	asBarrel[0] = Sum(asAt[HJ_Withers], Vec(0, 0, -HORSE_BARREL_LOW));
	asBarrel[1] = Sum(asAt[HJ_Croup], Vec(0, 0, -HORSE_BARREL_LOW));
	if (psGait != NULL)
	{
		fTime = 2 * FIGURE_PI * iStep / GAIT_STEPS;
		fPitch = -psGait->fPitch * cos(fTime - 2 * FIGURE_PI * .1);
		fUp = psGait->fBob * cos(psGait->iBobs * fTime - 2 * FIGURE_PI * psGait->fHighest) - psGait->fLower;
		fNod = psGait->fNeck + psGait->fNod * sin(psGait->iBobs * fTime);
		asAt[HJ_Neck] = BowRound(asAt[HJ_Neck], gasHorseAt[HJ_Withers], fNod);
		asAt[HJ_Poll] = BowRound(asAt[HJ_Poll], gasHorseAt[HJ_Withers], fNod);
		asAt[HJ_Muzzle] = Sum(asAt[HJ_Poll], BowDown(Less(gasHorseAt[HJ_Muzzle], gasHorseAt[HJ_Poll]), fNod - 2 * psGait->fNeck));
		asAt[HJ_TailMiddle] = BowRound(asAt[HJ_TailMiddle], gasHorseAt[HJ_TailBase], psGait->fTail + psGait->fTailWave * sin(fTime));
		asAt[HJ_TailTip] = BowRound(asAt[HJ_TailTip], gasHorseAt[HJ_TailBase], psGait->fTail + psGait->fTailWave * sin(fTime - 1));
		asAt[HJ_TailMiddle].y += psGait->fTailSway * sin(fTime);
		asAt[HJ_TailTip].y += psGait->fTailSway * 2 * sin(fTime - .8);

		sSeat = Vec(SEAT_ALONE / HORSE_HIGH, 0, 1);
		fSeatUp = (BowDown(sSeat, fPitch).z + fUp - sSeat.z) * HORSE_HIGH;
		fSeatRise = psGait->fSeatRise;
		fSeatLean = psGait->fSeatLean;
		for (i = 0; i < HJ_Max; i++)
		{
			if ((i < HJ_Elbow) || (((i - HJ_Elbow) % HJ_Side) % (HJ_Stifle - HJ_Elbow) == 0))
			{
				asAt[i] = Sum(BowRound(asAt[i], Vec(0, 0, 1), fPitch), Vec(0, 0, fUp));
			}
		}
		for (SFloat64Vec3& s : asBarrel)
		{
			s = Sum(BowRound(s, Vec(0, 0, 1), fPitch), Vec(0, 0, fUp));
		}
		PoseHorseLeg(&asAt[HJ_Elbow], psGait, HL_RightFore, iStep);
		PoseHorseLeg(&asAt[HJ_Stifle], psGait, HL_RightHind, iStep);
		PoseHorseLeg(&asAt[HJ_Elbow + HJ_Side], psGait, HL_LeftFore, iStep);
		PoseHorseLeg(&asAt[HJ_Stifle + HJ_Side], psGait, HL_LeftHind, iStep);
	}
	AddHorseAt(asAt);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetHandOnHorse(ERiderHold eHold, float64 xSeat, int32 y)
{
	if (eHold == RH_Waist)
	{
		return Vec(SEAT_FRONT + .2, y * .85, SEAT_HIGH + 1.2);
	}
	if (eHold == RH_BothReins)
	{
		return Vec(xSeat + 1.9, y * .3, SEAT_HIGH + 1);
	}
	if (y > 0)
	{
		return Vec(xSeat + 1.25, 1.15, SEAT_HIGH + .05);
	}
	return Vec(xSeat + 1.9, -.1, SEAT_HIGH + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Round their hips, as far as whatever's over them goes.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 TurnTrunk(const SFloat64Vec3& v, const SFloat64Vec3& sHips, float64 fTurn)
{
	return (fTurn == 0) ? v : Sum(sHips, TurnRound(Less(v, sHips), fTurn));
}


//////////////////////////////////////////////////////////////////////////
//
// Their ears are long, up and back.  Whatever they do standing still is from the waist up.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddRider(const char* szWho, const SFigureBuild* psBuild, ERiderHold eHold, float64 xSeat, const SRiderStill* psStill, bool bRight)
{
	static const SRiderStill	sNothing = {};
	SFloat64Vec3	sHead;
	SFloat64Vec3	sTo;
	float64			fTrunk;
	float64			fLook;
	float64			fHand;
	SFigureLegs		sLegs;
	SFigureArms		sArms;
	SFloat64Vec3	asAt[RJ_Max];
	SFloat64Vec3*	asSide;
	int32			iSide;
	int32			y;

	PoseLegs(&sLegs, psBuild, LP_Standing, 0);
	if (bHorse)
	{
		sLegs.sHips = Vec(xSeat, 0, SEAT_HIGH + fSeatUp + fSeatRise);
		sLegs.fLean += fSeatLean;
	}
	if (psStill == NULL)
	{
		psStill = &sNothing;
	}
	sLegs.fLean += psStill->fLean;
	fTrunk = bRight ? psStill->fTrunkTurn : -psStill->fTrunkTurn;
	fLook = fTrunk + (bRight ? psStill->fLook : -psStill->fLook);
	PoseArms(&sArms, psBuild, AP_Down, 0, sLegs.fLean, sLegs.sHips);
	sHead = TurnTrunk(sArms.sHead, sArms.sHips, fTrunk);
	asAt[RJ_Pelvis] = sArms.sHips;
	asAt[RJ_Neck] = TurnTrunk(sArms.GetTrunk(1), sArms.sHips, fTrunk);
	asAt[RJ_Nose] = Sum(sHead, TurnRound(BowDown(Vec(psBuild->fHead, 0, -psBuild->fHead * .1), psStill->fChin), fLook));
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		asSide = (gauiSideBones[iSide] == RIGHT_BONE) ? asAt : &asAt[RJ_Side];
		y = gaiSides[iSide];
		sTo = (y > 0) ? psStill->sRight : psStill->sLeft;
		fHand = (y > 0) ? psStill->fRight : psStill->fLeft;
		asSide[RJ_Shoulder] = TurnTrunk(sArms.asSides[iSide].sShoulder, sArms.sHips, fTrunk);
		asSide[RJ_Ear] = Sum(sHead, TurnRound(BowDown(Vec(-psBuild->fHead * .5, psBuild->fHead * 1.7 * y, psBuild->fHead * .55), psStill->fChin), fLook));
		if (bHorse)
		{
			asSide[RJ_Hand] = Sum(GetHandOnHorse(eHold, xSeat, y), Vec(0, 0, fSeatUp));
			if ((fHand > 0) || (fTrunk != 0) || (psStill->fLean != 0))
			{
				asSide[RJ_Hand] = GetReached(asSide[RJ_Shoulder], Mix(asSide[RJ_Hand], sTo, fHand), psBuild->fUpper + psBuild->fFore);
			}
			asSide[RJ_Elbow] = BendBones(asSide[RJ_Shoulder], asSide[RJ_Hand], psBuild->fUpper, psBuild->fFore, Vec(-.5, y * .7, -1));
			asSide[RJ_Hip] = Sum(sLegs.sHips, Vec(0, y * psBuild->fHips, 0));
			asSide[RJ_Ankle] = Vec(xSeat + .25, y * 1.7, SEAT_HIGH + fSeatUp - (psBuild->fThigh + psBuild->fShin) * .84);
			asSide[RJ_Knee] = BendBones(asSide[RJ_Hip], asSide[RJ_Ankle], psBuild->fThigh, psBuild->fShin, Vec(1, y * .7, 0));
			asSide[RJ_Toe] = Sum(asSide[RJ_Ankle], Vec(1.1, y * .25, -.1));
		}
		else
		{
			asSide[RJ_Hand] = TurnTrunk(sArms.asSides[iSide].sHand, sArms.sHips, fTrunk);
			asSide[RJ_Elbow] = TurnTrunk(sArms.asSides[iSide].sElbow, sArms.sHips, fTrunk);
			if (fHand > 0)
			{
				asSide[RJ_Hand] = GetReached(asSide[RJ_Shoulder], Mix(asSide[RJ_Hand], sTo, fHand), psBuild->fUpper + psBuild->fFore);
				asSide[RJ_Elbow] = BendBones(asSide[RJ_Shoulder], asSide[RJ_Hand], psBuild->fUpper, psBuild->fFore, Vec(-.5, y * .9, -.8));
			}
			asSide[RJ_Hip] = sLegs.asSides[iSide].sHip;
			asSide[RJ_Ankle] = sLegs.asSides[iSide].sAnkle;
			asSide[RJ_Knee] = sLegs.asSides[iSide].sKnee;
			asSide[RJ_Toe] = sLegs.asSides[iSide].sToe;
		}
	}
	AddPerson(szWho, psBuild, asAt, sHead);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddPerson(const char* szWho, const SFigureBuild* psBuild, const SFloat64Vec3* asAt, const SFloat64Vec3& sHead)
{
	asHeads[iHeads].iJoints = Add(szWho, gasRider, asAt, RJ_Max, bHorse ? HJ_Withers : RIDER_ROOT);
	asHeads[iHeads].sAt = sHead;
	asHeads[iHeads].fRadius = psBuild->fHead;
	iHeads++;
}


//////////////////////////////////////////////////////////////////////////
//
// It's worked out as if their right's nearest, and is the other way round if it isn't.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddMounting(const SMounting* psMounting, int32 iStep, bool bFromRight)
{
	const SFigureBuild*	psBuild;
	const SMountStep*	psStep;
	SFigureArms			sArms;
	SFloat64Vec3		asAt[RJ_Max];
	SFloat64Vec3		asMirror[RJ_Max];
	SFloat64Vec3*		asSide;
	SFloat64Vec3		sPelvis;
	SFloat64Vec3		sForward;
	SFloat64Vec3		sHead;
	SFloat64Vec3		sHand;
	float64				fLeg;
	int32				iFrom;
	int32				iSide;
	int32				i;
	int32				y;

	bMounting = true;
	if (iStep == MOUNT_STEPS - 1)
	{
		AddRider(psMounting->szWho, psMounting->psBuild, psMounting->eHold, SEAT_ALONE);
		return;
	}

	psBuild = psMounting->psBuild;
	psStep = &gasMountSteps[iStep];
	fLeg = psBuild->fThigh + psBuild->fShin;
	sPelvis = psStep->sPelvis;
	if (psStep->sFarAnkle.z < 1)
	{
		sPelvis.z = PyLesser(sPelvis.z, psBuild->GetHip());
	}
	sForward = TurnRound(Vec(1, 0, 0), -psStep->fTurned);
	PoseArms(&sArms, psBuild, AP_Down, 0, psStep->fLean, Vec(0, 0, 0));
	sHead = Sum(TurnRound(sArms.sHead, -psStep->fTurned), sPelvis);
	asAt[RJ_Pelvis] = sPelvis;
	asAt[RJ_Neck] = Sum(TurnRound(sArms.GetTrunk(1), -psStep->fTurned), sPelvis);
	asAt[RJ_Nose] = Sum(sHead, Sum(Scale(sForward, psBuild->fHead), Vec(0, 0, -psBuild->fHead * .1)));
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		asSide = (gauiSideBones[iSide] == RIGHT_BONE) ? asAt : &asAt[RJ_Side];
		y = gaiSides[iSide];
		asSide[RJ_Shoulder] = Sum(TurnRound(sArms.asSides[iSide].sShoulder, -psStep->fTurned), sPelvis);
		asSide[RJ_Ear] = Sum(sHead, TurnRound(Vec(-psBuild->fHead * .5, psBuild->fHead * 1.7 * y, psBuild->fHead * .55), -psStep->fTurned));
		if (iStep == 0)
		{
			asSide[RJ_Elbow] = Sum(TurnRound(sArms.asSides[iSide].sElbow, -psStep->fTurned), sPelvis);
			asSide[RJ_Hand] = Sum(TurnRound(sArms.asSides[iSide].sHand, -psStep->fTurned), sPelvis);
		}
		else
		{
			sHand = GetHandOnHorse(psMounting->eHold, SEAT_ALONE, bFromRight ? y : -y);
			sHand.y *= bFromRight ? 1 : -1;
			sHand = Mix((y > 0) ? Vec(1.9, .7, 9.8) : psStep->sFarHand, sHand, psStep->fRiding);
			asSide[RJ_Hand] = GetReached(asSide[RJ_Shoulder], sHand, psBuild->fUpper + psBuild->fFore);
			asSide[RJ_Elbow] = BendBones(asSide[RJ_Shoulder], asSide[RJ_Hand], psBuild->fUpper, psBuild->fFore, TurnRound(Vec(-.5, y * .7, -1), -psStep->fTurned));
		}
		asSide[RJ_Hip] = Sum(TurnRound(Vec(0, y * psBuild->fHips, 0), -psStep->fTurned), sPelvis);
		asSide[RJ_Ankle] = GetReached(asSide[RJ_Hip], (y > 0) ? psStep->sNearAnkle : psStep->sFarAnkle, fLeg);
		asSide[RJ_Knee] = BendBones(asSide[RJ_Hip], asSide[RJ_Ankle], psBuild->fThigh, psBuild->fShin, Vec(1, y * .4, 0));
		if (asSide[RJ_Ankle].z < 1)
		{
			asSide[RJ_Toe] = Sum(asSide[RJ_Ankle], Sum(Scale(sForward, MOUNT_TOE), Vec(0, 0, -.3)));
		}
		else
		{
			asSide[RJ_Toe] = Sum(asSide[RJ_Ankle], (y > 0) ? Vec(MOUNT_TOE, .2, -.1) : psStep->sFarToe);
		}
	}
	if (bFromRight)
	{
		AddPerson(psMounting->szWho, psBuild, asAt, sHead);
		return;
	}
	for (i = 0; i < RJ_Max; i++)
	{
		iFrom = i;
		if (i >= RJ_Shoulder)
		{
			iFrom = (i < RJ_Given) ? i + RJ_Side : i - RJ_Side;
		}
		asMirror[i] = Vec(asAt[iFrom].x, -asAt[iFrom].y, asAt[iFrom].z);
	}
	AddPerson(psMounting->szWho, psBuild, asMirror, Vec(sHead.x, -sHead.y, sHead.z));
}


//////////////////////////////////////////////////////////////////////////
//
// They bow from the hips and the neck, and their knees hardly bend.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::AddWalking(const char* szWho, const SFigureBuild* psBuild, int32 iStep, float64 fStoop)
{
	SFigureLegs			sLegs;
	SFigureArms			sArms;
	SFloat64Vec3		asAt[RJ_Max];
	SFloat64Vec3*		asSide;
	SFloat64Vec3		sOverNeck;
	SFloat64Vec3		sHead;
	float64				fBow;
	int32				iSide;
	int32				y;

	fBow = STOOP_BOW * fStoop;
	PoseLegs(&sLegs, psBuild, LP_Walking, iStep);
	sLegs.sHips.z -= STOOP_DROP * fStoop;
	PoseArms(&sArms, psBuild, AP_Swinging, iStep, sLegs.fLean + STOOP_LEAN * fStoop, sLegs.sHips);
	sOverNeck = Vec(0, 0, psBuild->fHead * .82);
	sHead = Sum(Less(sArms.sHead, sOverNeck), BowDown(sOverNeck, fBow));
	asAt[RJ_Pelvis] = sLegs.sHips;
	asAt[RJ_Neck] = sArms.GetTrunk(1);
	asAt[RJ_Nose] = Sum(sHead, BowDown(Vec(psBuild->fHead, 0, -psBuild->fHead * .1), fBow));
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		asSide = (gauiSideBones[iSide] == RIGHT_BONE) ? asAt : &asAt[RJ_Side];
		y = gaiSides[iSide];
		asSide[RJ_Shoulder] = sArms.asSides[iSide].sShoulder;
		asSide[RJ_Elbow] = sArms.asSides[iSide].sElbow;
		asSide[RJ_Hand] = sArms.asSides[iSide].sHand;
		asSide[RJ_Ear] = Sum(sHead, BowDown(Vec(-psBuild->fHead * .5, psBuild->fHead * 1.7 * y, psBuild->fHead * .55), fBow));
		asSide[RJ_Hip] = Sum(sLegs.sHips, Vec(0, y * psBuild->fHips, 0));
		asSide[RJ_Ankle] = sLegs.asSides[iSide].sAnkle;
		asSide[RJ_Knee] = BendBones(asSide[RJ_Hip], asSide[RJ_Ankle], psBuild->fThigh, psBuild->fShin, Vec(1, y * .12, 0));
		asSide[RJ_Toe] = sLegs.asSides[iSide].sToe;
	}
	AddPerson(szWho, psBuild, asAt, sHead);
}


//////////////////////////////////////////////////////////////////////////
//
// How far they go in a step, which is as far as the foot that's on the ground goes back.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetStooperStride(const SFigureBuild* psBuild)
{
	SFigureLegs	sBefore;
	SFigureLegs	sAfter;

	PoseLegs(&sBefore, psBuild, LP_Walking, 1);
	PoseLegs(&sAfter, psBuild, LP_Walking, 2);
	return sBefore.asSides[0].sAnkle.x - sAfter.asSides[0].sAnkle.x;
}


//////////////////////////////////////////////////////////////////////////
//
// The least there is over their head while any of it is in the doorway, as they go from each step to the next.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetRoomOverHead(const SStooping* psStooping)
{
	SRiderRig			sRig;
	const SRiderHead*	psHead;
	float64				fLeast;
	float64				fStride;
	float64				fAway;
	float64				fHighest;
	int32				iStep;
	int32				i;

	fLeast = DOOR_HIGH;
	fStride = GetStooperStride(psStooping->psBuild);
	for (iStep = 0; iStep < STOOP_STEPS; iStep++)
	{
		sRig.Init(false);
		sRig.AddWalking(psStooping->szWho, psStooping->psBuild, iStep, gafStoops[iStep]);
		psHead = &sRig.asHeads[0];
		for (i = 0; i < STOOP_BETWEEN; i++)
		{
			//From the middle of their head to the nearest of the frame.
			fAway = fabs(psHead->sAt.x + fStride * (iStep - STOOP_IN_DOOR + (float64)i / STOOP_BETWEEN)) - DOOR_THICK / 2;
			fAway = PyGreater(fAway, 0);
			if (fAway < psHead->fRadius)
			{
				fHighest = psHead->sAt.z + sqrt(psHead->fRadius * psHead->fRadius - fAway * fAway);
				fLeast = PyLesser(fLeast, DOOR_HIGH - fHighest);
			}
		}
	}
	return fLeast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsRightNear(int32 iHeading)
{
	return Dot(TurnRound(Vec(0, 1, 0), (iHeading - RIDER_AS_IS) * RIDER_TURN), FIGURE_VIEW) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 SRiderRig::GetTurned(const SFloat64Vec3& sAt, int32 iHeading) const
{
	return Sum(GetOnScreen(TurnRound(sAt, (iHeading - RIDER_AS_IS) * RIDER_TURN), false), Vec(iSize / 2, iFeetY, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// PixelLab's plugin keeps a joint as a pixel, and moves one of two that are on the same one.  It's done here so that what's drawn and
// what's written are what it has: whichever's later goes to the nearest that's free.
//
//////////////////////////////////////////////////////////////////////////
void SRiderRig::Turn(int32 iHeading)
{
	CGridOf<bool>	cTaken;
	SFloat64Vec3*	psAt;
	int32			xAt;
	int32			yAt;
	int32			xBest;
	int32			yBest;
	int32			iBest;
	int32			i;
	int32			x;
	int32			y;

	cTaken.Init(iSize, iSize, false, true);
	for (i = 0; i < iJoints; i++)
	{
		psAt = &asJoints[i].sAt;
		*psAt = GetTurned(*psAt, iHeading);
		xAt = (int32)floor(psAt->x);
		yAt = (int32)floor(psAt->y);
		xBest = xAt;
		yBest = yAt;
		iBest = cTaken.Get(xAt, yAt) ? iSize * iSize : 0;
		for (y = -3; y <= 3; y++)
		{
			for (x = -3; x <= 3; x++)
			{
				if ((x * x + y * y < iBest) && !cTaken.Get(xAt + x, yAt + y))
				{
					iBest = x * x + y * y;
					xBest = xAt + x;
					yBest = yAt + y;
				}
			}
		}
		cTaken.Set(xBest, yBest, true);
		psAt->x = xBest;
		psAt->y = yBest;
	}
	for (i = 0; i < iHeads; i++)
	{
		asHeads[i].sAt = GetTurned(asHeads[i].sAt, iHeading);
	}
	for (SFloat64Vec3& s : asBarrel)
	{
		s = GetTurned(s, iHeading);
	}
	bRightNear = IsRightNear(iHeading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::Init(int32 iWide, int32 iHigh, int32 iFiner)
{
	miFiner = iFiner;
	mcSheet.Init(iWide * iFiner, iHigh * iFiner);
	mcSheet.Fill(RIDER_BACKDROP);
	mcNearest.Init(iWide * iFiner, iHigh * iFiner, RIDER_FAR_OFF, -RIDER_FAR_OFF);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::Kill(void)
{
	mcSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Darker at its edge, so that it's plain when one's in front of another.
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawBall(const SInt32Vec2& sCorner, const SFloat64Vec3& sAt, float64 fThick, ARGB32 sColour)
{
	float64	fX;
	float64	fY;
	float64	fRadius;
	float64	fAway;
	float64	fNear;
	int32	x;
	int32	y;

	fX = sCorner.x + miFiner * (sAt.x + .5);
	fY = sCorner.y + miFiner * (sAt.y + .5);
	fRadius = miFiner * fThick / 2;
	for (y = (int32)floor(fY - fRadius); y <= (int32)ceil(fY + fRadius); y++)
	{
		for (x = (int32)floor(fX - fRadius); x <= (int32)ceil(fX + fRadius); x++)
		{
			fAway = (x + .5 - fX) * (x + .5 - fX) + (y + .5 - fY) * (y + .5 - fY);
			if (fAway > fRadius * fRadius)
			{
				continue;
			}
			fNear = sAt.z + sqrt(fRadius * fRadius - fAway) / (miFiner * FIGURE_SCALE);
			if (fNear > mcNearest.Get(x, y))
			{
				mcNearest.Set(x, y, fNear);
				mcSheet.Set(x, y, ScaleColour(sColour, ((fThick >= 2) && (fAway > (fRadius - 1) * (fRadius - 1))) ? 60 : 100, 100));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawStick(const SInt32Vec2& sCorner, const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo, float64 fThick, ARGB32 sColour)
{
	int32	iSteps;
	int32	i;

	iSteps = (int32)ceil(miFiner * (fabs(sTo.x - sFrom.x) + fabs(sTo.y - sFrom.y))) + 1;
	for (i = 0; i <= iSteps; i++)
	{
		DrawBall(sCorner, Mix(sFrom, sTo, (float64)i / iSteps), fThick, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground, pointing the way that they face.
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawArrow(const SInt32Vec2& sCorner, const SRiderRig* psRig, int32 iHeading)
{
	SFloat64Vec3	sTip;
	float64			fLong;
	int32			i;

	fLong = psRig->bHorse ? 9 : 3.2;
	sTip = psRig->GetTurned(Vec(fLong, 0, 0), iHeading);
	DrawStick(sCorner, psRig->GetTurned(Vec(0, 0, 0), iHeading), sTip, 1, RIDER_GROUND);
	for (i = -1; i <= 1; i += 2)
	{
		DrawStick(sCorner, psRig->GetTurned(Vec(fLong - 1, .8 * i, 0), iHeading), sTip, 1, RIDER_GROUND);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawRig(int32 x, int32 y, const SRiderRig* psRig, int32 iHeading)
{
	SInt32Vec2			sCorner;
	const SPlacedJoint*	psJoint;
	const SRiderHead*	psHead;
	int32				i;

	sCorner.Init(x * miFiner, y * miFiner);
	DrawArrow(sCorner, psRig, iHeading);
	if (psRig->bHorse)
	{
		DrawStick(sCorner, psRig->asBarrel[0], psRig->asBarrel[1], 2 * HORSE_GIRTH * HORSE_HIGH * FIGURE_SCALE, HORSE_BARREL);
	}
	for (i = 0; i < psRig->iJoints; i++)
	{
		psJoint = &psRig->asJoints[i];
		if ((psJoint->sJoint.iParent != RIDER_ROOT) && (psJoint->sJoint.fThick > 0))
		{
			DrawStick(sCorner, psRig->asJoints[psJoint->sJoint.iParent].sAt, psJoint->sAt, psJoint->sJoint.fThick, psJoint->sJoint.sColour);
		}
	}
	for (i = 0; i < psRig->iHeads; i++)
	{
		psHead = &psRig->asHeads[i];
		psJoint = &psRig->asJoints[psHead->iJoints];
		DrawStick(sCorner, psJoint[RJ_Neck].sAt, psHead->sAt, 2, RIDER_SPINE);
		DrawBall(sCorner, psHead->sAt, 2 * psHead->fRadius * FIGURE_SCALE, RIDER_FACE);
		DrawStick(sCorner, psHead->sAt, psJoint[RJ_Ear].sAt, 1.5, RIDER_RIGHT);
		DrawStick(sCorner, psHead->sAt, psJoint[RJ_Ear + RJ_Side].sAt, 1.5, RIDER_LEFT);
		DrawBall(sCorner, psJoint[RJ_Nose].sAt, 2.5, RIDER_NOSE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frame that they're going through, whose middle is so far ahead of them.
//
//////////////////////////////////////////////////////////////////////////
void CStickPage::DrawDoor(int32 x, int32 y, const SRiderRig* psRig, int32 iHeading, float64 fAhead)
{
	SInt32Vec2		sCorner;
	SFloat64Vec3	asTops[2];
	float64			fSide;
	int32			iFace;
	int32			i;

	sCorner.Init(x * miFiner, y * miFiner);
	for (iFace = -1; iFace <= 1; iFace += 2)
	{
		for (i = 0; i < 2; i++)
		{
			fSide = (i == 0) ? -DOOR_WIDE / 2 : DOOR_WIDE / 2;
			asTops[i] = psRig->GetTurned(Vec(fAhead + iFace * DOOR_THICK / 2, fSide, DOOR_HIGH), iHeading);
			DrawStick(sCorner, psRig->GetTurned(Vec(fAhead + iFace * DOOR_THICK / 2, fSide, 0), iHeading), asTops[i], 1, DOOR_FRAME);
		}
		DrawStick(sCorner, asTops[0], asTops[1], 1, DOOR_FRAME);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStickPage::Save(const char* szName)
{
	char	szFile[MOST_PATH];

	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "%s.png", szName);
	return mcSheet.SaveChanged(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLord(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
	psDest->AddRider("lord", &gsElfLord, RH_OneRein, SEAT_ALONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLady(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
	psDest->AddRider("lady", &gsElfLady, RH_BothReins, SEAT_ALONE);
}


//////////////////////////////////////////////////////////////////////////
//
// On one horse, with her behind him.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoth(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
	psDest->AddRider("lord", &gsElfLord, RH_OneRein, SEAT_FRONT);
	psDest->AddRider("lady", &gsElfLady, RH_Waist, SEAT_BEHIND);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHorse(SRiderRig* psDest)
{
	psDest->Init(true);
	psDest->AddHorse();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLordOnFoot(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("lord", &gsElfLord, RH_Down, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLadyOnFoot(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("lady", &gsElfLady, RH_Down, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMan(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("man", &gasFigureBuilds[FB_Man], RH_Down, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWoman(SRiderRig* psDest)
{
	psDest->Init(false);
	psDest->AddRider("woman", &gasFigureBuilds[FB_Woman], RH_Down, 0);
}


static const SRiders	gasRiders[] =
{
	{"lord", MakeLord},
	{"lady", MakeLady},
	{"both", MakeBoth},
	{"horse", MakeHorse},
	{"lord-on-foot", MakeLordOnFoot},
	{"lady-on-foot", MakeLadyOnFoot},
};


static const SMounting	gasMountings[] =
{
	{"lord-mounting", "lord", &gsElfLord, RH_OneRein},
	{"lady-mounting", "lady", &gsElfLady, RH_BothReins},
};


static const SStooping	gasStoopings[] =
{
	{"lord-stooping", "lord", &gsElfLord},
	{"lady-stooping", "lady", &gsElfLady},
};


static const SRiding	gasRidings[] =
{
	{"lord-mounted-walk", "lord", &gsElfLord, RH_OneRein, &gsHorseWalk},
	{"lady-mounted-walk", "lady", &gsElfLady, RH_BothReins, &gsHorseWalk},
	{"lord-mounted-gallop", "lord", &gsElfLord, RH_OneRein, &gsHorseGallop},
	{"lady-mounted-gallop", "lady", &gsElfLady, RH_BothReins, &gsHorseGallop},
	{"lord-walk", "lord", &gsElfLord, RH_Down, NULL},
	{"lady-walk", "lady", &gsElfLady, RH_Down, NULL},
};


//What they do standing still, in only the four ways that the city's sides are.  A cloak, ears and breath have no joints, so the prompt says what
//those do.
static const SStill	gasStills[] =
{
	{
		"breathing, its tail swishing", SF_Horse | SF_Mounted, 4,
		{{0, 0, 0, 0.05, 0, 0, 0}, {1, 0, 0, 0.11, 0, 0, 0}, {1, 0, 0, -0.05, 0, 0, 0}, {0, 0, 0, -0.11, 0, 0, 0}},
		{
			{-1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{-1.5, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{-1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
		},
	},
	{
		"resting a hind hoof", SF_Horse | SF_Mounted, 4,
		{{0, 0, 0, 0, 0.5, 0, 0}, {3, 0, 0, 0, 1, 0, 0}, {4, 0, 0, 0, 1, 0, 0}, {2, 0, 0, 0, 0.5, 0, 0}},
		{},
	},
	{
		"tossing its head", SF_Horse | SF_Mounted, 6,
		{{8, 0, 6, 0, 0, 0, 0}, {-10, 0, -12, 0, 0, 0, 0}, {-16, 0, -26, 0.05, 0, 0, 0}, {-4, 0, 8, 0, 0, 0, 0}, {-12, 0, -16, -0.05, 0, 0, 0}, {4, 0, 6, 0, 0, 0, 0}},
		{},
	},
	{
		"pawing the ground", SF_Horse | SF_Mounted, 6,
		{{6, 0, 0, 0, 0, 0.04, 0.14}, {8, 0, 0, 0, 0, 0.16, 0.16}, {10, 0, 0, 0, 0, 0.19, 0.03}, {10, 0, 0, 0, 0, 0.08, 0}, {8, 0, 0, 0, 0, -0.05, 0.01}, {6, 0, 0, 0, 0, 0, 0.12}},
		{},
	},
	{
		"turning its head to look", SF_Horse | SF_Mounted, 4,
		{{0, 20, 0, 0, 0, 0, 0}, {0, 42, -4, 0, 0, 0, 0}, {0, 46, -6, 0, 0, 0, 0}, {0, 24, 0, 0, 0, 0, 0}},
		{},
	},
	{
		"snorting", SF_Horse | SF_Mounted, 4,
		{{6, 0, 8, 0, 0, 0, 0}, {10, 0, 14, 0, 0, 0, 0}, {4, 0, -8, 0, 0, 0, 0}, {2, 0, -2, 0, 0, 0, 0}},
		{},
	},
	{
		"sniffing the ground", SF_Horse | SF_Mounted, 6,
		{{40, 0, 10, 0, 0, 0, 0}, {82, 0, 22, 0, 0, 0, 0}, {122, 0, 34, 0, 0, 0, 0}, {124, 0, 28, 0, 0, 0, 0}, {84, 0, 22, 0, 0, 0, 0}, {42, 0, 10, 0, 0, 0, 0}},
		{},
	},
	{
		"looking left and right", SF_Mounted, 6,
		{},
		{
			{0, 0, -25, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, -8, -55, 4, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, -25, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, 25, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 8, 55, 4, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, 25, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
		},
	},
	{
		"patting the horse's neck", SF_Mounted, 6,
		{},
		{
			{10, 0, 0, 0, {2.4, 0.6, 11}, 0.6, {0, 0, 0}, 0},
			{32, 0, 0, 10, {3.4, 0.35, 11.3}, 1, {0, 0, 0}, 0},
			{34, 0, 0, 12, {3.6, 0.35, 10.8}, 1, {0, 0, 0}, 0},
			{32, 0, 0, 10, {3.4, 0.35, 11.3}, 1, {0, 0, 0}, 0},
			{34, 0, 0, 12, {3.6, 0.35, 10.8}, 1, {0, 0, 0}, 0},
			{12, 0, 0, 0, {2.4, 0.6, 11}, 0.6, {0, 0, 0}, 0},
		},
	},
	{
		"their cloak in the wind, mounted", SF_Mounted, 4,
		{},
		{
			{-1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{-2, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{-1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
		},
	},
	{
		"gathering up the reins", SF_Mounted, 4,
		{},
		{
			{3, 0, 0, 0, {1.7, 0.35, 10.9}, 1, {1.9, -0.25, 10.8}, 1},
			{-2, 0, 0, -3, {1.45, 0.35, 11.3}, 1, {1.8, -0.25, 11}, 1},
			{-4, 0, 0, -5, {1.3, 0.4, 11.1}, 1, {1.6, -0.25, 11.1}, 1},
			{-3, 0, 0, -4, {1.5, 0.8, 10.1}, 1, {1.9, -0.15, 10.8}, 1},
		},
	},
	{
		"turning to look behind", SF_Mounted, 6,
		{},
		{
			{0, 14, 20, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 32, 40, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 44, 58, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 44, 62, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 30, 40, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 12, 18, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
		},
	},
	{
		"breathing, on foot", SF_OnFoot, 4,
		{},
		{
			{-1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{-2, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{-1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{1, 0, 0, 0, {0, 0, 0}, 0, {0, 0, 0}, 0},
		},
	},
	{
		"looking round, on foot", SF_OnFoot, 6,
		{},
		{
			{0, 0, -28, -5, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, -10, -58, -7, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, -26, -7, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, 28, -7, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 10, 58, -7, {0, 0, 0}, 0, {0, 0, 0}, 0},
			{0, 0, 26, -5, {0, 0, 0}, 0, {0, 0, 0}, 0},
		},
	},
	{
		"hands behind his back", SF_LordOnFoot, 4,
		{},
		{
			{0, 0, 0, 0, {-0.3, 1.2, 5.2}, 0.7, {-0.3, -1.2, 5.2}, 0.7},
			{-1, 0, 0, 0, {-0.7, 0.8, 5.2}, 1, {-0.7, -0.8, 5.2}, 1},
			{-2, 0, 0, -3, {-0.85, 0.2, 5.3}, 1, {-0.85, -0.15, 5.2}, 1},
			{-3, 0, 0, -5, {-0.85, 0.1, 5.35}, 1, {-0.85, -0.1, 5.2}, 1},
		},
	},
	{
		"drawing his cloak closed", SF_LordOnFoot, 6,
		{},
		{
			{0, 0, 0, 0, {0.5, 1.7, 5.9}, 1, {0.5, -1.7, 5.9}, 1},
			{0, 0, 0, 0, {0.9, 1.8, 6.7}, 1, {0.9, -1.8, 6.7}, 1},
			{0, 0, 0, 0, {1.3, 1, 7}, 1, {1.3, -1, 7}, 1},
			{0, 0, 0, 4, {1.2, 0.15, 7.1}, 1, {1.3, -0.1, 6.7}, 1},
			{0, 0, 0, 6, {1.1, -0.2, 7.2}, 1, {1.2, 0.2, 6.7}, 1},
			{0, 0, 0, 0, {1, 0.4, 6.4}, 1, {1, -0.4, 6}, 1},
		},
	},
	{
		"sweeping her hair back", SF_LadyOnFoot, 6,
		{},
		{
			{0, 0, 0, 0, {0.9, 0.9, 7.2}, 1, {0, 0, 0}, 0},
			{0, 0, -8, 6, {0.5, 0.95, 8.5}, 1, {0, 0, 0}, 0},
			{0, 0, -14, 8, {-0.1, 1, 8.7}, 1, {0, 0, 0}, 0},
			{0, 0, -16, 2, {-0.7, 1.1, 8.1}, 1, {0, 0, 0}, 0},
			{0, 0, -10, -4, {-0.8, 1.5, 7}, 1, {0, 0, 0}, 0},
			{0, 0, 0, 0, {-0.2, 1.5, 5.8}, 1, {0, 0, 0}, 0},
		},
	},
	{
		"smoothing her glove", SF_LadyOnFoot, 4,
		{},
		{
			{0, 0, 0, 10, {1.15, 0.35, 6.3}, 1, {1.25, -0.2, 6}, 1},
			{0, 0, 0, 14, {1.35, 0, 6.15}, 1, {1.25, -0.2, 6}, 1},
			{0, 0, 0, 14, {1, 0.45, 6.45}, 1, {1.25, -0.2, 6}, 1},
			{0, 0, 0, 10, {1.3, 0.05, 6.2}, 1, {1.25, -0.2, 6}, 1},
		},
	},
};


static const SStanding	gasStandings[] =
{
	{"horse-still", NULL, NULL, RH_Down, SF_Horse},
	{"lord-mounted-still", "lord", &gsElfLord, RH_OneRein, SF_Mounted},
	{"lady-mounted-still", "lady", &gsElfLady, RH_BothReins, SF_Mounted},
	{"lord-still", "lord", &gsElfLord, RH_Down, SF_LordOnFoot},
	{"lady-still", "lady", &gsElfLady, RH_Down, SF_LadyOnFoot},
};


//Side by side, to see how big they are.
static const SRiders	gasSizes[] =
{
	{"man", MakeMan},
	{"lord-on-foot", MakeLordOnFoot},
	{"woman", MakeWoman},
	{"lady-on-foot", MakeLadyOnFoot},
	{"horse", MakeHorse},
	{"lord", MakeLord},
};


//////////////////////////////////////////////////////////////////////////
//
// What kind it is and its picture's size, and each joint with what it hangs from and which of PixelLab's it's like.
//
//////////////////////////////////////////////////////////////////////////
static void WriteRig(CChars* pszDest, const SRiderRig* psRig)
{
	const SPlacedJoint*	psJoint;
	const char*			szParent;
	const char*			szEstimate;
	char				szLine[256];
	int32				i;

	snprintf(szLine, sizeof(szLine), "rig %s %i\n", psRig->bHorse ? "four-legged" : "person", psRig->iSize);
	pszDest->Append(szLine);
	for (i = 0; i < psRig->iJoints; i++)
	{
		psJoint = &psRig->asJoints[i];
		szParent = (psJoint->sJoint.iParent == RIDER_ROOT) ? "-" : psRig->asJoints[psJoint->sJoint.iParent].szName;
		szEstimate = psJoint->sJoint.szEstimate;
		if ((szEstimate == NULL) || (psRig->bHorse && (i >= HJ_Max)))
		{
			//PixelLab's four-legged animal has nobody on it.
			szEstimate = "-";
		}
		snprintf(szLine, sizeof(szLine), "joint %s %s %s\n", psJoint->szName, szParent, szEstimate);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Heading, step, joint, across, down, and whether it's near.  Somebody getting on is in front of the horse until their far leg's over it.
//
//////////////////////////////////////////////////////////////////////////
static void WriteHeading(CChars* pszDest, const SRiderRig* psRig, int32 iHeading, int32 iStep)
{
	const SPlacedJoint*	psJoint;
	const char*			szSide;
	char				szLine[128];
	int32				i;

	for (i = 0; i < psRig->iJoints; i++)
	{
		psJoint = &psRig->asJoints[i];
		szSide = "mid";
		if (psJoint->sJoint.eSide != RS_Middle)
		{
			szSide = ((psJoint->sJoint.eSide == RS_Right) == psRig->bRightNear) ? "near" : "far";
		}
		if (psRig->bMounting && (i >= HJ_Max))
		{
			szSide = (strcmp(szSide, "far") == 0) ? "mid" : "near";
		}
		snprintf(szLine, sizeof(szLine), "at %i %i %s %i %i %s\n", iHeading, iStep, psJoint->szName, (int32)psJoint->sAt.x, (int32)psJoint->sAt.y, szSide);
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody by themselves if they have no hold on a horse.
//
//////////////////////////////////////////////////////////////////////////
static void WriteStanding(CChars* pszDest, const char* szWho, const SFigureBuild* psBuild, ERiderHold eHold, int32 iHeading)
{
	SRiderRig	sRig;

	sRig.Init(eHold != RH_Down);
	if (eHold != RH_Down)
	{
		sRig.AddHorse();
	}
	sRig.AddRider(szWho, psBuild, eHold, (eHold != RH_Down) ? SEAT_ALONE : 0);
	sRig.Turn(iHeading);
	WriteHeading(pszDest, &sRig, iHeading, STANDING_STEP);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveRiders(CStickPage* pcPage, CChars* pszText, const char* szRiders)
{
	char	szName[PAINTING_NAME];
	char	szFile[MOST_PATH];
	bool	bResult;

	snprintf(szName, sizeof(szName), "riders %s", szRiders);
	bResult = pcPage->Save(szName);
	snprintf(szFile, sizeof(szFile), LOOK_FOLDER "%s.txt", szName);
	return WriteChanged(szFile, pszText) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ShowRiders(const SRiders* psRiders)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	CChars		szText;
	int32		iHeading;
	int32		iPlace;
	bool		bResult;

	psRiders->fMake(&sRig);
	cPage.Init(RIDER_ACROSS * sRig.iSize, VEHICLE_HEADINGS / RIDER_ACROSS * sRig.iSize, RIDER_FINER);
	szText.Init();
	WriteRig(&szText, &sRig);
	for (iHeading = 0; iHeading < VEHICLE_HEADINGS; iHeading++)
	{
		psRiders->fMake(&sRig);
		sRig.Turn(iHeading);
		iPlace = (iHeading + VEHICLE_HEADINGS - RIDER_FIRST) % VEHICLE_HEADINGS;
		cPage.DrawRig(iPlace % RIDER_ACROSS * sRig.iSize, iPlace / RIDER_ACROSS * sRig.iSize, &sRig, iHeading);
		WriteHeading(&szText, &sRig, iHeading, 0);
	}
	bResult = SaveRiders(&cPage, &szText, psRiders->szName);
	szText.Kill();
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A row to each of the four ways, and a column to each step.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowMounting(const SMounting* psMounting)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	CChars		szText;
	int32		iRow;
	int32		iStep;
	bool		bResult;

	cPage.Init(MOUNT_STEPS * MOUNTED_SIZE, sizeof(gaiMountHeadings) / sizeof(int32) * MOUNTED_SIZE, MOUNT_FINER);
	szText.Init();
	iRow = 0;
	for (int32 iHeading : gaiMountHeadings)
	{
		for (iStep = 0; iStep < MOUNT_STEPS; iStep++)
		{
			sRig.Init(true);
			sRig.AddHorse();
			sRig.AddMounting(psMounting, iStep, IsRightNear(iHeading));
			sRig.Turn(iHeading);
			if ((iRow == 0) && (iStep == 0))
			{
				WriteRig(&szText, &sRig);
			}
			cPage.DrawRig(iStep * MOUNTED_SIZE, iRow * MOUNTED_SIZE, &sRig, iHeading);
			WriteHeading(&szText, &sRig, iHeading, iStep);
		}
		iRow++;
	}
	bResult = SaveRiders(&cPage, &szText, psMounting->szName);
	szText.Kill();
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The furthest that a hoof on the ground is from where it ought to be, a step after it was there.  The horse goes forward as far as they go back.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHoofSlip(const SHorseGait* psGait)
{
	static const int32	aiHooves[HL_Max] = {HJ_ForeHoof, HJ_HindHoof, HJ_ForeHoof + HJ_Side, HJ_HindHoof + HJ_Side};
	SRiderRig			sRig;
	SRiderRig			sNext;
	SFloat64Vec3		sMoved;
	float64				fStride;
	float64				fSlip;
	int32				iStep;
	int32				i;

	fSlip = 0;
	fStride = 2 * psGait->fReach / psGait->fDuty / GAIT_STEPS * HORSE_HIGH;
	for (iStep = 0; iStep < GAIT_STEPS; iStep++)
	{
		sRig.Init(true);
		sRig.AddHorse(psGait, iStep);
		sNext.Init(true);
		sNext.AddHorse(psGait, iStep + 1);
		for (i = 0; i < HL_Max; i++)
		{
			if (GetLegPhase(psGait, (EHorseLeg)i, iStep) + 1.0 / GAIT_STEPS < psGait->fDuty)
			{
				sMoved = Less(sNext.asJoints[aiHooves[i]].sAt, sRig.asJoints[aiHooves[i]].sAt);
				fSlip = PyGreater(fSlip, Length(Sum(sMoved, Vec(fStride, 0, 0))));
			}
		}
	}
	return fSlip;
}


//////////////////////////////////////////////////////////////////////////
//
// A row to each of the twelve ways, from the first that faces us, and a column to each step.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowRiding(const SRiding* psRiding)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	CChars		szText;
	float64		fSlip;
	int32		iHeading;
	int32		iSize;
	int32		iRow;
	int32		iStep;
	bool		bResult;

	iSize = (psRiding->psGait != NULL) ? MOUNTED_SIZE : ON_FOOT_SIZE;
	cPage.Init(GAIT_STEPS * iSize, VEHICLE_HEADINGS * iSize, GAIT_FINER);
	szText.Init();
	for (iRow = 0; iRow < VEHICLE_HEADINGS; iRow++)
	{
		iHeading = (iRow + RIDER_FIRST) % VEHICLE_HEADINGS;
		for (iStep = 0; iStep < GAIT_STEPS; iStep++)
		{
			sRig.Init(psRiding->psGait != NULL);
			if (psRiding->psGait != NULL)
			{
				sRig.AddHorse(psRiding->psGait, iStep);
				sRig.AddRider(psRiding->szWho, psRiding->psBuild, psRiding->eHold, SEAT_ALONE);
			}
			else
			{
				sRig.AddWalking(psRiding->szWho, psRiding->psBuild, iStep, 0);
			}
			sRig.Turn(iHeading);
			if ((iRow == 0) && (iStep == 0))
			{
				WriteRig(&szText, &sRig);
			}
			cPage.DrawRig(iStep * iSize, iRow * iSize, &sRig, iHeading);
			WriteHeading(&szText, &sRig, iHeading, iStep);
		}
		WriteStanding(&szText, psRiding->szWho, psRiding->psBuild, psRiding->eHold, iHeading);
	}
	bResult = SaveRiders(&cPage, &szText, psRiding->szName);
	szText.Kill();
	cPage.Kill();
	if (psRiding->psGait != NULL)
	{
		fSlip = GetHoofSlip(psRiding->psGait);
		printf("%s: a hoof on the ground slides %.2f of a fine cell at most\n", psRiding->szName, fSlip);
		bResult = bResult && (fSlip <= GAIT_SLIP);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStill(SRiderRig* psDest, const SStanding* psStanding, const SStill* psStill, int32 iStep, int32 iHeading)
{
	bool	bMounted;
	bool	bRight;

	bMounted = (psStanding->eFor == SF_Horse) || (psStanding->eFor == SF_Mounted);
	bRight = IsRightNear(iHeading);
	psDest->Init(bMounted);
	if (bMounted)
	{
		if (psStill == NULL)
		{
			psDest->AddHorse();
		}
		else
		{
			psDest->AddStillHorse(&psStill->asHorse[iStep], bRight);
		}
	}
	if (psStanding->psBuild != NULL)
	{
		psDest->AddRider(psStanding->szWho, psStanding->psBuild, psStanding->eHold, bMounted ? SEAT_ALONE : 0, (psStill == NULL) ? NULL : &psStill->asRider[iStep], bRight);
	}
	psDest->Turn(iHeading);
}


//////////////////////////////////////////////////////////////////////////
//
// A row to each thing they do, twice across: from in front and from behind.  The rig has all four ways.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowStill(const SStanding* psStanding)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	CChars		szText;
	int32		iRow;
	int32		iRows;
	int32		iWay;
	int32		iStep;
	bool		bResult;

	iRows = 0;
	for (const SStill& s : gasStills)
	{
		iRows += ((s.iFor & psStanding->eFor) != 0) ? 1 : 0;
	}
	MakeStill(&sRig, psStanding, NULL, 0, RIDER_AS_IS);
	cPage.Init(STILL_SHOWN * STILL_STEPS * sRig.iSize, iRows * sRig.iSize, GAIT_FINER);
	szText.Init();
	WriteRig(&szText, &sRig);
	for (int32 iHeading : gaiMountHeadings)
	{
		MakeStill(&sRig, psStanding, NULL, 0, iHeading);
		WriteHeading(&szText, &sRig, iHeading, 0);
	}
	iRow = 0;
	for (const SStill& s : gasStills)
	{
		if ((s.iFor & psStanding->eFor) == 0)
		{
			continue;
		}
		printf("%s %i to %i: %s\n", psStanding->szName, (iRow + 1) * STILL_TENS, (iRow + 1) * STILL_TENS + s.iSteps - 1, s.szName);
		iWay = 0;
		for (int32 iHeading : gaiMountHeadings)
		{
			for (iStep = 0; iStep < s.iSteps; iStep++)
			{
				MakeStill(&sRig, psStanding, &s, iStep, iHeading);
				WriteHeading(&szText, &sRig, iHeading, (iRow + 1) * STILL_TENS + iStep);
				if (iWay % 2 == 0)
				{
					cPage.DrawRig((iWay / 2 * STILL_STEPS + iStep) * sRig.iSize, iRow * sRig.iSize, &sRig, iHeading);
				}
			}
			iWay++;
		}
		iRow++;
	}
	bResult = SaveRiders(&cPage, &szText, psStanding->szName);
	szText.Kill();
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, going through a doorway.  It's on the sheet but it isn't in the rig, as the game draws its own.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowStooping(const SStooping* psStooping)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	CChars		szText;
	float64		fRoom;
	float64		fStride;
	int32		iRow;
	int32		iStep;
	int32		x;
	int32		y;
	bool		bResult;

	fRoom = GetRoomOverHead(psStooping);
	fStride = GetStooperStride(psStooping->psBuild);
	printf("%s: %.2f of a fine cell over their head in the doorway\n", psStooping->szName, fRoom);
	cPage.Init(STOOP_STEPS * STOOP_CELL, sizeof(gaiMountHeadings) / sizeof(int32) * STOOP_CELL, RIDER_FINER);
	szText.Init();
	iRow = 0;
	for (int32 iHeading : gaiMountHeadings)
	{
		for (iStep = 0; iStep < STOOP_STEPS; iStep++)
		{
			sRig.Init(false);
			sRig.AddWalking(psStooping->szWho, psStooping->psBuild, iStep, gafStoops[iStep]);
			sRig.Turn(iHeading);
			if ((iRow == 0) && (iStep == 0))
			{
				WriteRig(&szText, &sRig);
			}
			x = iStep * STOOP_CELL + STOOP_CELL_X;
			y = iRow * STOOP_CELL + STOOP_CELL_Y;
			cPage.DrawDoor(x, y, &sRig, iHeading, fStride * (STOOP_IN_DOOR - iStep));
			cPage.DrawRig(x, y, &sRig, iHeading);
			WriteHeading(&szText, &sRig, iHeading, iStep);
		}
		WriteStanding(&szText, psStooping->szWho, psStooping->psBuild, RH_Down, iHeading);
		iRow++;
	}
	bResult = SaveRiders(&cPage, &szText, psStooping->szName);
	szText.Kill();
	cPage.Kill();
	if (fRoom < STOOP_ROOM)
	{
		printf("%s: that's too little\n", psStooping->szName);
		return false;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The elves beside the people whom they're 1.3 times as tall as, all with their feet on one line.
//
//////////////////////////////////////////////////////////////////////////
static bool ShowSizes(void)
{
	SRiderRig	sRig;
	CStickPage	cPage;
	int32		iAcross;
	bool		bResult;

	iAcross = 0;
	for (const SRiders& s : gasSizes)
	{
		s.fMake(&sRig);
		iAcross += sRig.iSize;
	}
	cPage.Init(iAcross, MOUNTED_SIZE, RIDER_FINER);
	iAcross = 0;
	for (const SRiders& s : gasSizes)
	{
		s.fMake(&sRig);
		sRig.Turn(RIDER_AS_IS);
		cPage.DrawRig(iAcross, MOUNTED_FEET_Y - sRig.iFeetY, &sRig, RIDER_AS_IS);
		iAcross += sRig.iSize;
	}
	bResult = cPage.Save("riders sizes");
	cPage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShowRiderSticks(int iArguments, char** aszArguments)
{
	bool	bResult;

	bResult = ShowSizes();
	for (const SRiders& s : gasRiders)
	{
		if (IsAsked(s.szName, iArguments, aszArguments))
		{
			bResult = ShowRiders(&s) && bResult;
		}
	}
	for (const SMounting& s : gasMountings)
	{
		if (IsAsked(s.szName, iArguments, aszArguments))
		{
			bResult = ShowMounting(&s) && bResult;
		}
	}
	for (const SRiding& s : gasRidings)
	{
		if (IsAsked(s.szName, iArguments, aszArguments))
		{
			bResult = ShowRiding(&s) && bResult;
		}
	}
	for (const SStanding& s : gasStandings)
	{
		if (IsAsked(s.szName, iArguments, aszArguments))
		{
			bResult = ShowStill(&s) && bResult;
		}
	}
	for (const SStooping& s : gasStoopings)
	{
		if (IsAsked(s.szName, iArguments, aszArguments))
		{
			bResult = ShowStooping(&s) && bResult;
		}
	}
	return bResult;
}

