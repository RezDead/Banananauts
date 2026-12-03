// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Banananauts/Data/Save/SaveData.h"
#include "Banananauts/Enums/BurnStatus.h"
#include "Banananauts/Enums/ShipSection.h"
#include "Banananauts/GAS/Attributes/ShipSegmentAttributes.h"
#include "Banananauts/Interfaces/AttachableSegment.h"
#include "Banananauts/Interfaces/Saveable.h"
#include "Banananauts/Items/AttachableSurface.h"
#include "UObject/Object.h"
#include "ShipSegmentManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeatStatusChanged, EBurnStatus, NewStatus);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBananasEmpty, bool, Empty);

USTRUCT(Blueprintable)
struct FEffectArrayWrapper
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Default", meta = (AllowPrivateAccess = "true"))
	TArray<FActiveGameplayEffectHandle> EffectArray;
};

/**
 * Holds the attributes and ASC that handles the state of the ship segments.
 * All data handling is handled by the attribute class.
 * 
 * Last Edited: 11/17/2026
 * Author: Julian Kroeger-Miller
 */
UCLASS(PrioritizeCategories="Default")
class BANANANAUTS_API AShipSegmentManager : public AActor, public IAbilitySystemInterface, public IAttachableSegment,
                                            public IGameplayTagAssetInterface, public ISaveable
{
	GENERATED_BODY()
	
public:
	AShipSegmentManager();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AS")
	UAbilitySystemComponent* AbilitySystemComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AS")
	UShipSegmentAttributes* Attributes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags")
	FGameplayTagContainer GameplayTags;
	
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& OutContainer) const override
	{ OutContainer = GameplayTags; }
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystemComponent; }
	
	UFUNCTION(BlueprintCallable, Category = "Items")
	TArray<AActor*> GetAttachedItems() const;
	
	/**
	 * Saving/Loading
	 */
	virtual void OnSaveGame_Implementation(USaveData* SaveGameObject, ESaveType SaveEvent) override;
	virtual void OnLoadGame_Implementation(USaveData* SaveGameObject, ESaveType LoadEvent) override;
	UFUNCTION()
	void HandleLoadGame(const TArray<FItemSaveInfo>& ItemSaveInfo) const;
	virtual void RegisterToSaveSubsystem_Implementation() override;
	virtual void UnregisterFromSaveSubsystem_Implementation() override;
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	void OnFlightSaveEvent(USaveData* SaveGameObject) const;
	void OnFailSaveEvent(USaveData* SaveGameObject) const;
	
	UPROPERTY()
	TObjectPtr<UAttachableSurface> AttachableComponent;

private:
	void InitAttributes() const;
	
	void SetupAttributeListeners();
	FDelegateHandle StabilityListener;
	void OnStabilityChanged(const FOnAttributeChangeData& Data) const;
	
	void AddTagToAllItems(FGameplayTag Tag) const;
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Default", meta = (AllowPrivateAccess = "true"))
	float MaxHeat = 0.0f;
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Default", meta = (AllowPrivateAccess = "true"))
	float MaxHeatAblation = 0.0f;
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Default", meta = (AllowPrivateAccess = "true"))
	int MaxBananas = 0;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Default", meta = (AllowPrivateAccess = "true"))
	TMap<AActor*, FEffectArrayWrapper> AttachedEffects;
	
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly, Category = "Default", meta = (AllowPrivateAccess = "true"))
	EShipSection SegmentType;
	
	UPROPERTY (BlueprintReadOnly, Category = "Default", meta = (AllowPrivateAccess = "true"))
	AActor* ShipRef;
	
};
