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
    TurnState state() const { return turn_state(board); }
    bool advance() { return turn_advance(board, state().revision); }
    bool submit(player* actor, TurnAction action) {
        return turn_submit(board, actor, state().revision, action);
    }
    player* a = game_get_player1(board);
    player* b = game_get_player2(board);

    void roll_to_eight() {
        dice_seed(42);
        player_set_x(game_get_nowplayer(board), (8 - dice_random(6)) * 60);
        dice_seed(42);
        CHECK(submit(game_get_nowplayer(board), TurnAction::Roll));
        CHECK(state().phase == TurnPhase::ResolveLanding);
        CHECK(!submit(game_get_nowplayer(board), TurnAction::Roll));
        CHECK(advance());
    }
};

static void lifecycle_and_decisions() {
    Match m;
    CHECK(m.session.phase() == GamePhase::Ready);
    CHECK(!m.session.pause() && !m.session.resume() && !m.advance());
    CHECK(!m.submit(m.a, TurnAction::Accept));
    CHECK(!m.submit(m.b, TurnAction::Roll));
    CHECK(m.session.start() && !m.session.start());
    CHECK(m.state().phase == TurnPhase::AwaitRoll);
    CHECK(!m.submit(m.b, TurnAction::Roll));
    CHECK(!m.submit(m.a, TurnAction::Accept));
    CHECK(!m.advance() && player_get_x(m.a) == 0);
    m.roll_to_eight();
    CHECK(m.state().phase == TurnPhase::BuyHouse);
    CHECK(!m.advance());
    CHECK(!m.submit(m.a, TurnAction::Roll));
    const auto oldPrompt = m.state().revision;
    CHECK(m.session.pause() && !m.session.pause());
    CHECK(!m.submit(m.a, TurnAction::Accept) && !m.advance());
    CHECK(!m.session.start() && m.session.resume() && !m.session.resume());
    CHECK(m.state().phase == TurnPhase::BuyHouse && player_get_cash(m.a) == 10000);
    CHECK(!turn_submit(m.board, m.a, oldPrompt, TurnAction::Accept));
    CHECK(!m.submit(m.b, TurnAction::Accept));
    CHECK(m.submit(m.a, TurnAction::Accept));
    CHECK(!m.submit(m.a, TurnAction::Accept));
    CHECK(m.state().phase == TurnPhase::EndTurn);
    CHECK(player_get_cash(m.a) == 9500 && player_get_count(m.a) == 1);
    CHECK(m.advance() && m.session.turn_number() == 2);
    CHECK(game_get_nowplayer(m.board) == m.b);
}

static void skip_and_decline() {
    Match m;
    player_set_prison(m.a, 1);
    player_set_hospital(m.b, 1);
    game_put_shop(m.board, UpgradeCard);
    CHECK(m.session.start());
    CHECK(m.advance());
    TurnState first = m.state();
    CHECK(first.notice == TurnNotice::SkipPrison && first.variant == 1 && player_get_card(m.a));
    CHECK(m.advance());
    CHECK(m.advance());
    TurnState second = m.state();
    CHECK(second.notice == TurnNotice::SkipHospital && second.variant == 1);
    CHECK(m.advance());
    CHECK(m.session.turn_number() == 3 && m.state().phase == TurnPhase::UseCard);
    CHECK(m.submit(m.a, TurnAction::Decline) && player_get_card(m.a));
    CHECK(m.state().phase == TurnPhase::AwaitRoll);
    m.roll_to_eight();
    CHECK(m.submit(m.a, TurnAction::Decline));
    CHECK(player_get_cash(m.a) == 10000 && player_get_count(m.a) == 0);
}

static void bankruptcy() {
    Match m;
    player_set_x(m.a, 8 * 60);
    game_buy_house(m.board);
    game_put_shop(m.board, AverageCard);
    game_turn_round(m.board);
    player_set_cash(m.b, 299);
    CHECK(m.session.start());
    m.roll_to_eight();
    CHECK(m.state().phase == TurnPhase::GameOver && m.session.phase() == GamePhase::Finished);
    CHECK(!m.session.resume() && !m.session.start() && !m.session.pause());
    CHECK(!m.advance() && !m.submit(m.b, TurnAction::Roll));
    CHECK(game_get_nowplayer(m.board) == m.b && player_get_cash(m.b) == -1);
    CHECK(player_get_card(m.a) && m.session.turn_number() == 1);
}

// Use only the session API to drive play. A cap catches a stalled transition.
static void play_to_end(unsigned seed) {
    Match m;
    dice_seed(seed);
    CHECK(m.session.start());
    for (int step = 0; step < 50000; ++step) {
        player* actor = game_get_nowplayer(m.board);
        switch (m.state().phase) {
        case TurnPhase::AwaitRoll:
            CHECK(m.submit(actor, TurnAction::Roll));
            break;
        case TurnPhase::BuyHouse:
        case TurnPhase::UpgradeHouse:
        case TurnPhase::BuyCard:
        case TurnPhase::BuyLottery:
        case TurnPhase::UseCard:
            CHECK(m.submit(actor, TurnAction::Accept));
            break;
        case TurnPhase::GameOver:
            CHECK(game_is_over(m.board) && m.session.phase() == GamePhase::Finished);
            return;
        default:
            CHECK(m.advance());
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
