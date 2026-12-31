// WHAT THE SCREEN KNOWS, as one plain list. The widgets draw it and ask nobody else, so a server
// can fill it one day and not a line of drawing changes.
#pragma once

#include "CoreMinimal.h"
#include "sv/round.h"

class ASvMatch;

/// Points that have just been earned, one line of one deed.
struct FSvAward
{
	FString Says;
	int32 Points = 0;
	int32 Group = 0;
	double At = 0.0;
};

/// Somebody did something to somebody: the list everybody sees.
struct FSvDeed
{
	FString Who;
	FString Whom;
	bool bStun = false;
	bool bYours = false;
	double At = 0.0;
};

struct FSvSaying
{
	FString Says;
	bool bLoud = false;
	double At = 0.0;
};

struct FSvRow
{
	FString Name;
	int32 Face = 0;
	int32 Place = 1;
	int32 Points = 0;
	int32 Kills = 0;
	int32 Deaths = 0;
	int32 Stuns = 0;
	int32 Escapes = 0;
	int32 Kinds = 0;
	bool bYou = false;
};

/// The best of something in a whole match, and whose it was.
struct FSvHighlight
{
	FString Says;
	FString Who;
	FString Much;
	int32 Face = 0;
};

/// How a chase stands, for whoever runs from it.
enum class ESvChase { None, Seen, Lost, Hidden };

struct FSvView
{
	/// Seconds since the match was put up. Everything that fades is counted by it.
	double Now = 0.0;
	sv::Phase Phase = sv::Phase::Lobby;
	int32 SecondsLeft = 0;
	double Times = 1.0;

	int32 Place = 1;
	int32 Points = 0;
	int32 Hunters = 0;
	ESvChase Run = ESvChase::None;
	double RunLeft = 0.0;

	bool bContract = false;
	int32 Face = 0;
	FString Name;
	bool bHunting = false;
	double HuntLeft = 0.0;

	double Heat = 0.0;
	int32 Tier = 0;
	bool bHidden = false;

	/// Of the view, clockwise, in radians.
	double Bearing = 0.0;
	double HalfWidth = 0.0;
	double Beat = 1.0;
	int32 Above = 0;
	bool bSeen = false;
	/// A blow would arrive, from a roof too; and whether it would without leaping, as a stun has to.
	bool bKills = false;
	bool bInReach = false;
	/// Before a seat nobody has.
	bool bMaySit = false;
	/// Of the two tricks: 0 is ready, 1 just used, and the seconds left.
	double Cooling[2] = {};
	int32 ReadyIn[2] = {};
	bool bMasked = false;
	bool bWarned = false;
	double WarnedFrom = 0.0;

	bool bDead = false;
	/// One looks at a kill of one's own: no ring lies round anybody's legs.
	bool bFilmed = false;
	FString Killer;
	int32 KillerFace = 0;
	double BackIn = 0.0;

	/// Shares of the window.
	/// Over whoever one has locked onto, and over whom one would if one let go now. It is one's own
	/// choice that is shown, and never who that is.
	TOptional<FVector2D> MarkLock;
	TOptional<FVector2D> MarkAim;
	bool bLocked = false;
	bool bAims = false;
	TOptional<FVector2D> MarkHunter;

	TArray<FSvAward> Awards;
	TArray<FSvDeed> Deeds;
	TArray<FSvSaying> Notices;
	TArray<FSvRow> Rows;
	bool bRows = false;
	/// Once it is over. `Group` counts how often.
	TArray<FSvAward> Sums;
	TArray<FSvHighlight> Highlights;
};

/// Fills the view from a round on this machine, and keeps what is only shown for a while.
class FSvReader
{
public:
	void Forget();
	void Read(const ASvMatch& Match, const class APlayerController& Player, double Look, double DeltaSeconds);
	const FSvView& View() const { return Is; }

private:
	void ReadYou(const sv::Round& Round);
	void ReadHunt(const sv::Round& Round, const ASvMatch& Match, double Look);
	void ReadChase(const sv::Round& Round, double Look);
	void ReadMarks(const sv::Round& Round, const ASvMatch& Match, const APlayerController& Player);
	void ReadAwards(const sv::Round& Round);
	void ReadEvents(const sv::Round& Round);
	void ReadSums(const sv::Round& Round);
	void ReadRows(const sv::Round& Round);
	void Tell(const FString& Key, bool bLoud = false);

	FSvView Is;
	size_t Awards = 0;
	size_t Events = 0;
	double RowsUntil = 0.0;
};
