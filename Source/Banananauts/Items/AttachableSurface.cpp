// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#include "AttachableSurface.h"
#include "ItemBase.h"
#include "Banananauts/Interfaces/AttachableSegment.h"

UAttachableSurface::UAttachableSurface()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAttachableSurface::BeginPlay()
{
	Super::BeginPlay();
	
	RootSurface = this;
	
	if (GetOwner() && GetOwner()->Implements<UAttachableSegment>())
	{
		AttachedSegment = GetOwner();
	}
}

void UAttachableSurface::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Segment = GetConnectedSegment())
	{
		for (AActor* Item : AttachedItems)
		{
			RemoveStatsForItem(Item, Segment);
		}
	}

	Super::EndPlay(EndPlayReason);
}

/**
 * Cycle & duplicate attachment prevention on attachment
 * @param ItemSurface Reference to the surface trying to attach
 * @return true if there will be a cycle, false if not
 */
bool UAttachableSurface::DetectCycle(UAttachableSurface* ItemSurface)
{
	if (!ItemSurface) return false;
	
	// Only floating surfaces (their own root) can be attached
	if (ItemSurface->RootSurface != ItemSurface) return true;
	
	// Cannot attach the root of our own tree to it
	return ItemSurface == RootSurface;
}

bool UAttachableSurface::AttachSurface(AActor* SurfaceActor)
{
	if (!IsValid(SurfaceActor) || SurfaceActor == GetOwner()) return false;
	
	UAttachableSurface* SurfaceComponent = SurfaceActor->FindComponentByClass<UAttachableSurface>();
	if (!SurfaceComponent || DetectCycle(SurfaceComponent)) return false;
	
	HandleAttachAttachable(SurfaceActor, SurfaceComponent);
	return true;
}

bool UAttachableSurface::AttachItem(AActor* Item)
{
	if (!IsValid(Item) || !Cast<AItemBase>(Item) || Item == GetOwner()) return false;

	if (MaxAttachableItems != -1 && AttachedItems.Num() >= MaxAttachableItems)
	{
		return false;
	}

	UAttachableSurface* SurfaceComponent = Item->FindComponentByClass<UAttachableSurface>();
	
	if (DetectCycle(SurfaceComponent)) return false;
	
	UPrimitiveComponent* ParentComp = Cast<UPrimitiveComponent>(Item->GetRootComponent());
	if (!ParentComp) return false;
	
	Item->SetActorEnableCollision(true);
	
	const FAttachmentTransformRules AttachRules(EAttachmentRule::KeepWorld,true);
	if (!Item->AttachToActor(GetOwner(), AttachRules))
		UE_LOG(LogTemp, Warning, TEXT("AttachItem failed to attach %s to %s"), *Item->GetName(), *GetOwner()->GetName());
	
	AttachedItems.Add(Item);
	Item->OnDestroyed.AddDynamic(this, &UAttachableSurface::HandleAttachedItemDestroyed);
	
	if (AActor* Segment = GetConnectedSegment())
	{
		ApplyStatsForItem(Item, Segment);
	}

	OnAttachItem(Item);
	HandleAttachAttachable(Item, SurfaceComponent);
	return true;
}

bool UAttachableSurface::DetachItemFromTree(AActor* Item)
{
	if (!IsValid(Item)) return false;
	
	return DetachInChildren(Item);
}

bool UAttachableSurface::DetachInChildren(AActor* Item)
{
	if (AttachedItems.Contains(Item)) return DetachItem(Item);
	if (AttachedAttachables.IsEmpty()) return false;
	
	for (const auto& Pair : AttachedAttachables)
	{
		if (Pair.Value->DetachInChildren(Item)) return true;
	}
	
	return false;
}

void UAttachableSurface::HandleAttachAttachable(AActor* AttachedItem, UAttachableSurface* SurfaceComponent)
{
	if (!IsValid(AttachedItem) || !SurfaceComponent) return;
	
	AttachedAttachables.Add(AttachedItem, SurfaceComponent);
	SurfaceComponent->UpdateRootSurface(RootSurface);
}

void UAttachableSurface::OnAttachItem_Implementation(AActor* Item)
{
}

bool UAttachableSurface::DetachSurface(AActor* Surface)
{
	if (!IsValid(Surface) || !AttachedAttachables.Contains(Surface)) return false;
	
	// Surfaces attached as items also need to be physically detached
	if (AttachedItems.Contains(Surface)) return DetachItem(Surface);
	
	HandleDetachAttachable(Surface);
	return true;
}

bool UAttachableSurface::DetachItem(AActor* Item)
{
	if (!IsValid(Item) || !AttachedItems.Contains(Item)) return false;
	
	// Bottom-up: float the item's own children before detaching the item itself
	HandleDetachAttachable(Item);
	
	Item->OnDestroyed.RemoveDynamic(this, &UAttachableSurface::HandleAttachedItemDestroyed);
	
	if (AActor* Segment = GetConnectedSegment())
	{
		RemoveStatsForItem(Item, Segment);
	}

	Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Item->GetRootComponent()))
	{
		Root->SetSimulatePhysics(true);
		Root->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	
	AttachedItems.Remove(Item);
	OnDetachItem(Item);
	return true;
}

void UAttachableSurface::HandleDetachAttachable(AActor* DetachedActor)
{
	TObjectPtr<UAttachableSurface> SurfaceComponent;
	if (!AttachedAttachables.RemoveAndCopyValue(DetachedActor, SurfaceComponent)) return;
	if (!IsValid(SurfaceComponent)) return;
	
	SurfaceComponent->DetachAllChildren();
	SurfaceComponent->UpdateRootSurface(SurfaceComponent);
}

void UAttachableSurface::DetachAllChildren()
{
	const TArray<TObjectPtr<AActor>> ItemsToDetach = AttachedItems;
	for (AActor* Item : ItemsToDetach)
	{
		DetachItem(Item);
	}
	
	// Surfaces attached via AttachSurface are not in AttachedItems
	TArray<TObjectPtr<AActor>> SurfacesToDetach;
	AttachedAttachables.GetKeys(SurfacesToDetach);
	for (AActor* Surface : SurfacesToDetach)
	{
		HandleDetachAttachable(Surface);
	}
}

void UAttachableSurface::HandleAttachedItemDestroyed(AActor* DestroyedActor)
{
	if (!DestroyedActor) return;
	DetachItem(DestroyedActor);
}

void UAttachableSurface::OnDetachItem_Implementation(AActor* Item)
{
}

void UAttachableSurface::ApplyStatsForItem(AActor* Item, AActor* Segment)
{
	if (!IsValid(Item) || !IsValid(Segment)) return;
	
	IAttachableSegment::Execute_AddStats(Segment, Item);
	
	UE_LOG(LogTemp, Log, TEXT("Applying stats for item %s"), *Item->GetName());
}

void UAttachableSurface::RemoveStatsForItem(AActor* Item, AActor* Segment)
{
	if (!IsValid(Item)) return;
	
	IAttachableSegment::Execute_RemoveStats(Segment, Item);
	
	UE_LOG(LogTemp, Log, TEXT("Removing stats for item %s"), *Item->GetName());
}

TArray<AActor*> UAttachableSurface::GetAttachedItems()
{
	TArray<AActor*> AttachedActors;
	GetAttachedActorsHelper(AttachedActors);
	return AttachedActors;
}

TArray<FAttachedItem> UAttachableSurface::GetAttachTree()
{
	TArray<FAttachedItem> Tree;
	FAttachedItem Root;
	Root.Item = GetOwner();
	Root.ParentIndex = -1;
	Root.IsAttachable = true;
	Root.Depth = 0;
	Tree.Add(Root);
	
	for (int i = 0; i < AttachedItems.Num(); i++)
	{
		AttachTreeHelper(Tree, 0, 1);
	}
	
	Tree.Sort([](const FAttachedItem& A, const FAttachedItem& B) {return A.Depth < B.Depth;});
	
	/*for (const auto& Item : Tree)
	{
		UE_LOG(LogTemp, Log, TEXT("Attached Item: %s, Parent Index: %d, Attachable: %d, Depth: %d"), *Item.Item->GetName(), Item.ParentIndex, Item.IsAttachable, Item.Depth);
	}*/
	
	return Tree;
}

void UAttachableSurface::AttachTreeHelper(TArray<FAttachedItem>& Tree, const int ParentIndex, const int Depth)
{
	//Int is the index of the attachable
	TArray<TPair<AActor*, int>> AttachedAttachablePairs;
	
	//Add all children
	for (auto& Item : AttachedItems)
	{
		FAttachedItem Data;
		Data.Item = Item;
		Data.ParentIndex = ParentIndex;
		Tree[ParentIndex].ChildrenIndices.Add(Tree.Num());
		if (AttachedAttachables.Contains(Item))
		{
			Data.IsAttachable = true;
			//Store attachables to add their children
			AttachedAttachablePairs.Emplace(Item,Tree.Num());
		}
		Data.Depth = Depth;
		Tree.Add(Data);
	}
	
	//Add all attachable children
	for (auto& Pair : AttachedAttachablePairs)
	{
		AttachedAttachables[Pair.Key]->AttachTreeHelper(Tree, Pair.Value, Depth + 1);
	}
}

void UAttachableSurface::GetAttachedActorsHelper(TArray<AActor*>& AttachedActors)
{
	for (const auto& Pair : AttachedAttachables)
	{
		Pair.Value->GetAttachedActorsHelper(AttachedActors);
	}
	
	AttachedActors.Append(AttachedItems);
}

AActor* UAttachableSurface::GetConnectedSegment() const
{
	return IsValid(RootSurface) ? RootSurface->AttachedSegment.Get() : nullptr;
}

void UAttachableSurface::UpdateRootSurface(UAttachableSurface* NewRoot)
{
	RootSurface = NewRoot;
	for (const auto& Pair : AttachedAttachables)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->UpdateRootSurface(NewRoot);
		}
	}
}