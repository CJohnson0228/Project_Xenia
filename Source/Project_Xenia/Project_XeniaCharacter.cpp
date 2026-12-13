// Copyright Epic Games, Inc. All Rights Reserved.

#include "Project_XeniaCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Net/UnrealNetwork.h"
#include "Project_Xenia.h"
#include "XeniaHealthComponent.h"
#include "XeniaTypes.h"
#include "XeniaMissionDirector.h"
#include "XeniaWorldActors.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "Components/SkeletalMeshComponent.h"

AProject_XeniaCharacter::AProject_XeniaCharacter()
{
	// Tick drives the camera blend
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	// Don't rotate rigidly with the controller; the movement component handles facing
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Camera mode defaults (tunable per Blueprint)
	ExplorationCamera.ArmLength = 150.0f;
	ExplorationCamera.SocketOffset = FVector(0.0f, 0.0f, 75.0f);
	CombatCamera.ArmLength = 80.0f;
	CombatCamera.SocketOffset = FVector(0.0f, 45.0f, 75.0f);

	// Start holstered: character faces its movement direction
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 720.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = ExplorationCamera.ArmLength;
	CameraBoom->SocketOffset = ExplorationCamera.SocketOffset;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Demo combat: health that regenerates like a shield, and capsules that stop weapon traces
	Health = CreateDefaultSubobject<UXeniaHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 150.0f;
	Health->RegenRate = 25.0f;
	Health->RegenDelay = 4.0f;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character)
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AProject_XeniaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// The camera only matters for the player controlling this character
	if (!IsLocallyControlled())
	{
		return;
	}

	UpdateInteraction(DeltaSeconds);

	// trigger held: automatic fire; reload finishes on a timer
	const double Now = GetWorld()->GetTimeSeconds();
	if (bReloading && Now >= ReloadDoneTime)
	{
		bReloading = false;
		Ammo = MagazineSize;
	}
	if (bFireHeld && bHasWeapon && bWeaponDrawn && !bReloading && !bDead && Now >= NextShotTime)
	{
		NextShotTime = Now + FireInterval;
		FireShot();
	}

	// Blend the boom toward the active camera mode
	const FXeniaCameraMode& Target = bWeaponDrawn ? CombatCamera : ExplorationCamera;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, Target.ArmLength, DeltaSeconds, CameraBlendSpeed);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, Target.SocketOffset, DeltaSeconds, CameraBlendSpeed);
}

void AProject_XeniaCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AProject_XeniaCharacter, bWeaponDrawn);
}

void AProject_XeniaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AProject_XeniaCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AProject_XeniaCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AProject_XeniaCharacter::Look);

		// Draw / holster weapon, fire, reload, interact: runtime actions (see EnsureDemoInput)
		EnsureDemoInput();
		EnhancedInputComponent->BindAction(DemoDrawAction, ETriggerEvent::Started, this, &AProject_XeniaCharacter::DoToggleWeapon);
		EnhancedInputComponent->BindAction(DemoFireAction, ETriggerEvent::Started, this, &AProject_XeniaCharacter::FireStarted);
		EnhancedInputComponent->BindAction(DemoFireAction, ETriggerEvent::Completed, this, &AProject_XeniaCharacter::FireStopped);
		EnhancedInputComponent->BindAction(DemoReloadAction, ETriggerEvent::Started, this, &AProject_XeniaCharacter::StartReload);
		EnhancedInputComponent->BindAction(DemoInteractAction, ETriggerEvent::Started, this, &AProject_XeniaCharacter::InteractStarted);
		EnhancedInputComponent->BindAction(DemoInteractAction, ETriggerEvent::Completed, this, &AProject_XeniaCharacter::InteractStopped);
	}
	else
	{
		UE_LOG(LogProject_Xenia, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AProject_XeniaCharacter::DoToggleWeapon()
{
	// unarmed at the start of the intro
	if (!bHasWeapon || bDead)
	{
		return;
	}

	// Apply locally right away so the input feels instant, then tell the server
	bWeaponDrawn = !bWeaponDrawn;
	ApplyMovementModel();

	if (!HasAuthority())
	{
		ServerSetWeaponDrawn(bWeaponDrawn);
	}
}

void AProject_XeniaCharacter::ServerSetWeaponDrawn_Implementation(bool bNewWeaponDrawn)
{
	// OnRep does not fire on the server, so apply here directly
	bWeaponDrawn = bNewWeaponDrawn;
	ApplyMovementModel();
}

void AProject_XeniaCharacter::OnRep_WeaponDrawn()
{
	ApplyMovementModel();
}

void AProject_XeniaCharacter::ApplyMovementModel()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = !bWeaponDrawn;
	Movement->bUseControllerDesiredRotation = bWeaponDrawn;
}

void AProject_XeniaCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AProject_XeniaCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AProject_XeniaCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AProject_XeniaCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AProject_XeniaCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AProject_XeniaCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

// =====================================================================================
// Demo combat and interaction (Lvl_Intro walkthrough)
// =====================================================================================

void AProject_XeniaCharacter::BeginPlay()
{
	Super::BeginPlay();
	Health->OnDeath.AddDynamic(this, &AProject_XeniaCharacter::HandleDeath);
	if (AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this))
	{
		Director->OnPlayerSpawned(this);
	}
}

void AProject_XeniaCharacter::EnsureDemoInput()
{
	if (DemoMappingContext)
	{
		return;
	}
	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};
	DemoFireAction = MakeAction(TEXT("IA_Demo_Fire"), EInputActionValueType::Boolean);
	DemoReloadAction = MakeAction(TEXT("IA_Demo_Reload"), EInputActionValueType::Boolean);
	DemoInteractAction = MakeAction(TEXT("IA_Demo_Interact"), EInputActionValueType::Boolean);
	DemoDrawAction = MakeAction(TEXT("IA_Demo_Draw"), EInputActionValueType::Boolean);

	DemoMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Demo"));
	DemoMappingContext->MapKey(DemoFireAction, EKeys::LeftMouseButton);
	DemoMappingContext->MapKey(DemoFireAction, EKeys::Gamepad_RightTrigger);
	DemoMappingContext->MapKey(DemoReloadAction, EKeys::R);
	DemoMappingContext->MapKey(DemoReloadAction, EKeys::Gamepad_FaceButton_Left);
	DemoMappingContext->MapKey(DemoInteractAction, EKeys::E);
	DemoMappingContext->MapKey(DemoInteractAction, EKeys::Gamepad_FaceButton_Right);
	DemoMappingContext->MapKey(DemoDrawAction, EKeys::X);
	DemoMappingContext->MapKey(DemoDrawAction, EKeys::Gamepad_FaceButton_Top);
}

void AProject_XeniaCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	EnsureDemoInput();
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DemoMappingContext, 1);
		}
	}
}

void AProject_XeniaCharacter::GiveWeapon(bool bDrawNow)
{
	bHasWeapon = true;
	Ammo = MagazineSize;
	bReloading = false;
	if (bDrawNow && !bWeaponDrawn)
	{
		DoToggleWeapon();
	}
}

void AProject_XeniaCharacter::StartReload()
{
	if (!bHasWeapon || bReloading || bDead || Ammo == MagazineSize)
	{
		return;
	}
	bReloading = true;
	ReloadDoneTime = GetWorld()->GetTimeSeconds() + ReloadTime;
}

float AProject_XeniaCharacter::GetHitMarkerAlpha() const
{
	const double Age = GetWorld()->GetTimeSeconds() - LastHitMarkerTime;
	return Age < 0.15 ? 1.0f : 0.0f;
}

void AProject_XeniaCharacter::FireShot()
{
	if (Ammo <= 0)
	{
		StartReload();
		return;
	}
	--Ammo;

	// aim from the camera through the crosshair, then draw the tracer from the rifle hand
	const FVector CamLoc = GetFollowCamera()->GetComponentLocation();
	const FVector Dir = FMath::VRandCone(GetFollowCamera()->GetForwardVector(), FMath::DegreesToRadians(0.6f));
	const FVector End = CamLoc + Dir * 15000.0f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(XeniaPlayerShot), true, this);
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CamLoc + Dir * 100.0f, End, ECC_Visibility, Params);
	const FVector Impact = bHit ? Hit.ImpactPoint : End;

	const FVector Muzzle = GetMesh()->DoesSocketExist(TEXT("hand_r")) ? GetMesh()->GetSocketLocation(TEXT("hand_r")) : GetActorLocation() + FVector(0, 0, 50);
	DrawDebugLine(GetWorld(), Muzzle, Impact, FColor(140, 230, 255), false, 0.05f, 0, 1.5f);

	if (bHit && Hit.GetActor())
	{
		UGameplayStatics::ApplyPointDamage(Hit.GetActor(), WeaponDamage, Dir, Hit, GetController(), this, UDamageType::StaticClass());
		if (XeniaTeams::AreHostile(EXeniaTeam::Ally, XeniaTeams::GetTeam(Hit.GetActor())))
		{
			LastHitMarkerTime = GetWorld()->GetTimeSeconds();
		}
	}
	if (Ammo <= 0)
	{
		StartReload();
	}
}

void AProject_XeniaCharacter::UpdateInteraction(float DeltaSeconds)
{
	if (!IsLocallyControlled())
	{
		return;
	}
	// nearest enabled interactable in range
	AXeniaInteractable* Best = nullptr;
	float BestDist = 320.0f;
	for (TActorIterator<AXeniaInteractable> It(GetWorld()); It; ++It)
	{
		if (It->bEnabled)
		{
			const float D = FVector::Dist(GetActorLocation(), It->GetActorLocation());
			if (D < BestDist) { Best = *It; BestDist = D; }
		}
	}
	if (Best != FocusInteractable)
	{
		FocusInteractable = Best;
		InteractProgress = 0.0f;
	}
	if (FocusInteractable && bInteractHeld && !bDead)
	{
		InteractProgress += DeltaSeconds / FMath::Max(0.1f, FocusInteractable->HoldTime);
		if (InteractProgress >= 1.0f)
		{
			InteractProgress = 0.0f;
			bInteractHeld = false;
			FocusInteractable->Complete();
		}
	}
}

void AProject_XeniaCharacter::HandleDeath(AActor* Killer)
{
	bDead = true;
	bFireHeld = false;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	GetMesh()->SetSimulatePhysics(true);
	GetCharacterMovement()->DisableMovement();
	if (AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this))
	{
		Director->NotifyPlayerDied();
	}
}
