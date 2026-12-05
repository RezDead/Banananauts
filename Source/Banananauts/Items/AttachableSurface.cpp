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
bool UAttachableSurface::DetectCycle(UAttachableSurface* ItemSurface) const
{
	if (!ItemSurface) return false;
	
	// Only floating surfaces (their own root) can be attached
	if (ItemSurface->RootSurface != ItemSurface) return true;
	
	// Cannot attach the root of our own tree to it
	return ItemSurface == RootSurface;
}

/**
 * Attaches an attachable surface
 * @param SurfaceActor Actor with attachable surface
 * @return True if success, false if not
 */
bool UAttachableSurface::AttachSurface(AActor* SurfaceActor)
{
	if (!IsValid(SurfaceActor) || SurfaceActor == GetOwner()) return false;
	
	UAttachableSurface* SurfaceComponent = SurfaceActor->FindComponentByClass<UAttachableSurface>();
	if (!SurfaceComponent || DetectCycle(SurfaceComponent)) return false;
	
	HandleAttachAttachable(SurfaceActor, SurfaceComponent);
	return true;
}


bool UAttachableSurface::CanAttachItem_Implementation(AActor* Item)
{
	if (!IsValid(Item) || !Cast<AItemBase>(Item) || Item == GetOwner()) return false;
	if (MaxAttachableItems != -1 && AttachedItems.Num() >= MaxAttachableItems) return false;
	// Detect Cycle
	if (UAttachableSurface* SurfaceComponent = Item->FindComponentByClass<UAttachableSurface>(); DetectCycle(SurfaceComponent)) return false;
	return true;
}

/**
 * Attaches an item to this surface
 * @param Item Item to attach
 * @return True if success, false if not
 */
bool UAttachableSurface::AttachItem(AActor* Item)
{
	if (!CanAttachItem(Item)) return false;
	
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
	
	UAttachableSurface* SurfaceComponent = Item->FindComponentByClass<UAttachableSurface>();
	HandleAttachAttachable(Item, SurfaceComponent);
	return true;
}

/**
 * Searches the entire tree for an item and detaches it
 * @param Item Item to detach
 * @return True if success, false if not
 */
bool UAttachableSurface::DetachItemFromTree(AActor* Item)
{
	if (!IsValid(Item)) return false;
	
	return DetachInChildren(Item);
}

/**
 * Recursive helper for detaching in children.
 * Checks the current node before children.
 * @param Item Item to detach
 * @return True if success, false if not
 */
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

/**
 * Handles what happens when attaching an attachable
 * @param AttachedItem Actor attached
 * @param SurfaceComponent Surface component
 */
void UAttachableSurface::HandleAttachAttachable(AActor* AttachedItem, UAttachableSurface* SurfaceComponent)
{
	if (!IsValid(AttachedItem) || !SurfaceComponent) return;
	
	AttachedAttachables.Add(AttachedItem, SurfaceComponent);
	SurfaceComponent->UpdateRootSurface(RootSurface);
}

/**
 * Handled in children and triggers what exposes room for blueprint functionality
 */
void UAttachableSurface::OnAttachItem_Implementation(AActor* Item)
{
}

/**
 * Detaches an attachable surface
 * @param Surface Actor with attachable surface
 * @return True if success, false if not
 */
bool UAttachableSurface::DetachSurface(AActor* Surface)
{
	if (!IsValid(Surface) || !AttachedAttachables.Contains(Surface)) return false;
	
	// Surfaces attached as items also need to be physically detached
	if (AttachedItems.Contains(Surface)) return DetachItem(Surface);
	
	HandleDetachAttachable(Surface);
	return true;
}

/**
 * Detaches an item to this surface
 * @param Item Item to attach
 * @return True if success, false if not
 */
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

/**
 * Handles what happens when detaching an attachable
 * @param DetachedActor Actor detached
 */
void UAttachableSurface::HandleDetachAttachable(AActor* DetachedActor)
{
	TObjectPtr<UAttachableSurface> SurfaceComponent;
	if (!AttachedAttachables.RemoveAndCopyValue(DetachedActor, SurfaceComponent)) return;
	if (!IsValid(SurfaceComponent)) return;
	
	SurfaceComponent->DetachAllChildren();
	SurfaceComponent->UpdateRootSurface(SurfaceComponent);
}

/**
 * Detaches all attached children of THIS surface component
 */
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

/**
 * Handles what happens when an attached item is destroyed
 * @param DestroyedActor Destroyed Actor
 */
void UAttachableSurface::HandleAttachedItemDestroyed(AActor* DestroyedActor)
{
	if (!DestroyedActor) return;
	DetachItem(DestroyedActor);
}

/**
 * Handled in children and triggers what exposes room for blueprint functionality
 */
void UAttachableSurface::OnDetachItem_Implementation(AActor* Item)
{
}

/**
 * Applies the stats of an item to the attached segment
 * @param Item Item Ref
 * @param Segment Segment Ref
 */
void UAttachableSurface::ApplyStatsForItem(AActor* Item, AActor* Segment)
{
	if (!IsValid(Item) || !IsValid(Segment)) return;
	
	IAttachableSegment::Execute_AddStats(Segment, Item);
	
	UE_LOG(LogTemp, Log, TEXT("Applying stats for item %s"), *Item->GetName());
}

/**
 * Removes the stats of an item from the attached segment
 * @param Item Item Ref
 * @param Segment Segment Ref
 */
void UAttachableSurface::RemoveStatsForItem(AActor* Item, AActor* Segment)
{
	if (!IsValid(Item)) return;
	
	IAttachableSegment::Execute_RemoveStats(Segment, Item);
	
	UE_LOG(LogTemp, Log, TEXT("Removing stats for item %s"), *Item->GetName());
}

/**
 * Gets all attached items including from children
 * @return Array of attached items
 */
TArray<AActor*> UAttachableSurface::GetAttachedItems()
{
	TArray<AActor*> AttachedActors;
	GetAttachedActorsHelper(AttachedActors);
	return AttachedActors;
}

/**
 * Returns information regarding the tree
 * @return Array of item information ordered by depth
 */
TArray<FAttachedItem> UAttachableSurface::GetAttachTree()
{
	TArray<FAttachedItem> Tree;
	FAttachedItem Root;
	Root.Item = GetOwner();
	Root.ParentIndex = -1;
	Root.IsAttachable = true;
	Root.Depth = 0;
	Tree.Add(Root);
	
	AttachTreeHelper(Tree, 0, 1);
	
	SortAttachTreeByDepth(Tree);	
	
	/*for (const auto& Item : Tree)
	{
		UE_LOG(LogTemp, Log, TEXT("Attached Item: %s, Parent Index: %d, Attachable: %d, Depth: %d"), *Item.Item->GetName(), Item.ParentIndex, Item.IsAttachable, Item.Depth);
	}*/
	
	return Tree;
}

/**
 * Recursive helper for getting the attach tree
 * @param Tree Current Tree Array
 * @param ParentIndex Index of parent attach
 * @param Depth Current depth
 */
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

/**
 * Sorts an attachment tree in ascending depth order while preserving original order for items at the same depth.
 * Updates parent and child index references so they continue to point to the correct items after reordering.
 * @param Tree Attachment tree to sort and reindex in place.
 */
void UAttachableSurface::SortAttachTreeByDepth(TArray<FAttachedItem>& Tree)
{
	struct FIndexedAttachedItem
	{
		FAttachedItem Item;
		int OldIndex = INDEX_NONE;
	};

	TArray<FIndexedAttachedItem> IndexedTree;
	IndexedTree.Reserve(Tree.Num());

	for (int Index = 0; Index < Tree.Num(); ++Index)
	{
		IndexedTree.Add({ .Item = Tree[Index], .OldIndex = Index });
	}

	IndexedTree.Sort([](const FIndexedAttachedItem& A, const FIndexedAttachedItem& B)
	{
		return A.Item.Depth < B.Item.Depth;
	});

	TArray<int> OldIndexToNewIndex;
	OldIndexToNewIndex.SetNum(Tree.Num());

	for (int NewIndex = 0; NewIndex < IndexedTree.Num(); ++NewIndex)
	{
		OldIndexToNewIndex[IndexedTree[NewIndex].OldIndex] = NewIndex;
	}

	Tree.Reset(IndexedTree.Num());

	for (const auto& [Item, OldIndex] : IndexedTree)
	{
		Tree.Add(Item);
	}

	for (FAttachedItem& Item : Tree)
	{
		if (Item.ParentIndex != INDEX_NONE)
		{
			Item.ParentIndex = OldIndexToNewIndex[Item.ParentIndex];
		}

		for (int& ChildIndex : Item.ChildrenIndices)
		{
			ChildIndex = OldIndexToNewIndex[ChildIndex];
		}
	}
}

/**
 * Helped to get all attached actors. Bottom up.
 * @param AttachedActors Gets all attached actors of this and children
 */
void UAttachableSurface::GetAttachedActorsHelper(TArray<AActor*>& AttachedActors)
{
	for (const auto& Pair : AttachedAttachables)
	{
		Pair.Value->GetAttachedActorsHelper(AttachedActors);
	}
	
	AttachedActors.Append(AttachedItems);
}

/**
 * Gets the currently connected segment
 * @return Segment if valid, nullptr if not
 */
AActor* UAttachableSurface::GetConnectedSegment() const
{
	return IsValid(RootSurface) ? RootSurface->AttachedSegment.Get() : nullptr;
}

/**
 * Updates the root surface in children upon update
 * @param NewRoot New root surface
 */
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