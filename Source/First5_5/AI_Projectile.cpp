// Fill out your copyright notice in the Description page of Project Settings.


#include "AI_Projectile.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Niagara/Classes/NiagaraSystem.h"
#include "AICharacter.h"
#include "SunActionComponent.h"
#include "Niagara/Public/NiagaraFunctionLibrary.h"
#include "Niagara/Public/NiagaraComponent.h"
#include "SQLBPFunctionLib.h"


AAI_Projectile::AAI_Projectile()
{

	PrimaryActorTick.bCanEverTick = true;

	SphereComp = CreateDefaultSubobject<USphereComponent>("SphereComp");
	SphereComp->SetCollisionProfileName("Projectile");
	RootComponent = SphereComp;

	MovementComp = CreateDefaultSubobject<UProjectileMovementComponent>("MovementComp");
	MovementComp->InitialSpeed = 2000.0f;
	MovementComp->bRotationFollowsVelocity = true;
	MovementComp->bInitialVelocityInLocalSpace = true;

	DamageAmount = 5.0f;
	DelayDuration = .5f;

}


void AAI_Projectile::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	SphereComp->OnComponentBeginOverlap.AddDynamic(this, &AAI_Projectile::OnActorOverLap);
	
}

void AAI_Projectile::OnActorOverLap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	

	if (OtherActor && OtherActor != GetInstigator() && OtherActor->ActorHasTag(PlayerTag))
	{

		USunActionComponent* ActionComp = Cast<USunActionComponent>(OtherActor->GetComponentByClass(USunActionComponent::StaticClass()));
		if (ActionComp && ActionComp->ActiveGameplayTags.HasTag(ParryTag))
		{

			MovementComp->Velocity = -MovementComp->Velocity;
			SetInstigator(Cast<APawn>(OtherActor));
			return;
			
		}


	}


	
	if (OtherActor && OtherActor != GetInstigator() && OtherActor->ActorHasTag(PlayerTag) || OtherActor->ActorHasTag(AITag))
	{
		
	BisHit = true;
	FVector SpawnScale = FVector(1.0f, 1.0f, 1.0f);

		

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		USQLBPFunctionLib::ApplyDamage(GetInstigator(), OtherActor, DamageAmount);
		
		UGameplayStatics::SpawnSoundAtLocation(this, OnHitSound, GetActorLocation(), FRotator::ZeroRotator);

		UNiagaraComponent* Niagara = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, EffectComp, GetActorLocation(), FRotator::ZeroRotator, SpawnScale, true, true, ENCPoolMethod::AutoRelease);

		Destroy();
			

	}
	
	if (OtherActor && OtherActor != GetInstigator() && OtherActor->ActorHasTag(LandscapeTag))
	{

		BisHit = true;
		FVector SpawnScale = FVector(1.0f, 1.0f, 1.0f);

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		UGameplayStatics::SpawnSoundAtLocation(this, OnHitSound, GetActorLocation(), FRotator::ZeroRotator);

		UNiagaraComponent* Niagara = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, EffectComp, GetActorLocation(), FRotator::ZeroRotator, SpawnScale, true, true, ENCPoolMethod::AutoRelease);

		Destroy();

	}
	
}

void AAI_Projectile::OnDelayElapsed()
{

	UE_LOG(LogTemp, Warning, TEXT("Delay for destroying explosion projectile niagara worked!"));
	GetWorldTimerManager().ClearTimer(DelayTimerHandle);

	Destroy();
}






