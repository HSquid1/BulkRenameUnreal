// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ModuleConfig.generated.h"

struct FTypeConfig;
/**
 * 
 */
UCLASS()
class BULKRENAMER_API UModuleConfig : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, meta=(Tooltip= "Whether to use '-' to split the pre/suffix and the object name or the default splitter '_'"))
	bool bUseHyphenAsSplitter = false;
	
	UPROPERTY(EditAnywhere)
	TArray<FTypeConfig> Classes;
	
	FString GetSplitter()
	{
		return bUseHyphenAsSplitter ? 
		"-":
		"_";
	}
};
