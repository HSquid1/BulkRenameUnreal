// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STileView.h"

class UModuleConfig;
class FToolBarBuilder;
class FMenuBuilder;

class FBulkRenameModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** This function will be bound to Command (by default it will bring up plugin window) */
	void PluginButtonClicked();

private:
	void RegisterMenus();
	void RebuildWindow() const;
	void RefreshData(bool bRepaint);
	TObjectPtr<UModuleConfig> CreateConfig();
	void LoadConfig();
	void BulkRename();
	void OpenDataAsset();
	
	TSharedRef<ITableRow> OnGenerateTile(TSharedPtr<FAssetData> Item, const TSharedRef<STableViewBase>& OwnerTable);

	void OnTileClicked(TSharedPtr<FAssetData> AssetData);
	TSharedRef<class SDockTab> OnSpawnPluginTab(const class FSpawnTabArgs& SpawnTabArgs);

private:
	TSharedPtr<class FUICommandList> PluginCommands;

	TArray<TSharedPtr<FAssetData>> AssetItems;
	TSharedPtr<STileView<TSharedPtr<FAssetData>>> AssetTileView;
	TSharedPtr<FAssetThumbnailPool> ThumbnailPool;

	TObjectPtr<UModuleConfig> ModuleConfig;
	
	bool bHasRedirectors = false;
};
