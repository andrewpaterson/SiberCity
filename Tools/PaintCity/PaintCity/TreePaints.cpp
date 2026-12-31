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
#include <string.h>
#include "TreePaints.h"


//The city's dusk halves how much lighter than 84 of 255 anything is, so the tones are further apart here than they're seen.  The darkest leaves can't be much
//darker than the grass is at night, or they look like holes in the tree.
static const STreeLeaves	gsBirchLush = {{0x143a24, 0x24562c, 0x548c34, 0x9ed04e}, 0xc6ec70};
static const STreeLeaves	gsBirchWell = {{0x163022, 0x345624, 0x72963a, 0xb4cc5c}, 0xcee27c};
static const STreeLeaves	gsSage = {{0x1c2a20, 0x3c4a2a, 0x647640, 0x8ea05c}, 0xaabc70};
static const STreeLeaves	gsStraw = {{0x22221c, 0x513f2b, 0x866b48, 0xa88c62}, 0xc6b285};
static const STreeLeaves	gsOakLush = {{0x0f2b1b, 0x173d1d, 0x275826, 0x447731}, 0x628d48};
static const STreeLeaves	gsOakWell = {{0x172918, 0x2d3f1d, 0x485827, 0x6b7338}, 0x83894d};
static const STreeLeaves	gsRust = {{0x34221a, 0x583120, 0x75462c, 0x95623e}, 0xa67b53};
static const STreeLeaves	gsOak2Lush = {{0x0e2a25, 0x163a31, 0x265344, 0x42705a}, 0x61876a};
static const STreeLeaves	gsOak2Well = {{0x152924, 0x293f33, 0x415644, 0x627158}, 0x7b8868};
static const STreeLeaves	gsPlaneLush = {{0x14351a, 0x265821, 0x41792f, 0x6c9c46}, 0x84ac59};
static const STreeLeaves	gsPlaneWell = {{0x21381f, 0x415b2a, 0x627939, 0x8c9a50}, 0x9eaa62};
static const STreeLeaves	gsCherryLush = {{0x1b371e, 0x305223, 0x486d2e, 0x68893c}, 0x809c51};
static const STreeLeaves	gsCherryWell = {{0x233721, 0x3e522a, 0x586a38, 0x798649}, 0x8e995c};
static const STreeLeaves	gsWillowLush = {{0x2b3a15, 0x52611a, 0x778629, 0xa4ae46}, 0xb3bb59};
static const STreeLeaves	gsWillowWell = {{0x313917, 0x5c5c20, 0x807e2f, 0xa8a24c}, 0xb6b15e};
static const STreeLeaves	gsGinkgoLush = {{0x6c3a10, 0xb9630f, 0xe29018, 0xf8bc34}, 0xf9c74a};
static const STreeLeaves	gsGinkgoWell = {{0x663c16, 0xac651c, 0xd28b30, 0xe8b050}, 0xecbd62};
static const STreeLeaves	gsGinkgoThin = {{0x4b3a25, 0x7a5831, 0x9a7441, 0xb99259}, 0xc4a469};
static const STreeLeaves	gsPoplarLush = {{0x0d2e25, 0x184b2e, 0x2e6c33, 0x5c943c}, 0x76a551};
static const STreeLeaves	gsPoplarWell = {{0x193228, 0x305134, 0x506f3c, 0x7c904a}, 0x91a25d};
static const STreeLeaves	gsPineLush = {{0x10292c, 0x1c4043, 0x305d5a, 0x527e74}, 0x6e9380};
static const STreeLeaves	gsPineWell = {{0x1b2f2c, 0x344a43, 0x526758, 0x7a8870}, 0x8f9b7c};
static const STreeLeaves	gsJacarandaLush = {{0x193224, 0x2a5130, 0x40703e, 0x5f9450}, 0x79a562};
static const STreeLeaves	gsJacarandaThin = {{0x283725, 0x445234, 0x5d6947, 0x7b855d}, 0x90986d};
static const STreeLeaves	gsStinkwoodLush = {{0x153724, 0x26572f, 0x3e763c, 0x65994b}, 0x7ea95d};
static const STreeLeaves	gsStinkwoodWell = {{0x1e3825, 0x385630, 0x56753d, 0x7d9750}, 0x92a862};
static const STreeLeaves	gsHookThornLush = {{0x25381e, 0x455b27, 0x667e36, 0x8ea34c}, 0xa0b25e};
static const STreeLeaves	gsHookThornWell = {{0x2d3924, 0x535c2d, 0x747e3d, 0x9b9f55}, 0xabae66};
static const STreeLeaves	gsHookThornThin = {{0x323725, 0x565330, 0x716d3e, 0x908952}, 0xa19c63};
static const STreeLeaves	gsCanaryLush = {{0x132f2d, 0x204a3f, 0x33664e, 0x55875c}, 0x709a6c};
static const STreeLeaves	gsCanaryWell = {{0x1e352f, 0x365341, 0x526f4e, 0x78905f}, 0x8ea26e};
static const STreeLeaves	gsCanaryThin = {{0x2d3a2b, 0x4c5738, 0x667146, 0x868d59}, 0x999f69};
static const STreeLeaves	gsCanaryDying = {{0x3c3126, 0x674a34, 0x856340, 0xa18153}, 0xb09565};
static const STreeLeaves	gsViburnumLush = {{0x11301c, 0x1d4c26, 0x337133, 0x599642}, 0x72a84f};
static const STreeLeaves	gsViburnumWell = {{0x1e351f, 0x34522b, 0x56773b, 0x7e994f}, 0x92a85e};
static const STreeLeaves	gsLillyPillyLush = {{0x1c251c, 0x303f24, 0x516432, 0x788846}, 0x8d9952};
static const STreeLeaves	gsLillyPillyWell = {{0x282f22, 0x444b2a, 0x696f3a, 0x909250}, 0xa2a05d};
static const STreeLeaves	gsLaurelLush = {{0x1a2d23, 0x2e4832, 0x506c47, 0x7a9461}, 0x90a671};
static const STreeLeaves	gsLaurelWell = {{0x263326, 0x404e36, 0x64714a, 0x8b9363}, 0x9da373};
static const STreeLeaves	gsLaurelThin = {{0x323829, 0x565a3c, 0x7a7f51, 0x9d9a6a}, 0xada97a};
static const STreeLeaves	gsHackberryLush = {{0x113219, 0x1f4f23, 0x346b30, 0x568c40}, 0x6e9f4e};
static const STreeLeaves	gsHackberryWell = {{0x1f351d, 0x375328, 0x547136, 0x7a934a}, 0x8fa25a};
static const STreeLeaves	gsKareeLush = {{0x1d3119, 0x344e25, 0x4f6b33, 0x748e46}, 0x8ba156};
static const STreeLeaves	gsKareeWell = {{0x2a341f, 0x47532c, 0x66713b, 0x8c9250}, 0xa0a360};

static const STreeFlowers	gsCherryFlowersLush = {{0x5a1c3c, 0x8c305c, 0xb84a7c, 0xd86c9a, 0xec96b8, 0xf8c2d4}, {{0x5f2744, 0xa94171, 0xd26594, 0xec96b8}, 0xefa7b9}};
static const STreeFlowers	gsCherryFlowersWell = {{0x552440, 0x80385e, 0xa8547c, 0xc8769a, 0xdc9cb6, 0xecc4d0}, {{0x582d47, 0x9a4a72, 0xc26f94, 0xdc9cb6}, 0xe2acb7}};
static const STreeFlowers	gsCherryFlowersThin = {{0x443244, 0x645066, 0x86708a, 0xa690a8, 0xc4b0c2}, {{0x443a49, 0x6f5a72, 0x8e7891, 0xac96ad}, 0xb9a7b0}};
static const STreeFlowers	gsJacarandaFlowersLush = {{0x2e2350, 0x45347a, 0x5d489c, 0x7760b8, 0x9079cc, 0xab98de, 0xc9bcf0}, {{0x332d5c, 0x5d489b, 0x8069bf, 0xa692da}, 0xb4a3d6}};
static const STreeFlowers	gsJacarandaFlowersThin = {{0x30284a, 0x4c406a, 0x685a86, 0x8476a0, 0x9e92b6, 0xb8aecb}, {{0x353250, 0x5e517c, 0x7e709b, 0x9e92b6}, 0xaea3b7}};

static const STreeWood	gsSilver = {{0x23262e, 0x4a4e58, 0x7f8590, 0xb3b8c2, 0xdde0e8, 0xf8f9fc}, {0x4a4e58, 0x8c929e, 0xc4c8d2, 0xf6f7fa}, 0x10141a, {120, 175, 222}, TB_Bars, 2};
static const STreeWood	gsOakWood = {{0x160c09, 0x2a1710, 0x412718, 0x5a3924, 0x755036, 0x946e50}, {0x2a1710, 0x412718, 0x5d3b26, 0x7d583c}, 0x160c09, {37, 55, 76}, TB_Furrows, 1};
static const STreeWood	gsPlaneWood = {{0x2c2c30, 0x4c4c50, 0x72727a, 0x9a9a9e, 0xbebeba, 0xdedccc}, {0x4c4c50, 0x72727a, 0x9e9ea1, 0xc6c6be}, 0x2c2c30, {96, 135, 172}, TB_Patches, 1};
static const STreeWood	gsCherryWood = {{0x1c1014, 0x34202a, 0x4e343a, 0x6a4a4c, 0x866662, 0xa2847c}, {0x34202a, 0x4e343a, 0x6d4d4e, 0x8d6e68}, 0x1c1014, {50, 72, 97}, TB_Bars, 1};
static const STreeWood	gsWillowWood = {{0x16161e, 0x2a2a34, 0x42404a, 0x5c5860, 0x7a7478, 0x98928e}, {0x2a2a34, 0x42404a, 0x5f5b62, 0x827c7e}, 0x16161e, {54, 78, 104}, TB_Furrows, 1};
static const STreeWood	gsPineWood = {{0x24120c, 0x44241a, 0x673a28, 0x8a5438, 0xac7450, 0xc8966e}, {0x44241a, 0x673a28, 0x8d573a, 0xb37c58}, 0x24120c, {57, 83, 113}, TB_Patches, 1};
static const STreeWood	gsStinkWood = {{0x2b2627, 0x494142, 0x6d6462, 0x948a82, 0xb9ae9f, 0xd8cfbd}, {0x494142, 0x6d6462, 0x988e85, 0xc1b6a6}, 0x2b2627, {85, 121, 158}, TB_Plain, 1};
static const STreeWood	gsHackberryWood = {{0x262322, 0x423c3a, 0x645c58, 0x88807a, 0xaaa197, 0xc8bfb2}, {0x423c3a, 0x645c58, 0x8b837d, 0xb2a89e}, 0x262322, {77, 111, 146}, TB_Plain, 1};
static const STreeWood	gsCanaryWood = {{0x26140f, 0x45241a, 0x6a3a28, 0x8f5438, 0xb0744e, 0xcc966c}, {0x45241a, 0x6a3a28, 0x92573a, 0xb77c56}, 0x26140f, {58, 85, 114}, TB_Patches, 1};
static const STreeWood	gsJacarandaWood = {{0x1e1614, 0x362822, 0x503c30, 0x6c5442, 0x8a6e56, 0xa68a70}, {0x362822, 0x503c30, 0x6f5744, 0x91755c}, 0x1e1614, {54, 77, 102}, TB_Furrows, 1};
static const STreeWood	gsBrown = {{0x1c1416, 0x33262a, 0x4c3a38, 0x69524a, 0x8a6f60, 0xa68c78}, {0x33262a, 0x4c3a38, 0x6c554c, 0x917666}, 0x1c1416, {53, 76, 103}, TB_Furrows, 1};
static const STreeWood	gsGrey = {{0x241c1c, 0x3c3230, 0x574a46, 0x746660, 0x92847c, 0xaea298}, {0x3c3230, 0x574a46, 0x776963, 0x998c83}, 0x241c1c, {65, 92, 120}, TB_Furrows, 1};


static const STreePaint	gasTreePaints[] =
{
	{"birch", &gsSilver, TL_Pointed, 3, 5, 15.3, false, .30, {&gsBirchLush, &gsBirchWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"birch 2", &gsSilver, TL_Pointed, 3, 5, 15.3, false, .30, {&gsBirchLush, &gsBirchWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"jacaranda", &gsJacarandaWood, TL_Pointed, 2, 4, 18, false, .30, {&gsJacarandaLush, &gsJacarandaLush, &gsJacarandaThin, &gsStraw}, {&gsJacarandaFlowersLush, &gsJacarandaFlowersLush, &gsJacarandaFlowersThin, NULL}},
	{"stinkwood", &gsStinkWood, TL_Pointed, 3, 5, 18, false, .30, {&gsStinkwoodLush, &gsStinkwoodWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"hook thorn", &gsBrown, TL_Pointed, 2, 4, 15.3, false, .30, {&gsHookThornLush, &gsHookThornWell, &gsHookThornThin, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"canary pine", &gsCanaryWood, TL_Needle, 4, 6, 18, false, .30, {&gsCanaryLush, &gsCanaryWell, &gsCanaryThin, &gsCanaryDying}, {NULL, NULL, NULL, NULL}},
	{"viburnum", &gsBrown, TL_Pointed, 3, 5, 15.3, false, .30, {&gsViburnumLush, &gsViburnumWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"lilly pilly", &gsBrown, TL_Pointed, 3, 5, 15.3, false, .30, {&gsLillyPillyLush, &gsLillyPillyWell, &gsHookThornThin, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"laurel", &gsBrown, TL_Pointed, 3, 5, 15.3, false, .30, {&gsLaurelLush, &gsLaurelWell, &gsLaurelThin, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"hackberry", &gsHackberryWood, TL_Pointed, 3, 5, 18, false, .30, {&gsHackberryLush, &gsHackberryWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"karee", &gsBrown, TL_Hanging, 2, 5, 15.3, false, .30, {&gsKareeLush, &gsKareeWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"oak", &gsOakWood, TL_Pointed, 3, 5, 18, false, .30, {&gsOakLush, &gsOakWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"oak 2", &gsOakWood, TL_Pointed, 3, 5, 18, false, .30, {&gsOak2Lush, &gsOak2Well, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"plane", &gsPlaneWood, TL_Pointed, 4, 6, 18, false, .30, {&gsPlaneLush, &gsPlaneWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"plane 2", &gsPlaneWood, TL_Pointed, 4, 6, 18, false, .30, {&gsPlaneLush, &gsPlaneWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"cherry", &gsCherryWood, TL_Pointed, 2, 4, 15.3, true, .30, {&gsCherryLush, &gsCherryWell, &gsSage, &gsStraw}, {&gsCherryFlowersLush, &gsCherryFlowersWell, &gsCherryFlowersThin, NULL}},
	{"willow", &gsWillowWood, TL_Hanging, 5, 9, 18, false, .30, {&gsWillowLush, &gsWillowWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"ginkgo", &gsGrey, TL_Pointed, 3, 4, 18, false, .30, {&gsGinkgoLush, &gsGinkgoWell, &gsGinkgoThin, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"poplar", &gsGrey, TL_Pointed, 3, 4, 18, false, .30, {&gsPoplarLush, &gsPoplarWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"pine", &gsPineWood, TL_Needle, 3, 5, 18, false, .30, {&gsPineLush, &gsPineWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"street cherry", &gsCherryWood, TL_Pointed, 2, 4, 13, true, .30, {&gsCherryLush, &gsCherryWell, &gsSage, &gsStraw}, {&gsCherryFlowersLush, &gsCherryFlowersWell, &gsCherryFlowersThin, NULL}},
	{"street ginkgo", &gsGrey, TL_Pointed, 3, 4, 13, false, .30, {&gsGinkgoLush, &gsGinkgoWell, &gsGinkgoThin, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"street hook thorn", &gsBrown, TL_Pointed, 2, 4, 13, false, .30, {&gsHookThornLush, &gsHookThornWell, &gsHookThornThin, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"street jacaranda", &gsJacarandaWood, TL_Pointed, 2, 4, 13, false, .30, {&gsJacarandaLush, &gsJacarandaLush, &gsJacarandaThin, &gsStraw}, {&gsJacarandaFlowersLush, &gsJacarandaFlowersLush, &gsJacarandaFlowersThin, NULL}},
	{"street plane", &gsPlaneWood, TL_Pointed, 3, 5, 13, false, .30, {&gsPlaneLush, &gsPlaneWell, &gsSage, &gsRust}, {NULL, NULL, NULL, NULL}},
	{"street stinkwood", &gsStinkWood, TL_Pointed, 3, 4, 13, false, .30, {&gsStinkwoodLush, &gsStinkwoodWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"street hackberry", &gsHackberryWood, TL_Pointed, 3, 4, 13, false, .30, {&gsHackberryLush, &gsHackberryWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
	{"street karee", &gsBrown, TL_Hanging, 2, 4, 13, false, .30, {&gsKareeLush, &gsKareeWell, &gsSage, &gsStraw}, {NULL, NULL, NULL, NULL}},
};


static const char* const	gaszHealths[TREE_HEALTHS] = {" lush", " well", " thin", " dying"};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const STreePaint* GetTreePaint(const char* szTree)
{
	size	ui;

	for (ui = 0; ui < sizeof(gasTreePaints) / sizeof(gasTreePaints[0]); ui++)
	{
		if (strcmp(gasTreePaints[ui].szTree, szTree) == 0)
		{
			return &gasTreePaints[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetTreeHealth(const char* szProp)
{
	int32	i;

	for (i = 0; i < TREE_HEALTHS; i++)
	{
		if (strstr(szProp, gaszHealths[i]) != NULL)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetTreeHealthName(int32 iHealth)
{
	return gaszHealths[iHealth];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint GetTreeColour(uint32 uiColour)
{
	return Rgb((uiColour >> 16) & 0xff, (uiColour >> 8) & 0xff, uiColour & 0xff);
}


//////////////////////////////////////////////////////////////////////////
//
// Or its flowers.  NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
const STreeLeaves* GetTreeLeaves(const STreePaint* psPaint, int32 iHealth, bool bFlower)
{
	if (!bFlower)
	{
		return psPaint->apsLeaves[iHealth];
	}
	return (psPaint->apsFlowers[iHealth] != NULL) ? &psPaint->apsFlowers[iHealth]->sPaint : NULL;
}

