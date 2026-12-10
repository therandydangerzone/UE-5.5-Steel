// Fill out your copyright notice in the Description page of Project Settings.


#include "AICharacter.h"
#include "Camera/CameraComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "MyAIController.h"
#include "BrainComponent.h"
#include "ActorAttributeComponent.h"
#include "MYSQL.h"
#include "SunActionComponent.h"
#include "ThirdParty/MYSQLLibrary/Public/include/mysqlx/xdevapi.h"
#include "ActorAttributeComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "SunUserWidget.h"


AAICharacter::AAICharacter()
{
 	
	PrimaryActorTick.bCanEverTick = true;

	AttributeComp = CreateDefaultSubobject<UActorAttributeComponent>("AttributeComp");

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	ActionComp = CreateDefaultSubobject<USunActionComponent>("ActionComp");

	GetMesh()->SetGenerateOverlapEvents(true);

	HealthSocketName;

	TargetActorKey = "TargetActor";
}


void AAICharacter::PostInitializeComponents()
{

	Super::PostInitializeComponents();
	AttributeComp->OnHealthChanged.AddDynamic(this, &AAICharacter::OnHealthChanged);

}

void AAICharacter::InitializeComponent()
{

	ActionComp->Activate(true);

}

void AAICharacter::OnHealthChanged(AActor* InstigatorActor, UActorAttributeComponent* OwningComp, float NewHealth, float Delta)
{
	if (Delta < 0.0f) 
	{
		
		AAIController* AIC = Cast<AAIController>(GetController());

		if (NewHealth <= 0.0f)
		{

		if (AIC)
		{
			AIC->GetBrainComponent()->StopLogic("Killed");
		}

		GetCharacterMovement()->DisableMovement();

		}

	}
}

AActor* AAICharacter::GetTargetActor() const 
{

	AMyAIController* AIC = Cast<AMyAIController>(GetController());
	if (AIC) 
	{

		return Cast<AActor>(AIC->GetBlackboardComponent()->GetValueAsObject(TargetActorKey));

	}

	return nullptr;
}


void AAICharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

