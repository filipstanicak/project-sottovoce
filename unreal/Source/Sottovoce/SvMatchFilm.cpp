// Of ASvMatch: the kills, for everybody in the street and for the two they are between.
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "SvDuel.h"
#include "SvFigure.h"
#include "SvMatch.h"
#include "SvPawn.h"
#include "SvSpace.h"
#include "sv/duel.h"
#include "sv/figure.h"

const USvFigure* ASvMatch::FigureOf(int32 Id) const
{
	if (Id == sv::kYou)
	{
		const ASvPawn* Pawn = GetWorld()->GetFirstPlayerController()->GetPawn<ASvPawn>();
		return Pawn != nullptr ? &Pawn->Body() : nullptr;
	}
	const FSeen* Is = Seen.Find(Id);
	return Is != nullptr ? Is->Figure.Get() : nullptr;
}

void ASvMatch::DrawKills(double Part, double DeltaSeconds)
{
	ASvPawn* Pawn = GetWorld()->GetFirstPlayerController()->GetPawn<ASvPawn>();
	if (Pawn == nullptr)
	{
		return;
	}
	for (const sv::Player& One : Now->players())
	{
		USvFigure* Figure = One.body.id == sv::kYou ? &Pawn->Body() : Seen.FindChecked(One.body.id).Figure.Get();
		const sv::figure::Acting Does = sv::figure::acting(One.body, Now->age() - 1 + Part, Rules);
		if (One.body.id == sv::kYou && !Now->plays_itself)
		{
			Pawn->Seem(Does);
		}
		if (One.body.id != sv::kYou || Does.act == sv::figure::Act::Kill || Figure->Armed())
		{
			SvDuel::Play(*Figure, FigureOf(One.body.victim), Does, Rules.combat.kill_scene_duration);
		}
	}
	Film(*Pawn, Part, DeltaSeconds);
}

void ASvMatch::Film(ASvPawn& Pawn, double Part, double DeltaSeconds)
{
	const sv::Figure& You = Now->player(sv::kYou).body;
	const bool bDies = You.doing == sv::Doing::Dies;
	const USvFigure* Other = bDies || You.doing == sv::Doing::Kills ? FigureOf(You.victim) : nullptr;
	if (Other == nullptr)
	{
		if (Films.Runs())
		{
			Films.End();
			Pawn.Watch({});
			for (USvFigure* One : Figures)
			{
				One->SetHiddenInGame(false, true);
			}
		}
		return;
	}
	TArray<FVector> Others;
	for (const sv::Figure* One : Everybody())
	{
		if (One->id != You.victim)
		{
			Others.Add(Seen.FindChecked(One->id).Figure->GetComponentLocation());
		}
	}
	const double Seconds = (Now->age() - 1 + Part - You.since) / Rules.net.server_tick;
	const sv::Figure& Strikes = bDies ? Now->player(You.victim).body : You;
	const FVector Ahead = SvSpace::FigureTurn(Strikes.turns_to).RotateVector(FVector::YAxisVector);
	Pawn.Watch(Films.Update(*GetWorld(), bDies ? *Other : Pawn.Body(), bDies ? Pawn.Body() : *Other, Ahead, Seconds, Others, DeltaSeconds, sv::duel::kind_of(You.scene) == sv::duel::Kind::Above));
	for (const auto& [Id, One] : Seen)
	{
		const FVector Feet = One.Figure->GetComponentLocation();
		// Whoever did it goes away and may cross the picture, but not fill it.
		const bool bHides = Id != You.victim ? Films.InTheWay(Feet) : FSvFilm::Over(Seconds) && Films.AtTheLens(Feet);
		One.Figure->SetHiddenInGame(bHides, true);
	}
}
