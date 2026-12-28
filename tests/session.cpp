#include "game.h"
#include "session.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expr); \
    std::abort(); } } while (false)

struct Match {
    std::unique_ptr<game, decltype(&game_destroy)> storage{game_create(), game_destroy};
    game* board = storage.get();
    GameSession& session = game_session(board);
    const TurnMachine& turn = session.turn();
    player* a = game_get_player1(board);
    player* b = game_get_player2(board);

    void roll_to_eight() {
        dice_seed(42);
        player_set_x(game_get_nowplayer(board), (8 - dice_random(6)) * 60);
        dice_seed(42);
        CHECK(session.submit(game_get_nowplayer(board), Action::Roll).accepted);
        CHECK(turn.phase() == TurnPhase::ResolveTile);
        CHECK(!session.submit(game_get_nowplayer(board), Action::Roll).accepted);
        CHECK(session.advance().accepted);
    }
};

static void lifecycle_and_decisions() {
    Match m;
    CHECK(m.session.phase() == GamePhase::Ready);
    CHECK(!m.session.pause() && !m.session.resume() && !m.session.advance().accepted);
    CHECK(!m.session.submit(m.a, Action::Roll).accepted);
    CHECK(m.session.start() && !m.session.start());
    CHECK(m.session.advance().accepted && m.turn.phase() == TurnPhase::AwaitRoll);
    CHECK(!m.session.submit(m.b, Action::Roll).accepted);
    CHECK(!m.session.submit(m.a, Action::Accept).accepted);
    CHECK(!m.session.advance().accepted && player_get_x(m.a) == 0);
    m.roll_to_eight();
    CHECK(m.turn.phase() == TurnPhase::AwaitDecision && m.turn.decision() == Decision::BuyHouse);
    CHECK(!m.session.advance().accepted);
    CHECK(!m.session.submit(m.a, Action::Roll).accepted);
    CHECK(m.session.pause() && !m.session.pause());
    CHECK(!m.session.submit(m.a, Action::Accept).accepted && !m.session.advance().accepted);
    CHECK(!m.session.start() && m.session.resume() && !m.session.resume());
    CHECK(m.turn.decision() == Decision::BuyHouse && player_get_cash(m.a) == 10000);
    CHECK(!m.session.submit(m.b, Action::Accept).accepted);
    CHECK(m.session.submit(m.a, Action::Accept).accepted);
    CHECK(!m.session.submit(m.a, Action::Accept).accepted);
    CHECK(m.turn.phase() == TurnPhase::End && m.turn.decision() == Decision::None);
    CHECK(player_get_cash(m.a) == 9500 && player_get_count(m.a) == 1);
    CHECK(m.session.advance().accepted && m.turn.number() == 2);
    CHECK(game_get_nowplayer(m.board) == m.b);
}

static void skip_and_decline() {
    Match m;
    player_set_prison(m.a, 1);
    player_set_hospital(m.b, 1);
    game_put_shop(m.board, UpgradeCard);
    CHECK(m.session.start());
    StepResult first = m.session.advance();
    CHECK(first.notice == Notice::PrisonDay && first.value == 1 && player_get_card(m.a));
    CHECK(m.session.advance().accepted);
    StepResult second = m.session.advance();
    CHECK(second.notice == Notice::HospitalDay && second.value == 1);
    CHECK(m.session.advance().accepted && m.session.advance().accepted);
    CHECK(m.turn.number() == 3 && m.turn.decision() == Decision::UseCard);
    CHECK(m.session.submit(m.a, Action::Decline).accepted && player_get_card(m.a));
    CHECK(m.turn.phase() == TurnPhase::AwaitRoll);
    m.roll_to_eight();
    CHECK(m.session.submit(m.a, Action::Decline).accepted);
    CHECK(player_get_cash(m.a) == 10000 && player_get_count(m.a) == 0);
}

static void bankruptcy() {
    Match m;
    player_set_x(m.a, 8 * 60);
    game_buy_house(m.board);
    game_put_shop(m.board, AverageCard);
    game_turn_round(m.board);
    player_set_cash(m.b, 299);
    CHECK(m.session.start() && m.session.advance().accepted);
    m.roll_to_eight();
    CHECK(m.turn.phase() == TurnPhase::Finished && m.session.phase() == GamePhase::Finished);
    CHECK(!m.session.resume() && !m.session.start() && !m.session.pause());
    CHECK(!m.session.advance().accepted && !m.session.submit(m.b, Action::Roll).accepted);
    CHECK(game_get_nowplayer(m.board) == m.b && player_get_cash(m.b) == -1);
    CHECK(player_get_card(m.a) && m.turn.number() == 1);
}

// Use only the session API to drive play. A cap catches a stalled transition.
static void play_to_end(unsigned seed) {
    Match m;
    dice_seed(seed);
    CHECK(m.session.start());
    for (int step = 0; step < 50000; ++step) {
        player* actor = game_get_nowplayer(m.board);
        switch (m.turn.phase()) {
        case TurnPhase::AwaitRoll:
            CHECK(m.session.submit(actor, Action::Roll).accepted);
            break;
        case TurnPhase::AwaitDecision:
            CHECK(m.turn.decision() != Decision::None);
            CHECK(m.session.submit(actor, Action::Accept).accepted);
            break;
        case TurnPhase::Finished:
            CHECK(game_is_over(m.board) && m.session.phase() == GamePhase::Finished);
            return;
        default:
            CHECK(m.session.advance().accepted);
        }
    }
    CHECK(false);
}

int main() {
    lifecycle_and_decisions();
    skip_and_decline();
    bankruptcy();
    for (unsigned seed = 0; seed < 100; ++seed) play_to_end(seed);
    std::puts("Passed session transitions and 100 complete games without a window.");
}
