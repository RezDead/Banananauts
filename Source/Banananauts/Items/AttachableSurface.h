// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttachableSurface.generated.h"

USTRUCT(Blueprintable)
struct FAttachedItem
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<AActor> Item;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool IsAttachable = false;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<int> ChildrenIndices;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int ParentIndex = -1;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int Depth = 0; 
	
};

UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BANANANAUTS_API UAttachableSurface : public UActorComponent
{
	GENERATED_BODY()

public:
	UAttachableSurface();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TObjectPtr<AActor> AttachedSegment;
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TObjectPtr<UAttachableSurface> RootSurface;
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, BlueprintPure, Category = "Attach Item")
	bool CanAttachItem(AActor* Item);
	
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool AttachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool DetachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool DetachItemFromTree(AActor* Item);
	
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	void DetachAllChildren();
	
	UFUNCTION(BlueprintCallable, Category = "Attach Surface")
	bool AttachSurface(AActor* SurfaceActor);
	UFUNCTION(BlueprintCallable, Category = "Attach Surface")
	bool DetachSurface(AActor* Surface);
	
	UFUNCTION(BlueprintPure, BlueprintCallable, Category = "Attach Item")
	TArray<AActor*> GetAttachedItems();
	UFUNCTION(BlueprintPure, BlueprintCallable, Category = "Attach Item")
	TArray<FAttachedItem> GetAttachTree();
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Attach Item")
	void OnAttachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Attach Item")
	void OnDetachItem(AActor* Item);
	
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Item")
	void AddStats(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Item")
	void RemoveStats(AActor* Item);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Default")
	int MaxAttachableItems = -1; // -1 = no limit
	
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TArray<TObjectPtr<AActor>> AttachedItems;
	UPROPERTY(BlueprintReadOnly, Category = "Attach Item")
	TMap<TObjectPtr<AActor>, TObjectPtr<UAttachableSurface>> AttachedAttachables;
	
	bool DetectCycle(UAttachableSurface* ItemSurface) const;
	AActor* GetConnectedSegment() const;
	void GetAttachedActorsHelper(TArray<AActor*>& AttachedActors);
	
	void HandleAttachAttachable(AActor* AttachedItem, UAttachableSurface* SurfaceComponent);
	void HandleDetachAttachable(AActor* DetachedActor);
	
	void ApplyStatsForItem(AActor* Item, AActor* Segment);
	void RemoveStatsForItem(AActor* Item, AActor* Segment);

	void UpdateRootSurface(UAttachableSurface* NewRoot);
	
	UFUNCTION()
	void HandleAttachedItemDestroyed(AActor* DestroyedActor);
	
	bool DetachInChildren(AActor* Item);
	void AttachTreeHelper(TArray<FAttachedItem>& Tree, int ParentIndex, int Depth);
	static void SortAttachTreeByDepth(TArray<FAttachedItem>& Tree);

};