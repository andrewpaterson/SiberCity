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
#ifndef __FIGURE_POSES_H__
#define __FIGURE_POSES_H__
#include "Figure.h"


//Legs and arms are chosen separately: see Part C of IndoorsPeopleAndBehaviourPlan.txt.
enum ELegPose
{
	LP_Standing,
	LP_Leaning,
	LP_Walking,
	LP_Dawdling,
	LP_Running,
	LP_Sitting,
	LP_Crouching,
	LP_Bending,
	LP_Stooping,
	LP_FallingHit,
	LP_FallingKneeling,
	LP_FallingOnHands,
	LP_Fallen,
	LP_Lying,

	LP_Max,
};


enum EArmPose
{
	AP_Down,
	AP_Swinging,
	AP_Pumping,
	AP_Forward,
	AP_ToHead,
	AP_Reaching,
	AP_InPockets,

	//At work: see gaasWorkSwings.
	AP_TypingRight,
	AP_TypingLeft,
	AP_Holding,
	AP_Offering,
	AP_PanLow,
	AP_PanHigh,
	AP_HammerHigh,
	AP_HammerHalf,
	AP_HammerLow,
	AP_Pulling,
	AP_WritingIn,
	AP_WritingOut,
	AP_WipingNear,
	AP_WipingOut,
	AP_WipingFar,
	AP_WipingIn,
	AP_Lifting,
	AP_Tending,
	AP_TendingOut,
	AP_TendingUp,
	AP_Welding,
	AP_Folded,
	AP_Embracing,
	AP_Covering,
	AP_HandsUp,

	//With a weapon: see GetGunHold.
	AP_Aiming,
	AP_AimingLong,
	AP_GunLow,
	AP_Raising,

	//Going down when they're hit.
	AP_FallingHit,
	AP_FallingKneeling,
	AP_FallingOnHands,
	AP_Fallen,

	AP_InLap,

	AP_Max,
};


//Legs and arms that mean something together.
enum EFigurePose
{
	FP_Standing,
	FP_StandingForward,
	FP_StandingToHead,
	FP_StandingReaching,
	FP_StandingInPockets,
	FP_Leaning,
	FP_LeaningToHead,
	FP_LeaningInPockets,
	FP_Walking,
	FP_WalkingForward,
	FP_WalkingToHead,
	FP_WalkingInPockets,
	FP_Dawdling,
	FP_DawdlingToHead,
	FP_DawdlingInPockets,
	FP_Running,
	FP_RunningForward,
	FP_Sitting,
	FP_SittingForward,
	FP_SittingToHead,
	FP_SittingReaching,
	FP_CrouchingForward,
	FP_CrouchingReaching,
	FP_SittingTypingRight,
	FP_SittingTypingLeft,
	FP_StandingHolding,
	FP_StandingOffering,
	FP_StandingPanLow,
	FP_StandingPanHigh,
	FP_StandingHammerHigh,
	FP_StandingHammerHalf,
	FP_StandingHammerLow,
	FP_StandingPulling,
	FP_StandingWritingIn,
	FP_StandingWritingOut,
	FP_StoopingWipingNear,
	FP_StoopingWipingOut,
	FP_StoopingWipingFar,
	FP_StoopingWipingIn,
	FP_StandingLifting,
	FP_BendingTending,
	FP_BendingTendingOut,
	FP_BendingTendingUp,
	FP_StoopingWelding,
	FP_StandingBowed,
	FP_WalkingBowed,
	FP_StandingEmbracing,
	FP_CrouchingCovering,
	FP_StandingHandsUp,
	FP_StandingAiming,
	FP_StandingAimingLong,
	FP_StandingGunLow,
	FP_WalkingGunLow,
	FP_StandingRaising,
	FP_FallingHit,
	FP_FallingKneeling,
	FP_FallingOnHands,
	FP_Fallen,			//On their front, where they've fallen.
	FP_Lying,

	FP_Max,

	FP_SittingInLap = FP_Max,		//Painted by itself, each way that a vehicle points: see PeopleTurning.h.  It isn't one of the poses that are listed.
};


enum EFigureBuild
{
	FB_Man,
	FB_Woman,
	FB_Child,

	FB_Max,
};


#define FIGURE_STEPS	8		//Frames of a walk, 54 / 64 of a fine cell of ground apart.
#define LYING_LEAN		-90
#define FALLEN_LEAN		84
#define FIGURE_SIDES	2		//Their right, at y > 0, and their left.


//How long someone's bones are.
struct SFigureBuild
{
	const char*	szName;
	float64		fThigh;
	float64		fShin;
	float64		fAnkle;
	float64		fHips;
	float64		fShoulders;
	float64		fTrunk;
	float64		fNeck;
	float64		fUpper;
	float64		fFore;
	float64		fHead;
	bool		bWoman;

	float64		GetHip(void) const;		//How high the hips are, standing.
	bool		IsGrown(void) const;
};


struct SLegJoints
{
	SFloat64Vec3	sHip;
	SFloat64Vec3	sKnee;
	SFloat64Vec3	sAnkle;
	SFloat64Vec3	sToe;
	SFloat64Vec3	sHeel;
};


struct SFigureLegs
{
	SFloat64Vec3	sHips;
	float64			fLean;		//Degrees forward.
	SLegJoints		asSides[FIGURE_SIDES];
};


struct SArmJoints
{
	SFloat64Vec3	sShoulder;
	SFloat64Vec3	sElbow;
	SFloat64Vec3	sHand;
};


//The arms, and the trunk they're on.
struct SFigureArms
{
	SFloat64Vec3	sHips;
	SFloat64Vec3	sUp;		//Along the trunk, and out of its front.
	SFloat64Vec3	sOut;
	float64			fTrunk;
	SFloat64Vec3	sHead;
	SFloat64Vec3	sOverNeck;		//Where a head's put on them. It's only somewhere else when they fall: they were painted with it hanging, and it looked as if it wasn't on their neck.
	SArmJoints		asSides[FIGURE_SIDES];

	SFloat64Vec3	GetTrunk(float64 fUp, float64 fForward = 0) const;	//The spine, from 0 at the hips to 1 at the shoulders.
};


extern const SFigureBuild	gasFigureBuilds[FB_Max];
extern const uint16			gauiSideBones[FIGURE_SIDES];		//RIGHT_BONE and LEFT_BONE.
extern const int32			gaiSides[FIGURE_SIDES];				//Which way y is.
extern const int32			gaiLegFrames[LP_Max];


bool	IsFalling(EFigurePose ePose);		//Or fallen.
bool	IsAtWork(EFigurePose ePose);		//One hand or both held out to something, or up.
bool	IsOneHanded(EArmPose ePose);		//Whether it's done with the left hand alone.
bool	IsHoldingWeapon(EArmPose ePose);
void	PoseLegs(SFigureLegs* psDest, const SFigureBuild* psBuild, ELegPose ePose, int32 iFrame);
void	PoseArms(SFigureArms* psDest, const SFigureBuild* psBuild, EArmPose ePose, int32 iFrame, float64 fLean, const SFloat64Vec3& sHips);


#endif // __FIGURE_POSES_H__

