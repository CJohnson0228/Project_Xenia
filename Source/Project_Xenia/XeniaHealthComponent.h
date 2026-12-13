// Project Xenia - health with optional regeneration, used by the player and every NPC

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "XeniaHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FXeniaDeathSignature, AActor*, Killer);

UCLASS(ClassGroup=(Xenia), meta=(BlueprintSpawnableComponent))
class UXeniaHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UXeniaHealthComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Health")
	float MaxHealth = 100.0f;

	/** Seconds without damage before regeneration starts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Health")
	float RegenDelay = 4.0f;

	/** Health per second while regenerating (0 = none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Health")
	float RegenRate = 0.0f;

	/** Never drops below 1 (story-critical allies in the demo) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Health")
	bool bImmortal = false;

	UPROPERTY(BlueprintAssignable, Category="Health")
	FXeniaDeathSignature OnDeath;

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category="Health")
	float GetFraction() const { return MaxHealth > 0.0f ? Health / MaxHealth : 0.0f; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsDead() const { return bDead; }

	/** Restore to full health and clear the dead state */
	void Revive();

	/** Change the maximum and refill */
	void SetMaxHealth(float NewMax);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	UPROPERTY(VisibleAnywhere, Category="Health")
	float Health = 100.0f;

	bool bDead = false;
	double LastDamageTime = -1000.0;
};
