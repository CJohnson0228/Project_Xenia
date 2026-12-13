// Project Xenia - game mode for the playable intro

#include "XeniaGameMode.h"
#include "XeniaHUD.h"
#include "XeniaTypes.h"
#include "XeniaNPC.h"
#include "Project_XeniaCharacter.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

AXeniaGameMode::AXeniaGameMode()
{
	// The template Blueprints carry the mannequin mesh, anim BP, input assets and camera tuning
	static ConstructorHelpers::FClassFinder<APawn> PawnBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	static ConstructorHelpers::FClassFinder<APlayerController> ControllerBP(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"));
	if (PawnBP.Succeeded()) DefaultPawnClass = PawnBP.Class;
	if (ControllerBP.Succeeded()) PlayerControllerClass = ControllerBP.Class;
	HUDClass = AXeniaHUD::StaticClass();
}

EXeniaTeam XeniaTeams::GetTeam(const AActor* Actor)
{
	if (const AXeniaNPC* NPC = Cast<AXeniaNPC>(Actor))
	{
		return NPC->Team;
	}
	if (Cast<AProject_XeniaCharacter>(Actor))
	{
		return EXeniaTeam::Ally;
	}
	return EXeniaTeam::Civilian;
}
