// Copyright Epic Games, Inc. All Rights Reserved.

#include "BulkRenameCommands.h"

#define LOCTEXT_NAMESPACE "FTestModule"

void FBulkRenameCommands::RegisterCommands()
{
	UI_COMMAND(OpenPluginWindow, "Bulk Rename", "Bring up Bulk Rename window", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
