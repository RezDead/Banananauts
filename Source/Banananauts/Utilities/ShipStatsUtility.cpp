// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.


#include "ShipStatsUtility.h"

#include "Banananauts/Data/Tables/TRB_Levels.h"
#include "Banananauts/GAS/Attributes/Items/ItemStability.h"
#include "Banananauts/GAS/Effects/EModifyBananas.h"

//Variables
float UShipStatsUtility::NegativeDoubleChance = 50.0f;
float UShipStatsUtility::AdheredEventBlockChance = 10.0f;

/**
 * Gets the total value of all of a ship segment attribute
 * 
 * @param Attribute Attribute to get the total of
 * @param Segments Map of segments
 * @return Total value of the attributes
 */
float UShipStatsUtility::GetAttributeTotal(const FGameplayAttribute& Attribute,
                                           const TMap<EShipSection, AShipSegmentManager*>& Segments)
{
	float Total = 0;
	for (const TPair<EShipSection, AShipSegmentManager*>& SegmentPair : Segments)
	{
		const AShipSegmentManager* Segment = SegmentPair.Value;
		if (!Segment){continue;}
		
		UAbilitySystemComponent* ASC = Segment->GetAbilitySystemComponent();
		if (!ASC) {continue;}
		
		Total += ASC->GetNumericAttribute(Attribute);
	}
	return Total;
}

/**
 * Use bananas from the ship and its segments if available.
 * 
 * @param Amount Number of bananas to use. Must be greater than 0.
 * @param Segments Map of ship section types to segment instances.
 * @return True if the operation was successful, false if bananas are insufficient or invalid amount.
 */
bool UShipStatsUtility::UseBananas(int& Amount, const TMap<EShipSection, AShipSegmentManager*>& Segments)
{
	if (Amount <= 0) {return false;}
	//Banana Count < Amount
	if (GetAttributeTotal(UShipSegmentAttributes::GetBananasAttribute(), Segments) < Amount){return false;}
	
	for (const TPair<EShipSection, AShipSegmentManager*>& SegmentPair : Segments)
	{
		AShipSegmentManager* Segment = SegmentPair.Value;
		if (!Segment)
		{
			continue;
		}

		if (RemoveBananaHelper(Amount, Segment)) {return true;}
	}
	return false;
}

/**
 * Try to add bananas to the ship and its segments if you can add.
 * 
 * @param Amount Number of bananas to add. Must be greater than 0.
 * @param Segments Map of ship section types to segment instances.
 * @return True if the operation was successful, false if bananas are full or invalid amount added.
 */
bool UShipStatsUtility::AddBananas(int& Amount, const TMap<EShipSection, AShipSegmentManager*>& Segments)
{
	if (Amount <= 0) {return false;}
	if (GetAttributeTotal(UShipSegmentAttributes::GetBananasAttribute(), Segments) >= GetAttributeTotal(
		UShipSegmentAttributes::GetMaxBananasAttribute(), Segments)) { return false; }
	
	for (const TPair<EShipSection, AShipSegmentManager*>& SegmentPair : Segments)
	{
		AShipSegmentManager* Segment = SegmentPair.Value;
		if (!Segment)
		{
			continue;
		}

		if (AddBananaHelper(Amount, Segment)) {return true;}
	}
	return false;
}

/**
 * Pop off a specified number of random items from a designated ship section.
 * 
 * @param Section Section of the ship to pop off.
 * @param Segments Map of ship segment references.
 * @param Amount Number of items to pop off.
 */
void UShipStatsUtility::TriggerEvent(const EShipSection Section, const TMap<EShipSection, AShipSegmentManager*>& Segments, int Amount)
{
	if (Amount <= 0 || Segments.Num() <= 0)
	{
		return;
	}
	
	StabilityEventHelper(Section, Segments, Amount);
	
	TArray<TPair<AActor*,EShipSection>> AttachedItems;
	
	switch (Section)
	{
	case EShipSection::Whole:
		if (Segments.Find(EShipSection::Nose))
			for (const auto& Item : Segments[EShipSection::Nose]->GetAttachedItems())
				AttachedItems.Add({Item, EShipSection::Nose});
		if (Segments.Find(EShipSection::Body))
			for (const auto& Item : Segments[EShipSection::Body]->GetAttachedItems())
				AttachedItems.Add({Item, EShipSection::Body});
		if (Segments.Find(EShipSection::Tail))
			for (const auto& Item : Segments[EShipSection::Tail]->GetAttachedItems())
				AttachedItems.Add({Item, EShipSection::Tail});
		break;
	case EShipSection::Nose:
		if (Segments.Find(EShipSection::Nose))
			for (const auto& Item : Segments[EShipSection::Nose]->GetAttachedItems())
				AttachedItems.Add({Item, EShipSection::Nose});
		break;
	case EShipSection::Body:
		if (Segments.Find(EShipSection::Body))
			for (const auto& Item : Segments[EShipSection::Body]->GetAttachedItems())
				AttachedItems.Add({Item, EShipSection::Body});
		break;
	case EShipSection::Tail:
		if (Segments.Find(EShipSection::Tail))
			for (const auto& Item : Segments[EShipSection::Tail]->GetAttachedItems())
				AttachedItems.Add({Item, EShipSection::Tail});
		break;
	}
	
	AttachedItems.RemoveAll([](const TPair<AActor*,EShipSection>& Item)
	{
		return !IsValid(Item.Key);
	});
	
	if (AttachedItems.Num() <= 0) {return;}
	
	TArray<float> Weight;
	float TotalWeight = 0;
	
	CalculateWeightFromAttachedItems(AttachedItems, Weight, TotalWeight);
	
	for (int i = 0; i < Amount; i++)
	{
		if (TotalWeight <= 0 || AttachedItems.Num() <= 0) {break;}
		PopOffItem(AttachedItems, TotalWeight, Weight, Segments);
	}
}

/**
 * Helper function to remove bananas from a ship segment.
 * 
 * @param Amount Number of bananas remaining to remove.
 * @param Segment Array of ship segments.
 * @return True if all remaining bananas were removed, false if not or the ability system component is invalid.
 */
bool UShipStatsUtility::RemoveBananaHelper(int& Amount, AShipSegmentManager* Segment)
{
	UAbilitySystemComponent* ASC = Segment->GetAbilitySystemComponent();
	if (!ASC) {return false;}

	const int Num = ASC->GetNumericAttribute(UShipSegmentAttributes::GetBananasAttribute());

	const FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(
		UEModifyBananas::StaticClass(),
		1.0f,
		ContextHandle
	);
	
	if (Num < Amount)
	{
		SpecHandle.Data.Get()->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Magnitude")), -Num);
		ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		Amount -= Num;
		return false;
	}

	SpecHandle.Data.Get()->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Magnitude")), -Amount);
	ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	return true;
}

/**
 * Helper function to add bananas to a ship segment.
 * 
 * @param Amount Number of bananas remaining to add.
 * @param Segment Array of ship segments.
 * @return True if all remaining bananas were added, false if not or the ability system component is invalid.
 */
bool UShipStatsUtility::AddBananaHelper(int& Amount, AShipSegmentManager* Segment)
{
	UAbilitySystemComponent* ASC = Segment->GetAbilitySystemComponent();
	if (!ASC) {return false;}
	
	//Max Bananas - Bananas
	int Num = ASC->GetNumericAttribute(UShipSegmentAttributes::GetMaxBananasAttribute()) - ASC->GetNumericAttribute(UShipSegmentAttributes::GetBananasAttribute());
	
	const FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
	FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(
		UEModifyBananas::StaticClass(),
		1.0f,
		ContextHandle
	);
	
	if (Num < Amount)
	{
		SpecHandle.Data.Get()->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Magnitude")), Num);
		ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		Amount -= Num;
		return false;
	}
	
	SpecHandle.Data.Get()->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Magnitude")), Amount);
	ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	return true;
}

/**
 * Calculates the probability weight of items based on their stability.
 * 
 * @param AttachedItems Items attached to the ship.
 * @param Weight An empty array to store the calculated weights in.
 * @param TotalWeight A reference to the total weight of all items.
 */
void UShipStatsUtility::CalculateWeightFromAttachedItems(const TArray<TPair<AActor*,EShipSection>>& AttachedItems, TArray<float>& Weight, float& TotalWeight)
{
	for (int i = 0; i < AttachedItems.Num(); i++)
	{
		if (const IAbilitySystemInterface* ASCInterface = Cast<IAbilitySystemInterface>(AttachedItems[i].Key))
		{
			const UAbilitySystemComponent* ItemASC = ASCInterface->GetAbilitySystemComponent();
			
			if (!ItemASC) {Weight.Add(0.0f); continue;}
			
			const float ItemWeight = FMath::Max(0.0f,100 - ItemASC->GetNumericAttribute(UItemStability::GetStabilityAttribute()));
			Weight.Add(ItemWeight);
			TotalWeight += ItemWeight;
			continue;
		}
		
		UE_LOG(LogTemp, Warning, TEXT("ShipStatsUtility::PopOffItem - Failed to get ASC from actor %s"), *AttachedItems[i].Key->GetName());
		Weight.Add(0.0f);
	}
}

/**
 * Checks if an item should be popped off based on adhered status.
 * @param Item Item to check
 * @return True if still pop off, false if not
 */
bool UShipStatsUtility::AdheredPopCheck(const AActor* Item)
{
	if (!Item) {return false;}
	UAbilitySystemComponent* ItemASC = nullptr;
	if (const IAbilitySystemInterface* ASCInterface = Cast<IAbilitySystemInterface>(Item))
	{
		ItemASC = ASCInterface->GetAbilitySystemComponent();
	}

	const FGameplayTag TagToCheck = FGameplayTag::RequestGameplayTag(FName("Status.Adhered"));
	
	if (ItemASC && ItemASC->HasMatchingGameplayTag(TagToCheck))
	{
		ItemASC->RemoveLooseGameplayTag(TagToCheck);
		if (FMath::FRandRange(0.0f, 100.0f) <= AdheredEventBlockChance) {return false;}
	}
	return true;
}

/**
 * Checks if the number of events should be increase based on negative stability
 * @param Section Section being checked
 * @param Segments Map of segments
 * @param Amount Reference to event amount
 */
void UShipStatsUtility::StabilityEventHelper(const EShipSection& Section,
                                             const TMap<EShipSection, AShipSegmentManager*>& Segments, int& Amount)
{
	const AShipSegmentManager* Nose = Segments[EShipSection::Nose];
	const AShipSegmentManager* Body = Segments[EShipSection::Body];
	const AShipSegmentManager* Tail = Segments[EShipSection::Tail];
		
	if (!Nose || !Body || !Tail) {return;}
	bool bNegative = false;
	
	switch (Section) {
	case EShipSection::Whole:
		if (Nose->GetAbilitySystemComponent()->GetNumericAttribute(UItemStability::GetStabilityAttribute()) + Body
			->GetAbilitySystemComponent()->GetNumericAttribute(UItemStability::GetStabilityAttribute()) + Tail->
			GetAbilitySystemComponent()->GetNumericAttribute(UItemStability::GetStabilityAttribute()) < 0)
		{bNegative = true;}
		break;
	case EShipSection::Nose:
		if (Nose->GetAbilitySystemComponent()->GetNumericAttribute(UItemStability::GetStabilityAttribute()) < 0) {bNegative = true;}
		break;
	case EShipSection::Body:
		if (Body->GetAbilitySystemComponent()->GetNumericAttribute(UItemStability::GetStabilityAttribute()) < 0) {bNegative = true;}
		break;
	case EShipSection::Tail:
		if (Tail->GetAbilitySystemComponent()->GetNumericAttribute(UItemStability::GetStabilityAttribute()) < 0) {bNegative = true;}
		break;
	}
	
	if (!bNegative) {return;}
	
	for (int i = 0; i < Amount; i++)
	{
		if (FMath::FRandRange(0.0f, 100.0f) <= NegativeDoubleChance)
		{
			Amount++;
		}
	}
}

/**
 * Pops off a randomly selected item based on weighted probability.
 * 
 * @param AttachedItems Array of items attached to the ship, updated upon pop off.
 * @param TotalWeight Current total weighting of items, updated upon pop off.
 * @param Weight Array of item weights in the same order as attached items, updated upon pop off.
 */
void UShipStatsUtility::PopOffItem(TArray<TPair<AActor*, EShipSection>>& AttachedItems, float& TotalWeight,
                                   TArray<float>& Weight, const TMap<EShipSection, AShipSegmentManager*>& Segments)
{
	if (AttachedItems.Num() == 0 || Weight.Num() != AttachedItems.Num() || TotalWeight <= 0.0f)
	{
		return;
	}
	
	float CurrentWeight = 0;
	const float TargetWeight = FMath::FRandRange(0.0f, TotalWeight);
	
	for (int i = 0; i < AttachedItems.Num(); i++)
	{
		if (Weight[i] <= 0) {continue;}
		CurrentWeight += Weight[i];
		
		if (CurrentWeight >= TargetWeight)
		{
			if (!AdheredPopCheck(AttachedItems[i].Key)) break;
			
			if (AActor* Segment = Segments[AttachedItems[i].Value])
			{
				if (Segment->Implements<UAttachableSegment>())
				{
					IAttachableSegment::Execute_DetachItem(Segment, AttachedItems[i].Key);
				}
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("UShipStatsUtility::PopOffItem - Removed Item is not attached to a segment"));
			}
			
			//Remove Current Item from values
			TotalWeight -= Weight[i];
			Weight[i] = Weight[Weight.Num() - 1];
			AttachedItems[i] = AttachedItems[AttachedItems.Num() - 1];
			Weight.Pop();
			AttachedItems.Pop();
			
			break;
		}
	}
}

/**
* Calculates the heat multiplier for a given ship segment.
* 
* @param Segment The ship segment to calculate the heat multiplier for.
* @return The heat multiplier for the given ship segment, 0 if ASC is null.
*/
float UShipStatsUtility::CalculateHeatMult(const AShipSegmentManager* Segment)
{
	UAbilitySystemComponent* ASC = Segment->GetAbilitySystemComponent();
	if (!ASC) {return 0;}
	
	if (ASC->GetNumericAttribute(UShipSegmentAttributes::GetMaxHeatAblationAttribute()) == 0.0f) return .5f;

	const float HeatAblationPercent = ASC->GetNumericAttribute(UShipSegmentAttributes::GetHeatAblationAttribute()) / ASC->GetNumericAttribute(UShipSegmentAttributes::GetMaxHeatAblationAttribute());

	//If less than 50% heat ablation
	if (HeatAblationPercent <= 0.5f)
	{
		// Mult by two to accomodate for lerp range
		return FMath::Lerp(2.0f, 1.0f, HeatAblationPercent * 2.0f);
	}

	// -0.5f because we want to remove the 0-50% range and just calculate the 50-100% range, *2 to compensate for loss
	return FMath::Lerp(1.0f, 0.5f, (HeatAblationPercent - 0.5f) * 2.0f);
}

/**
 * Calculates the percent progress additive for the ship since last tick.
 * 
 * @param Mass Mass of the ship
 * @param Thrust Thrust of the ship
 * @param MinTime Minimum time for the ship to reach max progress
 * @param LinearGrowthRate Linear growth rate of the ship
 * @param DeltaSeconds Delta time since last tick
 * @return Percent progress additive for the ship since last tick
 */
float UShipStatsUtility::CalculateShipProgressAdditive(const float& Mass, const float& Thrust, const float& MinTime,
                                                       const float& LinearGrowthRate, const float& DeltaSeconds)
{
	//Time at a given moment (60 is to convert min to seconds)
	const float Time = 60 * (MinTime + LinearGrowthRate * Mass - Thrust);
	
	return DeltaSeconds / Time;
}

