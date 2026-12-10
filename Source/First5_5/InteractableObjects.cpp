// Fill out your copyright notice in the Description page of Project Settings.


#include "InteractableObjects.h"
#include "Components/StaticMeshComponent.h"



AInteractableObjects::AInteractableObjects()
{
	PrimaryActorTick.bCanEverTick = true;

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	RootComponent = BaseMesh;

	TopMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TopMesh"));
	TopMesh->SetupAttachment(BaseMesh);

	TreasureMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TreasureMesh"));
	TreasureMesh->SetupAttachment(BaseMesh);

	TargetPitch = 110.0f;

}

void AInteractableObjects::Interact_Implementation(APawn* InstigatorPawn)
{

	

}





