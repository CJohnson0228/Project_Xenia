// Project Xenia - shared gameplay types for the playable intro demo

#pragma once

#include "CoreMinimal.h"
#include "XeniaTypes.generated.h"

/** Which side an actor fights for. The player is always Ally. */
UENUM(BlueprintType)
enum class EXeniaTeam : uint8
{
	Civilian,
	Ally,
	Enemy
};

/**
 * The opening's branch decision, stored as a typed fact (README section 3: no boolean story flags).
 * Civilians = help the friend with the civilians; HQ = go with the recruit to Guard HQ.
 */
UENUM(BlueprintType)
enum class EXeniaBranch : uint8
{
	None,
	Civilians,
	HQ
};

namespace XeniaTeams
{
	/** Team of any actor: NPCs report their own, the player character is Ally, anything else is Civilian */
	EXeniaTeam GetTeam(const AActor* Actor);

	/** Enemies are hostile to everyone else; nobody else is hostile to each other */
	inline bool AreHostile(EXeniaTeam A, EXeniaTeam B)
	{
		return (A == EXeniaTeam::Enemy) != (B == EXeniaTeam::Enemy);
	}
}
