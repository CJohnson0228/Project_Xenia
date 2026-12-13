// Project Xenia - simple tick-driven AI for the demo (no Behavior Tree assets needed)

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "XeniaAIController.generated.h"

class AXeniaNPC;

UCLASS()
class AXeniaAIController : public AAIController
{
	GENERATED_BODY()

public:
	AXeniaAIController();
	virtual void Tick(float DeltaSeconds) override;

protected:
	void TickCombatant(AXeniaNPC* Self, float DeltaSeconds);
	void TickCivilian(AXeniaNPC* Self);

	/** Nearest visible hostile within range */
	AActor* FindTarget(AXeniaNPC* Self, float Range) const;
	bool HasLineOfSight(const AActor* From, const AActor* To) const;
	void ShootAt(AXeniaNPC* Self, AActor* Target);

	UPROPERTY()
	TObjectPtr<AActor> CurrentTarget;

	double NextRetargetTime = 0.0;
	double NextShotTime = 0.0;
	double NextMoveTime = 0.0;
	bool bFleeIssued = false;
	int32 BurstLeft = 0;
};
