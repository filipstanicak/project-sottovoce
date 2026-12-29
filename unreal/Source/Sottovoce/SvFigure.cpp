#include "SvFigure.h"

#include "Animation/AnimSequence.h"
#include "Animation/MorphTarget.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "SvFigureAnim.h"

namespace
{
	/// Metres from which the plainer meshes do, and how far one has to come back for the better one.
	constexpr double PlainFrom[] = {14.0, 34.0};
	constexpr double ComesBack = 1.5;
	/// The part of a movement in which the cloth sinks, or in getting up is lifted again.
	struct FSinks { sv::figure::Act Act; double From; double To; };
	constexpr FSinks Sinks[] = {{sv::figure::Act::Die, 0.30, 0.55}, {sv::figure::Act::Fall, 0.05, 0.40}, {sv::figure::Act::Rise, 0.60, 0.25}};

	int32 PlainnessOf(const FString& Mesh) { return Mesh.EndsWith(TEXT("_L1")) ? 1 : Mesh.EndsWith(TEXT("_L2")) ? 2 : 0; }
}

void USvFigure::Wear(const FString& Who, bool bOfTheStreet)
{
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
	bGrey = false;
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
/// umbrella over whoever lies in it. A figure without such cloth has no such shape.
/// The importer drops the shapes' names. A face has eight of them and cloth has this one.
void USvFigure::LetTheClothLie(sv::figure::Act Act, double Part)
{
	double Lies = 0.0;
	for (const FSinks& One : Sinks)
	{
		if (One.Act == Act)
		{
			Lies = FMath::SmoothStep(0.0, 1.0, (Part - One.From) / (One.To - One.From));
		}
	}
	if (FMath::IsNearlyEqual(Lies, Lying, 0.001))
	{
		return;
	}
	Lying = Lies;
	for (USkeletalMeshComponent* One : Parts)
	{
		if (const auto& Shapes = One->GetSkeletalMeshAsset()->GetMorphTargets(); Shapes.Num() == 1)
		{
			One->SetMorphTarget(Shapes[0]->GetFName(), float(Lies));
		}
	}
}

void USvFigure::SetAct(sv::figure::Act Act, double Part)
{
	LetTheClothLie(Act, Part);
	if (USvFigureAnim* Is = Anim())
	{
		Is->SetAct(Act, Part);
	}
}

void USvFigure::Grey(bool bIs)
{
	if (bIs == bGrey)
	{
		return;
	}
	bGrey = bIs;
	UMaterialInterface* Veil = bIs ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fx/M_Grey.M_Grey")) : nullptr;
	for (USkeletalMeshComponent* Part : Parts)
	{
		Part->SetOverlayMaterial(Veil);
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
