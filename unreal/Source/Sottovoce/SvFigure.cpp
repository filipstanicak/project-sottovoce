#include "SvFigure.h"

#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "SvFigureAnim.h"

void USvFigure::Wear(const FString& Who)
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
		if (Asset.IsInstanceOf<USkeletalMesh>())
		{
			// The plainer ones are for a distance.
			if (!Name.EndsWith(TEXT("_L1")) && !Name.EndsWith(TEXT("_L2")))
			{
				Meshes.Add(Cast<USkeletalMesh>(Asset.GetAsset()));
			}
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
	for (USkeletalMesh* Mesh : Meshes)
	{
		USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(GetOwner());
		Part->SetupAttachment(this);
		Part->SetSkeletalMeshAsset(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Parts.IsEmpty())
		{
			Part->SetAnimInstanceClass(USvFigureAnim::StaticClass());
		}
		else
		{
			// One skeleton moves, and the face and the clothes go with it.
			Part->SetLeaderPoseComponent(Parts[0]);
		}
		// Seen or not: a foot that stands must be known to stand.
		Part->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Part->RegisterComponent();
		Parts.Add(Part);
		if (Parts.Num() == 1)
		{
			Anim()->Wear(Clips);
		}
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

void USvFigure::SetAct(sv::figure::Act Act, double Part)
{
	if (USvFigureAnim* Is = Anim())
	{
		Is->SetAct(Act, Part);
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
	return Parts.IsEmpty() ? GetComponentLocation() : Parts[0]->GetBoneLocation(Name);
}

void USvFigure::StandIn()
{
	UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(GetOwner());
	Shape->SetupAttachment(this);
	Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shape->RegisterComponent();
	Shape->SetRelativeLocation(FVector(0.0, 0.0, 90.0));
	Shape->SetRelativeScale3D(FVector(0.5, 0.35, 1.8));
}
