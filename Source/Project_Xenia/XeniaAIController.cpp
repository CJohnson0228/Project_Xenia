// Project Xenia - simple tick-driven AI

#include "XeniaAIController.h"
#include "XeniaNPC.h"
#include "XeniaTypes.h"
#include "XeniaHealthComponent.h"
#include "XeniaMissionDirector.h"
#include "Project_XeniaCharacter.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"
#include "Navigation/PathFollowingComponent.h"

AXeniaAIController::AXeniaAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
}

void AXeniaAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AXeniaNPC* Self = Cast<AXeniaNPC>(GetPawn());
	if (!Self || !Self->IsActive() || !Self->IsAlive())
	{
		return;
	}
	if (Self->Team == EXeniaTeam::Civilian)
	{
		TickCivilian(Self);
	}
	else
	{
		TickCombatant(Self, DeltaSeconds);
	}
}

void AXeniaAIController::TickCivilian(AXeniaNPC* Self)
{
	if (!Self->IsFleeing())
	{
		return;
	}
	if (!bFleeIssued)
	{
		MoveToLocation(Self->GetFleeTarget(), 150.0f, true, true, true, false);
		bFleeIssued = true;
	}
	// arrived, or stuck: either way they have left the fight
	if (FVector::Dist2D(Self->GetActorLocation(), Self->GetFleeTarget()) < 300.0f ||
		GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		Self->Vanish();
	}
}

bool AXeniaAIController::HasLineOfSight(const AActor* From, const AActor* To) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(XeniaLOS), true, From);
	Params.AddIgnoredActor(To);
	const FVector Eye = From->GetActorLocation() + FVector(0, 0, 60);
	const FVector Aim = To->GetActorLocation() + FVector(0, 0, 40);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Eye, Aim, ECC_Visibility, Params);
}

AActor* AXeniaAIController::FindTarget(AXeniaNPC* Self, float Range) const
{
	AActor* Best = nullptr;
	float BestDist = Range;
	auto Consider = [&](AActor* Candidate)
	{
		const float D = FVector::Dist(Self->GetActorLocation(), Candidate->GetActorLocation());
		if (D < BestDist && HasLineOfSight(Self, Candidate))
		{
			Best = Candidate;
			BestDist = D;
		}
	};

	for (TActorIterator<AXeniaNPC> It(GetWorld()); It; ++It)
	{
		AXeniaNPC* Other = *It;
		if (Other != Self && Other->IsActive() && Other->IsAlive() && Other->Team != EXeniaTeam::Civilian &&
			XeniaTeams::AreHostile(Self->Team, Other->Team))
		{
			Consider(Other);
		}
	}
	if (Self->Team == EXeniaTeam::Enemy)
	{
		if (AProject_XeniaCharacter* Player = Cast<AProject_XeniaCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
		{
			if (!Player->IsDead())
			{
				Consider(Player);
			}
		}
	}
	return Best;
}

void AXeniaAIController::TickCombatant(AXeniaNPC* Self, float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const bool bEnemy = Self->Team == EXeniaTeam::Enemy;
	ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);

	if (Now >= NextRetargetTime)
	{
		NextRetargetTime = Now + 0.5;
		CurrentTarget = FindTarget(Self, bEnemy ? 5500.0f : 4500.0f);
		if (CurrentTarget)
		{
			SetFocus(CurrentTarget);
		}
		else
		{
			ClearFocus(EAIFocusPriority::Gameplay);
		}
	}

	if (CurrentTarget)
	{
		const float Dist = FVector::Dist(Self->GetActorLocation(), CurrentTarget->GetActorLocation());
		const float Engage = bEnemy ? 1800.0f : 1500.0f;
		if (Now >= NextMoveTime)
		{
			NextMoveTime = Now + 1.0;
			if (Dist > Engage)
			{
				MoveToActor(CurrentTarget, Engage * 0.7f, true, true, true);
			}
			else
			{
				StopMovement();
			}
		}

		// allies who are unarmed civilians-in-uniform (the friend) only shoot once the player is armed
		const AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this);
		const bool bMayShoot = bEnemy || Self->StoryRole != TEXT("Friend") || (Director && Director->bPlayerHasWeapon);
		if (bMayShoot && Now >= NextShotTime)
		{
			ShootAt(Self, CurrentTarget);
			if (BurstLeft > 0)
			{
				--BurstLeft;
				NextShotTime = Now + 0.12;
			}
			else
			{
				BurstLeft = Self->bHeavy ? 5 : 2;
				NextShotTime = Now + FMath::FRandRange(0.9, 1.6);
			}
		}
		return;
	}

	// no target in sight
	if (Now < NextMoveTime || !Player)
	{
		return;
	}
	NextMoveTime = Now + 1.0;
	const float PlayerDist = FVector::Dist(Self->GetActorLocation(), Player->GetActorLocation());
	if (Self->Team == EXeniaTeam::Ally && Self->bFollowPlayer)
	{
		if (PlayerDist > 450.0f)
		{
			MoveToActor(Player, 300.0f, true, true, true);
		}
	}
	else if (bEnemy && PlayerDist < 7000.0f)
	{
		// push toward the player to find a firing line
		MoveToActor(Player, 1200.0f, true, true, true);
	}
}

void AXeniaAIController::ShootAt(AXeniaNPC* Self, AActor* Target)
{
	const FVector Muzzle = Self->GetActorLocation() + Self->GetActorForwardVector() * 50.0f + FVector(0, 0, 45);
	const FVector Aim = Target->GetActorLocation() + FVector(0, 0, 40);
	const float SpreadDeg = Self->Team == EXeniaTeam::Enemy ? (Self->bHeavy ? 2.5f : 3.5f) : 2.0f;
	const FVector Dir = FMath::VRandCone((Aim - Muzzle).GetSafeNormal(), FMath::DegreesToRadians(SpreadDeg));
	const FVector End = Muzzle + Dir * 8000.0f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(XeniaShot), true, Self);
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Muzzle, End, ECC_Visibility, Params);
	const FVector Impact = bHit ? Hit.ImpactPoint : End;

	const FColor Tracer = Self->Team == EXeniaTeam::Enemy ? FColor(255, 60, 40) : FColor(80, 160, 255);
	DrawDebugLine(GetWorld(), Muzzle, Impact, Tracer, false, 0.06f, 0, 2.0f);

	if (bHit && Hit.GetActor())
	{
		const float Damage = Self->Team == EXeniaTeam::Enemy ? (Self->bHeavy ? 9.0f : 6.0f) : 18.0f;
		UGameplayStatics::ApplyPointDamage(Hit.GetActor(), Damage, Dir, Hit, this, Self, UDamageType::StaticClass());
	}
}
