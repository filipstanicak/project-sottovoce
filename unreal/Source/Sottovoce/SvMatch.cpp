#include "SvMatch.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PhysicsEngine/BodySetup.h"
#include "SvBody.h"
#include "SvFigure.h"
#include "SvPawn.h"
#include "SvNets.h"
#include "SvSpace.h"
#include "UObject/UObjectIterator.h"
#include "sv/duel.h"
#include "sv/figure.h"
#include "sv/follow.h"
#include "sv/ticks.h"
#include "sv/vetraio.gen.h"

namespace
{
	/// Two or more of whom are here is a match; six is what the map has places for.
	constexpr int32 Players = 6;
	/// Eight clones of each persona, and twelve who are nobody's.
	constexpr int32 People = 60;
	constexpr int32 MostTicksAFrame = 4;
	constexpr double TreeKerb = 145.0;
	constexpr double WidestThing = 520.0;   // Centimetres. What is wider is a house or a roof.
	const TCHAR* const Folders[] = {TEXT("vetraio"), TEXT("lucerna"), TEXT("pesatore"), TEXT("cantatrice"), TEXT("cerusico"), TEXT("giullare"),
		TEXT("porter"), TEXT("fishwife"), TEXT("mendicant"), TEXT("watercarrier"), TEXT("child")};
	static_assert(UE_ARRAY_COUNT(Folders) == sv::kFaces);
}

ASvMatch::ASvMatch()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Nets = CreateDefaultSubobject<USvNets>(TEXT("Nets"));
	Nets->SetupAttachment(RootComponent);
	Pales = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Pales"));
	Pales->SetupAttachment(RootComponent);
	Pales->bUnbound = true;
	Pales->bEnabled = false;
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
	const auto Block = [&](const UStaticMesh& Mesh, const FTransform& Where)
	{
		// A tree is as wide as its crown, and in the way as far as the kerb round its foot.
		const bool bTree = Mesh.GetName().Contains(TEXT("_tree_"));
		const FVector Foot = Where.GetLocation();
		const FBox Is = bTree ? FBox(Foot - FVector(TreeKerb, TreeKerb, 0.0), Foot + FVector(TreeKerb, TreeKerb, 46.0)) : Mesh.GetBoundingBox().TransformBy(Where);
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
		const UStaticMesh& Mesh = *It->GetStaticMesh();
		if (const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(*It))
		{
			bool bAny = false;
			for (int32 I = 0; I < Many->GetInstanceCount(); ++I)
			{
				FTransform Where;
				Many->GetInstanceTransform(I, Where, true);
				bAny |= Block(Mesh, Where);
			}
			if (bAny)
			{
				Solid.Add(*It);
			}
			continue;
		}
		if (Block(Mesh, It->GetComponentTransform()))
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
	Now->furnish({std::begin(sv::vetraio::kBenches), std::end(sv::vetraio::kBenches)});
	Pales->AddOrUpdateBlendable(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fx/M_Hidden.M_Hidden")));
#if WITH_EDITOR
	// Not first made when first seen: until it is, the engine shows something green instead.
	for (const TCHAR* Name : {TEXT("M_Net"), TEXT("M_Woven"), TEXT("M_Threads"), TEXT("M_Hidden"), TEXT("M_Smoke")})
	{
		LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Fx/%s.%s"), Name, Name))->EnsureIsComplete();
	}
#endif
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
	Nets->Weave({}, FVector::ZeroVector, false, 10.0);
	Pales->bEnabled = false;
	if (ASvPawn* Pawn = GetWorld()->GetFirstPlayerController()->GetPawn<ASvPawn>())
	{
		Pawn->Hide(false, 10.0);
	}
	Figures.Reset();
	Seen.Reset();
	Was.Reset();
	Now.Reset();
	Owed = 0.0;
	bKill = bStun = bSit = false;
	Lock = sv::Lock::None;
	Aims = 0.0;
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
	bSit |= Player->WasInputKeyJustPressed(EKeys::E) || Player->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down);
	bTrick[0] |= Player->WasInputKeyJustPressed(EKeys::Q) || Player->WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder);
	bTrick[1] |= Player->WasInputKeyJustPressed(EKeys::F) || Player->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder);
	// Pressed and let go it takes whoever is in sight, held it aims.
	bool bHeld = FSvInput::Marks(*Player);
#if !UE_BUILD_SHIPPING
	// A press, a press that lets go, and then a second of aiming, at moments one can count on.
	const int32 At = FParse::Param(FCommandLine::Get(), TEXT("SvLocks")) ? Now->now() : 0;
	bHeld |= At == 30 || At == 150 || (At >= 180 && At < 240);
#endif
	if (!bHeld && Aims > 0.0)
	{
		Lock = Aiming() ? sv::Lock::Aimed : sv::Lock::Quick;
	}
	Aims = bHeld ? Aims + DeltaSeconds : 0.0;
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
	You.hands_on = Pawn.HandsOn();
	You.kill = bKill;
	You.stun = bStun;
	You.sit = bSit;
	You.lock = Lock;
	Lock = sv::Lock::None;
	LookOut(You);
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
	bKill = bStun = bSit = false;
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
	const bool bSits = Body.sitting != sv::Sitting::None && Body.sitting != sv::Sitting::Goes;
	How.bHeld = Body.doing != sv::Doing::Moves || bBefore || bSits;
	How.Looks = sv::figure::acting(Body, Now->age(), Rules);
	const bool bStrikes = Body.doing == sv::Doing::Kills || Body.doing == sv::Doing::Stuns || Body.doing == sv::Doing::Dies;
	const int32 Into = Now->age() - Body.since + (Body.doing == sv::Doing::Stuns ? 0 : Body.lead);
	if (sv::duel::flies(Body, Now->age(), Rules))
	{
		How.bFlies = true;
		How.To = sv::duel::carried(Body, Now->age() + 1, Rules);
		How.Seconds = 1.0 / Rules.net.server_tick;
	}
	else if (bSits)
	{
		How.To = Body.at;
		How.Seconds = 1.0 / Rules.net.server_tick;
	}
	else if (bStrikes && Into < sv::net_ticks(0.3, Rules))
	{
		How.To = Body.steps_to;
		How.Seconds = 0.3 - double(Into) / Rules.net.server_tick;
	}
	Pawn.Hold(How);
	Pawn.Lead(Now->led(), Body.sitting == sv::Sitting::Goes);
	Pawn.Wear(Folder(Body.face));
}

void ASvMatch::LookOut(sv::Local& You) const
{
	FVector Eye;
	FRotator Turn;
	GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye, Turn);
	You.eye = SvSpace::FromUnreal(Eye);
	const FVector Way = Turn.Vector();
	You.gaze = {float(Way.X), float(Way.Z), float(Way.Y)};
}

int32 ASvMatch::AimsAt() const
{
	if (!Aiming() || !Now.IsValid())
	{
		return sv::kNobody;
	}
	sv::Local You;
	LookOut(You);
	return Now->in_view_of(sv::kYou, You, true);
}
