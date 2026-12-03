// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.


#include "SnapPoint.h"
#include "Banananauts/Subsystems/SaveSubsystem.h"

ASnapPoint::ASnapPoint()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ASnapPoint::BeginPlay()
{
	Super::BeginPlay();
	
	AttachableComponent = Cast<UAttachableSurface>(GetComponentByClass(UAttachableSurface::StaticClass()));
	Execute_RegisterToSaveSubsystem(this);
}

void ASnapPoint::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	Execute_UnregisterFromSaveSubsystem(this);
}

void ASnapPoint::OnSaveGame_Implementation(USaveData* SaveGameObject, ESaveType SaveEvent)
{
	ISaveable::OnSaveGame_Implementation(SaveGameObject, SaveEvent);
	
	TArray<FAttachedItem> AttachedItems = AttachableComponent->GetAttachTree();
	TArray<FItemSaveInfo> ItemSaveInfo;

	//i = 1 to ignore saving snap as an item
	for (int i = 1; i < AttachedItems.Num(); i++)
	{
		const auto& Data = AttachedItems[i];
		FItemSaveInfo Info;
		Info.ItemType = Data.Item->GetClass();

		const FTransform ItemTransform = Data.Item->GetActorTransform();
		const FTransform SelfTransform = GetActorTransform();
		Info.RelativeTransform = ItemTransform.GetRelativeTransform(SelfTransform);
		
		Info.IsAttachable = Data.IsAttachable;
		Info.ParentIndex = Data.ParentIndex;
		Info.ChildrenIndices = Data.ChildrenIndices;
		Info.Depth = Data.Depth;

		ItemSaveInfo.Add(Info);
	}

	FAttachSaveWrapper Wrapper;
	Wrapper.SectionItems = ItemSaveInfo;

	SaveGameObject->SnapPointItems.Add(UniqueID, Wrapper);
}

void ASnapPoint::OnLoadGame_Implementation(USaveData* SaveGameObject, ESaveType LoadEvent)
{
	ISaveable::OnLoadGame_Implementation(SaveGameObject, LoadEvent);
	
	if (LoadEvent != ESaveType::Flight) return;
	if (!SaveGameObject->SnapPointItems.Contains(UniqueID)) return;

	const TArray<FItemSaveInfo>& ItemSaveInfo = SaveGameObject->SnapPointItems[UniqueID].SectionItems;
	
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	
	TArray<AActor*> SpawnedItems;

	for (const auto& Item : ItemSaveInfo)
	{
		UClass* ItemClass = Item.ItemType.LoadSynchronous();
		if (!ItemClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to load item class for spawning."));
			continue;
		}
		
		const FTransform SpawnTransform = Item.RelativeTransform * GetActorTransform();
		AActor* SpawnedItem = GetWorld()->SpawnActor(ItemClass, &SpawnTransform, SpawnParams);
		
		if (!SpawnedItem)
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to spawn item type: %s, on flight begin"), *ItemClass->GetName());
			continue;
		}
		
		SpawnedItems.Add(SpawnedItem);
		
		// Handle Root Items
		if (Item.Depth <= 1)
		{
			SpawnedItem->DisableComponentsSimulatePhysics();
			AttachableComponent->AttachItem(SpawnedItem);
			continue;
		}
		
		// If not attachable (error) spawn anyway
		if (!ItemSaveInfo[Item.ParentIndex - 1].IsAttachable) continue;
		
		// -1 for parent offset
		const AActor* ParentActor = SpawnedItems[Item.ParentIndex - 1];
		UAttachableSurface* ParentSurface = Cast<UAttachableSurface>(ParentActor->GetComponentByClass(UAttachableSurface::StaticClass()));
		if (!ParentSurface) continue;
		
		ParentSurface->AttachItem(SpawnedItem);
	}
}

void ASnapPoint::RegisterToSaveSubsystem_Implementation()
{
	ISaveable::RegisterToSaveSubsystem_Implementation();
	
	if (USaveSubsystem* SaveSubsystem = GetGameInstance()->GetSubsystem<USaveSubsystem>())
	{
		SaveSubsystem->RegisterSaveable(this, ESaveType::Flight);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("ASnapPoint::RegisterToSaveSubsystem_Implementation - SaveSubsystem is null, how did we get here?"))
	}
}

void ASnapPoint::UnregisterFromSaveSubsystem_Implementation()
{
	ISaveable::UnregisterFromSaveSubsystem_Implementation();
	
	if (USaveSubsystem* Subsystem = GetGameInstance()->GetSubsystem<USaveSubsystem>())
	{
		Subsystem->UnregisterSaveable(this, ESaveType::Flight);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("ASnapPoint::UnregisterFromSaveSubsystem_Implementation - SaveSubsystem is null, how did we get here?"))
	}
}

