#include "SvView.h"

#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "SvMatch.h"
#include "SvWords.h"
#include "sv/compass_math.h"
#include "sv/ticks.h"

namespace
{
	using sv::Happened;
	using sv::kYou;

	constexpr double AwardStays = 4.0;      // TUN-UI-SCOREFEED-DURATION
	constexpr double DeedStays = 6.0;
	constexpr double NoticeStays = 3.0;     // TUN-UI-NOTICE-DURATION
	constexpr double RowsStay = 4.0;
	constexpr int32 MostDeeds = 4;
	/// Metres within which a hunter that is chasing one is pointed out.
	constexpr double HunterIsKnown = 20.0;

	FString NameOf(int32 Id) { return Id == kYou ? SvWords::Say(TEXT("ui.you")) : SvWords::Say(FString::Printf(TEXT("ui.rival.%d"), Id - 1)); }
}

void FSvReader::Forget()
{
	Is = FSvView();
	Awards = Events = 0;
	RowsUntil = 0.0;
}

void FSvReader::Tell(const FString& Key, bool bLoud) { Is.Notices.Add({SvWords::Say(Key), bLoud, Is.Now}); }

void FSvReader::Read(const ASvMatch& Match, const APlayerController& Player, double Look, double DeltaSeconds)
{
	const sv::Round& Round = *Match.Round();
	Is.Now += DeltaSeconds;
	Is.Phase = Round.phase();
	Is.SecondsLeft = FMath::CeilToInt32(double(Round.remaining()) / Round.tuning().match.tick_rate);
	Is.Times = Round.phase() == sv::Phase::Final ? Round.tuning().match.finalphase_mult : 1.0;
	ReadYou(Round);
	ReadHunt(Round, Match, Look);
	ReadChase(Round, Look);
	ReadMarks(Round, Match, Player);
	ReadAwards(Round);
	ReadEvents(Round);
	ReadRows(Round);
	if (Is.Phase == sv::Phase::Results && Is.Highlights.IsEmpty())
	{
		ReadSums(Round);
	}
	const double T = Is.Now;
	Is.Awards.RemoveAll([T](const FSvAward& One) { return T - One.At > AwardStays; });
	Is.Deeds.RemoveAll([T](const FSvDeed& One) { return T - One.At > DeedStays; });
	Is.Notices.RemoveAll([T](const FSvSaying& One) { return T - One.At > NoticeStays; });
	const bool bAsked = Player.IsInputKeyDown(EKeys::Tab) || Player.IsInputKeyDown(EKeys::Gamepad_Special_Left);
	Is.bRows = bAsked || T < RowsUntil;
}

void FSvReader::ReadYou(const sv::Round& Round)
{
	const sv::Player& You = Round.player(kYou);
	Is.Heat = You.heat.value / Round.tuning().suspicion.max_value;
	Is.Tier = int32(You.tier);
	Is.bHidden = You.heat.blending;
	Is.bInReach = Round.stun_ready(kYou);
	Is.bKills = Round.kill_ready(kYou);
	Is.bMaySit = Round.seat_for(kYou) >= 0;
	for (int32 I = 0; I < 2; ++I)
	{
		Is.Cooling[I] = Round.cooling(kYou, sv::Trick(I));
		Is.ReadyIn[I] = FMath::CeilToInt32(FMath::Max(You.ready[I] - Round.now(), 0) / Round.tuning().net.server_tick);
	}
	Is.bMasked = You.own_face >= 0;
	Is.bDead = You.body.doing == sv::Doing::Dies;
	Is.BackIn = double(FMath::Max(You.comes_back - Round.now(), 0)) / Round.tuning().net.server_tick;
	if (Is.bDead)
	{
		Is.Killer = NameOf(You.body.victim);
		Is.KillerFace = Round.dealt_face(You.body.victim);
	}
}

void FSvReader::ReadHunt(const sv::Round& Round, const ASvMatch& Match, double Look)
{
	const sv::Player& You = Round.player(kYou);
	const bool bHad = Is.bContract;
	Is.bFilmed = Match.Filming();
	Is.bContract = You.contract != sv::kNobody && !Is.bDead;
	if (!Is.bContract)
	{
		Is.bHunting = Is.bSeen = false;
		return;
	}
	const sv::Tuning& T = Round.tuning();
	const sv::Player& Prey = Round.player(You.contract);
	Is.Face = Round.dealt_face(You.contract);
	Is.Name = NameOf(You.contract);
	Is.bSeen = You.sees_contract;
	const double Metres = sv::compass::distance_to(You.body.at, Prey.body.at);
	const double Shown = -sv::compass::angle_between(Look, sv::compass::shown_bearing(You.body.at, Prey.body.at, You.contract, Round.now(), T));
	// The rule speaks thirty times a second, the eye asks for sixty.
	Is.Bearing = bHad ? Is.Bearing + FMath::FindDeltaAngleRadians(Is.Bearing, Shown) * 0.35 : Shown;
	const double Half = sv::compass::arc_halfwidth_for(Metres, T.compass);
	Is.HalfWidth = bHad ? FMath::Lerp(Is.HalfWidth, Half, 0.2) : Half;
	Is.Beat = sv::compass::period_for(Metres, T.compass);
	const double Up = double(Prey.body.at.y) - You.body.at.y;
	Is.Above = Up > T.compass.vertical_threshold ? 1 : Up < -T.compass.vertical_threshold ? -1 : 0;
	Is.bHunting = Round.pursuit().prey_of(kYou) == You.contract;
	Is.HuntLeft = Is.bHunting ? Round.pursuit().fraction_of(kYou, sv::net_ticks(T.contract.pursuit_duration, T)) : 0.0;
}

void FSvReader::ReadChase(const sv::Round& Round, double Look)
{
	const sv::Player& You = Round.player(kYou);
	const sv::Tuning& T = Round.tuning();
	Is.Hunters = Round.hunter_of(kYou) != sv::kNobody ? 1 : 0;
	const int32 Hunter = Round.pursuit().hunter_of(kYou);
	Is.Run = ESvChase::None;
	if (Hunter != sv::kNobody && !Is.bDead)
	{
		Is.RunLeft = Round.pursuit().fraction_of(Hunter, sv::net_ticks(T.contract.pursuit_duration, T));
		Is.Run = Is.RunLeft >= 1.0 ? ESvChase::Seen : Is.bHidden ? ESvChase::Hidden : ESvChase::Lost;
	}
	const int32 After = Round.hunter_of(kYou);
	Is.bWarned = You.warned_until > Round.now() && After != sv::kNobody;
	if (Is.bWarned)
	{
		Is.WarnedFrom = -sv::compass::angle_between(Look, sv::compass::bearing_to(You.body.at, Round.player(After).body.at));
	}
}

/// A mark over whoever one has picked out oneself, and over a hunter who is in the open.
void FSvReader::ReadMarks(const sv::Round& Round, const ASvMatch& Match, const APlayerController& Player)
{
	const auto On = [&](int32 Id) -> TOptional<FVector2D>
	{
		int32 Wide = 0;
		int32 High = 0;
		FVector2D At;
		Player.GetViewportSize(Wide, High);
		if (Wide <= 0 || High <= 0 || !Player.ProjectWorldLocationToScreen(Match.HeadOf(Id), At))
		{
			return {};
		}
		return FVector2D(At.X / Wide, At.Y / High);
	};
	const sv::Player& You = Round.player(kYou);
	Is.MarkLock.Reset();
	Is.MarkAim.Reset();
	Is.MarkHunter.Reset();
	Is.bLocked = You.locked != sv::kNobody;
	Is.bAims = Match.Aiming() && !Is.bDead;
	if (Is.bLocked)
	{
		Is.MarkLock = On(You.locked);
	}
	const int32 Aimed = Is.bAims ? Match.AimsAt() : sv::kNobody;
	if (Aimed != sv::kNobody && Aimed != You.locked)
	{
		Is.MarkAim = On(Aimed);
	}
	const int32 Hunter = Round.pursuit().hunter_of(kYou);
	if (Is.Run == ESvChase::Seen && sv::compass::distance_to(You.body.at, Round.player(Hunter).body.at) < HunterIsKnown)
	{
		Is.MarkHunter = On(Hunter);
	}
}

void FSvReader::ReadAwards(const sv::Round& Round)
{
	const sv::score::Log& Log = Round.log();
	for (; Awards < Log.size(); ++Awards)
	{
		const sv::ScoreEvent& One = Log[Awards];
		if (One.actor == kYou && One.kind != sv::ScoreKind::Death)
		{
			// A new deed sends the last one's lines away.
			Is.Awards.RemoveAll([&](const FSvAward& Old) { return Old.Group != One.group; });
			Is.Awards.Add({SvWords::Bonus(int32(One.kind)), One.points, One.group, Is.Now});
		}
	}
}

void FSvReader::ReadEvents(const sv::Round& Round)
{
	const std::vector<sv::Event>& Log = Round.events();
	for (; Events < Log.size(); ++Events)
	{
		const sv::Event& One = Log[Events];
		const bool bMe = One.who == kYou;
		switch (One.what)
		{
		case Happened::Begun: Tell(TEXT("ui.notice.begun"), true); break;
		case Happened::FinalPhase: Tell(TEXT("ui.notice.final"), true); break;
		case Happened::NewContract:
			if (bMe) { Tell(TEXT("ui.notice.new_contract")); }
			if (One.whom == kYou) { Tell(TEXT("ui.notice.new_pursuer")); }
			break;
		case Happened::KilledCivilian: if (bMe) { Tell(TEXT("ui.notice.civilian")); } break;
		case Happened::LostSight: if (bMe) { Tell(TEXT("ui.notice.escaped_you")); } break;
		case Happened::Escaped: if (bMe) { Tell(TEXT("ui.notice.escaped")); } break;
		case Happened::TookTheLead: if (bMe) { Tell(TEXT("ui.notice.took_lead")); } break;
		case Happened::Killed:
		case Happened::Stunned:
			if (One.what == Happened::Stunned && One.whom == kYou) { Tell(TEXT("ui.notice.stunned")); }
			Is.Deeds.Add({NameOf(One.who), NameOf(One.whom), One.what == Happened::Stunned, bMe || One.whom == kYou, Is.Now});
			if (Is.Deeds.Num() > MostDeeds) { Is.Deeds.RemoveAt(0); }
			if (One.what == Happened::Killed && (bMe || One.whom == kYou)) { RowsUntil = Is.Now + RowsStay; }
			break;
		default: break;
		}
	}
}

/// What a match comes to, once it is over: whose was the best of each, and what one's own points
/// were paid for.
void FSvReader::ReadSums(const sv::Round& Round)
{
	Is.Sums.Reset();
	Is.Highlights.Reset();
	const sv::score::Breakdown Mine = sv::score::breakdown(Round.log(), kYou);
	for (int32 Kind = 0; Kind < int32(Mine.size()); ++Kind)
	{
		const int32 Times = sv::score::count_of(Round.log(), kYou, sv::ScoreKind(Kind));
		if (Times > 0 && sv::ScoreKind(Kind) != sv::ScoreKind::Death)
		{
			Is.Sums.Add({SvWords::Bonus(Kind), Mine[size_t(Kind)], Times, 0.0});
		}
	}
	Is.Sums.StableSort([](const FSvAward& A, const FSvAward& B) { return A.Points > B.Points; });
	const auto Best = [this](const TCHAR* Key, int32 FSvRow::* Of)
	{
		const FSvRow* Top = nullptr;
		for (const FSvRow& Row : Is.Rows)
		{
			Top = Top == nullptr || Row.*Of > Top->*Of ? &Row : Top;
		}
		if (Top != nullptr && Top->*Of > 0)
		{
			Is.Highlights.Add({SvWords::Say(Key), Top->Name, FString::FromInt(Top->*Of), Top->Face});
		}
	};
	const sv::score::BestKill Kill = sv::score::best_kill(Round.log());
	if (Kill.points > 0)
	{
		Is.Highlights.Add({SvWords::Say(TEXT("ui.best.kill")), NameOf(Kill.actor), FString::FromInt(Kill.points), Round.dealt_face(Kill.actor)});
	}
	Best(TEXT("ui.best.kills"), &FSvRow::Kills);
	Best(TEXT("ui.best.stuns"), &FSvRow::Stuns);
	Best(TEXT("ui.best.escapes"), &FSvRow::Escapes);
	Best(TEXT("ui.best.kinds"), &FSvRow::Kinds);
}

void FSvReader::ReadRows(const sv::Round& Round)
{
	Is.Rows.Reset();
	for (const sv::score::Standing& One : Round.standings())
	{
		FSvRow Row;
		Row.Name = NameOf(One.slot);
		Row.Face = Round.dealt_face(One.slot);
		Row.Place = One.place;
		Row.Points = One.points;
		Row.Kills = sv::score::count_of(Round.log(), One.slot, sv::ScoreKind::Contract);
		Row.Deaths = sv::score::count_of(Round.log(), One.slot, sv::ScoreKind::Death);
		Row.Stuns = sv::score::count_of(Round.log(), One.slot, sv::ScoreKind::Stun);
		Row.Escapes = sv::score::count_of(Round.log(), One.slot, sv::ScoreKind::Escape);
		Row.Kinds = sv::score::kinds_earned(Round.log(), One.slot);
		Row.bYou = One.slot == kYou;
		if (Row.bYou)
		{
			Is.Place = One.place;
			Is.Points = One.points;
		}
		Is.Rows.Add(Row);
	}
}
