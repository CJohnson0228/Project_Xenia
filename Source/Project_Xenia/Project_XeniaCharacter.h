// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Project_XeniaCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/** Camera placement for one camera mode */
USTRUCT(BlueprintType)
struct FXeniaCameraMode
{
	GENERATED_BODY()

	/** Distance from the pivot to the camera */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera")
	float ArmLength = 150.0f;

	/** Offset of the camera at the end of the arm (Y = shoulder, Z = height) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera")
	FVector SocketOffset = FVector(0.0f, 0.0f, 75.0f);
};

/**
 *  Player-controllable third person character with
 *  exploration and over-the-shoulder combat camera modes
 */
UCLASS(abstract)
class AProject_XeniaCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	/** Draw / holster weapon Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> DrawWeaponAction;

	/** Camera placement while exploring (weapon holstered) */
	UPROPERTY(EditAnywhere, Category="Camera")
	FXeniaCameraMode ExplorationCamera;

	/** Camera placement in combat (weapon drawn) */
	UPROPERTY(EditAnywhere, Category="Camera")
	FXeniaCameraMode CombatCamera;

	/** How quickly the camera blends between modes. Higher is faster. */
	UPROPERTY(EditAnywhere, Category="Camera", meta = (ClampMin = "0.1"))
	float CameraBlendSpeed = 8.0f;

	/** True while the weapon is drawn. Replicated so every machine uses the same rotation model. */
	UPROPERTY(ReplicatedUsing = OnRep_WeaponDrawn, BlueprintReadOnly, Category="Combat")
	bool bWeaponDrawn = false;

public:

	/** Constructor */
	AProject_XeniaCharacter();

	virtual void Tick(float DeltaSeconds) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** Called on clients when bWeaponDrawn arrives from the server */
	UFUNCTION()
	void OnRep_WeaponDrawn();

	/** Client asks the server to change the weapon state */
	UFUNCTION(Server, Reliable)
	void ServerSetWeaponDrawn(bool bNewWeaponDrawn);

	/** Switches between orient-to-movement and strafe based on bWeaponDrawn */
	void ApplyMovementModel();

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	/** Draws or holsters the weapon, switching camera and movement modes */
	UFUNCTION(BlueprintCallable, Category="Combat")
	virtual void DoToggleWeapon();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};