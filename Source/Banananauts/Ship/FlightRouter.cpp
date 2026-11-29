// Banananauts© 2026 by Monkey Business. Bananauts is a student project and is provided entirely not-for-profit. Bananauts uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.


#include "FlightRouter.h"

#include "Banananauts/Data/Tables/TRB_Levels.h"
#include "Banananauts/Interfaces/ShipCommunication.h"
#include "Banananauts/Subsystems/EndStateSubsystem.h"
#include "Banananauts/Subsystems/LevelManagerSubsystem.h"
#include "Banananauts/Subsystems/SaveSubsystem.h"


AFlightRouter::AFlightRouter()
{
	RouteType = EFlightType::Flight;
}

/**
 * What happens when the ship reaches the end of the route.
 */
void AFlightRouter::Success()
{
	Super::Success();
	
	if (USaveSubsystem* Subsystem = GetGameInstance()->GetSubsystem<USaveSubsystem>())
	{
		Subsystem->UpdateAndCommitSave(ESaveType::Success);
	}
	
	if (const UEndStateSubsystem* Subsystem = GetWorld()->GetSubsystem<UEndStateSubsystem>())
	{
		Subsystem->TriggerSuccess();
	}
}

void AFlightRouter::BeginPlay()
{
	Super::BeginPlay();
	
	Execute_RegisterToSaveSubsystem(this);
	StartTime = GetWorld()->GetTimeSeconds();
}

void AFlightRouter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	Execute_UnregisterFromSaveSubsystem(this);
}

/**
 * Begins flight route
 */
void AFlightRouter::BeginRoute() const
{
	if (const IShipCommunication* Communication = Cast<IShipCommunication>(ShipRef))
	{
		Communication->Execute_BeginFlightSequence(ShipRef);
	}
}

void AFlightRouter::OnSaveGame_Implementation(USaveData* SaveGameObject, ESaveType SaveEvent)
{
	ISaveable::OnSaveGame_Implementation(SaveGameObject, SaveEvent);
	if (SaveEvent != ESaveType::Fail && SaveEvent != ESaveType::Success) return;
	
	SaveGameObject->FlightTime += GetWorld()->GetTimeSeconds() - StartTime;
}

void AFlightRouter::RegisterToSaveSubsystem_Implementation()
{
	ISaveable::RegisterToSaveSubsystem_Implementation();
	if (USaveSubsystem* Subsystem = GetGameInstance()->GetSubsystem<USaveSubsystem>())
	{
		Subsystem->RegisterSaveable(this, ESaveType::Success);
		Subsystem->RegisterSaveable(this, ESaveType::Fail);
	}
}

void AFlightRouter::UnregisterFromSaveSubsystem_Implementation()
{
	ISaveable::UnregisterFromSaveSubsystem_Implementation();
	if (USaveSubsystem* Subsystem = GetGameInstance()->GetSubsystem<USaveSubsystem>())
	{
		Subsystem->UnregisterSaveable(this, ESaveType::Success);
		Subsystem->UnregisterSaveable(this, ESaveType::Fail);
	}
}

void AFlightRouter::TriggerEvent_Implementation(const FGameplayTag EventAction)
{
	Super::TriggerEvent_Implementation(EventAction);
	
	FGameplayTagContainer EventTag;
	EventTag.AddTag(EventAction);
	
	UE_LOG(LogTemp, Log, TEXT("FlightRouter::TriggerEvent - %s"), *EventTag.ToString());
	
	if (!EventTag.HasTag(FGameplayTag::RequestGameplayTag(FName("Event.Flight"))))
	{
		UE_LOG(LogTemp, Error, TEXT("FlightRouter::TriggerEvent - Invalid event tag, no event triggered"));
		return;
	}
	
	if (EventTag.HasTagExact(FGameplayTag::RequestGameplayTag(FName("Event.Flight.Turbulence.1"))))
	{
		TriggerTurbulenceEvents(TurbulenceZone1Events);
	}
	else if (EventTag.HasTagExact(FGameplayTag::RequestGameplayTag(FName("Event.Flight.Turbulence.2"))))
	{
		TriggerTurbulenceEvents(TurbulenceZone2Events);
	}
	else if (EventTag.HasTagExact(FGameplayTag::RequestGameplayTag(FName("Event.Flight.Turbulence.3"))))
	{
		TriggerTurbulenceEvents(TurbulenceZone3Events);
	}
	else if (EventTag.HasTagExact(FGameplayTag::RequestGameplayTag(FName("Event.Flight.FinalStretch"))))
	{
		TriggerTurbulenceEvents(FinalStretchEvents);
	}
	
}


void AFlightRouter::TriggerTurbulenceEvents(const TArray<FTurbulenceEvent>& Events) const
{
	if (ShipRef == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("FlightRouter::TriggerTurbulenceEvents - ShipRef is null"));
		return;
	}
	
	TMap<EEventType, int> EventsToTrigger;

	for (const auto& Event : Events)
	{
		//If fail chance check, continue
		if (FMath::FRandRange(0.0f, 1.0f) > Event.Chance)
			continue;
		
		if (!EventsToTrigger.Contains(Event.Type))
		{
			EventsToTrigger.Add(Event.Type, 1);
			continue;
		}
		
		EventsToTrigger[Event.Type]++;
	}
	
	for (const auto& Event : EventsToTrigger)
	{
		IShipCommunication::Execute_TriggerEvent(ShipRef, Event.Key, EShipSection::Whole, Event.Value);
	}
}

