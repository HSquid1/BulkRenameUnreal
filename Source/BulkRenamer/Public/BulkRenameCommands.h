// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Framework/Commands/Commands.h"
#include "BulkRenamerStyle.h"

class FBulkRenameCommands : public TCommands<FBulkRenameCommands>
{
public:

	FBulkRenameCommands()
		: TCommands<FBulkRenameCommands>(TEXT("Bulk Rename"), NSLOCTEXT("Contexts", "Bulk Rename", "Open the Bulk Rename window"), NAME_None, FBulkRenamerStyle::GetStyleSetName())
	{
	}

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr< FUICommandInfo > OpenPluginWindow;
};