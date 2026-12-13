// Project Xenia - Lvl_Intro demo flow (see builddocs/Lvl_Intro_Blockout_map.md for the trigger table)

#include "XeniaMissionDirector.h"
#include "XeniaNPC.h"
#include "XeniaWorldActors.h"
#include "XeniaHealthComponent.h"
#include "Project_XeniaCharacter.h"
#include "Project_Xenia.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	TWeakObjectPtr<AXeniaMissionDirector> GDirector;
}

AXeniaMissionDirector::AXeniaMissionDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	FlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	FlashLight->SetupAttachment(RootComponent);
	FlashLight->SetIntensity(0.0f);
	FlashLight->SetAttenuationRadius(6000.0f);
	FlashLight->SetLightColor(FLinearColor(1.0f, 0.55f, 0.25f));
	FlashLight->SetMobility(EComponentMobility::Movable);
}

AXeniaMissionDirector* AXeniaMissionDirector::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (GDirector.IsValid() && GDirector->GetWorld() == World)
	{
		return GDirector.Get();
	}
	if (World)
	{
		TActorIterator<AXeniaMissionDirector> It(const_cast<UWorld*>(World));
		if (It)
		{
			GDirector = *It;
			return *It;
		}
	}
	return nullptr;
}

void AXeniaMissionDirector::BeginPlay()
{
	Super::BeginPlay();
	GDirector = this;
	SetStage(EXeniaStage::Festival, TEXT("The festival is in full swing. Head to the stage for the performance."));
	Say(TEXT("[Demo controls] WASD move, Mouse look, Space jump, E interact (hold)"), 12.0f);
}

void AXeniaMissionDirector::Say(const FString& Text, float Seconds)
{
	Lines.Add({Text, GetWorld()->GetTimeSeconds() + Seconds});
	if (Lines.Num() > 5)
	{
		Lines.RemoveAt(0);
	}
	UE_LOG(LogProject_Xenia, Log, TEXT("[Director] %s"), *Text);
}

void AXeniaMissionDirector::SetStage(EXeniaStage NewStage, const FString& NewObjective)
{
	Stage = NewStage;
	StageStart = GetWorld()->GetTimeSeconds();
	Objective = NewObjective;
	SaveCheckpoint();
	UE_LOG(LogProject_Xenia, Log, TEXT("[Director] Stage %d: %s"), (int32)NewStage, *NewObjective);
}

void AXeniaMissionDirector::SaveCheckpoint()
{
	if (const ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0))
	{
		if (const AProject_XeniaCharacter* X = Cast<AProject_XeniaCharacter>(Player); X && X->IsDead())
		{
			return;
		}
		Checkpoint = FTransform(FRotator(0, Player->GetActorRotation().Yaw, 0), Player->GetActorLocation() + FVector(0, 0, 20));
		bHasCheckpoint = true;
	}
}

// ------------------------------------------------------------------ lookups
AXeniaNPC* AXeniaMissionDirector::FindRole(FName Role) const
{
	for (TActorIterator<AXeniaNPC> It(GetWorld()); It; ++It)
	{
		if (It->StoryRole == Role && It->IsAlive())
		{
			return *It;
		}
	}
	return nullptr;
}

AXeniaInteractable* AXeniaMissionDirector::FindInteractable(FName Id) const
{
	for (TActorIterator<AXeniaInteractable> It(GetWorld()); It; ++It)
	{
		if (It->InteractId == Id) return *It;
	}
	return nullptr;
}

AXeniaBlocker* AXeniaMissionDirector::FindBlocker(FName Id) const
{
	for (TActorIterator<AXeniaBlocker> It(GetWorld()); It; ++It)
	{
		if (It->BlockerId == Id) return *It;
	}
	return nullptr;
}

AActor* AXeniaMissionDirector::FindTagged(FName Tag) const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(Tag)) return *It;
	}
	return nullptr;
}

void AXeniaMissionDirector::ActivateGroup(FName Group)
{
	int32 Count = 0;
	for (TActorIterator<AXeniaNPC> It(GetWorld()); It; ++It)
	{
		if (It->ActivationId == Group)
		{
			It->Activate();
			++Count;
		}
	}
	UE_LOG(LogProject_Xenia, Log, TEXT("[Director] Activated group %s (%d)"), *Group.ToString(), Count);
}

int32 AXeniaMissionDirector::AliveInGroup(FName Group) const
{
	int32 Count = 0;
	for (TActorIterator<AXeniaNPC> It(GetWorld()); It; ++It)
	{
		if (It->ActivationId == Group && It->IsAlive() && It->IsActive())
		{
			++Count;
		}
	}
	return Count;
}

void AXeniaMissionDirector::SendAway(AXeniaNPC* NPC, FName GateTag)
{
	if (!NPC) return;
	NPC->SetFollowPlayer(false);
	if (const AActor* Gate = FindTagged(GateTag))
	{
		NPC->FleeTo(Gate->GetActorLocation());   // walks off through that gate, then leaves play
		NPC->Team = EXeniaTeam::Civilian;        // stops fighting while leaving
	}
	else
	{
		NPC->Vanish();
	}
}

// ------------------------------------------------------------------ triggers
void AXeniaMissionDirector::HandleTrigger(FName Id, AActor* Volume)
{
	const FString S = Id.ToString();

	if (S == TEXT("TRG-01") && Stage == EXeniaStage::Festival)
	{
		SetStage(EXeniaStage::Attack, TEXT("Enjoy the show."));
		Say(TEXT("Friend: \"There you are! Grab a spot, it's about to start.\""));
	}
	else if (S == TEXT("TRG-02") && (Stage == EXeniaStage::Attack || Stage == EXeniaStage::Festival))
	{
		if (!bAttackDone) TriggerAttack();
		SetStage(EXeniaStage::Rescue, TEXT("Someone is trapped under the wreckage. Free them (hold E)."));
		if (AXeniaInteractable* I = FindInteractable(TEXT("Rescue"))) I->SetEnabled(true);
		Say(TEXT("Civilian: \"Help! I'm stuck!\""));
	}
	else if (S == TEXT("TRG-05") && Stage == EXeniaStage::ToTerrace)
	{
		SetStage(EXeniaStage::TerraceFight, TEXT("Dropships on the terrace. Clear the Invaders."));
		ActivateGroup(TEXT("Z3"));
		Say(TEXT("Guard: \"Contacts landing on the terrace!\""));
	}
	else if (S == TEXT("TRG-06") && Stage == EXeniaStage::ToJunction)
	{
		SetStage(EXeniaStage::Choice, TEXT("CHOOSE: north gate to Guard HQ (the intel), or south gate to the evac shelter (the civilians)."));
		Say(TEXT("Recruit: \"They're hitting HQ. If the intel falls, we lose everything. Come with me!\""), 10.0f);
		Say(TEXT("Friend: \"There are civilians trapped in the shelter. They need us now!\""), 10.0f);
		if (AXeniaNPC* Recruit = FindRole(TEXT("Recruit"))) Recruit->Activate();
	}
	else if (S == TEXT("TRG-07") && Stage == EXeniaStage::Choice)
	{
		Branch = EXeniaBranch::Civilians;
		if (AXeniaBlocker* B = FindBlocker(TEXT("Block_HQ"))) B->SetBlocking(true);
		SendAway(FindRole(TEXT("Recruit")), TEXT("Gate_HQ"));
		Say(TEXT("Recruit: \"Fine. I'll hold HQ myself.\""));
		SetStage(EXeniaStage::A_ToShelter, TEXT("Get down the ramp and through the tunnel to the evac shelter."));
	}
	else if (S == TEXT("TRG-08") && Stage == EXeniaStage::Choice)
	{
		Branch = EXeniaBranch::HQ;
		if (AXeniaBlocker* B = FindBlocker(TEXT("Block_Shelter"))) B->SetBlocking(true);
		AXeniaNPC* Friend = FindRole(TEXT("Friend"));
		SendAway(Friend, TEXT("Gate_Shelter"));
		if (AXeniaNPC* Recruit = FindRole(TEXT("Recruit"))) { Recruit->Activate(); Recruit->SetFollowPlayer(true); }
		Say(TEXT("Friend: \"Go. I'll get the civilians out. Don't wait for me.\""));
		SetStage(EXeniaStage::B_ToHQ, TEXT("Cross the bridge to Guard HQ."));
	}
	else if (S == TEXT("TRG-09") && Stage == EXeniaStage::A_ToShelter)
	{
		Say(TEXT("Civilians: \"The Guard is here! Please, get us out!\""));
		Objective = TEXT("Lead the civilians out: through the east door onto the landing beach.");
		SaveCheckpoint();
	}
	else if (S == TEXT("TRG-10") && Stage == EXeniaStage::A_ToShelter)
	{
		SetStage(EXeniaStage::A_Defend, TEXT("Hold the beach while the civilians evacuate."));
		Wave = 1;
		ActivateGroup(TEXT("ZA_W1"));
		const AActor* Exfil = FindTagged(TEXT("ExfilPoint"));
		for (TActorIterator<AXeniaNPC> It(GetWorld()); It; ++It)
		{
			if (It->StoryRole == TEXT("Shelter") && Exfil) It->FleeTo(Exfil->GetActorLocation());
		}
		Say(TEXT("Friend: \"Drop pods! Keep them off the civilians!\""));
	}
	else if (S == TEXT("TRG-11") && Stage == EXeniaStage::B_ToHQ)
	{
		SetStage(EXeniaStage::B_Lobby, TEXT("Fight through the lobby. The intel core is in the server vault upstairs (ramp at the back)."));
		ActivateGroup(TEXT("ZB_L"));
		ActivateGroup(TEXT("ZB_U"));
		if (AXeniaInteractable* I = FindInteractable(TEXT("Intel"))) I->SetEnabled(true);
	}
	else if (S == TEXT("TRG-13"))
	{
		if (Stage == EXeniaStage::A_ToExfil || Stage == EXeniaStage::B_ToExfil)
		{
			FinishDemo();
		}
		else if (Stage != EXeniaStage::Done)
		{
			Say(TEXT("Exfil isn't ready. Finish the objective first."), 3.0f);
		}
	}
}

void AXeniaMissionDirector::HandleInteract(FName Id, AXeniaInteractable* Interactable)
{
	if (Id == TEXT("Rescue"))
	{
		if (AXeniaNPC* Trapped = FindRole(TEXT("Trapped")))
		{
			if (const AActor* Away = FindTagged(TEXT("FleePoint_West")))
			{
				Trapped->FleeTo(Away->GetActorLocation());
			}
		}
		Say(TEXT("Civilian: \"Thank you! The Guard Outpost is that way, they have weapons!\""));
		SetStage(EXeniaStage::ToOutpost, TEXT("Get to the Guard Outpost armory and take a rifle."));
		if (AXeniaInteractable* W = FindInteractable(TEXT("Weapon"))) W->SetEnabled(true);
	}
	else if (Id == TEXT("Weapon"))
	{
		bPlayerHasWeapon = true;
		if (AProject_XeniaCharacter* Player = Cast<AProject_XeniaCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
		{
			Player->GiveWeapon(true);
		}
		Say(TEXT("Rifle acquired. X draw / holster, Left Mouse fire, R reload."), 10.0f);
		SetStage(EXeniaStage::OutpostFight, TEXT("Invaders inbound. Defend the outpost."));
		bOutpostSquadLanded = false;
	}
	else if (Id == TEXT("Intel"))
	{
		SetStage(EXeniaStage::B_Intel, TEXT("Intel secured. Something big is coming. Survive."));
		ActivateGroup(TEXT("ZB_HEAVY"));
		Say(TEXT("Recruit: \"Got it! Wait... Heavy! Heavy on the floor!\""));
	}
}

// ------------------------------------------------------------------ the attack
void AXeniaMissionDirector::TriggerAttack()
{
	bAttackDone = true;
	FVector Blast = FVector(0, -2600, 1000);
	if (AActor* Arch = FindTagged(TEXT("StageArch")))
	{
		Blast = Arch->GetActorLocation();
		if (UStaticMeshComponent* SM = Arch->FindComponentByClass<UStaticMeshComponent>())
		{
			SM->SetMobility(EComponentMobility::Movable);
			SM->SetSimulatePhysics(true);
			SM->AddImpulse(FVector(0, 400, 200), NAME_None, true);
			SM->AddAngularImpulseInDegrees(FVector(40, 0, 15), NAME_None, true);
		}
	}
	Flash(Blast);

	// everyone at the festival runs; the friend sticks with you
	const AActor* West = FindTagged(TEXT("FleePoint_West"));
	const AActor* East = FindTagged(TEXT("FleePoint_East"));
	for (TActorIterator<AXeniaNPC> It(GetWorld()); It; ++It)
	{
		AXeniaNPC* N = *It;
		if (N->Team == EXeniaTeam::Civilian && (N->StoryRole.IsNone() || N->StoryRole == TEXT("Performer")))
		{
			const AActor* Dest = (N->GetActorLocation().X < 2000.0f || !East) ? West : East;
			if (Dest) N->FleeTo(Dest->GetActorLocation() + FVector(FMath::FRandRange(-600.0f, 600.0f), FMath::FRandRange(-400.0f, 400.0f), 0.0f));
		}
	}
	if (AXeniaNPC* Friend = FindRole(TEXT("Friend")))
	{
		Friend->Activate();
		Friend->SetFollowPlayer(true);
	}
	Say(TEXT("An explosion tears the stage arch apart. Ships are dropping out of the sky!"), 8.0f);
	Say(TEXT("Friend: \"Invaders! We have to move, down the promenade!\""), 8.0f);
	Objective = TEXT("Get out of the amphitheater. Head east down the promenade.");
}

void AXeniaMissionDirector::Flash(const FVector& Where)
{
	FlashLight->SetWorldLocation(Where);
	FlashStart = GetWorld()->GetTimeSeconds();
}

// ------------------------------------------------------------------ deaths / respawn
void AXeniaMissionDirector::NotifyNPCDied(AXeniaNPC* NPC)
{
	if (NPC && NPC->Team == EXeniaTeam::Enemy)
	{
		const int32 Left = AliveInGroup(NPC->ActivationId);
		if (Left > 0 && Left <= 3)
		{
			Say(FString::Printf(TEXT("%d hostile%s left."), Left, Left == 1 ? TEXT("") : TEXT("s")), 3.0f);
		}
	}
}

void AXeniaMissionDirector::NotifyPlayerDied()
{
	Say(TEXT("You're down. Regrouping at the last checkpoint..."), 3.0f);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AXeniaMissionDirector::RespawnPlayer, 3.0f, false);
}

void AXeniaMissionDirector::RespawnPlayer()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	AGameModeBase* GM = UGameplayStatics::GetGameMode(this);
	if (!PC || !GM) return;
	if (APawn* Old = PC->GetPawn())
	{
		PC->UnPossess();
		Old->Destroy();
	}
	if (bHasCheckpoint)
	{
		GM->RestartPlayerAtTransform(PC, Checkpoint);
	}
	else
	{
		GM->RestartPlayer(PC);
	}
}

void AXeniaMissionDirector::OnPlayerSpawned(AProject_XeniaCharacter* Player)
{
	if (Player && bPlayerHasWeapon)
	{
		Player->GiveWeapon(false);
	}
}

void AXeniaMissionDirector::FinishDemo()
{
	SetStage(EXeniaStage::Done, TEXT(""));
	bEnded = true;
	if (Branch == EXeniaBranch::HQ)
	{
		EndTitle = TEXT("You recovered the intel.");
		EndBody = TEXT("Your friend got the civilians out of the shelter, but was captured by the Invaders.\nThey are taking prisoners to orbit. You can still reach them.");
	}
	else
	{
		EndTitle = TEXT("The civilians made it out.");
		EndBody = TEXT("With no one else holding Guard HQ, the recruit was overrun and the Invaders took the intel.\nIt hasn't left the planet yet.");
	}
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (APawn* P = PC->GetPawn()) P->DisableInput(PC);
	}
}

// ------------------------------------------------------------------ tick
void AXeniaMissionDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	const double T = Now - StageStart;

	Lines.RemoveAll([Now](const FLine& L) { return L.Expire < Now; });

	// explosion flash fades out over 1.5 s
	const double FT = Now - FlashStart;
	FlashLight->SetIntensity(FT < 1.5 ? 4.0e7f * (1.0 - FT / 1.5) : 0.0f);

	switch (Stage)
	{
	case EXeniaStage::Attack:
		if (!bAttackDone && T > AttackDelay) TriggerAttack();
		break;

	case EXeniaStage::OutpostFight:
		if (!bOutpostSquadLanded && T > OutpostSquadDelay)
		{
			bOutpostSquadLanded = true;
			ActivateGroup(TEXT("Z2"));
			Say(TEXT("Guard: \"Drop pod! Three hostiles, east side!\""));
		}
		else if (bOutpostSquadLanded && AliveInGroup(TEXT("Z2")) == 0)
		{
			Say(TEXT("Guard: \"Outpost is clear. They're landing on the garden terrace, go!\""));
			SetStage(EXeniaStage::ToTerrace, TEXT("Take the ramp and cross the skybridge to the garden terrace."));
		}
		break;

	case EXeniaStage::TerraceFight:
		if (AliveInGroup(TEXT("Z3")) == 0)
		{
			Say(TEXT("Terrace clear."));
			SetStage(EXeniaStage::ToJunction, TEXT("Regroup at the junction past the terrace."));
		}
		break;

	case EXeniaStage::A_Defend:
		if (Wave == 1 && (AliveInGroup(TEXT("ZA_W1")) == 0 || T > 45.0))
		{
			Wave = 2; ActivateGroup(TEXT("ZA_W2"));
			Say(TEXT("Friend: \"More pods coming down!\""));
		}
		else if (Wave == 2 && (AliveInGroup(TEXT("ZA_W2")) == 0 || T > 95.0))
		{
			Wave = 3; ActivateGroup(TEXT("ZA_HEAVY"));
			Say(TEXT("Friend: \"That's a Heavy! Focus fire!\""));
		}
		else if (Wave == 3 && AliveInGroup(TEXT("ZA_HEAVY")) == 0)
		{
			Wave = 4;
			Say(TEXT("Friend: \"That's the last of them. The shuttle's waiting at the exfil pad!\""));
			SetStage(EXeniaStage::A_ToExfil, TEXT("Get to the exfil pad: up the ramp at the north end of the beach."));
		}
		break;

	case EXeniaStage::B_Intel:
		if (AliveInGroup(TEXT("ZB_HEAVY")) == 0)
		{
			Say(TEXT("Recruit: \"Heavy's down! Out the east door, across the skybridge to exfil!\""));
			SetStage(EXeniaStage::B_ToExfil, TEXT("Leave through the upper east door and cross the skybridge to the exfil pad."));
		}
		break;

	default:
		break;
	}
}
