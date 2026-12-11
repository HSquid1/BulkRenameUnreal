// Copyright Epic Games, Inc. All Rights Reserved.

#include "BulkRename.h"

#include "AssetToolsModule.h"
#include "ContentBrowserModule.h"
#include "FTypeConfig.h"
#include "IAssetTools.h"
#include "IContentBrowserSingleton.h"
#include "ModuleConfig.h"
#include "BulkRenamerStyle.h"
#include "BulkRenameCommands.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STileView.h"
#include "ToolMenus.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Cooker/CookDependency.h"
#include "UObject/SavePackage.h"

static const FName BulkRenameTabName("Bulk Rename and Sort");
static const FString FullDataPackagePath("/Game/BulkRenamerPlugin/DA_ToolConfig");
static const FString DataPackagePath("/Game/BulkRenamerPlugin/");

#define LOCTEXT_NAMESPACE "FBulkRenameModule"

void FBulkRenameModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module

	FBulkRenamerStyle::Initialize();
	FBulkRenamerStyle::ReloadTextures();

	FBulkRenameCommands::Register();

	PluginCommands = MakeShareable(new FUICommandList);

	PluginCommands->MapAction(
		FBulkRenameCommands::Get().OpenPluginWindow,
		FExecuteAction::CreateRaw(this, &FBulkRenameModule::PluginButtonClicked),
		FCanExecuteAction());

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FBulkRenameModule::RegisterMenus));

	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(BulkRenameTabName,
	                                                  FOnSpawnTab::CreateRaw(
		                                                  this, &FBulkRenameModule::OnSpawnPluginTab))
	                        .SetDisplayName(LOCTEXT("FBulkRenameTabTitle", "Bulk Rename"))
	                        .SetMenuType(ETabSpawnerMenuType::Hidden);
}

void FBulkRenameModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	UToolMenus::UnRegisterStartupCallback(this);

	UToolMenus::UnregisterOwner(this);

	FBulkRenamerStyle::Shutdown();

	FBulkRenameCommands::Unregister();

	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BulkRenameTabName);
}


static constexpr int32 ThumbSize = 96;

TSharedRef<SDockTab> FBulkRenameModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
	RefreshData(false);
	
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(4)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Open Config")))
				.OnClicked_Lambda([this]
				{
					OpenDataAsset();
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(4)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Refresh")))
				.OnClicked_Lambda([this]()
				{
					RefreshData(true);
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(4)
			[
				SNew(SButton)
				.Text(FText::FromString(TEXT("Bulk Rename")))
				.OnClicked_Lambda([this]
				{
					BulkRename();
					return FReply::Handled();
				})
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SAssignNew(AssetTileView, STileView<TSharedPtr<FAssetData>>)
				.ListItemsSource(&AssetItems)
				.OnGenerateTile_Raw(this, &FBulkRenameModule::OnGenerateTile)
				.ItemWidth(ThumbSize + 16)
				.ItemHeight(ThumbSize + 40)
				.SelectionMode(ESelectionMode::Single)
				.OnMouseButtonClick_Raw(this, &FBulkRenameModule::OnTileClicked)
			]
		];
}

void FBulkRenameModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(BulkRenameTabName);
}

void FBulkRenameModule::RegisterMenus()
{
	// Owner will be used for cleanup in call to UToolMenus::UnregisterOwner
	FToolMenuOwnerScoped OwnerScoped(this);

	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
		{
			FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
			Section.AddMenuEntryWithCommandList(FBulkRenameCommands::Get().OpenPluginWindow, PluginCommands);
		}
	}

	{
		UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
		{
			FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("PluginTools");
			{
				FToolMenuEntry& Entry = Section.AddEntry(
					FToolMenuEntry::InitToolBarButton(FBulkRenameCommands::Get().OpenPluginWindow));
				Entry.SetCommandList(PluginCommands);
			}
		}
	}
}

void FBulkRenameModule::RebuildWindow() const
{
	if (AssetTileView.IsValid())
	{
		AssetTileView->RebuildList();
		AssetTileView->Invalidate(EInvalidateWidgetReason::LayoutAndVolatility);
	}
}

void FBulkRenameModule::RefreshData(const bool bRepaint)
{
	if (ModuleConfig == nullptr)
	{
		LoadConfig();
	}

	FARFilter Filter;

	Filter.PackagePaths.Add(FName("/Game"));
	Filter.bRecursivePaths = true;

	TArray<FAssetData> Assets;
	const FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	
	ARM.Get().GetAssets(Filter, Assets);
	
	FARFilter ExcludeFilter;
	ExcludeFilter.PackagePaths.Add(FName(DataPackagePath));
	ExcludeFilter.bRecursivePaths = true;

	ARM.Get().UseFilterToExcludeAssets(Assets, ExcludeFilter);
	

	AssetItems.Reset();
	for (FAssetData Asset : Assets)
	{
		bool bIsFine = true;
		for (FTypeConfig& Type : ModuleConfig->Classes)
		{
			if (Type.TargetClass != Asset.GetClass()) continue;

			// Name
			FName Name = Asset.AssetName;

			if (!Type.Prefix.IsEmpty())
			{
				if (!Name.GetPlainNameString().StartsWith(Type.Prefix))
				{
					bIsFine = false;
					break;
				}
			}
			if (!Type.Suffix.IsEmpty())
			{
				if (!Name.GetPlainNameString().EndsWith(Type.Suffix))
				{
					bIsFine = false;
					break;
				}
			}

			FName FilePath = Asset.PackagePath;

			if (!Type.FilePath.IsEmpty())
			{
				FString TargetFilePath = "/Game/" + Type.FilePath;
				if (!FilePath.ToString().StartsWith(TargetFilePath))
				{
					bIsFine = false;
					break;
				}
			}

			break;
		}
		if (!bIsFine)
		{
			AssetItems.Add(MakeShared<FAssetData>(Asset));
		}
	}

	if (bRepaint)
	{
		RebuildWindow();
	}
}

TObjectPtr<UModuleConfig> FBulkRenameModule::CreateConfig()
{
	// Create
	UPackage* Package = CreatePackage(*FullDataPackagePath);
	UObject* NewAsset = NewObject<UObject>(Package, UModuleConfig::StaticClass(),
	                                       *FPackageName::GetLongPackageAssetName(FullDataPackagePath),
	                                       RF_Public | RF_Standalone | RF_Transactional);

	if (!NewAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not create asset at path %s"), *FullDataPackagePath);
		return nullptr;
	}

	if (TObjectPtr<UModuleConfig> Config = Cast<UModuleConfig>(NewAsset))
	{
		FAssetRegistryModule::AssetCreated(NewAsset);
		// ReSharper disable once CppExpressionWithoutSideEffects
		Package->MarkPackageDirty();

		const FString FilePath = FPackageName::LongPackageNameToFilename(
			FullDataPackagePath, FPackageName::GetAssetPackageExtension());

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		UPackage::SavePackage(Package, NewAsset, *FilePath, SaveArgs);
		return Config;
	}

	return nullptr;
}

void FBulkRenameModule::LoadConfig()
{
	const FString AssetName = FPackageName::GetLongPackageAssetName(FullDataPackagePath);
	const FSoftObjectPath ObjectPath(FullDataPackagePath + TEXT(".") + AssetName);

	// Exists
	FAssetRegistryModule& ARM =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	const FAssetData Existing = ARM.Get().GetAssetByObjectPath(ObjectPath);
	if (Existing.IsValid())
	{
		UObject* Object = Existing.GetAsset(); // loads it if needed
		if (TObjectPtr<UModuleConfig> Config = Cast<UModuleConfig>(Object))
		{
			ModuleConfig = Config;
			return;
		}
	}

	// UAsset creation cannot be multithreaded
	ModuleConfig = CreateConfig();
}

void FBulkRenameModule::BulkRename()
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	TArray<FAssetRenameData> Renames;

	for (TSharedPtr<FAssetData> AssetData : AssetItems)
	{
		FAssetData* Data = AssetData.Get();
		if (!Data->IsValid())
		{
			UE_LOG(LogTemp, Warning, TEXT("Found invalid asset data, some assets may not have been renamed"));
			continue;
		}
		for (FTypeConfig& Type : ModuleConfig->Classes)
		{
			if (Type.TargetClass != Data->GetClass()) continue;

			FString Name = Data->AssetName.ToString();

			TArray<FString> NameParts;
			Name.ParseIntoArray(NameParts, *ModuleConfig->GetSplitter());

			bool bHasPrefix = !Type.Prefix.IsEmpty();
			if (bHasPrefix && NameParts[0] != Type.Prefix)
			{
				if (NameParts[0].Len() <= Type.Prefix.Len())
				{
					NameParts[0] = Type.Prefix;
				}
				else
				{
					NameParts.Insert(Type.Prefix, 0);
				}
			}

			bool bHasSuffix = !Type.Suffix.IsEmpty();
			if (bHasSuffix && NameParts[NameParts.Num() - 1] != Type.Suffix)
			{
				if (NameParts[NameParts.Num() - 1].Len() <= Type.Suffix.Len())
				{
					NameParts[NameParts.Num() - 1] = Type.Suffix;
				}
				else
				{
					NameParts.Add(Type.Suffix);
				}
			}

			Name = FString::Join(NameParts, *ModuleConfig->GetSplitter());

			FString Path = Data->PackagePath.ToString();

			if (!Type.FilePath.IsEmpty())
			{
				TArray<FString> PathParts;
				FString Split = "/";
				Path.ParseIntoArray(PathParts, *Split, true);

				TArray<FString> TargetFilePathParts;
				Type.FilePath.ParseIntoArray(TargetFilePathParts, *Split, true);
				bool bMatches = true;
				for (int i = 0; i < TargetFilePathParts.Num(); i++)
				{
					if (PathParts[i] != TargetFilePathParts[i])
					{
						bMatches = false;
						break;
					}
				}

				if (!bMatches)
				{
					if (PathParts.Num() > 1)
					{
						for (FString TargetFilePathPart : TargetFilePathParts)
						{
							for (int i = PathParts.Num() - 1; i >= 0; i--)
							{
								if (PathParts[i] == TargetFilePathPart)
									PathParts.RemoveAt(i);
							}
						}
					}
					PathParts.Insert(Type.FilePath, 1);
					PathParts.Insert("", 0);
					Path = FString::Join(PathParts, *Split);
				}
			}

			IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").
				Get();

			FAssetData Existing;
			Existing = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(Path + "/" + Name));

			int Iteration, TargetNamePartId;

			if (Existing.IsValid())
			{
				Iteration = 0;
				TargetNamePartId = bHasSuffix ? NameParts.Num() - 1 : NameParts.Num();
				NameParts.Insert("0", TargetNamePartId);
			}

			while (Existing.IsValid())
			{
				Iteration++;
				NameParts[TargetNamePartId] = FString::FromInt(Iteration);

				Name = FString::Join(NameParts, *ModuleConfig->GetSplitter());

				Existing = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(Path + "/" + Name));
			}

			UE_LOG(LogTemp, Log, TEXT("NewFullPath: %s"), *(Path + "/" + Name));

			Renames.Emplace(Data->GetAsset(), Path, Name);
		}

		// IAssetTools::RenameAssets cannot be multithreaded, due to also influencing redirectors and hash tables 
		AssetTools.RenameAssets(Renames);

		RefreshData(true);
	}
}

void FBulkRenameModule::OpenDataAsset()
{
	LoadConfig();

	UAssetEditorSubsystem* Subsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Subsystem->OpenEditorForAsset(ModuleConfig);
}

TSharedRef<ITableRow> FBulkRenameModule::OnGenerateTile(TSharedPtr<FAssetData> Item,
                                                        const TSharedRef<STableViewBase>& OwnerTable)
{
	TSharedPtr<FAssetThumbnail> Thumbnail = MakeShared<FAssetThumbnail>(*Item, ThumbSize, ThumbSize, ThumbnailPool);

	FAssetThumbnailConfig Config;
	Config.bAllowFadeIn = true;

	return SNew(STableRow<TSharedPtr<FAssetData>>, OwnerTable)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(4)
			[
				SNew(SBox)
				.WidthOverride(ThumbSize)
				.HeightOverride(ThumbSize)
				[
					Thumbnail->MakeThumbnailWidget(Config)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(ThumbSize)
				[
					SNew(STextBlock)
					.Text(FText::FromName(Item->AssetName))
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
			]
		];
}

void FBulkRenameModule::OnTileClicked(TSharedPtr<FAssetData> AssetData)
{
	FContentBrowserModule& Browser = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	TArray<FString> Selection;
	Selection.Add(AssetData->PackagePath.ToString());

	Browser.Get().SetSelectedPaths(Selection);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FBulkRenameModule, Test)
