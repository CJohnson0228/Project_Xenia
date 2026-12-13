// Project Xenia - drives the Lvl_Intro demo: TRG-01..TRG-13, the branch choice, waves and the ending

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "XeniaTypes.h"
#include "XeniaMissionDirector.generated.h"

class AXeniaNPC;
class AXeniaInteractable;
class AXeniaBlocker;
class AProject_XeniaCharacter;
class UPointLightComponent;

UENUM()
enum class EXeniaStage : uint8
{
	Festival, Attack, Rescue, ToOutpost, OutpostFight, ToTerrace, TerraceFight, ToJunction, Choice,
	A_ToShelter, A_Defend, A_ToExfil,
	B_ToHQ, B_Lobby, B_Intel, B_ToExfil,
	Done
};

UCLASS()
class AXeniaMissionDirector : public AActor
{
	GENERATED_BODY()

public:
	AXeniaMissionDirector();

	/** The director placed in the current world (one per level) */
	static AXeniaMissionDirector* Get(const UObject* WorldContext);

	void HandleTrigger(FName TriggerId, AActor* Volume);
	void HandleInteract(FName InteractId, AXeniaInteractable* Interactable);
	void NotifyNPCDied(AXeniaNPC* NPC);
	void NotifyPlayerDied();
	void OnPlayerSpawned(AProject_XeniaCharacter* Player);

	/** Timed line shown under the objective */
	void Say(const FString& Text, float Seconds = 6.0f);

	// --- read by the HUD (and tests)
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Xenia")
	FString Objective;
	FString EndTitle;
	FString EndBody;
	bool bEnded = false;
	bool bPlayerHasWeapon = false;
	EXeniaBranch Branch = EXeniaBranch::None;

	struct FLine { FString Text; double Expire; };
	TArray<FLine> Lines;

	/** Seconds between reaching the stage (TRG-01) and the first blast */
	UPROPERTY(EditAnywhere, Category="Xenia")
	float AttackDelay = 4.0f;

	/** Seconds after taking the rifle before the outpost squad lands */
	UPROPERTY(EditAnywhere, Category="Xenia")
	float OutpostSquadDelay = 4.0f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void SetStage(EXeniaStage NewStage, const FString& NewObjective);
	void TriggerAttack();
	void ActivateGroup(FName Group);
	int32 AliveInGroup(FName Group) const;
	AXeniaNPC* FindRole(FName Role) const;
	AXeniaInteractable* FindInteractable(FName Id) const;
	AXeniaBlocker* FindBlocker(FName Id) const;
	AActor* FindTagged(FName Tag) const;
	void SaveCheckpoint();
	void RespawnPlayer();
	void Flash(const FVector& Where);
	void SendAway(AXeniaNPC* NPC, FName GateTag);
	void FinishDemo();

	UPROPERTY(VisibleAnywhere, Category="Xenia")
	TObjectPtr<UPointLightComponent> FlashLight;

	EXeniaStage Stage = EXeniaStage::Festival;
	double StageStart = 0.0;
	bool bAttackDone = false;
	bool bOutpostSquadLanded = false;
	bool bLobbyActivated = false;
	int32 Wave = 0;
	double FlashStart = -100.0;
	FTransform Checkpoint;
	bool bHasCheckpoint = false;
	FTimerHandle RespawnTimer;
};
