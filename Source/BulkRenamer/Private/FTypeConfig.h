#pragma once

#include "CoreMinimal.h"
#include "FTypeConfig.generated.h"


USTRUCT(BlueprintType)
struct FTypeConfig
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere)
	UClass* TargetClass;

	UPROPERTY(EditAnywhere, Category = "Naming Rule")
	FString Prefix;

	UPROPERTY(EditAnywhere, Category = "Naming Rule")
	FString Suffix;

	UPROPERTY(EditAnywhere, Category = "Naming Rule")
	FString FilePath;

};
