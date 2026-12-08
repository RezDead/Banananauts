// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.


#include "ShipSegmentAttributes.h"

UShipSegmentAttributes::UShipSegmentAttributes()
{
	Heat = 0;
	MaxHeat = 0;
	HeatAblation = 0;
	MaxHeatAblation = 0;
	Bananas = 0;
	MaxBananas = 0;
	Stability = 0;
	MaxStability = 0;
}

void UShipSegmentAttributes::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	//Heat handling
	if (Attribute == GetHeatAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHeat());
	}
	
	//Ablation handling
	else if (Attribute == GetHeatAblationAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHeatAblation());
	}
	
	//Banana handling
	else if (Attribute == GetBananasAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxBananas());
	}
}

void UShipSegmentAttributes::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetHeatAttribute())
	{
		UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
		const float MaxHeatVal = GetMaxHeat();
		if (!ASC || MaxHeatVal <= 0.0f) return;

		const float HeatPercent = NewValue / MaxHeatVal;

		const FGameplayTag ExplosiveTag   = FGameplayTag::RequestGameplayTag("Status.Heat.Explosive");
		const FGameplayTag BurningTag     = FGameplayTag::RequestGameplayTag("Status.Heat.Burning");
		const FGameplayTag OverheatingTag = FGameplayTag::RequestGameplayTag("Status.Heat.Overheating");
		const FGameplayTag OptimalTag     = FGameplayTag::RequestGameplayTag("Status.Heat.Optimal");

		FGameplayTag DesiredTag = OptimalTag;
		if (HeatPercent > 0.99f)      DesiredTag = ExplosiveTag;
		else if (HeatPercent > 0.66f) DesiredTag = BurningTag;
		else if (HeatPercent > 0.33f) DesiredTag = OverheatingTag;

		const TArray<FGameplayTag> AllHeatTags = { ExplosiveTag, BurningTag, OverheatingTag, OptimalTag };
		for (const FGameplayTag& Tag : AllHeatTags)
		{
			if (Tag != DesiredTag)
			{
				if (ASC->HasMatchingGameplayTag(Tag))
				{
					ASC->RemoveLooseGameplayTag(Tag);
				}
			}
		}
		if (!ASC->HasMatchingGameplayTag(DesiredTag))
		{
			ASC->AddLooseGameplayTag(DesiredTag);
		}
		
	}
}

void UShipSegmentAttributes::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	
	if (Attribute == GetHeatAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHeat());
	}
	
	else if (Attribute == GetHeatAblationAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHeatAblation());
	}
	
	else if (Attribute == GetBananasAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxBananas());
	}
}
