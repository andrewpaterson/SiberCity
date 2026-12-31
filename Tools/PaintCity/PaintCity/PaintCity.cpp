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
#include "Commands.h"
#include "Grounds.h"
#include "Insides.h"
#include "PeopleCommands.h"
#include "PictureView.h"
#include "PlantCommands.h"
#include "PropCommands.h"
#include "RampEnds.h"
#include "Train.h"
#include "VehicleDoors.h"
#include "WallSheets.h"


static const SCommand	gasCommands[] =
{
	{"props",	0,	RunPropCommand,		"<command>",	"the props' models, their tables and their finished sheets"},
	{"plants",	0,	RunPlantCommand,	"<command>",	"trees, shrubs and hedges from TreeBuilder's drawings, in the city's size and colours"},
	{"grounds",	0,	RunGroundCommand,	"<command>",	"slabs of ground and water, and the cliffs' and the canal's walls"},
	{"insides",	0,	RunInsideCommand,	"<command>",	"the walls and floors of rooms"},
	{"walls",	0,	RunWallCommand,		"<command>",	"the outside walls' sheets, Pictures/Facades"},
	{"people",	0,	RunPeopleCommand,	"<command>",	"what people are put together from, Pictures/People"},
	{"ramps",	0,	RunRampCommand,		"<command>",	"the ends of the motorway's slip roads, in Pictures/Finished"},
	{"train",	0,	DrawTrain,			"[folder]",		"the railway's train, that \"vehicles carriers\" cuts the windows of"},
	{"vehicles",	0,	RunVehicleCommand,	"<command>",	"vehicles' doors as they open and what's seen in them, Pictures/Vehicles"},
	{"zoom",	3,	ZoomPictures,		"<to> <scale> <file[,x,y,wide,high]...>",	"any pictures, or pieces of them, side by side and enlarged"},
};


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

	bResult = RunCommand(gasCommands, sizeof(gasCommands) / sizeof(SCommand), "", argc - 1, &argv[1]);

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
