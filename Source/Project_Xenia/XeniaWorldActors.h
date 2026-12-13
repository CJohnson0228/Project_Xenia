// Project Xenia - level actors the mission director listens to: triggers, interactables, blockers

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "XeniaWorldActors.generated.h"

class UBoxComponent;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

/** Box volume that reports the player entering it (TRG-01 .. TRG-13 from the blockout) */
UCLASS()
class AXeniaTriggerVolume : public AActor
{
	GENERATED_BODY()

public:
	AXeniaTriggerVolume();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	FName TriggerId;

	UPROPERTY(VisibleAnywhere, Category="Xenia")
	TObjectPtr<UBoxComponent> Box;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);
};

/** Something the player holds Interact on (free the trapped civilian, take a rifle, download intel) */
UCLASS()
class AXeniaInteractable : public AActor
{
	GENERATED_BODY()

public:
	AXeniaInteractable();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	FName InteractId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	FString Prompt = TEXT("Interact");

	/** Seconds the key must be held */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	float HoldTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	bool bEnabled = false;

	UPROPERTY(VisibleAnywhere, Category="Xenia")
	TObjectPtr<USphereComponent> Range;

	UPROPERTY(VisibleAnywhere, Category="Xenia")
	TObjectPtr<UPointLightComponent> Marker;

	void SetEnabled(bool bNewEnabled);

	/** Finish the interaction (also callable from editor scripts / tests) */
	UFUNCTION(BlueprintCallable, Category="Xenia")
	void Complete();

protected:
	virtual void BeginPlay() override;
};

/** Invisible-until-needed barrier (locks the branch the player did not choose) */
UCLASS()
class AXeniaBlocker : public AActor
{
	GENERATED_BODY()

public:
	AXeniaBlocker();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	FName BlockerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Xenia")
	bool bStartBlocking = false;

	UPROPERTY(VisibleAnywhere, Category="Xenia")
	TObjectPtr<UStaticMeshComponent> Mesh;

	void SetBlocking(bool bBlock);

protected:
	virtual void BeginPlay() override;
};
