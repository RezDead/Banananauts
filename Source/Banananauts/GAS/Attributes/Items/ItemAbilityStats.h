// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "ItemAbilityStats.generated.h"

UCLASS()
class BANANANAUTS_API UItemAbilityStats : public UAttributeSet
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly, Category = "Size")
	FGameplayAttributeData Size;
	ATTRIBUTE_ACCESSORS_BASIC(UItemAbilityStats, Size)
	
	UPROPERTY(BlueprintReadOnly, Category = "Strength")
	FGameplayAttributeData Strength;
	ATTRIBUTE_ACCESSORS_BASIC(UItemAbilityStats, Strength)
	
	UPROPERTY(BlueprintReadOnly, Category = "Duration")
	FGameplayAttributeData Duration;
	ATTRIBUTE_ACCESSORS_BASIC(UItemAbilityStats, Duration)
	
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
};
