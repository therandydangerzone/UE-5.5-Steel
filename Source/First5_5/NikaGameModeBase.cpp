// Fill out your copyright notice in the Description page of Project Settings.


#include "NikaGameModeBase.h"
#include "AICharacter.h"
#include "EngineUtils.h"
#include "MainCharacter.h"
#include "ActorAttributeComponent.h"
#include "EnvironmentQuery/EnvQueryManager.h"
#include "GameFramework/GameStateBase.h"
#include "NikaPlayerState.h"
#include "Async/Async.h"
#include "MYSQL.h"
#include "ThirdParty/MYSQLLibrary/Public/include/mysqlx/xdevapi.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "EnvironmentQuery/EnvQueryInstanceBlueprintWrapper.h"
#include "DrawDebugHelpers.h"
#include "Interfaces/IHttpRequest.h"
#include "Json.h"


static TAutoConsoleVariable<bool> CVarSpawnBots(TEXT("su.SpawnBots"), true, TEXT("Enable spawning of bots via timer."), ECVF_Cheat);


ANikaGameModeBase::ANikaGameModeBase()
{

	AddKill = 0.0f;
	PlayerStateClass = ANikaPlayerState::StaticClass();

	
	
}

void ANikaGameModeBase::TriggerDelayedStartupDatabaseTest()
{
	UE_LOG(LogTemp, Log, TEXT("[GAMEMODE] Timer elapsed. Initializing live network payload..."));

	SendKillTotalToAPI(TEXT("GameMode_Timer_User"), 250.0f);
}

void ANikaGameModeBase::SendKillTotalToAPI(FString PlayerID, float KillsCount)
{
	FHttpModule* Http = &FHttpModule::Get();
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = Http->CreateRequest();

	Request->SetURL(TEXT("http://localhost:8000/update-kills"));
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));

	TSharedPtr<FJsonObject> JsonObject = MakeShareable(new FJsonObject());
	JsonObject->SetStringField(TEXT("player_id"), PlayerID);
	JsonObject->SetNumberField(TEXT("kills"), KillsCount);

	FString PayloadString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&PayloadString);
	FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer);

	Request->SetContentAsString(PayloadString);

	Request->OnProcessRequestComplete().BindUObject(this, &ANikaGameModeBase::OnKillTotalResponseReceived);

	Request->ProcessRequest();
	UE_LOG(LogTemp, Log, TEXT("[GAMEMODE OUTBOUND] Network request generated and pushed to background thread."));
}


void ANikaGameModeBase::OnKillTotalResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnectedSuccessfully)
{
	if (!bConnectedSuccessfully || !Response.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[GAMEMODE CRITICAL] Failed to connect to FastAPI Server. Check if your Python server is running!"));
		return;
	}

	if (EHttpResponseCodes::IsOk(Response->GetResponseCode()))
	{
		FString ServerContent = Response->GetContentAsString();
		UE_LOG(LogTemp, Log, TEXT("[GAMEMODE SUCCESS] Transaction committed to MySQL via Python. Server says: %s"), *ServerContent);
	}
	else
	{
		int32 ResponseCode = Response->GetResponseCode();
		FString ErrorBody = Response->GetContentAsString();
		UE_LOG(LogTemp, Warning, TEXT("[GAMEMODE REFUSAL] Backend server rejected transaction packet. Code: %d. Error body: %s"), ResponseCode, *ErrorBody);
	}
}



void ANikaGameModeBase::StartPlay()
{

	Super::StartPlay();

	GetWorldTimerManager().SetTimer(TimerHandle_SpawnBots, this, &ANikaGameModeBase::SpawnBotTimerElapsed, SpawnTimerInterval, true);

	FTimerHandle StartupTimerHandle;
	GetWorldTimerManager().SetTimer(
		StartupTimerHandle,
		this,
		&ANikaGameModeBase::TriggerDelayedStartupDatabaseTest,
		2.0f,
		false
	);
}

void ANikaGameModeBase::SpawnBotTimerElapsed()
{


	if (!CVarSpawnBots.GetValueOnGameThread())
	{
		return;
	}

	int32 NumOfAliveBots = 0;

	for (AAICharacter* Bot : TActorRange<AAICharacter>(GetWorld()))
	{

		UActorAttributeComponent* AttributeComp = UActorAttributeComponent::GetAttributes(Bot);
		if (ensure(AttributeComp) && AttributeComp->IsAlive())
		{
			NumOfAliveBots++;
		}

	}

	UE_LOG(LogTemp, Log, TEXT("Found %i alive bots."), NumOfAliveBots);

	float MaxBotCount = 10.0;

	if (DifficultyCurve)
	{
		MaxBotCount = DifficultyCurve->GetFloatValue(GetWorld()->TimeSeconds);
	}

	if (NumOfAliveBots >= MaxBotCount)
	{
		UE_LOG(LogTemp, Log, TEXT("At maximum Bot Capacity. No more spawning"));
		return;
	}

	UEnvQueryInstanceBlueprintWrapper* QueryInstance = UEnvQueryManager::RunEQSQuery(this, SpawnBotQuery, this, EEnvQueryRunMode::RandomBest5Pct, nullptr);
	if (ensure(QueryInstance))
	{
		
		QueryInstance->GetOnQueryFinishedEvent().AddDynamic(this, &ANikaGameModeBase::OnBotSpawnQueryCompleted);
	}

}

void ANikaGameModeBase::RespawnPlayerElapsed(AController* Controller)
{
	if (ensure(Controller))
	{

		Controller->UnPossess();
		RestartPlayer(Controller);

	}
}

void ANikaGameModeBase::OnBotSpawnQueryCompleted(UEnvQueryInstanceBlueprintWrapper* QueryInstance, EEnvQueryStatus::Type QueryStatus)
{



	if (QueryStatus != EEnvQueryStatus::Success)
	{
		UE_LOG(LogTemp, Warning, TEXT("Spawn bot EQS Query Failed"));
		return;
	}

	TArray<FVector> Locations = QueryInstance->GetResultsAsLocations();
	if (Locations.IsValidIndex(0))
	{

		GetWorld()->SpawnActor<AActor>(MinionClass, Locations[0], FRotator::ZeroRotator);

	}

}

void ANikaGameModeBase::OnActorKilled(AActor* Killed, AActor* Shooter)
{
	UE_LOG(LogTemp, Log, TEXT("OnActorKilled: Victim: %s, Killer: %s"), *GetNameSafe(Killed), *GetNameSafe(Shooter));

	
	APawn* KillerPawn = Cast<APawn>(Shooter);
	
	if (KillerPawn)
	{

			ANikaPlayerState* PS = KillerPawn->GetPlayerState<ANikaPlayerState>();
			if (PS)
			{
				PS->AddKills(AddKill);
				
			}

	}

}

