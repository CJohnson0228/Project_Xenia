// Project Xenia - health with optional regeneration

#include "XeniaHealthComponent.h"
#include "XeniaTypes.h"
#include "GameFramework/Actor.h"

UXeniaHealthComponent::UXeniaHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UXeniaHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UXeniaHealthComponent::HandleAnyDamage);
	}
}

void UXeniaHealthComponent::SetMaxHealth(float NewMax)
{
	MaxHealth = FMath::Max(1.0f, NewMax);
	Health = MaxHealth;
}

void UXeniaHealthComponent::Revive()
{
	bDead = false;
	Health = MaxHealth;
}

void UXeniaHealthComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (bDead || Damage <= 0.0f)
	{
		return;
	}

	// No friendly fire: only hostile teams can hurt each other
	const AActor* Source = DamageCauser ? DamageCauser : (InstigatedBy ? InstigatedBy->GetPawn() : nullptr);
	if (Source && !XeniaTeams::AreHostile(XeniaTeams::GetTeam(Source), XeniaTeams::GetTeam(GetOwner())))
	{
		return;
	}

	LastDamageTime = GetWorld()->GetTimeSeconds();
	Health = FMath::Max(bImmortal ? 1.0f : 0.0f, Health - Damage);

	if (Health <= 0.0f)
	{
		bDead = true;
		OnDeath.Broadcast(const_cast<AActor*>(Source));
	}
}

void UXeniaHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bDead && RegenRate > 0.0f && Health < MaxHealth && GetWorld()->GetTimeSeconds() - LastDamageTime > RegenDelay)
	{
		Health = FMath::Min(MaxHealth, Health + RegenRate * DeltaTime);
	}
}
