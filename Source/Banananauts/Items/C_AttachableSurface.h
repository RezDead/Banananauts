// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "C_AttachableSurface.generated.h"


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BANANANAUTS_API UC_AttachableSurface : public UActorComponent
{
	GENERATED_BODY()

public:
	UC_AttachableSurface();
	
	virtual void BeginPlay() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<AActor> AttachedSegment;
	
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool AttachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, Category = "Attach Item")
	bool DetachItem(AActor* Item);
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Item")
	void OnAttachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Item")
	void OnDetachItem(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Stats")
	void ApplyStats(AActor* Item);
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Attach Stats")
	void RemoveStats(AActor* Item);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int MaxAttachableItems = -1; // -1 = no limit
	
	UPROPERTY(BlueprintReadOnly)
	TMap<AActor*,UC_AttachableSurface*> AttachedItems;
};
