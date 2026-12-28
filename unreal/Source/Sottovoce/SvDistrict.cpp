#include "SvDistrict.h"

#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "SvBody.h"
#include "SvSpace.h"
#include "UObject/ConstructorHelpers.h"
#include "sv/vetraio.gen.h"

const FName ASvDistrict::DressingTag(TEXT("SvDressing"));

ASvDistrict::ASvDistrict()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Found(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cube = Found.Object;
}

bool ASvDistrict::IsDressed() const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(DressingTag))
		{
			return true;
		}
	}
	return false;
}

void ASvDistrict::LightTheBoxes()
{
	UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(this);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetupAttachment(RootComponent);
	Sun->RegisterComponent();
	Sun->SetWorldRotation(FRotator(-40.0, 35.0, 0.0));
	USkyAtmosphereComponent* Sky = NewObject<USkyAtmosphereComponent>(this);
	Sky->SetupAttachment(RootComponent);
	Sky->RegisterComponent();
}

void ASvDistrict::BeginPlay()
{
	Super::BeginPlay();
	const bool bShow = !IsDressed();
	if (bShow)
	{
		LightTheBoxes();
	}
	for (const sv::vetraio::Box& Solid : sv::vetraio::kSolid)
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetupAttachment(RootComponent);
		Box->SetBoxExtent(SvSpace::ToUnreal(Solid.size) * 0.5);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(SvWorldChannel, ECR_Block);
		Box->RegisterComponent();
		Box->SetWorldLocation(SvSpace::ToUnreal(Solid.at));
		if (bShow)
		{
			UStaticMeshComponent* Seen = NewObject<UStaticMeshComponent>(this);
			Seen->SetupAttachment(RootComponent);
			Seen->SetStaticMesh(Cube);
			Seen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Seen->RegisterComponent();
			Seen->SetWorldLocation(SvSpace::ToUnreal(Solid.at));
			Seen->SetWorldScale3D(SvSpace::ToUnreal(Solid.size) / 100.0);
		}
	}
}
