#ifndef MONOPOLY_SESSION_H
#define MONOPOLY_SESSION_H

struct game;
struct player;

enum class GamePhase { Ready, Playing, Paused, Finished };
enum class TurnPhase { Start, AwaitRoll, ResolveTile, AwaitDecision, End, Finished };
enum class Decision { None, UseCard, BuyHouse, UpgradeHouse, BuyCard, BuyLottery };
enum class Action { Roll, Accept, Decline };
enum class Notice { None, PrisonDay, HospitalDay, News, Hospital, Park, Bank, Prison };

// One step may produce an informational event. Questions persist in decision().
struct StepResult {
    bool accepted;
    Notice notice;
    int value;
    StepResult(bool ok, Notice event = Notice::None, int detail = 0)
        : accepted(ok), notice(event), value(detail) {}
};

class TurnMachine {
public:
    TurnPhase phase() const { return phase_; }
    Decision decision() const { return pending_; }
    unsigned number() const { return number_; }

private:
    friend class GameSession;
    TurnPhase phase_ = TurnPhase::Start;
    Decision pending_ = Decision::None;
    unsigned number_ = 1;

    StepResult advance(game& board);
    StepResult submit(game& board, Action action);
    StepResult resolve(game& board);
    StepResult ask(Decision question);
    void settle(game& board);
};

// Each game owns exactly one session. Only the outer machine can drive the turn.
class GameSession {
public:
    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;
    GamePhase phase() const { return phase_; }
    const TurnMachine& turn() const { return turn_; }
    bool start();
    bool pause();
    bool resume();

    // Automatic steps and player actions are deliberately separate.
    StepResult advance();
    StepResult submit(const player* actor, Action action);

private:
    friend struct game;
    explicit GameSession(game& board) : board_(board) {}
    StepResult finishStep(StepResult result);
    game& board_;
    GamePhase phase_ = GamePhase::Ready;
    TurnMachine turn_;
};

GameSession& game_session(game* board);

#endif
