#include "SvFigure.h"

#include "Animation/AnimSequence.h"
#include "Animation/MorphTarget.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "SvFigureAnim.h"
#include "sv/duel.h"

namespace
{
	/// Metres from which the plainer meshes do, and how far one has to come back for the better one.
	constexpr double PlainFrom[] = {14.0, 34.0};
	constexpr double ComesBack = 1.5;
	/// The part of a movement in which the cloth sinks, or in getting up is lifted again.
	struct FSinks { sv::figure::Act Act; double From; double To; };
	constexpr FSinks Sinks[] = {{sv::figure::Act::Fall, 0.05, 0.40}, {sv::figure::Act::Rise, 0.60, 0.25}};
	/// And in which a gown comes to lie over a lap, or leaves it again.
	constexpr FSinks Laps[] = {{sv::figure::Act::SitDown, 0.35, 0.90}, {sv::figure::Act::Sit, -1.0, -0.5}, {sv::figure::Act::StandUp, 0.60, 0.10}};
	/// Centimetres the hips are up when somebody struck on a bench does not sit there any more, and when they do.
	constexpr double SitsNoMore = 80.0;
	constexpr double SitsStill = 60.0;

	/// Centimetres the hips are up when the cloth begins to sink, and when it lies.
	constexpr double SinksFrom = 48.0;
	constexpr double SinksTo = 20.0;
	/// Whoever is struck is thrown out of the place he was built in.
	constexpr float Thrown = 2.6f;

	int32 PlainnessOf(const FString& Mesh) { return Mesh.EndsWith(TEXT("_L1")) ? 1 : Mesh.EndsWith(TEXT("_L2")) ? 2 : 0; }
}

void USvFigure::Wear(const FString& InWho, bool bOfTheStreet)
{
	Who = InWho;
	TArray<FAssetData> Found;
	const FAssetRegistryModule& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	const FString Folder = TEXT("/Game/Cast/") + Who;
	// Out of the editor the registry is still reading the disk when the first pawn stands up.
	Registry.Get().ScanPathsSynchronous({Folder});
	Registry.Get().GetAssetsByPath(FName(Folder), Found, true);
	Found.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
	TMap<FString, UAnimSequence*> Clips;
	TArray<USkeletalMesh*> Meshes;
	for (const FAssetData& Asset : Found)
	{
		const FString Name = Asset.AssetName.ToString();
		if (Asset.IsInstanceOf<USkeletalMesh>() && (bOfTheStreet || PlainnessOf(Name) == 0))
		{
			Meshes.Add(Cast<USkeletalMesh>(Asset.GetAsset()));
		}
		else if (Asset.IsInstanceOf<UAnimSequence>())
		{
			// "vetraioWalk": the folder's name, then the clip's.
			Clips.Add(Name.RightChop(Who.Len()), Cast<UAnimSequence>(Asset.GetAsset()));
		}
	}
	if (Meshes.IsEmpty() || !Clips.Contains(TEXT("Idle")) || !Clips.Contains(TEXT("Walk")))
	{
		StandIn();
		return;
	}
	// A full one leads.
	Meshes.StableSort([](const USkeletalMesh& A, const USkeletalMesh& B) { return PlainnessOf(A.GetName()) < PlainnessOf(B.GetName()); });
	for (USkeletalMesh* Mesh : Meshes)
	{
		PutOn(Mesh, PlainnessOf(Mesh->GetName()));
		if (Parts.Num() == 1)
		{
			Anim()->Wear(Clips);
		}
	}
	// Of its own accord the engine left a figure's cloth a blur for good, wherever nobody else near by wore the
	// same: a clone out of focus beside a player in focus. The sheets are shared, eleven figures' in all.
	for (USkeletalMeshComponent* Part : Parts)
	{
		Part->SetTextureForceResidentFlag(true);
	}
}

void USvFigure::TakeOff()
{
	for (USkeletalMeshComponent* Part : Parts)
	{
		Part->DestroyComponent();
	}
	Parts.Reset();
	Plain.Reset();
	Shown = 0;
	Lying = 0.0;
	Veil.Forget();
	Face.Forget();
	PutAway();
	if (Capsule != nullptr)
	{
		Capsule->DestroyComponent();
		Capsule = nullptr;
	}
}

void USvFigure::PutOn(USkeletalMesh* Mesh, int32 Plainness)
{
	USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(GetOwner());
	Part->SetupAttachment(this);
	Part->SetSkeletalMeshAsset(Mesh);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// The net lies on the ground and not on the shoes.
	Part->SetReceivesDecals(false);
	if (Parts.IsEmpty())
	{
		Part->SetAnimInstanceClass(USvFigureAnim::StaticClass());
		// Seen or not: a foot that stands must be known to stand.
		Part->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}
	else
	{
		// One skeleton moves, and the face and the clothes go with it.
		Part->SetLeaderPoseComponent(Parts[0]);
	}
	Part->SetVisibility(Plainness == 0);
	Part->RegisterComponent();
	Parts.Add(Part);
	Plain.Add(Plainness);
}

void USvFigure::SeeFrom(double Metres)
{
	int32 Wanted = Shown;
	while (Wanted < 2 && Metres > PlainFrom[Wanted] + ComesBack && Plain.Contains(Wanted + 1))
	{
		++Wanted;
	}
	while (Wanted > 0 && Metres < PlainFrom[Wanted - 1])
	{
		--Wanted;
	}
	if (Wanted == Shown)
	{
		return;
	}
	Shown = Wanted;
	for (int32 I = 0; I < Parts.Num(); ++I)
	{
		Parts[I]->SetVisibility(Plain[I] == Shown);
	}
}

USvFigureAnim* USvFigure::Anim() const { return Parts.IsEmpty() ? nullptr : Cast<USvFigureAnim>(Parts[0]->GetAnimInstance()); }

void USvFigure::SetPace(double MetresPerSecond)
{
	if (USvFigureAnim* Is = Anim())
	{
		Is->SetPace(MetresPerSecond);
	}
}

/// A gown has a second shape, sunk onto the legs. Without it a stiff one stands open like an
/// umbrella over whoever lies in it. The singer's has a third, for sitting. A figure without such
/// cloth has no such shape, and a face has eight of its own.
void USvFigure::LetTheClothLie(const sv::figure::Acting& Does)
{
	const auto Part = [&Does](TConstArrayView<FSinks> All)
	{
		double Is = 0.0;
		for (const FSinks& One : All)
		{
			Is = One.Act == Does.act ? FMath::SmoothStep(0.0, 1.0, (Does.part - One.From) / (One.To - One.From)) : Is;
		}
		return Is;
	};
	double Lies = Part(Sinks);
	double Sits = Part(Laps);
	if (Does.act == sv::figure::Act::Die)
	{
		// Every one of them falls at its own moment.
		const double High = Joint(TEXT("Hips")).Z - GetComponentLocation().Z;
		Lies = 1.0 - FMath::SmoothStep(SinksTo, SinksFrom, High);
		Sits = sv::duel::on_a_bench(Does.scene) ? (1.0 - FMath::SmoothStep(SitsStill, SitsNoMore, High)) * (1.0 - Lies) : 0.0;
	}
	if (FMath::IsNearlyEqual(Lies, Lying, 0.001) && FMath::IsNearlyEqual(Sits, Sitting, 0.001))
	{
		return;
	}
	Lying = Lies;
	Sitting = Sits;
	for (USkeletalMeshComponent* One : Parts)
	{
		const auto& Shapes = One->GetSkeletalMeshAsset()->GetMorphTargets();
		for (int32 I = 0; I < Shapes.Num() && Shapes.Num() < 3; ++I)
		{
			// The importer drops the shapes' names, and this one was made after it.
			One->SetMorphTarget(Shapes[I]->GetFName(), float(Shapes[I]->GetFName() == TEXT("Sits") ? Sits : Lies));
		}
	}
}

void USvFigure::SetAct(const sv::figure::Acting& Does)
{
	LetTheClothLie(Does);
	Face.Update(GetWorld()->GetTimeSeconds(), Does, Parts);
	const float Wide = Does.act == sv::figure::Act::Die || Does.act == sv::figure::Act::Kill ? Thrown : 1.0f;
	if (!Parts.IsEmpty() && Parts[0]->BoundsScale != Wide)
	{
		for (USkeletalMeshComponent* One : Parts)
		{
			One->SetBoundsScale(Wide);
		}
	}
	if (USvFigureAnim* Is = Anim())
	{
		Is->SetAct(Does);
	}
}

void USvFigure::Bow(bool bIs)
{
	if (USvFigureAnim* Is = Anim())
	{
		Is->SetBowed(bIs);
	}
}

void USvFigure::SetHands(const sv::figure::Hands& Hands)
{
	if (USvFigureAnim* Is = Anim())
	{
		Is->SetHands(Hands);
	}
}

FVector USvFigure::Joint(FName Name) const
{
	if (Parts.IsEmpty())
	{
		return GetComponentLocation();
	}
	// Its pose is worked out beside the game: whoever asks waits for this frame's.
	Parts[0]->HandleExistingParallelEvaluationTask(true, true);
	return Parts[0]->GetBoneLocation(Name);
}

void USvFigure::StandIn()
{
	UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(GetOwner());
	Shape->SetupAttachment(this);
	Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shape->RegisterComponent();
	Shape->SetRelativeLocation(FVector(0.0, 0.0, 90.0));
	Capsule = Shape;
	Shape->SetRelativeScale3D(FVector(0.5, 0.35, 1.8));
}
