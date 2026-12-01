// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#include "C_AttachableSurface.h"
#include "ItemBase.h"
#include "Banananauts/Interfaces/AttachableSegment.h"

UC_AttachableSurface::UC_AttachableSurface()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UC_AttachableSurface::BeginPlay()
{
	Super::BeginPlay();
	
	RootSurface = this;
	
	if (GetOwner() && GetOwner()->Implements<UAttachableSegment>())
	{
		AttachedSegment = GetOwner();
	}
}

void UC_AttachableSurface::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (LastAppliedSegment)
	{
		for (AActor* Item : AppliedStatsItems)
		{
			RemoveStatsForItem(Item, LastAppliedSegment);
		}
		AppliedStatsItems.Empty();
		LastAppliedSegment = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

/**
 * Cycle & duplicate attachment prevention on attachment
 * @param ItemSurface Reference to the surface trying to attach
 * @return true if there will be a cycle, false if not
 */
bool UC_AttachableSurface::DetectCycle(UC_AttachableSurface* ItemSurface)
{
	if (ItemSurface)
	{
		// Cannot attach if Item is already part of the same tree hierarchy
		if (ItemSurface->RootSurface == this->RootSurface && this->RootSurface != nullptr && this->RootSurface != this)
		{
			return true;
		}
		if (ItemSurface == this->RootSurface)
		{
			return true;
		}
	}
	return false;
}

bool UC_AttachableSurface::AttachSurface(AActor* SurfaceActor)
{
	UC_AttachableSurface* SurfaceComponent = Cast<UC_AttachableSurface>(SurfaceActor->GetComponentByClass(UC_AttachableSurface::StaticClass()));
	if (!IsValid(SurfaceActor) || !SurfaceComponent || SurfaceActor == GetOwner()) return false;
	
	if (DetectCycle(SurfaceComponent)) return false;
	
	HandleAttachAttachable(SurfaceActor, SurfaceComponent);
	PropagateTree();
	
	return true;
}

bool UC_AttachableSurface::AttachItem(AActor* Item)
{
	if (!IsValid(Item) || !Cast<AItemBase>(Item) || Item == GetOwner()) return false;

	if (MaxAttachableItems != -1 && AttachedItems.Num() >= MaxAttachableItems)
	{
		return false;
	}

	UC_AttachableSurface* SurfaceComponent = Item->FindComponentByClass<UC_AttachableSurface>();
	
	if (DetectCycle(SurfaceComponent)) return false;
	
	UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Item->GetRootComponent());
	if (!Root) return false;
	Root->SetSimulatePhysics(false);
	
	Item->AttachToActor(GetOwner(), FAttachmentTransformRules::KeepWorldTransform);
	AttachedItems.Add(Item);
	Item->OnDestroyed.AddDynamic(this, &UC_AttachableSurface::HandleAttachedItemDestroyed);

	OnAttachItem(Item);
	HandleAttachAttachable(Item, SurfaceComponent);
	PropagateTree();
	return true;
}

void UC_AttachableSurface::HandleAttachAttachable(AActor* AttachedItem, UC_AttachableSurface* SurfaceComponent)
{
	if (!IsValid(AttachedItem) || !SurfaceComponent) return;
	
	AttachedAttachables.Add(AttachedItem, SurfaceComponent);
}

void UC_AttachableSurface::OnAttachItem_Implementation(AActor* Item)
{
}

bool UC_AttachableSurface::DetachSurface(AActor* Surface)
{
	UC_AttachableSurface* SurfaceComponent = Cast<UC_AttachableSurface>(Surface->GetComponentByClass(UC_AttachableSurface::StaticClass()));
	if (!IsValid(Surface) || !SurfaceComponent) return false;
	
	HandleDetachAttachable(Surface, SurfaceComponent);
	return true;
}

bool UC_AttachableSurface::DetachItem(AActor* Item)
{
	if (!IsValid(Item) || !AttachedItems.Contains(Item)) return false;
	
	Item->OnDestroyed.RemoveDynamic(this, &UC_AttachableSurface::HandleAttachedItemDestroyed);

	UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Item->GetRootComponent());
	Root->SetSimulatePhysics(true);
	
	Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	
	if (AppliedStatsItems.Contains(Item))
	{
		RemoveStatsForItem(Item, LastAppliedSegment);
		AppliedStatsItems.Remove(Item);
	}
	
	AttachedItems.Remove(Item);
	OnDetachItem(Item);
	if (UC_AttachableSurface* SurfaceComponent = AttachedAttachables.FindRef(Item))
		HandleDetachAttachable(Item, SurfaceComponent);
	return true;
}

void UC_AttachableSurface::HandleDetachAttachable(AActor* DetachedActor, UC_AttachableSurface* SurfaceComponent)
{
	if (!IsValid(DetachedActor) || !SurfaceComponent) return;
	if (!AttachedAttachables.Contains(DetachedActor)) return;
	
	AttachedAttachables.Remove(DetachedActor);
	SurfaceComponent->RootSurface = SurfaceComponent;
	SurfaceComponent->PropagateTree();
	
}

void UC_AttachableSurface::HandleAttachedItemDestroyed(AActor* DestroyedActor)
{
	if (!DestroyedActor) return;
	DetachItem(DestroyedActor);
}

void UC_AttachableSurface::OnDetachItem_Implementation(AActor* Item)
{
}

void UC_AttachableSurface::ApplyStatsForItem(AActor* Item, AActor* Segment)
{
	if (!IsValid(Item) || !IsValid(Segment)) return;
	
	UE_LOG(LogTemp, Log, TEXT("Applying stats for item %s"), *Item->GetName());
}

void UC_AttachableSurface::RemoveStatsForItem(AActor* Item, AActor* Segment)
{
	if (!IsValid(Item)) return;
	
	UE_LOG(LogTemp, Log, TEXT("Removing stats for item %s"), *Item->GetName());
}

void UC_AttachableSurface::PropagateTree()
{
	AActor* CurrentSegment = (IsValid(RootSurface) ? RootSurface->AttachedSegment.Get() : nullptr);
	const bool bIsConnectedToSegment = (CurrentSegment != nullptr);

	//Propagate RootSurface down the hierarchy
	for (const auto& Pair : AttachedAttachables)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->RootSurface = RootSurface;
			Pair.Value->PropagateTree();
		}
	}
    
	//Apply or remove stats for all directly attached items
	if (bIsConnectedToSegment)
	{
		if (LastAppliedSegment && LastAppliedSegment != CurrentSegment)
		{
			for (AActor* Item : AppliedStatsItems)
			{
				RemoveStatsForItem(Item, LastAppliedSegment);
			}
			AppliedStatsItems.Empty();
		}

		LastAppliedSegment = CurrentSegment;

		for (AActor* Item : AttachedItems)
		{
			if (IsValid(Item) && !AppliedStatsItems.Contains(Item))
			{
				ApplyStatsForItem(Item, CurrentSegment);
				AppliedStatsItems.Add(Item);
			}
		}
	}
	else
	{
		if (LastAppliedSegment)
		{
			for (AActor* Item : AppliedStatsItems)
			{
				RemoveStatsForItem(Item, LastAppliedSegment);
			}
		}
		AppliedStatsItems.Empty();
		LastAppliedSegment = nullptr;
	}
}