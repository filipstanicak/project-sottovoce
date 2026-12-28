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
	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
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
			Idle = Name.EndsWith(TEXT("Idle")) ? Cast<UAnimSequence>(Asset.GetAsset()) : Idle;
			Walk = Name.EndsWith(TEXT("Walk")) ? Cast<UAnimSequence>(Asset.GetAsset()) : Walk;
		}
	}
	if (Meshes.IsEmpty() || Idle == nullptr || Walk == nullptr)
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
		Part->SetAnimInstanceClass(USvFigureAnim::StaticClass());
		Part->RegisterComponent();
		if (USvFigureAnim* Anim = Cast<USvFigureAnim>(Part->GetAnimInstance()))
		{
			Anim->Wear(Idle, Walk);
		}
		Parts.Add(Part);
	}
}

void USvFigure::SetPace(double MetresPerSecond)
{
	for (USkeletalMeshComponent* Part : Parts)
	{
		if (USvFigureAnim* Anim = Cast<USvFigureAnim>(Part->GetAnimInstance()))
		{
			Anim->SetPace(MetresPerSecond);
		}
	}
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
