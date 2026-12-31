#pragma once

#include <optional>

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SvInput.h"
#include "SvFilm.h"
#include "SvHeft.h"
#include "SvTrail.h"
#include "sv/crowd.h"
#include "sv/figure.h"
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
	USvFigure& Body() { return *Figure; }
	/// Whether it is hidden among people: it bows, and the colour leaves it.
	void Hide(bool bIs, double DeltaSeconds);
	/// Where it is drawn standing.
	FVector Feet() const { return GetActorLocation(); }
	double StepSeconds() const;

	/// Somebody's blow, or one's own: until it is over the hands do nothing, and the body is
	/// carried `Seconds` long to where the blow is struck from.
	struct FHeld
	{
		bool bHeld = false;
		sv::figure::Acting Looks;
		sv::Vec3 To;
		double Seconds = 0.0;
		/// Through the air: no ground, no wall and no weight, only the way it is told.
		bool bFlies = false;
	};
	void Hold(const FHeld& How);
	/// The same between two ticks, once a frame: told thirty times a second, one's own blow would stutter.
	void Seem(const sv::figure::Acting& Does) { Held.Looks = Does; }
	/// Looked at from there, until it is called with nothing.
	void Watch(const std::optional<FSvShot>& From) { Shot = From; }
	/// The place a company has for it, from the round. It is walked there while no hand is on the stick.
	/// `bInsists` when it was asked for: then the stick that was held already does not stop it.
	void Lead(const std::optional<sv::Slot>& Place, bool bInsists) { Led = Place; LedFor = 0.0; bLedOn = bInsists; }
	/// Whether a hand is on the stick, also while the body does not listen to it.
	bool HandsOn() const { return bHandsOn; }
	/// Where the player looks, as of this frame and not of the last step.
	double LooksAt() const { return Looks; }
	void Wear(const FString& Who);
	/// Carried by the round and not by hands: where it was, where it is, and how far in between.
	void Carry(sv::Vec3 From, const sv::Figure& Body, double Part);
	/// With a menu open nobody plays: the body stands, and the camera goes round to its face.
	void Show(bool bInMenu, bool bFromTheFront);

	/// Walls as the reference build climbs them, by their bare face. Only to be compared with it.
	bool bBareWalls = false;

	/// While set, the hands are ignored and this is asked instead. For measuring.
	TFunction<sv::Command()> Script;

private:
	void Draw(double Between, double DeltaSeconds);
	void PlaceCamera(sv::Vec3 Feet, double DeltaSeconds);
	void HoldTheMouse();
	void ShowFace(sv::Vec3 Feet, double DeltaSeconds);
	void Lens(double Degrees);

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
	std::optional<sv::Slot> Led;
	double LedFor = 0.0;
	bool bLedOn = false;
	bool bHandsOn = false;
	double Looks = 0.0;
	double LooksUp = 0.0;
	/// Where the figure is drawn, a little behind where the rule has it.
	FSvHeft Heft;
	/// What the camera has yet to make up after the body has set off or stopped.
	FSvTrail Trail;
	/// Where the figure is drawn facing, a little behind where the rule has it.
	double Facing = 0.0;
	double FacingSpeed = 0.0;
	double Arm = 0.0;
	double Fov = 0.0;
	bool bMouseHeld = false;
	bool bMenu = false;
	bool bFace = false;
	bool bCarried = false;
	double CarriedPart = 1.0;
	double Shown = 0.0;
	FString Worn;
	FHeld Held;
	std::optional<FSvShot> Shot;
};
