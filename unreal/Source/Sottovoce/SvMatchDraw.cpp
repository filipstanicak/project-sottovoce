// Of ASvMatch: how what the round says is drawn.
#include "SvMatch.h"

#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SvBody.h"
#include "SvFigure.h"
#include "SvNets.h"
#include "SvPawn.h"
#include "SvSpace.h"
#include "sv/duel.h"
#include "sv/figure.h"

namespace
{
	constexpr double GroundHalf = 10.0;     // How fast a figure follows a kerb, a second.
	constexpr double HeadIs = 42.0;         // Centimetres above the neck, with a hand's breadth of air.
}

ASvMatch::FSeen& ASvMatch::Dress(const sv::Figure& One)
{
	if (FSeen* Is = Seen.Find(One.id))
	{
		if (Is->Face != One.face)
		{
			// Another face is put on or taken off.
			Is->Face = One.face;
			Is->Figure->TakeOff();
			Is->Figure->Wear(Folder(One.face), true);
		}
		return *Is;
	}
	USvFigure* Figure = NewObject<USvFigure>(this);
	Figure->SetupAttachment(RootComponent);
	Figure->RegisterComponent();
	Figure->Wear(Folder(One.face), true);
	Figures.Add(Figure);
	return Seen.Add(One.id, {Figure, One.at.y * 100.0, One.face});
}

void ASvMatch::Draw(double Part, double DeltaSeconds)
{
	FVector Eye;
	FRotator Turn;
	GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye, Turn);
	bool bAnyPale = false;
	for (const sv::Figure* One : Everybody())
	{
		bAnyPale |= DrawOne(*One, Part, DeltaSeconds, Eye);
	}
	DrawClouds();
	DrawKills(Part, DeltaSeconds);
	const std::vector<sv::Net> All = Now->nets();
	Nets->Show(All, DeltaSeconds);
	const bool bAmong = Now->player(sv::kYou).heat.blending;
	if (ASvPawn* Pawn = GetWorld()->GetFirstPlayerController()->GetPawn<ASvPawn>())
	{
		Pawn->Hide(bAmong, DeltaSeconds);
		Nets->Weave(All, Pawn->Feet(), bAmong, DeltaSeconds);
		bAnyPale |= Pawn->Body().Hidden();
	}
	Pales->bEnabled = bAnyPale;
}

bool ASvMatch::DrawOne(const sv::Figure& One, double Part, double DeltaSeconds, const FVector& Eye)
{
	FSeen& Is = Dress(One);
	const FWas* From = Was.Find(One.id);
	// Put somewhere else, it does not fly there.
	const bool bNear = From != nullptr && From->At.distance_to(One.at) < 1.5f;
	const sv::Vec3 At = bNear ? From->At + (One.at - From->At) * float(Part) : One.at;
	const double Yaw = bNear ? From->Yaw + FMath::FindDeltaAngleRadians(From->Yaw, One.yaw) * Part : One.yaw;
	FVector Place = SvSpace::ToUnreal(At);
	FHitResult Hit;
	const FVector Up(0.0, 0.0, 60.0);
	const double Ground = GetWorld()->LineTraceSingleByChannel(Hit, Place + Up, Place - Up, SvWorldChannel) ? Hit.Location.Z : Place.Z;
	Is.Ground = bNear ? FMath::Lerp(Is.Ground, Ground, 1.0 - FMath::Exp(-GroundHalf * DeltaSeconds)) : Ground;
	if (sv::duel::flies(One, Now->age() - 1 + Part, Rules))
	{
		Is.Ground = Place.Z;
	}
	Place.Z = Is.Ground;
	const bool bGoes = One.doing == sv::Doing::Moves;
	Place = Is.Heft.After(Place, bGoes, DeltaSeconds);
	Is.Figure->SetWorldLocationAndRotation(Place, SvSpace::FigureTurn(Yaw));
	Is.Figure->SetPace(bGoes ? Is.Heft.Pace() : 0.0);
	const sv::figure::Acting Does = sv::figure::acting(One, Now->age() - 1 + Part, Rules);
	Is.Figure->SetAct(Does);
	Is.Figure->Hide(Now->hides(One, sv::kYou), DeltaSeconds);
	Is.Figure->SeeFrom(FVector::Dist(Eye, Place) / 100.0);
	return Is.Figure->Hidden();
}

/// A ball of smoke as wide as the rule has it, quickly there and slowly gone.
void ASvMatch::DrawClouds()
{
	const std::vector<sv::Cloud>& All = Now->clouds();
	while (Clouds.Num() < int32(All.size()))
	{
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(this);
		One->SetupAttachment(RootComponent);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		One->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fx/M_Smoke.M_Smoke")));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCastShadow(false);
		// Or the light would take it for a wall.
		One->SetVisibleInRayTracing(false);
		One->SetAffectDynamicIndirectLighting(false);
		One->SetAffectDistanceFieldLighting(false);
		One->RegisterComponent();
		Clouds.Add(One);
	}
	for (int32 I = 0; I < Clouds.Num(); ++I)
	{
		const bool bThere = I < int32(All.size());
		Clouds[I]->SetVisibility(bThere);
		if (!bThere)
		{
			continue;
		}
		const double Tick = Now->now() + Owed * Rules.net.server_tick;
		const double Since = (Tick - All[I].from) / Rules.net.server_tick;
		const double Left = (All[I].until - Tick) / Rules.net.server_tick;
		const double Wide = Rules.cinderfall.radius * 100.0 * (1.0 - 0.85 * FMath::Exp(-7.0 * Since));
		const FVector At = SvSpace::ToUnreal(All[I].at) + FVector(0.0, 0.0, Wide * 0.18);
		Clouds[I]->SetWorldLocation(At);
		// The engine's ball is a metre across, and has corners the smoke must not reach.
		Clouds[I]->SetWorldScale3D(FVector(Wide * 1.06 / 50.0));
		UMaterialInstanceDynamic* Look = Clouds[I]->CreateAndSetMaterialInstanceDynamic(0);
		Look->SetVectorParameterValue(TEXT("Ball"), FLinearColor(float(At.X), float(At.Y), float(At.Z), float(Wide)));
		Look->SetScalarParameterValue(TEXT("Thick"), float(5.5 * FMath::Clamp(Left / 1.6, 0.0, 1.0)));
		Look->SetScalarParameterValue(TEXT("Age"), float(Since));
	}
}

FVector ASvMatch::HeadOf(int32 Id) const
{
	const FSeen* Is = Seen.Find(Id);
	return Is != nullptr ? Is->Figure->Joint(TEXT("Neck")) + FVector(0.0, 0.0, HeadIs) : FVector::ZeroVector;
}
