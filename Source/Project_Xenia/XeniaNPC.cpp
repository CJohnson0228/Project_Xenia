// Project Xenia - placeholder NPC

#include "XeniaNPC.h"
#include "XeniaAIController.h"
#include "XeniaHealthComponent.h"
#include "XeniaMissionDirector.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Animation/AnimInstance.h"
#include "Engine/SkeletalMesh.h"

AXeniaNPC::AXeniaNPC()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
	// weapon line traces use the Visibility channel; make characters stop them
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> MannyAnim(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (MannyMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(MannyMesh.Object);
	}
	if (MannyAnim.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(MannyAnim.Class);
	}
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));

	// Face where the controller looks (focus target or path direction)
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 420.0f;

	Health = CreateDefaultSubobject<UXeniaHealthComponent>(TEXT("Health"));

	AIControllerClass = AXeniaAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AXeniaNPC::BeginPlay()
{
	Super::BeginPlay();

	switch (Team)
	{
	case EXeniaTeam::Enemy:
		Health->SetMaxHealth(bHeavy ? 700.0f : 100.0f);
		break;
	case EXeniaTeam::Ally:
		Health->SetMaxHealth(250.0f);
		Health->RegenRate = 40.0f;
		Health->bImmortal = true;     // story allies can't be lost in the demo
		GetCharacterMovement()->MaxWalkSpeed = 520.0f;
		break;
	case EXeniaTeam::Civilian:
		Health->bImmortal = true;
		break;
	}
	if (bHeavy)
	{
		SetActorScale3D(FVector(1.3f));
		GetCharacterMovement()->MaxWalkSpeed = 300.0f;
	}
	Health->OnDeath.AddDynamic(this, &AXeniaNPC::HandleDeath);

	ApplyTeamLook();

	if (ActivationId.IsNone())
	{
		bActive = true;
	}
	else if (bHiddenUntilActive)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		GetCharacterMovement()->DisableMovement();
	}
}

void AXeniaNPC::ApplyTeamLook()
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Xenia/Materials/M_Xenia_Surface.M_Xenia_Surface"));
	if (!Base)
	{
		return;
	}
	FLinearColor Color(0.1f, 0.55f, 0.15f);                 // civilians: green
	if (Team == EXeniaTeam::Ally)  Color = FLinearColor(0.08f, 0.25f, 0.85f);   // allies: blue
	if (Team == EXeniaTeam::Enemy) Color = bHeavy ? FLinearColor(0.35f, 0.01f, 0.01f) : FLinearColor(0.75f, 0.04f, 0.03f);

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
	MID->SetVectorParameterValue(TEXT("BaseColor"), Color);
	MID->SetScalarParameterValue(TEXT("Roughness"), 0.45f);
	MID->SetScalarParameterValue(TEXT("Metallic"), Team == EXeniaTeam::Enemy ? 0.6f : 0.0f);
	for (int32 i = 0; i < GetMesh()->GetNumMaterials(); ++i)
	{
		GetMesh()->SetMaterial(i, MID);
	}
}

bool AXeniaNPC::IsAlive() const
{
	return Health && !Health->IsDead();
}

void AXeniaNPC::Activate()
{
	if (bActive || !IsAlive())
	{
		return;
	}
	bActive = true;
	if (bHiddenUntilActive)
	{
		SetActorHiddenInGame(false);
		SetActorEnableCollision(true);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void AXeniaNPC::FleeTo(const FVector& Destination)
{
	Activate();
	bFleeing = true;
	FleeTarget = Destination;
	GetCharacterMovement()->MaxWalkSpeed = 560.0f;
}

void AXeniaNPC::Vanish()
{
	bActive = false;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	GetCharacterMovement()->DisableMovement();
	SetLifeSpan(0.5f);
}

void AXeniaNPC::HandleDeath(AActor* Killer)
{
	bActive = false;
	if (AController* C = GetController())
	{
		C->StopMovement();
		C->UnPossess();
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	GetCharacterMovement()->DisableMovement();
	SetLifeSpan(20.0f);

	if (AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this))
	{
		Director->NotifyNPCDied(this);
	}
}
