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
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "PropCommands.h"


typedef bool (*PaintCommand)(int iArguments, char** aszArguments);


//What the first word on the command line can be.
struct SPaintCommand
{
	const char*		szName;
	PaintCommand	fRun;
	const char*		szWhat;
};


static const SPaintCommand	gasCommands[] =
{
	{"props",	RunPropCommand,	"the props' models, their tables and their finished sheets"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool PaintCity(int argc, char* argv[])
{
	size	ui;

	for (ui = 0; (argc > 1) && (ui < sizeof(gasCommands) / sizeof(SPaintCommand)); ui++)
	{
		if (strcmp(argv[1], gasCommands[ui].szName) == 0)
		{
			return gasCommands[ui].fRun(argc - 2, &argv[2]);
		}
	}
	for (ui = 0; ui < sizeof(gasCommands) / sizeof(SPaintCommand); ui++)
	{
		printf("PaintCity %s <command>	: %s\n", gasCommands[ui].szName, gasCommands[ui].szWhat);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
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

	bResult = PaintCity(argc, argv);

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	LeakDetection();
	gcLogger.Kill();
	return bResult ? 0 : 1;
}
