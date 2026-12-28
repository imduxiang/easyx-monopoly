#ifndef MONOPOLY_TURN_H
#define MONOPOLY_TURN_H

struct game;
struct player;

enum class TurnPhase {
    AwaitRoll, ResolveLanding, BuyHouse, UpgradeHouse, BuyCard,
    BuyLottery, EndTurn, UseCard, GameOver, SkipTurn
};

enum class TurnAction { Roll, Accept, Decline };
enum class TurnNotice {
    None, News, Hospital, Prison, Park, Bank, SkipHospital, SkipPrison
};

// Value snapshot. A revision identifies one step, including automatic steps.
struct TurnState {
    TurnPhase phase;
    unsigned long long revision;
    TurnNotice notice;
    int variant;  // Event variant or remaining days before a skipped turn.
};

TurnState turn_state(const game *g);

// Only the current player may answer the current prompt. Rejected inputs do
// not move the game forward or consume randomness.
bool turn_submit(game *g, const player *actor, unsigned long long revision, TurnAction action);

// For the game loop only. Never makes a choice on behalf of a player.
bool turn_advance(game *g, unsigned long long revision);

#endif
