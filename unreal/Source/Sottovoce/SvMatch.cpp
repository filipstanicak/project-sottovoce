#include "SvMatch.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodySetup.h"
#include "SvBody.h"
#include "SvFigure.h"
#include "SvPawn.h"
#include "SvNets.h"
#include "SvSpace.h"
#include "UObject/UObjectIterator.h"
#include "sv/figure.h"
#include "sv/follow.h"
#include "sv/ticks.h"
#include "sv/vetraio.gen.h"

namespace
{
	/// Two or more of whom are here is a match; six is what the map has places for.
	constexpr int32 Players = 6;
	constexpr int32 People = 48;
	constexpr int32 MostTicksAFrame = 4;
	constexpr double GroundHalf = 10.0;     // How fast a figure follows a kerb, a second.
	constexpr double WidestThing = 520.0;   // Centimetres. What is wider is a house or a roof.
	constexpr double HeadIs = 196.0;        // Centimetres, with a hand's breadth of air.
	const TCHAR* const Folders[] = {TEXT("vetraio"), TEXT("lucerna"), TEXT("pesatore"), TEXT("cantatrice"),
		TEXT("porter"), TEXT("fishwife"), TEXT("mendicant"), TEXT("watercarrier"), TEXT("child")};
	static_assert(UE_ARRAY_COUNT(Folders) == sv::kFaces);
}

ASvMatch::ASvMatch()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Nets = CreateDefaultSubobject<USvNets>(TEXT("Nets"));
	Nets->SetupAttachment(RootComponent);
}

FString ASvMatch::Folder(int32 Face) { return Folders[FMath::Clamp(Face, 0, sv::kFaces - 1)]; }

/// By its own triangles: a tree is as wide as its trunk where a body meets it, and not as its crown.
void ASvMatch::StandInTheWay(UStaticMeshComponent& Thing)
{
	UBodySetup* Setup = Thing.GetStaticMesh()->GetBodySetup();
	if (Setup == nullptr)
	{
		return;
	}
	if (Setup->CollisionTraceFlag != CTF_UseComplexAsSimple)
	{
		Setup->CollisionTraceFlag = CTF_UseComplexAsSimple;
		Setup->InvalidatePhysicsData();
		Setup->CreatePhysicsMeshes();
	}
	Thing.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Thing.SetCollisionResponseToAllChannels(ECR_Ignore);
	Thing.SetCollisionResponseToChannel(SvThingChannel, ECR_Block);
	Thing.RecreatePhysicsState();
}

/// The solid world and, on top of it, what the art has put on the ground: nobody walks through a
/// cart. The ways go round it and the player's body is stopped by it; no rule asks for it.
void ASvMatch::LayStreets()
{
	Streets = MakeUnique<sv::Streets>(sv::vetraio::kSolid, 120);
	int32 Things = 0;
	const auto Block = [&](const FBox& Is)
	{
		const FVector Size = Is.GetSize();
		const bool bStands = Is.Min.Z < 60.0 && Is.Max.Z > 35.0;
		if (bStands && FMath::Max(Size.X, Size.Y) < WidestThing && FMath::Max(Size.X, Size.Y) > 15.0)
		{
			Streets->block(SvSpace::FromUnreal(Is.Min), SvSpace::FromUnreal(Is.Max));
			++Things;
			return true;
		}
		return false;
	};
	TArray<UStaticMeshComponent*> Solid;
	for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
	{
		if (It->GetWorld() != GetWorld() || It->GetStaticMesh() == nullptr)
		{
			continue;
		}
		const FBox Mesh = It->GetStaticMesh()->GetBoundingBox();
		if (const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(*It))
		{
			bool bAny = false;
			for (int32 I = 0; I < Many->GetInstanceCount(); ++I)
			{
				FTransform Where;
				Many->GetInstanceTransform(I, Where, true);
				bAny |= Block(Mesh.TransformBy(Where));
			}
			if (bAny)
			{
				Solid.Add(*It);
			}
			continue;
		}
		if (Block(Mesh.TransformBy(It->GetComponentTransform())))
		{
			Solid.Add(*It);
		}
	}
	for (UStaticMeshComponent* Thing : Solid)
	{
		StandInTheWay(*Thing);
	}
	Streets->open_from(sv::vetraio::kSpawns[0]);
	UE_LOG(LogTemp, Display, TEXT("SVSTREETS %d things on the ground, %d square metres to walk on"), Things, Streets->count());
}

void ASvMatch::Begin(int32 Face, uint64 Seed)
{
	End();
	if (!Streets.IsValid())
	{
		LayStreets();
	}
	const std::vector<sv::Vec3> Spawns(std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns));
	Now = MakeUnique<sv::Round>(*Streets, sv::vetraio::kSolid, Spawns, Rules, Seed, Face, Players, People);
#if !UE_BUILD_SHIPPING
	Now->plays_itself = FParse::Param(FCommandLine::Get(), TEXT("SvSelf"));
	int32 RunsFor = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("SvLater="), RunsFor))
	{
		// To see a later minute, or with a great number the results, without waiting for it.
		const bool bSelf = Now->plays_itself;
		Now->plays_itself = true;
		for (int32 I = 0; I < RunsFor * int32(Rules.net.server_tick) && Now->phase() != sv::Phase::Results; ++I)
		{
			Now->tick({});
		}
		Now->plays_itself = bSelf;
	}
#endif
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (ASvPawn* Pawn = Player != nullptr ? Player->GetPawn<ASvPawn>() : nullptr)
	{
		Pawn->Hold({});
		Pawn->Wear(Folder(Face));
		Pawn->StandAt(Now->spawn_of(sv::kYou));
	}
}

void ASvMatch::End()
{
	for (USvFigure* Figure : Figures)
	{
		Figure->TakeOff();
		Figure->DestroyComponent();
	}
	for (UStaticMeshComponent* One : Clouds)
	{
		One->SetVisibility(false);
	}
	Nets->Show({}, 1.0);
	Figures.Reset();
	Seen.Reset();
	Was.Reset();
	Now.Reset();
	Owed = 0.0;
	bKill = bStun = false;
}

TArray<const sv::Figure*> ASvMatch::Everybody() const
{
	TArray<const sv::Figure*> All;
	for (const sv::Player& One : Now->players())
	{
		if (One.body.id != sv::kYou)
		{
			All.Add(&One.body);
		}
	}
	for (const sv::Figure& One : Now->people())
	{
		All.Add(&One);
	}
	return All;
}

void ASvMatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	ASvPawn* Pawn = Player != nullptr ? Player->GetPawn<ASvPawn>() : nullptr;
	if (!Now.IsValid() || Pawn == nullptr || bWaits)
	{
		return;
	}
	// A press between two ticks is kept for the next one.
	bKill |= Player->WasInputKeyJustPressed(EKeys::LeftMouseButton) || Player->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left);
	bStun |= Player->WasInputKeyJustPressed(EKeys::RightMouseButton) || Player->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);
	bTrick[0] |= Player->WasInputKeyJustPressed(EKeys::Q) || Player->WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder);
	bTrick[1] |= Player->WasInputKeyJustPressed(EKeys::F) || Player->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder);
	const double Whole = 1.0 / Rules.net.server_tick;
	Owed = FMath::Min(Owed + DeltaSeconds, MostTicksAFrame * Whole);
	while (Owed >= Whole)
	{
		Owed -= Whole;
		TickOnce(*Pawn);
	}
	Draw(Owed / Whole, DeltaSeconds);
	if (Now->plays_itself)
	{
		const sv::Figure& Body = Now->player(sv::kYou).body;
		const FWas* From = Was.Find(sv::kYou);
		const bool bNear = From != nullptr && From->At.distance_to(Body.at) < 1.5f;
		Pawn->Carry(bNear ? From->At : Body.at, Body, Owed / Whole);
	}
}

void ASvMatch::TickOnce(ASvPawn& Pawn)
{
	for (const sv::Figure* One : Everybody())
	{
		Was.Add(One->id, {One->at, One->yaw});
	}
	Was.Add(sv::kYou, {Now->player(sv::kYou).body.at, Now->player(sv::kYou).body.yaw});
	const sv::Pawn& Body = Pawn.State();
	sv::Local You;
	You.at = Body.position;
	You.yaw = Body.yaw;
	You.look = Pawn.LastCommand().look_yaw;
	You.speed = FMath::Sqrt(FMath::Square(double(Body.velocity.x)) + FMath::Square(double(Body.velocity.z)));
	You.state = Body.state;
	You.grounded = Body.grounded;
	You.hands_on = sv::follow::hands_on(Pawn.LastCommand());
	You.kill = bKill;
	You.stun = bStun;
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("SvTricks")))
	{
		// Both of them, at a moment one can count on.
		bTrick[0] |= Now->now() == 90;
		bTrick[1] |= Now->now() == 330;
	}
#endif
	You.trick[0] = bTrick[0];
	You.trick[1] = bTrick[1];
	bTrick[0] = bTrick[1] = false;
	bKill = bStun = false;
	const bool bWasDead = Now->player(sv::kYou).body.doing == sv::Doing::Dies;
	const size_t Known = Now->events().size();
	Now->tick(You);
	for (size_t I = Known; I < Now->events().size(); ++I)
	{
		const sv::Event& One = Now->events()[I];
		UE_LOG(LogTemp, Verbose, TEXT("SVEVENT %.1f s: %d did %d to %d"), double(Now->age()) / Rules.net.server_tick, One.who, int(One.what), One.whom);
	}
	Told(Pawn, Now->player(sv::kYou), bWasDead);
}

/// What the round says of the local player is done to the pawn.
void ASvMatch::Told(ASvPawn& Pawn, const sv::Player& You, bool bWasDead)
{
	const sv::Figure& Body = You.body;
	if (bWasDead && Body.doing == sv::Doing::Moves)
	{
		Pawn.StandAt(Body.at);
	}
	ASvPawn::FHeld How;
	const bool bBefore = Now->phase() == sv::Phase::Warmup || Now->phase() == sv::Phase::Results;
	How.bHeld = Body.doing != sv::Doing::Moves || bBefore;
	How.Looks = sv::figure::acting(Body, Now->age(), Rules);
	const bool bStrikes = Body.doing == sv::Doing::Kills || Body.doing == sv::Doing::Stuns;
	if (bStrikes && Now->age() - Body.since < sv::net_ticks(0.3, Rules))
	{
		How.To = Body.steps_to;
		How.Seconds = 0.3 - double(Now->age() - Body.since) / Rules.net.server_tick;
	}
	Pawn.Hold(How);
	Pawn.Lead(Now->led());
	Pawn.Wear(Folder(Body.face));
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
	for (const sv::Figure* One : Everybody())
	{
		DrawOne(*One, Part, DeltaSeconds, Eye);
	}
	DrawClouds();
	Nets->Show(Now->nets(), DeltaSeconds);
	if (ASvPawn* Pawn = GetWorld()->GetFirstPlayerController()->GetPawn<ASvPawn>())
	{
		Pawn->Grey(Now->player(sv::kYou).heat.blending);
	}
}

void ASvMatch::DrawOne(const sv::Figure& One, double Part, double DeltaSeconds, const FVector& Eye)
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
	Place.Z = Is.Ground;
	Is.Figure->SetWorldLocationAndRotation(Place, SvSpace::FigureTurn(Yaw));
	Is.Figure->SetPace(One.doing == sv::Doing::Moves ? One.pace : 0.0);
	const sv::figure::Acting Does = sv::figure::acting(One, Now->age() - 1 + Part, Rules);
	Is.Figure->SetAct(Does.act, Does.part);
	Is.Figure->Grey(Now->hides(One, sv::kYou));
	Is.Figure->SeeFrom(FVector::Dist(Eye, Place) / 100.0);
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
	return Is != nullptr ? Is->Figure->GetComponentLocation() + FVector(0.0, 0.0, HeadIs) : FVector::ZeroVector;
}
