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
#include <stdlib.h>
#include <string.h>
#include "SiberCityLib/CityNumbers.h"
#include "GrownPlants.h"
#include "PythonMath.h"


static const SPlantRamp	gsSage = {5, {0x2a3322, 0x424e2e, 0x5e6a3c, 0x7c8650, 0xa0a36c}};
static const SPlantRamp	gsStraw = {5, {0x3a2c20, 0x5a4630, 0x7a6040, 0x987c54, 0xb4986c}};
static const SPlantRamp	gsRust = {5, {0x321a14, 0x4e2a1c, 0x6e4028, 0x8c5a38, 0xa87a50}};
static const SPlantRamp	gsBrown = {6, {0x1c1416, 0x33262a, 0x4c3a38, 0x69524a, 0x8a6f60, 0xa68c78}};
static const SPlantRamp	gsGrey = {6, {0x241c1c, 0x3c3230, 0x574a46, 0x746660, 0x92847c, 0xaea298}};
static const SPlantRamp	gsDead = {6, {0x111012, 0x1e1c1f, 0x2f2c2f, 0x423e40, 0x58524f, 0x706862}};
static const SPlantRamp	gsSilver = {6, {0x23262e, 0x4a4e58, 0x7f8590, 0xb3b8c2, 0xdde0e8, 0xf8f9fc}};
static const SPlantRamp	gsCanaryWood = {6, {0x26140f, 0x45241a, 0x6a3a28, 0x8f5438, 0xb0744e, 0xcc966c}};
static const SPlantRamp	gsCherryWood = {6, {0x1c1014, 0x34202a, 0x4e343a, 0x6a4a4c, 0x866662, 0xa2847c}};
static const SPlantRamp	gsJacarandaWood = {6, {0x1e1614, 0x362822, 0x503c30, 0x6c5442, 0x8a6e56, 0xa68a70}};
static const SPlantRamp	gsOakWood = {6, {0x160c09, 0x2a1710, 0x412718, 0x5a3924, 0x755036, 0x946e50}};
static const SPlantRamp	gsPineWood = {6, {0x24120c, 0x44241a, 0x673a28, 0x8a5438, 0xac7450, 0xc8966e}};
static const SPlantRamp	gsPlaneWood = {6, {0x2c2c30, 0x4c4c50, 0x72727a, 0x9a9a9e, 0xbebeba, 0xdedccc}};
static const SPlantRamp	gsStinkWood = {6, {0x2b2627, 0x494142, 0x6d6462, 0x948a82, 0xb9ae9f, 0xd8cfbd}};
static const SPlantRamp	gsHackberryWood = {6, {0x262322, 0x423c3a, 0x645c58, 0x88807a, 0xaaa197, 0xc8bfb2}};
static const SPlantRamp	gsWillowWood = {6, {0x16161e, 0x2a2a34, 0x42404a, 0x5c5860, 0x7a7478, 0x98928e}};
static const SPlantRamp	gsBirchLush = {7, {0x0b2a12, 0x15431a, 0x26631d, 0x47861f, 0x78ab35, 0xa9cc4e, 0xd8e87a}};
static const SPlantRamp	gsBirchWell = {7, {0x16301a, 0x284a20, 0x446726, 0x66852f, 0x90a644, 0xb9c45f, 0xdcdc88}};
static const SPlantRamp	gsOakLush = {6, {0x0e2819, 0x183f1e, 0x28602a, 0x407c2f, 0x5d983c, 0x80ae50}};
static const SPlantRamp	gsOakWell = {6, {0x121f12, 0x203318, 0x344620, 0x4d5c29, 0x6b7338, 0x8a8b4e}};
static const SPlantRamp	gsOak2Lush = {6, {0x081a18, 0x0f2b26, 0x183e34, 0x285444, 0x416e58, 0x668a70}};
static const SPlantRamp	gsOak2Well = {6, {0x111f1b, 0x1d332b, 0x2f4638, 0x465a47, 0x627158, 0x828a6c}};
static const SPlantRamp	gsPlaneLush = {6, {0x102a12, 0x1b451b, 0x2c6224, 0x467f32, 0x6c9c46, 0x9aba64}};
static const SPlantRamp	gsPlaneWell = {6, {0x1c2e18, 0x304a22, 0x4a642e, 0x687e3c, 0x8c9a50, 0xb0b46e}};
static const SPlantRamp	gsCherryLush = {5, {0x18301a, 0x28491f, 0x40662b, 0x608338, 0x86a04c}};
static const SPlantRamp	gsCherryWell = {5, {0x20301c, 0x354a26, 0x506434, 0x707e44, 0x949a5a}};
static const SPlantRamp	gsCherryFlowersLush = {6, {0x5a1c3c, 0x8c305c, 0xb84a7c, 0xd86c9a, 0xec96b8, 0xf8c2d4}};
static const SPlantRamp	gsCherryFlowersWell = {6, {0x552440, 0x80385e, 0xa8547c, 0xc8769a, 0xdc9cb6, 0xecc4d0}};
static const SPlantRamp	gsCherryFlowersThin = {5, {0x443244, 0x645066, 0x86708a, 0xa690a8, 0xc4b0c2}};
static const SPlantRamp	gsWillowLush = {6, {0x26300e, 0x3e4c14, 0x5c6c1e, 0x7e8c2c, 0xa4ae46, 0xc8cc70}};
static const SPlantRamp	gsWillowWell = {6, {0x2c300f, 0x484a18, 0x666624, 0x868432, 0xa8a24c, 0xc6be72}};
static const SPlantRamp	gsGinkgoLush = {6, {0x6a300a, 0x9c4c0c, 0xc87010, 0xe8981a, 0xf8bc34, 0xfcdc70}};
static const SPlantRamp	gsGinkgoWell = {6, {0x66300f, 0x925014, 0xba7020, 0xd89234, 0xe8b050, 0xf0cc80}};
static const SPlantRamp	gsGinkgoThin = {5, {0x4c3420, 0x6e4e2c, 0x926c3c, 0xb48c52, 0xccac74}};
static const SPlantRamp	gsPoplarLush = {6, {0x0a2420, 0x10392a, 0x1c5430, 0x327234, 0x5c943c, 0x94bc50}};
static const SPlantRamp	gsPoplarWell = {6, {0x142822, 0x224030, 0x385a36, 0x56743e, 0x7c904a, 0xa4ae62}};
static const SPlantRamp	gsPineLush = {6, {0x0c2024, 0x143236, 0x20484a, 0x34625e, 0x527e74, 0x7c9e8e}};
static const SPlantRamp	gsPineWell = {6, {0x162624, 0x263a36, 0x3c524a, 0x586c5c, 0x7a8870, 0x9ea488}};
static const SPlantRamp	gsJacarandaLush = {6, {0x16281c, 0x21402a, 0x2f5a34, 0x447640, 0x5f9450, 0x86b06c}};
static const SPlantRamp	gsJacarandaThin = {5, {0x26301f, 0x3c4a2e, 0x566342, 0x727c56, 0x90966e}};
static const SPlantRamp	gsJacarandaFlowersLush = {7, {0x2e2350, 0x45347a, 0x5d489c, 0x7760b8, 0x9079cc, 0xab98de, 0xc9bcf0}};
static const SPlantRamp	gsJacarandaFlowersThin = {6, {0x30284a, 0x4c406a, 0x685a86, 0x8476a0, 0x9e92b6, 0xb8aecb}};
static const SPlantRamp	gsStinkwoodLush = {6, {0x12301f, 0x1c4527, 0x2c6033, 0x437c3e, 0x65994b, 0x94bb68}};
static const SPlantRamp	gsStinkwoodWell = {6, {0x1a3020, 0x294629, 0x405f33, 0x5b7a40, 0x7d9750, 0xa5b56f}};
static const SPlantRamp	gsHookThornLush = {6, {0x20301a, 0x34481f, 0x4e652b, 0x6c8439, 0x8ea34c, 0xb6c26c}};
static const SPlantRamp	gsHookThornWell = {6, {0x283020, 0x414a26, 0x5d6631, 0x7a8440, 0x9b9f55, 0xbbb775}};
static const SPlantRamp	gsHookThornThin = {5, {0x303020, 0x4c4a2c, 0x6a663a, 0x88824c, 0xa8a068}};
static const SPlantRamp	gsCanaryLush = {6, {0x0f2628, 0x183a35, 0x245244, 0x376b50, 0x55875c, 0x7ea672}};
static const SPlantRamp	gsCanaryWell = {6, {0x1a2c28, 0x29443a, 0x3d5b45, 0x577450, 0x78905f, 0x9ba878}};
static const SPlantRamp	gsCanaryThin = {5, {0x2a3328, 0x434e34, 0x5f6a42, 0x7e8653, 0xa0a26c}};
static const SPlantRamp	gsCanaryDying = {5, {0x3a2820, 0x5c4230, 0x7e5c3c, 0x9c7a4e, 0xb49a68}};
static const SPlantRamp	gsViburnumLush = {6, {0x0e2a1a, 0x173f22, 0x23582a, 0x357434, 0x54933f, 0x86b659}};
static const SPlantRamp	gsViburnumWell = {6, {0x1a2e1c, 0x294526, 0x3e5f30, 0x597a3c, 0x7a964c, 0xa2b46a}};
static const SPlantRamp	gsLillyPillyLush = {6, {0x171f1a, 0x26331f, 0x3a4b28, 0x546733, 0x748543, 0x9da65c}};
static const SPlantRamp	gsLillyPillyWell = {6, {0x222820, 0x373e26, 0x50582f, 0x6c723b, 0x8c8f4d, 0xb0ac68}};
static const SPlantRamp	gsLaurelLush = {6, {0x16271f, 0x243c2b, 0x385539, 0x536f49, 0x76905e, 0xa2b47e}};
static const SPlantRamp	gsLaurelWell = {6, {0x202c22, 0x34432f, 0x4b5a3c, 0x67744c, 0x879060, 0xabaf80}};
static const SPlantRamp	gsLaurelThin = {5, {0x2c3226, 0x474c34, 0x646843, 0x838556, 0xa5a271}};
static const SPlantRamp	gsHackberryLush = {6, {0x0e2c16, 0x173f1e, 0x245726, 0x387032, 0x568c40, 0x84b05a}};
static const SPlantRamp	gsHackberryWell = {6, {0x1a2e1b, 0x294322, 0x3f5c2c, 0x597639, 0x7a934a, 0xa1b068}};
static const SPlantRamp	gsKareeLush = {6, {0x182a16, 0x273e1e, 0x3b5629, 0x547036, 0x748e46, 0xa0b264}};
static const SPlantRamp	gsKareeWell = {6, {0x232d1c, 0x374224, 0x505c30, 0x6c763e, 0x8c9250, 0xb2b26e}};
static const SPlantRamp	gsBoxLush = {6, {0x0a2012, 0x12301a, 0x1e4a24, 0x306a30, 0x4a8a3c, 0x78ac54}};
static const SPlantRamp	gsBoxWell = {6, {0x182a1a, 0x283f24, 0x3f5a2c, 0x5d7838, 0x7d9648, 0xa2b064}};
static const SPlantRamp	gsPrivetLush = {6, {0x0c241c, 0x143828, 0x205638, 0x34764a, 0x549660, 0x84b880}};
static const SPlantRamp	gsPrivetWell = {6, {0x1a2c24, 0x2a4234, 0x415e42, 0x5f7c50, 0x809860, 0xa4b278}};
static const SPlantRamp	gsPlumbagoLush = {6, {0x16301c, 0x244a28, 0x386a34, 0x548a42, 0x78a856, 0xa4c674}};
static const SPlantRamp	gsPlumbagoWell = {6, {0x203420, 0x34502e, 0x4e6e3a, 0x6c8a48, 0x8fa65c, 0xb0bc78}};
static const SPlantRamp	gsPlumbagoFlowersLush = {6, {0x3a4a7c, 0x5468a0, 0x7890c4, 0x9cb4dc, 0xbcd0ee, 0xdce8f8}};
static const SPlantRamp	gsNumNumLush = {6, {0x0a2418, 0x103820, 0x1a5229, 0x2a6e34, 0x459040, 0x74b25a}};
static const SPlantRamp	gsNumNumWell = {6, {0x182c1c, 0x263f26, 0x3a5a30, 0x547640, 0x74924e, 0x9caa66}};
static const SPlantRamp	gsNumNumFlowersLush = {6, {0x7c8878, 0xa4ac9c, 0xc4cabc, 0xdce0d4, 0xeef0e8, 0xfafaf6}};
static const SPlantRamp	gsBarberryLush = {6, {0x1e0812, 0x3e0e1e, 0x681a2e, 0x962e42, 0xc04a54, 0xe07c74}};
static const SPlantRamp	gsBarberryWell = {6, {0x26101a, 0x461a24, 0x6a3034, 0x8c4a46, 0xae6a5e, 0xcc9484}};
static const SPlantRamp	gsBarberryThin = {5, {0x30201e, 0x4c3430, 0x685044, 0x846c58, 0xa28a70}};
static const SPlantRamp	gsHibiscusLush = {6, {0x0e2a16, 0x174220, 0x25602c, 0x3a8038, 0x5a9e48, 0x8abe60}};
static const SPlantRamp	gsHibiscusWell = {6, {0x1c301c, 0x2c4826, 0x446434, 0x60803e, 0x809a4e, 0xa4b266}};
static const SPlantRamp	gsHibiscusFlowersLush = {6, {0x5c0c14, 0x8c1420, 0xb8202c, 0xdc3a3c, 0xf0665c, 0xf8a08c}};
static const SPlantRamp	gsCanaryDead = {6, {0x241813, 0x3e2a22, 0x5e4336, 0x7d5e4b, 0x9c7c64, 0xb89c82}};

static const SPlantRamp	gsRubberLush = {6, {0x0a201a, 0x123428, 0x1c4e34, 0x2e6c40, 0x4c8e50, 0x86b878}};
static const SPlantRamp	gsRubberWood = {5, {0x241a16, 0x3c2c24, 0x584236, 0x745a48, 0x90745e}};
static const SPlantRamp	gsFernLush = {6, {0x12301a, 0x1e4a22, 0x306a2c, 0x4c8a38, 0x74aa48, 0xa4cc66}};
static const SPlantRamp	gsGlowLush = {6, {0x0e5850, 0x1a8470, 0x30b08c, 0x58d6a8, 0x8cf0c8, 0xccffe8}};
static const SPlantRamp	gsGlowWood = {5, {0x2c2228, 0x4a3838, 0x6e544c, 0x927464, 0xb49480}};

static const SPlantSize	gsLarge = {128, 144, 140, 13, 1};
static const SPlantSize	gsLarger = {166, 187, 182, 13, 1.3};
static const SPlantSize	gsLargest = {204, 230, 224, 13, 1.6};
static const SPlantSize	gsStreet = {60, 88, 82, 7, 1};
static const SPlantSize	gsShrub = {60, 60, 54, 4, 1};


#define NUM_GROWN_TREES	(sizeof(gasGrownTrees) / sizeof(gasGrownTrees[0]))


static const char* const	gaszStages[PLANT_STAGES] = {"lush", "well", "thin", "dying", "dead"};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBlue(int32 r, int32 g, int32 b)
{
	return (b > g * 1.02) && (b > r * 1.05);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPink(int32 r, int32 g, int32 b)
{
	return (b > g * 1.02) && (r > g * 1.05);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsViolet(int32 r, int32 g, int32 b)
{
	return (b > r * 1.02) && (b > g);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsWhite(int32 r, int32 g, int32 b)
{
	return (Lesser(Lesser(r, g), b) > 120) && (Greater(Greater(r, g), b) < Lesser(Lesser(r, g), b) * 1.35);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsRed(int32 r, int32 g, int32 b)
{
	return (r > g * 1.6) && (r > 90);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCrimson(int32 r, int32 g, int32 b)
{
	return r > g * 1.5;
}


//They're young trees, to one scale with the city's people, who are 46 pixels high and 1.75 metres: 26 pixels to a metre.  A grown plane would be 790.  The larger
//kinds have been made a little larger and the smaller ones a little smaller, each by a random amount.  Leaves are three or four times as long as real ones, so that
//each shows, and a tree's as old as it has to be for them to fill its crown.  The large ones come in three sizes, but not those on pavements, which have no room.
static const SGrownTree	gasGrownTrees[] =
{
	{"birch", "--kind birch --seed 2 --thickness 2.07 --leaf-size 1.62", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 124, false, 6, 5, .3,
		{{&gsBirchLush, &gsBirchWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsSilver, &gsDead, NULL, NULL, PY_Dying, true}},
	{"birch 2", "--kind birch --seed 5 --thickness 2.07 --leaf-size 1.93", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 108, false, 6, 5, .3,
		{{&gsBirchLush, &gsBirchWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsSilver, &gsDead, NULL, NULL, PY_Dying, true}},
	{"jacaranda", "--kind jacaranda --seed 2 --branch-angle 40 --thickness 1.71 --leaf-size 2 --flower-size 1.35", {&gsLarge, &gsLarger, &gsLargest}, {6, 7, 9}, 104, false, 6, 5, .3,
		{{&gsJacarandaLush, &gsJacarandaLush, &gsJacarandaThin, &gsStraw}, {&gsJacarandaFlowersLush, &gsJacarandaFlowersLush, &gsJacarandaFlowersThin, &gsStraw}, &gsJacarandaWood, &gsJacarandaWood, IsViolet, NULL, PY_Dying, false}},
	{"stinkwood", "--kind white-stinkwood --seed 1 --thickness 1.5 --leaf-size 2", {&gsLarge, &gsLarger, &gsLargest}, {5, 7, 9}, 101, false, 6, 5, .3,
		{{&gsStinkwoodLush, &gsStinkwoodWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsStinkWood, &gsStinkWood, NULL, NULL, PY_Dying, false}},
	{"hook thorn", "--kind hook-thorn --seed 2 --thickness 1.44 --leaf-size 2.34", {&gsLarge, &gsLarger, &gsLargest}, {6, 7, 9}, 73, false, 6, 5, .3,
		{{&gsHookThornLush, &gsHookThornWell, &gsHookThornThin, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"canary pine", "--kind canary-pine --seed 2 --thickness 1.44 --leaf-size 3.8", {&gsLarge, &gsLarger, &gsLargest}, {8, 10, 12}, 140, false, 6, 5, .3,
		{{&gsCanaryLush, &gsCanaryWell, &gsCanaryThin, &gsCanaryDying}, {NULL, NULL, NULL, NULL}, &gsCanaryWood, &gsCanaryDead, NULL, NULL, PY_Dying, false}},
	{"viburnum", "--kind sweet-viburnum --seed 3 --thickness 1.35 --leaf-size 2.3", {&gsLarge, &gsLarger, &gsLargest}, {4, 5, 6}, 49, true, 6, 5, .3,
		{{&gsViburnumLush, &gsViburnumWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"lilly pilly", "--kind lilly-pilly --seed 2 --thickness 1.35 --leaves 5 --leaf-years 4 --leaf-size 2.4", {&gsLarge, &gsLarger, &gsLargest}, {4, 5, 6}, 78, true, 6, 5, .3,
		{{&gsLillyPillyLush, &gsLillyPillyWell, &gsHookThornThin, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"laurel", "--kind bay --seed 3 --thickness 1.35 --leaf-years 4 --leaf-size 2.4", {&gsLarge, &gsLarger, &gsLargest}, {4, 5, 6}, 72, true, 6, 5, .3,
		{{&gsLaurelLush, &gsLaurelWell, &gsLaurelThin, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"hackberry", "--kind chinese-hackberry --seed 11 --thickness 1.5 --leaf-size 2", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 112, false, 6, 5, .3,
		{{&gsHackberryLush, &gsHackberryWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsHackberryWood, &gsHackberryWood, NULL, NULL, PY_Thin, false}},
	{"karee", "--kind karee --seed 4 --branch-angle 52 --rise 0.02 --thickness 1.6 --leaf-size 3.2 --leaf-droop 1.8", {&gsLarge, &gsLarger, &gsLargest}, {7, 9, 11}, 84, false, 6, 5, .3,
		{{&gsKareeLush, &gsKareeWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Thin, false}},
	{"oak", "--kind oak --seed 15 --thickness 1.5 --leaf-size 2.2", {&gsLarge, &gsLarger, &gsLargest}, {7, 9, 11}, 126, false, 6, 5, .3,
		{{&gsOakLush, &gsOakWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}, &gsOakWood, &gsDead, NULL, NULL, PY_Dying, false}},
	{"oak 2", "--kind oak --seed 21 --thickness 1.44 --leaf-size 2.19", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 111, false, 6, 5, .3,
		{{&gsOak2Lush, &gsOak2Well, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}, &gsOakWood, &gsDead, NULL, NULL, PY_Dying, false}},
	{"plane", "--kind plane --seed 1 --thickness 1.44 --leaf-size 3.17", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 131, false, 6, 5, .3,
		{{&gsPlaneLush, &gsPlaneWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}, &gsPlaneWood, &gsDead, NULL, NULL, PY_Dying, false}},
	{"plane 2", "--kind plane --seed 22 --thickness 1.44 --leaf-size 3.78", {&gsLarge, &gsLarger, &gsLargest}, {7, 9, 11}, 131, false, 6, 5, .3,
		{{&gsPlaneLush, &gsPlaneWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}, &gsPlaneWood, &gsDead, NULL, NULL, PY_Dying, false}},
	{"cherry", "--kind cherry --seed 8 --thickness 1.62 --leaf-size 1.4 --blossom 7 --flower-size 1.2", {&gsLarge, &gsLarger, &gsLargest}, {6, 7, 9}, 81, false, 6, 5, .3,
		{{&gsCherryLush, &gsCherryWell, &gsSage, &gsStraw}, {&gsCherryFlowersLush, &gsCherryFlowersWell, &gsCherryFlowersThin, &gsStraw}, &gsCherryWood, &gsDead, IsPink, NULL, PY_Dying, false}},
	{"willow", "--kind willow --seed 18 --branch-angle 60 --rise 0 --growth 1.8 --shedding 0.3 --thickness 2.7 --leaves 8 --leaf-years 1 --leaf-size 4.8 --leaf-angle 85 --leaf-droop 2.4 --leaf-width 0.32 --leaflets 20", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 109, false, 60, 5, .3,
		{{&gsWillowLush, &gsWillowWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsWillowWood, &gsDead, NULL, NULL, PY_Thin, false}},
	{"ginkgo", "--kind ginkgo --seed 2 --thickness 1.62 --leaf-size 1.72", {&gsLarge, &gsLarger, &gsLargest}, {5, 6, 8}, 128, false, 6, 5, .3,
		{{&gsGinkgoLush, &gsGinkgoWell, &gsGinkgoThin, &gsRust}, {NULL, NULL, NULL, NULL}, &gsGrey, &gsDead, NULL, NULL, PY_Always, false}},
	{"poplar", "--kind poplar --seed 3 --thickness 1.62 --leaf-size 2.06", {&gsLarge, &gsLarger, &gsLargest}, {4, 6, 7}, 140, false, 6, 5, .3,
		{{&gsPoplarLush, &gsPoplarWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsGrey, &gsDead, NULL, NULL, PY_Dying, false}},
	{"pine", "--kind pine --seed 21 --thickness 1.17 --leaf-size 1.95", {&gsLarge, &gsLarger, &gsLargest}, {6, 8, 10}, 128, false, 6, 5, .3,
		{{&gsPineLush, &gsPineWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}, &gsPineWood, &gsDead, NULL, NULL, PY_Dying, false}},
	{"street cherry", "--kind cherry --seed 4 --branch-angle 40 --thickness 1.98 --leaf-size 1.4 --blossom 7 --flower-size 1.1", {&gsStreet}, {6}, 59, false, 6, 5, .3,
		{{&gsCherryLush, &gsCherryWell, &gsSage, &gsStraw}, {&gsCherryFlowersLush, &gsCherryFlowersWell, &gsCherryFlowersThin, &gsStraw}, &gsCherryWood, &gsDead, IsPink, NULL, PY_Dying, false}},
	{"street ginkgo", "--kind ginkgo --seed 7 --thickness 1.98 --leaf-size 2.26", {&gsStreet}, {6}, 80, false, 6, 5, .3,
		{{&gsGinkgoLush, &gsGinkgoWell, &gsGinkgoThin, &gsRust}, {NULL, NULL, NULL, NULL}, &gsGrey, &gsDead, NULL, NULL, PY_Always, false}},
	{"street hook thorn", "--kind hook-thorn --seed 12 --thickness 1.8 --leaf-size 2.89", {&gsStreet}, {5}, 47, false, 6, 5, .3,
		{{&gsHookThornLush, &gsHookThornWell, &gsHookThornThin, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"street jacaranda", "--kind jacaranda --seed 11 --branch-angle 35 --thickness 1.98 --leaf-size 2.2 --flower-size 1.4", {&gsStreet}, {5}, 69, false, 6, 5, .3,
		{{&gsJacarandaLush, &gsJacarandaLush, &gsJacarandaThin, &gsStraw}, {&gsJacarandaFlowersLush, &gsJacarandaFlowersLush, &gsJacarandaFlowersThin, &gsStraw}, &gsJacarandaWood, &gsJacarandaWood, IsViolet, NULL, PY_Dying, false}},
	{"street plane", "--kind plane --seed 7 --branch-angle 30 --thickness 1.71 --leaf-size 3.2", {&gsStreet}, {6}, 78, false, 6, 5, .3,
		{{&gsPlaneLush, &gsPlaneWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}, &gsPlaneWood, &gsDead, NULL, NULL, PY_Dying, false}},
	{"street stinkwood", "--kind white-stinkwood --seed 11 --thickness 1.98 --leaf-size 2.28", {&gsStreet}, {5}, 60, false, 6, 5, .3,
		{{&gsStinkwoodLush, &gsStinkwoodWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsStinkWood, &gsStinkWood, NULL, NULL, PY_Dying, false}},
	{"street hackberry", "--kind chinese-hackberry --seed 9 --branch-angle 45 --thickness 1.98 --leaf-size 2.2", {&gsStreet}, {6}, 62, false, 6, 5, .3,
		{{&gsHackberryLush, &gsHackberryWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsHackberryWood, &gsHackberryWood, NULL, NULL, PY_Thin, false}},
	{"street karee", "--kind karee --seed 20 --trunk 0.55 --branch-angle 36 --rise 0.05 --thickness 2 --leaf-size 3 --leaf-droop 1.6", {&gsStreet}, {6}, 66, false, 6, 5, .3,
		{{&gsKareeLush, &gsKareeWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Thin, false}},
	{"plumbago shrub", "--kind plumbago --seed 5 --thickness 1 --leaf-size 2 --flower-size 0.8", {&gsShrub}, {4}, 36, true, 6, 0, .12,
		{{&gsPlumbagoLush, &gsPlumbagoWell, &gsSage, &gsStraw}, {&gsPlumbagoFlowersLush, &gsPlumbagoFlowersLush, &gsPlumbagoFlowersLush, NULL}, &gsBrown, &gsBrown, IsBlue, NULL, PY_Dying, false}},
	{"num num shrub", "--kind num-num --seed 8 --thickness 1 --leaves 4 --leaf-years 3 --leaf-size 2.4 --flower-size 1.8", {&gsShrub}, {5}, 32, true, 6, 0, .12,
		{{&gsNumNumLush, &gsNumNumWell, &gsSage, &gsStraw}, {&gsNumNumFlowersLush, &gsNumNumFlowersLush, &gsNumNumFlowersLush, NULL}, &gsBrown, &gsBrown, IsWhite, NULL, PY_Dying, false}},
	{"barberry shrub", "--kind barberry --seed 8 --thickness 1 --buds 4 --leaves 5 --leaf-years 2 --leaf-size 2", {&gsShrub}, {3}, 28, true, 6, 0, .12,
		{{&gsBarberryLush, &gsBarberryWell, &gsBarberryThin, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, IsCrimson, PY_Dying, false}},
	{"hibiscus shrub", "--kind hibiscus --seed 1 --thickness 1 --leaf-size 1.7 --flower-size 0.8", {&gsShrub}, {5}, 40, true, 6, 0, .12,
		{{&gsHibiscusLush, &gsHibiscusWell, &gsSage, &gsStraw}, {&gsHibiscusFlowersLush, &gsHibiscusFlowersLush, &gsHibiscusFlowersLush, NULL}, &gsBrown, &gsBrown, IsRed, NULL, PY_Dying, false}},
	{"box shrub", "--kind box --seed 3 --thickness 1 --clip-height 5 --clip-width 5.8 --clip-round 1 --leaves 5 --leaf-years 4 --leaf-size 1.8", {&gsShrub}, {6}, 30, true, 6, 0, .12,
		{{&gsBoxLush, &gsBoxWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
};


//The first three are clipped, round on top, and the others grow as they like.
static const SGrownHedge	gasGrownHedges[] =
{
	{"box", "--kind box --seed 3 --clip-height 7 --clip-width 5 --clip-round 1 --age 7 --leaves 5 --leaf-years 4 --leaf-size 1.8 --row-apart 6", 2,
		{{&gsBoxLush, &gsBoxWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"barberry", "--kind barberry --seed 8 --clip-height 6 --clip-width 4.2 --clip-round 1 --age 5 --buds 4 --leaves 5 --leaf-years 2 --leaf-size 2 --row-apart 6", 2,
		{{&gsBarberryLush, &gsBarberryWell, &gsBarberryThin, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, IsCrimson, PY_Dying, false}},
	{"privet", "--kind privet --clip-height 8 --clip-width 5.2 --clip-round 1 --age 9 --buds 4 --blossom 0 --leaf-size 1.3 --leaf-width 0.7 --row-apart 5", 2,
		{{&gsPrivetLush, &gsPrivetWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"plumbago", "--kind plumbago --seed 5 --age 5 --leaf-size 2 --flower-size 1.2 --row-apart 9", 2,
		{{&gsPlumbagoLush, &gsPlumbagoWell, &gsSage, &gsStraw}, {&gsPlumbagoFlowersLush, &gsPlumbagoFlowersLush, &gsPlumbagoFlowersLush, NULL}, &gsBrown, &gsBrown, IsBlue, NULL, PY_Dying, false}},
	{"num num", "--kind num-num --seed 8 --age 5 --leaves 4 --leaf-years 3 --leaf-size 2.2 --flower-size 1.8 --row-apart 7", 2,
		{{&gsNumNumLush, &gsNumNumWell, &gsSage, &gsStraw}, {&gsNumNumFlowersLush, &gsNumNumFlowersLush, &gsNumNumFlowersLush, NULL}, &gsBrown, &gsBrown, IsWhite, NULL, PY_Dying, false}},
	{"hibiscus", "--kind hibiscus --seed 1 --age 5 --leaf-size 1.7 --flower-size 0.9 --row-apart 7", 2,
		{{&gsHibiscusLush, &gsHibiscusWell, &gsSage, &gsStraw}, {&gsHibiscusFlowersLush, &gsHibiscusFlowersLush, &gsHibiscusFlowersLush, NULL}, &gsBrown, &gsBrown, IsRed, NULL, PY_Dying, false}},
};


//A box that's clipped round stands in pots as well as in planters.
static const SGrownPot	gasGrownPots[] =
{
	{"rubber plant", "--kind rubber-plant --seed 3 --leaves 13 --leaf-size 0.42 --leaf-width 0.55 --thickness 0.02", 38, .30, false,
		{{&gsRubberLush, &gsRubberLush, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsRubberWood, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"fern", "--kind boston-fern --seed 1", 15, .30, false,
		{{&gsFernLush, &gsFernLush, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"bonsai", "--kind hook-thorn --seed 8 --age 7 --thickness 3.4 --leaf-size 4", 21, .30, false,
		{{&gsGlowLush, &gsGlowLush, &gsGlowLush, &gsGlowLush}, {NULL, NULL, NULL, NULL}, &gsGlowWood, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"clipped box", "--kind box --seed 3 --age 5 --thickness 1 --clip-height 5 --clip-width 5 --clip-round 1 --leaves 4 --leaf-years 3 --leaf-size 2.8", 20, .12, false,
		{{&gsBoxLush, &gsBoxWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"small clipped box", "--kind box --seed 5 --age 5 --thickness 1 --clip-height 4 --clip-width 4 --clip-round 1 --leaves 4 --leaf-years 3 --leaf-size 2.8", 15, .12, false,
		{{&gsPrivetLush, &gsPrivetWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsBrown, &gsBrown, NULL, NULL, PY_Dying, false}},
	{"sapling", "--kind white-stinkwood --seed 12 --age 6 --trunk 0.62 --shedding 0.6 --shade 0.35 --branch-angle 52 --thickness 1.8 --leaf-size 2.6", 58, .30, true,
		{{&gsStinkwoodLush, &gsStinkwoodLush, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}, &gsStinkWood, &gsStinkWood, NULL, NULL, PY_Dying, false}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 NumTreeSizes(const SGrownTree* psTree)
{
	int32	iSizes;

	for (iSizes = 0; (iSizes < TREE_SIZES) && (psTree->apsSizes[iSizes] != NULL); iSizes++)
	{
	}
	return iSizes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumSizedTrees(void)
{
	int32	iTrees;
	size	ui;

	iTrees = 0;
	for (ui = 0; ui < NUM_GROWN_TREES; ui++)
	{
		iTrees += NumTreeSizes(&gasGrownTrees[ui]);
	}
	return iTrees;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* FindTreeNumber(const char* szName)
{
	const char*	szEnd;
	const char*	szNumber;

	szEnd = szName + strlen(szName);
	for (szNumber = szEnd; (szNumber > szName) && (szNumber[-1] >= '0') && (szNumber[-1] <= '9'); szNumber--)
	{
	}
	return ((szNumber < szEnd) && (szNumber > szName) && (szNumber[-1] == ' ')) ? szNumber - 1 : szEnd;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsSameKind(const char* szOne, const char* szOther)
{
	size	uiLength;

	uiLength = FindTreeNumber(szOne) - szOne;
	return (uiLength == (size)(FindTreeNumber(szOther) - szOther)) && (strncmp(szOne, szOther, uiLength) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void NameTree(CChars* pszDest, const SGrownTree* psTree, int32 iSize)
{
	const char*	szNumber;
	int32		iNumber;
	size		ui;

	szNumber = FindTreeNumber(psTree->szName);
	iNumber = (szNumber[0] == 0) ? 1 : atoi(szNumber);
	for (ui = 0; ui < NUM_GROWN_TREES; ui++)
	{
		iNumber += IsSameKind(gasGrownTrees[ui].szName, psTree->szName) ? iSize : 0;
	}
	pszDest->Init(psTree->szName, 0, (size)(szNumber - psTree->szName));
	if (iNumber > 1)
	{
		pszDest->Append(" ")->Append(iNumber);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetSizedTree(SSizedTree* psDest, int32 iTree)
{
	const SGrownTree*	psTree;

	psTree = gasGrownTrees;
	while (iTree >= NumTreeSizes(psTree))
	{
		iTree -= NumTreeSizes(psTree);
		psTree++;
	}
	NameTree(&psDest->szName, psTree, iTree);
	psDest->psTree = psTree;
	psDest->psSize = psTree->apsSizes[iTree];
	psDest->iAge = psTree->aiAges[iTree];
	psDest->iHigh = PyRound(psTree->iHigh * psDest->psSize->fTimes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGrownTree* FindGrownTree(const char* szName)
{
	const SGrownTree*	psTree;
	SSizedTree			sTree;
	int32				i;

	psTree = NULL;
	for (i = 0; i < NumSizedTrees(); i++)
	{
		GetSizedTree(&sTree, i);
		psTree = sTree.szName.Equals(szName) ? sTree.psTree : psTree;
		sTree.szName.Kill();
	}
	return psTree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumGrownHedges(void)
{
	return (int32)(sizeof(gasGrownHedges) / sizeof(gasGrownHedges[0]));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGrownHedge* GetGrownHedge(int32 iHedge)
{
	return &gasGrownHedges[iHedge];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGrownHedge* FindGrownHedge(const char* szName)
{
	int32	i;

	for (i = 0; i < NumGrownHedges(); i++)
	{
		if (strcmp(gasGrownHedges[i].szName, szName) == 0)
		{
			return &gasGrownHedges[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetPlantStageName(int32 iStage)
{
	return gaszStages[iStage];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumGrownPots(void) { return (int32)(sizeof(gasGrownPots) / sizeof(gasGrownPots[0])); }
const SGrownPot* GetGrownPot(int32 iPot) { return &gasGrownPots[iPot]; }

