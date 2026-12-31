/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/Guide.h"
#include "SiberCityLib/ProgramOptions.h"
#include "SiberCityLib/TableRows.h"
#include "TreeLayers.h"
#include "TreePicture.h"
#include "TreeWindow.h"


//Draws the city's trees, as references to paint and model them from.
//
//With nothing on its command line it's a window to play with a tree in (CTreeWindow).
//
//With anything on it there's no window.  It draws a picture of a tree, on a clear ground, and ends.  --kind says which tree, and any of its settings
//may be told too, by its name (AppendSettingOption).
//
//--kind, --stage and --turn may each be all: a picture for every one of the city's kinds, or for every stage, or one picture of all the turns.
//
//--layers draws the trunk and each group of branches by itself too, to be moved by the wind, and writes where they go (AppendLayers).
#define TREE_BUILDER_FOLDER	"Pictures" _FS_ "Trees"
#define TREE_BUILDER_SCALE	4
#define TREE_BUILDER_RAYS	48
#define TREE_BUILDER_ALL	"all"
#define TREE_BUILDER_PICTURE	".png"
#define TREE_BUILDER_NONE	-1
#define TREE_BUILDER_WEIGHT	1000	//All of a tree's layers together, in its layers' file.
#define TREE_BUILDER_LINE	160


static const EPlantGenerator	gaeGenerators[] = {PGN_Tree, PGN_Plant};	//Those that kinds are made by.


enum ETreeBuilderOption
{
	TBO_Kind,
	TBO_Stage,
	TBO_Turn,
	TBO_Scale,
	TBO_Rays,
	TBO_ToScale,
	TBO_Layers,
	TBO_To,
	TBO_Max,
};


static const SProgramOption	gasOptions[TBO_Max] =
{
	{"--kind", "<kind>|all"},
	{"--stage", "lush|well|thin|dying|dead|all"},
	{"--turn", "<1 to 4>|all"},
	{"--scale", "<1 to 16>"},
	{"--rays", "<1 to 4096>"},
	{"--to-scale", "<0 to 100>"},
	{"--layers", "<2 to 24>"},
	{"--to", "<folder>|<file>.png"},
};


struct STreeBuilderOptions
{
	const char*		szTo;
	int32			iKind;		//TREE_BUILDER_NONE for all of them, as the stage is.
	int32			iStage;
	int32			iTurn;
	int32			iLayers;	//0 for the whole tree alone.
	STreeDrawing	sDrawing;
	bool			bKind;		//It was told a kind.
	bool			abSettings[MESH_GENERATOR_SETTINGS];	//The settings that aren't to be the kind's own,
	float64			afSettings[MESH_GENERATOR_SETTINGS];	//and what they are.
};


static bool IsAll(const char* szValue) { return StringCompare(szValue, TREE_BUILDER_ALL) == 0; }


//////////////////////////////////////////////////////////////////////////
//
// False if what comes after it isn't what it wants.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOption(STreeBuilderOptions* psOptions, int32 iOption, const char* szValue)
{
	switch (iOption)
	{
	case TBO_Kind:
		psOptions->bKind = true;
		psOptions->iKind = FindTreeKind(szValue);
		return (psOptions->iKind != TREE_BUILDER_NONE) || IsAll(szValue);

	case TBO_Stage:
		psOptions->iStage = FindTreeStage(szValue);
		return (psOptions->iStage != TREE_BUILDER_NONE) || IsAll(szValue);

	case TBO_Turn:
		if (IsAll(szValue))
		{
			psOptions->iTurn = TREE_ALL_TURNS;
			return true;
		}
		if (!ReadOptionNumber(szValue, 1, TREE_TURNS, &psOptions->iTurn))
		{
			return false;
		}
		psOptions->iTurn--;
		return true;

	case TBO_Scale:
		return ReadOptionNumber(szValue, 1, TREE_MOST_SCALE, &psOptions->sDrawing.iScale);

	case TBO_Rays:
		return ReadOptionNumber(szValue, 1, TREE_MOST_RAYS, &psOptions->sDrawing.iRays);

	case TBO_ToScale:
		return ReadOptionNumber(szValue, 0, TREE_MOST_TO_SCALE, &psOptions->sDrawing.iToScale);

	case TBO_Layers:
		return ReadOptionNumber(szValue, TREE_LEAST_LAYERS, TREE_MOST_LAYERS, &psOptions->iLayers);

	case TBO_To:
		psOptions->szTo = szValue;
		return szValue[0] != 0;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPictureName(const char* szTo)
{
	size	uiLength;

	uiLength = strlen(szTo);
	return (uiLength > 4) && (StringCompare(&szTo[uiLength - 4], TREE_BUILDER_PICTURE) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PrintSettings(CMeshGenerator* pcTree)
{
	const SMeshModifierParameter*	psParameter;
	CChars							szName;
	int32							i;

	for (i = 0; i < pcTree->NumParameters(); i++)
	{
		psParameter = pcTree->GetParameter(i);
		szName.Init();
		AppendSettingOption(&szName, psParameter->szName);
		printf("  %-16s <%g to %.8g>%s%s\n", szName.Text(), psParameter->fMinimum, psParameter->fMaximum, (psParameter->eKind == MMPK_Whole) ? ", whole" : "", (psParameter->eUnits == MMPU_Degrees) ? ", in degrees" : "");
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The settings are the kind's generator's, or both's when it isn't known which.
//
//////////////////////////////////////////////////////////////////////////
static void PrintHelp(const STreeKind* psKind)
{
	EPlantGenerator	eGenerator;
	size			uiGenerator;
	int32			i;

	PrintUsage("TreeBuilder", gasOptions, TBO_Max);
	printf("\nA kind is one of these, and all is the city's own, the first %d:\n", NumCityTreeKinds());
	for (i = 0; i < NumTreeKinds(); i++)
	{
		printf("  %-16s %s\n", GetTreeKind(i)->szName, GetTreeKindPlant(GetTreeKind(i))->szLatin);
	}
	for (uiGenerator = 0; uiGenerator < NUM_ROWS(gaeGenerators); uiGenerator++)
	{
		eGenerator = gaeGenerators[uiGenerator];
		if ((psKind == NULL) || (psKind->eGenerator == eGenerator))
		{
			for (i = 0; GetTreeKind(i)->eGenerator != eGenerator; i++)
			{
			}
			printf((eGenerator == PGN_Tree) ? "\nA tree or a bush that's grown has these settings:\n" : "\nA palm, a grass or another plant that isn't grown has these settings:\n");
			PrintSettings(&MakeTreeKindGenerator(GetTreeKind(i)));
		}
	}
	printf("\nWith nothing at all it opens a window to play with a tree in.\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever it is on the command line, as which settings there are is by it.  NULL for all of them, or none told.
//
//////////////////////////////////////////////////////////////////////////
static const STreeKind* FindKindTold(int argc, char* argv[])
{
	int32	iKind;
	int		i;

	for (i = 1; i + 1 < argc; i++)
	{
		if (StringCompare(argv[i], gasOptions[TBO_Kind].szName) == 0)
		{
			iKind = FindTreeKind(argv[i + 1]);
			return (iKind == TREE_BUILDER_NONE) ? NULL : GetTreeKind(iKind);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A setting's option isn't in the table: the generator's own table has it.  False, having said what's wrong, if they won't do.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOptions(int argc, char* argv[], STreeBuilderOptions* psOptions)
{
	const STreeKind*	psKind;
	Ptr<CMeshGenerator>	pTree;
	const char*	szOption;
	const char*	szValue;
	int32		iOption;
	int32		iSetting;
	bool		bResult;
	int			i;

	psKind = FindKindTold(argc, argv);
	pTree = MakeTreeKindGenerator((psKind == NULL) ? GetTreeKind(0) : psKind);
	i = 1;
	while (i < argc)
	{
		szOption = argv[i];
		iSetting = FindSettingOption(&pTree, szOption);
		if (iSetting != -1)
		{
			psOptions->abSettings[iSetting] = true;
			bResult = (i + 1 < argc) && ReadSettingOption(&pTree, iSetting, argv[i + 1], &psOptions->afSettings[iSetting]);
			i += 2;
		}
		else
		{
			iOption = ReadProgramOption(gasOptions, TBO_Max, argc, argv, &i, &szValue);
			bResult = ReadOption(psOptions, iOption, szValue);
		}
		if (!bResult)
		{
			PrintHelp(psKind);
			printf("\n%s isn't an option, or it doesn't have a value that it can be.\n", szOption);
			return false;
		}
	}
	if (!psOptions->bKind)
	{
		PrintHelp(psKind);
		printf("\nThere's no --kind to say which tree to draw.\n");
		return false;
	}
	if (IsPictureName(psOptions->szTo) && ((psOptions->iKind == TREE_BUILDER_NONE) || (psOptions->iStage == TREE_BUILDER_NONE)))
	{
		printf("There's more than one picture, so --to has to be a folder.\n");
		return false;
	}
	return true;
}


//How near a layer is, for the order they're drawn in.
struct STreeLayerPlace
{
	int32	iLayer;
	int32	iDepth;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SayWritten(const char* szFileName, bool bWritten)
{
	printf(bWritten ? "%s\n" : "%s: can't be written\n", szFileName);
	fflush(stdout);
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// iLayer is TREE_BUILDER_NONE for the whole tree.
//
//////////////////////////////////////////////////////////////////////////
static bool BuildLayer(CTreeTracer* pcTracer, CStagedTree* pcStaged, const STreeSize* psSize, STreePicture* psPicture, CTreeLayers* pcLayers, int32 iLayer, const char* szFileName)
{
	CColourPicture	cPicture;
	bool			bResult;

	cPicture.Init();
	if (iLayer == TREE_BUILDER_NONE)
	{
		pcTracer->Begin(pcStaged, psSize, psPicture->iTurn, psPicture->sDrawing.iScale);
	}
	else
	{
		pcStaged->ChooseLayer(pcLayers, iLayer);
		pcTracer->BeginLayer(pcStaged, psSize, psPicture->iTurn, psPicture->sDrawing.iScale);
	}
	pcTracer->AddRays(&cPicture, psPicture->sDrawing.iRays, NULL);
	bResult = SayWritten(szFileName, cPicture.Save(szFileName));
	cPicture.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Those as near as each other stay in their own order.
//
//////////////////////////////////////////////////////////////////////////
static void FindOrder(CTreeTracer* pcTracer, CTreeLayers* pcLayers, int32 iTurn, STreeLayerPlace* pasPlaces)
{
	STreeSeen		sSeen;
	STreeLayerPlace	sPlace;
	int32			i;
	int32			j;

	for (i = 0; i < pcLayers->NumLayers(); i++)
	{
		sPlace.iLayer = i;
		sPlace.iDepth = 0;
		if (i != TREE_TRUNK_LAYER)
		{
			pcTracer->GetSeen(&sSeen, &pcLayers->GetLayer(i)->sMiddle, iTurn);
			sPlace.iDepth = (int32)floorf(sSeen.fNear * DEPTH_UNITS + 0.5f);
		}
		for (j = i; (j > 0) && (pasPlaces[j - 1].iDepth > sPlace.iDepth); j--)
		{
			pasPlaces[j] = pasPlaces[j - 1];
		}
		pasPlaces[j] = sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line for each layer of a turn, from the back to the front: the turn, the layer, how near it is, where its joint and its middle are, and its share of
// the leaves.  A place is in the game's pixels from the turn's left and top, and then how much nearer than the trunk it is, in the game's fine cells.
//
//////////////////////////////////////////////////////////////////////////
static void AppendLayers(CLargeChars* pszDest, CTreeTracer* pcTracer, CTreeLayers* pcLayers, int32 iTurn)
{
	STreeLayerPlace	asPlaces[TREE_MOST_LAYERS];
	STreeLayer*		psLayer;
	STreeSeen		sJoint;
	STreeSeen		sMiddle;
	char			szLine[TREE_BUILDER_LINE];
	int32			i;

	FindOrder(pcTracer, pcLayers, iTurn, asPlaces);
	for (i = 0; i < pcLayers->NumLayers(); i++)
	{
		psLayer = pcLayers->GetLayer(asPlaces[i].iLayer);
		pcTracer->GetSeen(&sJoint, &psLayer->sJoint, iTurn);
		pcTracer->GetSeen(&sMiddle, &psLayer->sMiddle, iTurn);
		snprintf(szLine, TREE_BUILDER_LINE, "%d %d %d %.1f %.1f %.1f %.1f %.1f %.1f %d\n", iTurn + 1, asPlaces[i].iLayer, asPlaces[i].iDepth, sJoint.fX, sJoint.fY, sJoint.fNear, sMiddle.fX, sMiddle.fY, sMiddle.fNear,
			(int32)((int64)psLayer->iWeight * TREE_BUILDER_WEIGHT / Greater(pcLayers->GetWeight(), 1)));
		pszDest->Append(szLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool BuildLayersFile(CTreeTracer* pcTracer, CTreeLayers* pcLayers, int32 iTurn, const char* szFileName)
{
	CTextFile	cFile;
	bool		bResult;
	int32		i;

	cFile.Init();
	cFile.mcText.Append("turn layer depth joint-x joint-y joint-near middle-x middle-y middle-near weight\n");
	for (i = 0; i < TREE_TURNS; i++)
	{
		if ((iTurn == TREE_ALL_TURNS) || (iTurn == i))
		{
			AppendLayers(&cFile.mcText, pcTracer, pcLayers, i);
		}
	}
	bResult = SayWritten(szFileName, cFile.Write(szFileName));
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The layers' files have the whole tree's name, with which they are after it.  pcLayers is NULL for the whole tree alone.
//
//////////////////////////////////////////////////////////////////////////
static bool BuildPicture(Ptr<CGrownTree> pGrown, const STreeSize* psSize, CTreeTracer* pcTracer, STreePicture* psPicture, CTreeLayers* pcLayers, const char* szTo)
{
	Ptr<CStagedTree>	pStaged;
	CChars				szName;		//Without its .png.
	CChars				szFileName;
	bool				bResult;
	int32				i;

	pStaged = OTMalloc<CStagedTree>(pGrown, GetTreeStage(psPicture->iStage));
	szName.Init(szTo);
	if (!IsPictureName(szTo))
	{
		szName.Append(_FS_);
		AppendPictureName(&szName, psPicture);
	}
	bResult = BuildLayer(pcTracer, &pStaged, psSize, psPicture, NULL, TREE_BUILDER_NONE, szName.Text());
	szName.RemoveFromEnd((int)strlen(TREE_BUILDER_PICTURE));
	if (bResult && (pcLayers != NULL))
	{
		szFileName.Init(szName.Text());
		szFileName.Append(" layers.txt");
		bResult = BuildLayersFile(pcTracer, pcLayers, psPicture->iTurn, szFileName.Text());
		szFileName.Kill();
		for (i = 0; bResult && (i < pcLayers->NumLayers()); i++)
		{
			szFileName.Init(szName.Text());
			szFileName.Append(" layer ")->Append(i)->Append(TREE_BUILDER_PICTURE);
			bResult = BuildLayer(pcTracer, &pStaged, psSize, psPicture, pcLayers, i, szFileName.Text());
			szFileName.Kill();
		}
	}
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool BuildKind(int32 iKind, CTreeTracer* pcTracer, STreeBuilderOptions* psOptions)
{
	const STreeKind*		psKind;
	const SPlantSpecies*	psSpecies;
	Ptr<CGrownTree>		pGrown;
	STreeOwnSize		sOwn;
	STreeSize			sSize;
	STreePicture		sPicture;
	CTreeLayers			cLayers;
	bool				bResult;
	int32				i;

	psKind = GetTreeKind(iKind);
	sPicture.iKind = iKind;
	sPicture.iTurn = psOptions->iTurn;
	sPicture.sDrawing = psOptions->sDrawing;
	sPicture.sSettings.Init(psKind);
	for (i = 0; i < MESH_GENERATOR_SETTINGS; i++)
	{
		sPicture.sSettings.afValues[i] = psOptions->abSettings[i] ? psOptions->afSettings[i] : sPicture.sSettings.afValues[i];
	}

	psSpecies = GetTreeKindPlant(psKind);
	printf("%s: %s.  %s.  %s.  %s.\n", psKind->szName, psSpecies->szLatin, psSpecies->psHabitat->szFrom, psSpecies->psHabitat->szClimate, psSpecies->psHabitat->szGround);
	pGrown = OTMalloc<CGrownTree>(psKind, &sPicture.sSettings);
	sOwn.Init();
	if (sPicture.sDrawing.iToScale != 0)
	{
		sOwn.Find(psKind, NULL);
	}
	pGrown->GetSize(&sSize, sPicture.sDrawing.iToScale, &sOwn);
	printf("%s: %d faces, %.1f fine cells high of %.1f and %.1f wide of %.1f\n", psKind->szName, pGrown->GetMesh()->NumFaces(), sSize.fHigh, psKind->fHigh, sSize.fWide, psKind->fWide);
	cLayers.Init();
	bResult = (psOptions->iLayers == 0) || cLayers.Share(&pGrown, psOptions->iLayers);
	if (!bResult)
	{
		printf("%s: it isn't grown, so it has no branches to make layers of\n", psKind->szName);
	}
	for (i = 0; bResult && (i < NumTreeStages()); i++)
	{
		if ((psOptions->iStage == TREE_BUILDER_NONE) || (psOptions->iStage == i))
		{
			sPicture.iStage = i;
			bResult = BuildPicture(pGrown, &sSize, pcTracer, &sPicture, (psOptions->iLayers == 0) ? NULL : &cLayers, psOptions->szTo);
		}
	}
	cLayers.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool BuildTrees(STreeBuilderOptions* psOptions)
{
	CTreeTracer	cTracer;
	CFileUtil	cFileUtil;
	bool		bResult;
	int32		i;

	cFileUtil.TouchDir(psOptions->szTo, IsPictureName(psOptions->szTo));
	cTracer.Init();
	if (psOptions->iKind != TREE_BUILDER_NONE)
	{
		bResult = BuildKind(psOptions->iKind, &cTracer, psOptions);
	}
	else
	{
		bResult = true;
		for (i = 0; bResult && (i < NumCityTreeKinds()); i++)
		{
			bResult = BuildKind(i, &cTracer, psOptions);
		}
	}
	cTracer.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool RunTreeBuilder(int argc, char* argv[])
{
	STreeBuilderOptions	sOptions;

	memset(&sOptions, 0, sizeof(sOptions));
	sOptions.szTo = TREE_BUILDER_FOLDER;
	sOptions.sDrawing.iScale = TREE_BUILDER_SCALE;
	sOptions.sDrawing.iRays = TREE_BUILDER_RAYS;
	if (argc <= 1)
	{
		return OpenTreeWindow(&sOptions.sDrawing);
	}

	if (!ReadOptions(argc, argv, &sOptions))
	{
		return false;
	}
	return BuildTrees(&sOptions);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each tool starts the libraries that it uses, and ends them the other way round.
int __cdecl main(int argc, char* argv[])
{
	bool	bResult;

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
	ImageChannelDescriptorInit();

	bResult = RunTreeBuilder(argc, argv);

	ImageChannelDescriptorKill();
	ObjectsFlush();
	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	LeakDetection();
	gcLogger.Kill();
	return bResult ? 0 : 1;
}
