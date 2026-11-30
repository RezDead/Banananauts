// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.


#include "C_AttachableSurface.h"
#include "Banananauts/Interfaces/AttachableSegment.h"


UC_AttachableSurface::UC_AttachableSurface()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UC_AttachableSurface::BeginPlay()
{
	Super::BeginPlay();
	
	if (GetOwner() && GetOwner()->Implements<UAttachableSegment>())
	{
		AttachedSegment = GetOwner();
	}
}

bool UC_AttachableSurface::AttachItem(AActor* Item)
{
	if (MaxAttachableItems != -1 || AttachedItems.Num() >= MaxAttachableItems)
	{
		return false;
	}
	
	UC_AttachableSurface* AttachComponent = Cast<UC_AttachableSurface>(Item->GetComponentByClass(UC_AttachableSurface::StaticClass()));
	
	if (!AttachComponent) return false;
	
	UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Item->GetRootComponent());
	
	if (!Root) return false;
	
	AttachComponent->AttachedSegment = AttachedSegment;
	ApplyStats(Item);
	Root->SetSimulatePhysics(false);
	Item->AttachToActor(GetOwner(), FAttachmentTransformRules::KeepWorldTransform);
	AttachedItems.Add(Item, AttachComponent);
	OnAttachItem(Item);
	return true;
}

bool UC_AttachableSurface::DetachItem(AActor* Item)
{
	if (!AttachedItems.Find(Item)) return false;
	
	UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Item->GetRootComponent());
	if (Root) { Root->SetSimulatePhysics(true); }
	
	RemoveStats(Item);
	AttachedItems.FindChecked(Item)->AttachedSegment = nullptr;
	Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	AttachedItems.Remove(Item);
	OnDetachItem(Item);
	return true;
}
