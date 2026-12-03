// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once
#include "CoreMinimal.h"
#include "Banananauts/Enums/ShipSection.h"
#include "Banananauts/Items/ItemBase.h"
#include "ItemSaveInfo.generated.h"

/**
 * Struct for saving item data.
 * 
 * Last Edited: 12/2/2026
 * Author: Julian Kroeger-Miller
 */
USTRUCT(BlueprintType)
struct FItemSaveInfo
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	TSoftClassPtr<AItemBase> ItemType;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	FTransform RelativeTransform;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	bool IsAttachable = false;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int ParentIndex = -1;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	TArray<int> ChildrenIndices;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int Depth = 0;
	
};
