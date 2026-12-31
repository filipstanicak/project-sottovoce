// The clips a figure has, and what they are called. Included by SvFigureAnim.cpp alone.
#pragma once

#include "SvFigureAnim.h"
#include "sv/duel.h"

namespace
{
	enum EClip { Idle, Walk, Stroll, Run, Sprint, Climb, TopOut, Vault, Air, Land, Hang, LeapUp, LeapLeft, LeapRight, WallRun, Plunge,
		Kill, Stun, Die, Fall, Rise, Talk, Cough, SitDown, Sits, StandUp, Roll, BrakeL, BrakeR,
		/// The kills: what the striker does, and from `Slain` on what is done to somebody, as sv/duel.h counts them.
		Slay, SlayDown = Slay + sv::duel::kKinds, SlayAbove, SlayBench, SlayBehind, Slain };
	const TCHAR* const Names[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Stroll"), TEXT("Run"), TEXT("Sprint"), TEXT("Climb"),
		TEXT("TopOut"), TEXT("Vault"), TEXT("Air"), TEXT("Land"), TEXT("Hang"), TEXT("LeapUp"), TEXT("LeapLeft"), TEXT("LeapRight"),
		TEXT("WallRun"), TEXT("Plunge"), TEXT("Kill"), TEXT("Stun"), TEXT("Die"), TEXT("Fall"), TEXT("Rise"), TEXT("Talk"), TEXT("Cough"),
		TEXT("SitDown"), TEXT("Sits"), TEXT("StandUp"), TEXT("Roll"),
		TEXT("BrakeL"), TEXT("BrakeR"),
		TEXT("SlayFront"), TEXT("SlayBack"), TEXT("SlayRunFront"), TEXT("SlayRunBack"), TEXT("SlayDown"), TEXT("SlayAbove"), TEXT("SlayBench"), TEXT("SlayBehind"),
		TEXT("SlainVetraioFront"), TEXT("SlainVetraioBack"), TEXT("SlainVetraioRunFront"), TEXT("SlainVetraioRunBack"),
		TEXT("SlainLucernaFront"), TEXT("SlainLucernaBack"), TEXT("SlainLucernaRunFront"), TEXT("SlainLucernaRunBack"),
		TEXT("SlainPesatoreFront"), TEXT("SlainPesatoreBack"), TEXT("SlainPesatoreRunFront"), TEXT("SlainPesatoreRunBack"),
		TEXT("SlainCantatriceFront"), TEXT("SlainCantatriceBack"), TEXT("SlainCantatriceRunFront"), TEXT("SlainCantatriceRunBack"),
		TEXT("SlainCerusicoFront"), TEXT("SlainCerusicoBack"), TEXT("SlainCerusicoRunFront"), TEXT("SlainCerusicoRunBack"),
		TEXT("SlainGiullareFront"), TEXT("SlainGiullareBack"), TEXT("SlainGiullareRunFront"), TEXT("SlainGiullareRunBack"),
		TEXT("SlainAnyDown"),
		TEXT("SlainVetraioAbove"), TEXT("SlainLucernaAbove"), TEXT("SlainPesatoreAbove"), TEXT("SlainCantatriceAbove"), TEXT("SlainCerusicoAbove"), TEXT("SlainGiullareAbove"),
		TEXT("SlainVetraioBench"), TEXT("SlainLucernaBench"), TEXT("SlainPesatoreBench"), TEXT("SlainCantatriceBench"), TEXT("SlainCerusicoBench"), TEXT("SlainGiullareBench"),
		TEXT("SlainAnyBehind")};
	static_assert(UE_ARRAY_COUNT(Names) == USvFigureAnim::ClipCount);
	static_assert(Slain + sv::duel::kScenes == USvFigureAnim::ClipCount);
}
