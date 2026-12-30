// Of USvFigure: a place on its body, and what it holds in its hand.
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "SvFigure.h"
#include "SvLimbs.h"

namespace
{
	/// How high the neck of somebody of 1.75 m is, for whom the places on a body are written down.
	constexpr double NeckOfEveryman = 146.0;
	constexpr double Fist = 7.0;             // Centimetres from the wrist to the middle of the closed hand.

	/// The fist is at its middle and the point is up.
	const TCHAR* const Rapier = TEXT("/Game/Props/Rapier/StaticMeshes/Rapier.Rapier");
	const TCHAR* const HiltIsOf = TEXT("steel");

	/// Centimetres: of the blade its length, how wide and how thick it is; and of the grip.
	struct FMade { const TCHAR* Who; double Long; double Wide; double Thick; double Grip; const TCHAR* Blade; const TCHAR* Handle; };
	constexpr FMade Made[] = {
		{TEXT("vetraio"), 21.0, 3.8, 1.4, 10.0, TEXT("molten"), TEXT("bronze")},
		{TEXT("pesatore"), 23.0, 2.0, 1.5, 10.0, TEXT("iron"), TEXT("gilt")},
		{TEXT("cantatrice"), 17.0, 1.0, 1.0, 5.0, TEXT("gilt"), TEXT("gilt")},
		{TEXT("lucerna"), 15.0, 2.4, 0.8, 9.0, TEXT("iron"), TEXT("leather")},
		{TEXT("cerusico"), 14.0, 0.7, 0.7, 11.0, TEXT("iron"), TEXT("bronze")},      // What he has in it goes in through that.
		{TEXT("giullare"), 25.0, 3.0, 0.9, 11.0, TEXT("iron"), TEXT("gilt")}};

	/// As the skeleton was built.
	FTransform RestOf(const FReferenceSkeleton& Bones, FName Name)
	{
		FTransform Is = FTransform::Identity;
		for (int32 Bone = Bones.FindBoneIndex(Name); Bone != INDEX_NONE; Bone = Bones.GetParentIndex(Bone))
		{
			Is = Is * Bones.GetRefBonePose()[Bone];
		}
		return Is;
	}
}

FVector USvFigure::On(FName Name, const FVector& Off) const
{
	if (Parts.IsEmpty())
	{
		return GetComponentLocation();
	}
	const FReferenceSkeleton& Bones = Parts[0]->GetSkeletalMeshAsset()->GetRefSkeleton();
	const FVector There = Joint(Name);
	const FQuat Turned = Parts[0]->GetBoneQuaternion(Name) * RestOf(Bones, Name).GetRotation().Inverse();
	return There + Turned.RotateVector(Off * 100.0 * RestOf(Bones, TEXT("Neck")).GetLocation().Z / NeckOfEveryman);
}

void USvFigure::Forge(int32 InHand)
{
	const FMade* Is = &Made[0];
	for (const FMade& One : Made)
	{
		Is = Who == One.Who ? &One : Is;
	}
	const FReferenceSkeleton& Bones = Parts[0]->GetSkeletalMeshAsset()->GetRefSkeleton();
	const FTransform Hand = RestOf(Bones, SvLimbs::Arms[InHand][2]);
	// Out of the fist the way the arm goes.
	const FVector Way = (Hand.GetLocation() - RestOf(Bones, SvLimbs::Arms[InHand][1]).GetLocation()).GetSafeNormal();
	Blade = NewObject<USceneComponent>(GetOwner());
	Blade->SetupAttachment(Parts[0], SvLimbs::Arms[InHand][2]);
	Blade->RegisterComponent();
	Blade->SetRelativeLocationAndRotation(Hand.InverseTransformVector(Way) * Fist, FRotationMatrix::MakeFromZ(Hand.InverseTransformVector(Way)).ToQuat());
	BladeIn = InHand;
	if (bDrawn)
	{
		UStaticMeshComponent* Sword = NewObject<UStaticMeshComponent>(GetOwner());
		Sword->SetupAttachment(Blade);
		Sword->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Rapier));
		Sword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sword->SetReceivesDecals(false);
		Sword->RegisterComponent();
		return;
	}
	const auto Piece = [&](const TCHAR* Shape, const TCHAR* Stuff, const FVector& At, const FVector& Size)
	{
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(GetOwner());
		One->SetupAttachment(Blade);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Shape));
		One->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Mat/%s.%s"), Stuff, Stuff)));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetReceivesDecals(false);
		One->SetRelativeLocation(At);
		One->SetRelativeScale3D(Size / 100.0);
		One->RegisterComponent();
	};
	const TCHAR* const Round = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	Piece(Round, Is->Handle, FVector::ZeroVector, FVector(2.2, 2.2, Is->Grip));
	Piece(Round, Is->Handle, FVector(0.0, 0.0, Is->Grip * 0.5), FVector(Is->Wide * 1.9, 1.8, 1.0));
	Piece(TEXT("/Engine/BasicShapes/Cone.Cone"), Is->Blade, FVector(0.0, 0.0, (Is->Grip + Is->Long) * 0.5), FVector(Is->Wide, Is->Thick, Is->Long));
}

/// The hilt at the hip is a stuff of its own, so that it can be gone from there while it is in the hand.
void USvFigure::Draw(bool bIs)
{
	bDrawn = bIs;
	for (USkeletalMeshComponent* Part : Parts)
	{
		const USkeletalMesh* Mesh = Part->GetSkeletalMeshAsset();
		const FSkeletalMeshRenderData* Drawn = Mesh->GetResourceForRendering();
		const int32 Slot = Mesh->GetMaterials().IndexOfByPredicate([](const FSkeletalMaterial& One)
		{
			return One.MaterialInterface != nullptr && One.MaterialInterface->GetName() == HiltIsOf;
		});
		for (int32 Lod = 0; Slot != INDEX_NONE && Drawn != nullptr && Lod < Drawn->LODRenderData.Num(); ++Lod)
		{
			const auto& Sections = Drawn->LODRenderData[Lod].RenderSections;
			for (int32 I = 0; I < Sections.Num(); ++I)
			{
				if (Sections[I].MaterialIndex == Slot)
				{
					Part->ShowMaterialSection(Slot, I, !bIs, Lod);
				}
			}
		}
	}
}

void USvFigure::PutAway()
{
	if (Blade != nullptr)
	{
		TArray<USceneComponent*> Pieces;
		Blade->GetChildrenComponents(true, Pieces);
		for (USceneComponent* One : Pieces)
		{
			One->DestroyComponent();
		}
		Blade->DestroyComponent();
		Blade = nullptr;
	}
	BladeIn = INDEX_NONE;
	if (bDrawn)
	{
		Draw(false);
	}
}

void USvFigure::Show(int32 InHand, bool bIs, bool bSword)
{
	if (!bIs || Parts.IsEmpty())
	{
		PutAway();
	}
	else if (BladeIn != InHand || bDrawn != bSword)
	{
		PutAway();
		if (bSword)
		{
			Draw(true);
		}
		Forge(InHand);
	}
}
