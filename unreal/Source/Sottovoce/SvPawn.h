#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SvInput.h"
#include "sv/gait.h"
#include "SvPawn.generated.h"

class UCameraComponent;
class UMaterialParameterCollection;
class USvFigure;

/// The local player's body and camera. The core decides speed and state at a FIXED 60 Hz step,
/// SvBody moves the result through the district, and what is drawn lies between the last two
/// steps, so the picture is smooth at any frame rate and the rules never see that rate.
UCLASS()
class ASvPawn : public APawn
{
	GENERATED_BODY()

public:
	ASvPawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void StandAt(sv::Vec3 Feet);
	void Step(const sv::Command& Command);
	const sv::Pawn& State() const { return Now; }
	const sv::Command& LastCommand() const { return Last; }
	const USvFigure& Body() const { return *Figure; }
	double StepSeconds() const;

	/// Walls as the reference build climbs them, by their bare face. Only to be compared with it.
	bool bBareWalls = false;

	/// While set, the hands are ignored and this is asked instead. For measuring.
	TFunction<sv::Command()> Script;

private:
	void Draw(double Between, double DeltaSeconds);
	void PlaceCamera(sv::Vec3 Feet, double DeltaSeconds);
	void HoldTheMouse();

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<USvFigure> Figure;
	/// What the content repository's cloth reads: tools/unreal/see_through.py.
	UPROPERTY()
	TObjectPtr<UMaterialParameterCollection> SeeThrough;

	sv::Tuning Tuning;
	sv::Pawn Now;
	sv::Pawn Before;
	sv::Command Last;
	FSvInput Hands;
	double Owed = 0.0;
	/// Where the figure is drawn facing, a little behind where the rule has it.
	double Facing = 0.0;
	double Arm = 0.0;
	double Fov = 0.0;
	bool bMouseHeld = false;
};
