// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "AttachableSurface.h"
#include "GameplayTagAssetInterface.h"
#include "Banananauts/Interfaces/Saveable.h"
#include "GameFramework/Actor.h"
#include "SnapPoint.generated.h"

UCLASS(Abstract)
class BANANANAUTS_API ASnapPoint : public AActor, public IGameplayTagAssetInterface, public ISaveable
{
	GENERATED_BODY()

public:
	ASnapPoint();
	
	virtual void OnSaveGame_Implementation(USaveData* SaveGameObject, ESaveType SaveEvent) override;
	virtual void OnLoadGame_Implementation(USaveData* SaveGameObject, ESaveType LoadEvent) override;
	virtual void RegisterToSaveSubsystem_Implementation() override;
	virtual void UnregisterFromSaveSubsystem_Implementation() override;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Default")
	FGameplayTagContainer GameplayTags;
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& OutContainer) const override
	{ OutContainer = GameplayTags; }
	
	UPROPERTY()
	TObjectPtr<UAttachableSurface> AttachableComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,  Category = "Default")
	int UniqueID;
	
	protected:
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
