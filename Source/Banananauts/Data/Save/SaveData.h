// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Banananauts/Structs//ItemSaveInfo.h"
#include "GameFramework/SaveGame.h"
#include "SaveData.generated.h"

USTRUCT(Blueprintable)
struct FSectionSaveWrapper
{
	GENERATED_BODY()
	
	UPROPERTY(SaveGame, BlueprintReadWrite, EditAnywhere, Category = "Default", meta = (AllowPrivateAccess = "true"))
	TArray<FItemSaveInfo> SectionItems;
};

USTRUCT(Blueprintable)
struct FSaveAttachTree
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	TObjectPtr<AActor> Item;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	bool IsAttachable = false;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	TArray<int> ChildrenIndices;
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int ParentIndex = -1;
};

/**
 * Save game object that stores persistent data for Banananauts.
 * 
 * Last Edited: 10/17/2026
 * Author: Julian Kroeger-Miller
 */
UCLASS()
class BANANANAUTS_API USaveData : public USaveGame
{
	GENERATED_BODY()
	
public:
	//These MUST be a UPROPERTY to save them
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	TMap<EShipSection, FSectionSaveWrapper> ShipItems;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	float CurrentFuel;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	TMap<TSoftClassPtr<AItemBase>, int> FailItems;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	float IslandTime;
	UPROPERTY(BlueprintReadWrite, EditAnywhere, SaveGame)
	float FlightTime;
};
