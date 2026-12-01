// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "C_AttachableSurface.generated.h"

UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BANANANAUTS_API UC_AttachableSurface : public UActorComponent
{
	GENERATED_BODY()

public:
	UC_AttachableSurface();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	bool DetectCycle(UC_AttachableSurface* ItemSurface);

	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TObjectPtr<AActor> AttachedSegment;
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TObjectPtr<UC_AttachableSurface> RootSurface;
	
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool AttachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool DetachItem(AActor* Item);
	
	UFUNCTION(BlueprintCallable, Category = "Attach SurfaceActor")
	bool AttachSurface(AActor* SurfaceActor);
	UFUNCTION(BlueprintCallable, Category = "Attach Surface")
	bool DetachSurface(AActor* Surface);
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Attach Item")
	void OnAttachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Attach Item")
	void OnDetachItem(AActor* Item);
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Item")
	void AddStats(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Item")
	void RemoveStats(AActor* Item);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Attach Item")
	int MaxAttachableItems = -1; // -1 = no limit
	
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TArray<TObjectPtr<AActor>> AttachedItems;
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TMap<TObjectPtr<AActor>, TObjectPtr<UC_AttachableSurface>> AttachedAttachables;
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TArray<TObjectPtr<AActor>> AppliedStatsItems;
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TObjectPtr<AActor> LastAppliedSegment;
	
	void HandleAttachAttachable(AActor* AttachedItem, UC_AttachableSurface* SurfaceComponent);
	void HandleDetachAttachable(AActor* DetachedActor, UC_AttachableSurface* SurfaceComponent);
	void PropagateTree();
	
	void ApplyStatsForItem(AActor* Item, AActor* Segment);
	void RemoveStatsForItem(AActor* Item, AActor* Segment);

	UFUNCTION()
	void HandleAttachedItemDestroyed(AActor* DestroyedActor);
};