// Project Xenia - level actors the mission director listens to

#include "XeniaWorldActors.h"
#include "XeniaMissionDirector.h"
#include "Project_XeniaCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

// ------------------------------------------------------------------ trigger
AXeniaTriggerVolume::AXeniaTriggerVolume()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetBoxExtent(FVector(500.0f));
	Box->bHiddenInGame = true;
	RootComponent = Box;
}

void AXeniaTriggerVolume::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AXeniaTriggerVolume::OnOverlap);
}

void AXeniaTriggerVolume::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	if (Cast<AProject_XeniaCharacter>(Other))
	{
		if (AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this))
		{
			Director->HandleTrigger(TriggerId, this);
		}
	}
}

// ------------------------------------------------------------------ interactable
AXeniaInteractable::AXeniaInteractable()
{
	Range = CreateDefaultSubobject<USphereComponent>(TEXT("Range"));
	Range->SetSphereRadius(260.0f);
	Range->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = Range;

	Marker = CreateDefaultSubobject<UPointLightComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Range);
	Marker->SetRelativeLocation(FVector(0, 0, 80));
	Marker->SetIntensity(6000.0f);
	Marker->SetAttenuationRadius(350.0f);
	Marker->SetLightColor(FLinearColor(1.0f, 0.75f, 0.2f));
	Marker->SetCastShadows(false);
}

void AXeniaInteractable::BeginPlay()
{
	Super::BeginPlay();
	SetEnabled(bEnabled);
}

void AXeniaInteractable::SetEnabled(bool bNewEnabled)
{
	bEnabled = bNewEnabled;
	Marker->SetVisibility(bEnabled);
}

void AXeniaInteractable::Complete()
{
	if (!bEnabled)
	{
		return;
	}
	SetEnabled(false);
	if (AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this))
	{
		Director->HandleInteract(InteractId, this);
	}
}

// ------------------------------------------------------------------ blocker
AXeniaBlocker::AXeniaBlocker()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void AXeniaBlocker::BeginPlay()
{
	Super::BeginPlay();
	SetBlocking(bStartBlocking);
}

void AXeniaBlocker::SetBlocking(bool bBlock)
{
	SetActorHiddenInGame(!bBlock);
	SetActorEnableCollision(bBlock);
}
