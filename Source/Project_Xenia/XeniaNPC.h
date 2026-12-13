// Project Xenia - placeholder NPC (UE5 mannequin tinted by team) for the intro demo

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "XeniaTypes.h"
#include "XeniaNPC.generated.h"

class UXeniaHealthComponent;

UCLASS()
class AXeniaNPC : public ACharacter
{
	GENERATED_BODY()

public:
	AXeniaNPC();

	/** Civilian (green), Ally (blue) or Enemy (red) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	EXeniaTeam Team = EXeniaTeam::Civilian;

	/** Group name the mission director activates (e.g. "Z2"). None = active from the start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	FName ActivationId;

	/** Hidden, non-colliding and frozen until activated (enemies "arriving" by drop pod) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	bool bHiddenUntilActive = false;

	/** Bigger, tougher Invader */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	bool bHeavy = false;

	/** Allies only: follow the player instead of holding position */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	bool bFollowPlayer = false;

	/** Story role the director looks for: Friend, Recruit, Trapped, Performer, Shelter, or None */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	FName StoryRole;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Xenia")
	TObjectPtr<UXeniaHealthComponent> Health;

	bool IsActive() const { return bActive; }
	bool IsAlive() const;

	/** Wake up (and appear, if hidden) */
	void Activate();

	/** Civilians: run to a destination, then vanish (evacuated) */
	void FleeTo(const FVector& Destination);
	bool IsFleeing() const { return bFleeing; }
	const FVector& GetFleeTarget() const { return FleeTarget; }

	/** Remove from play without dying (left the scene) */
	void Vanish();

	/** Allies: start/stop following the player */
	void SetFollowPlayer(bool bFollow) { bFollowPlayer = bFollow; }

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleDeath(AActor* Killer);

	void ApplyTeamLook();

	bool bActive = false;
	bool bFleeing = false;
	FVector FleeTarget = FVector::ZeroVector;
};
