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

		// Draw / holster weapon
		if (DrawWeaponAction)
		{
			EnhancedInputComponent->BindAction(DrawWeaponAction, ETriggerEvent::Started, this, &AProject_XeniaCharacter::DoToggleWeapon);
		}
	}
	else
	{
		UE_LOG(LogProject_Xenia, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AProject_XeniaCharacter::DoToggleWeapon()
{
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