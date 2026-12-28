#include "game.h"
#include "turn.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #condition); \
    std::abort(); } } while (false)

// No controller, window or mocked UI is linked into this executable.
struct Match {
    game *g = game_create();
    Match() { CHECK(g); }
    ~Match() { game_destroy(g); }
    Match(const Match &) = delete;
    Match &operator=(const Match &) = delete;

    TurnState state() const { return turn_state(g); }
    player *current() const { return game_get_nowplayer(g); }
    bool submit(TurnAction action) {
        return turn_submit(g, current(), state().revision, action);
    }
    bool advance() { return turn_advance(g, state().revision); }

    // Choose the starting tile using the same first roll on every STL.
    void land(int target, unsigned seed = 42) {
        dice_seed(seed);
        const int n = (target + 38 - dice_random(6)) % 38;
        player_set_x(current(), 60 * (n <= 12 ? n : n <= 19 ? 12 : n <= 31 ? 31-n : 0));
        player_set_y(current(), 60 * (n <= 12 ? 0 : n <= 19 ? n-12 : n <= 31 ? 7 : 38-n));
        dice_seed(seed);
        CHECK(submit(TurnAction::Roll));
        CHECK(state().phase == TurnPhase::ResolveLanding);
        const auto revision = state().revision;
        CHECK(!submit(TurnAction::Roll));
        CHECK(advance());
        CHECK(!turn_advance(g, revision));
    }
};

static void validate_commands() {
    Match m;
    player *a = m.current(), *b = game_get_player2(m.g);
    CHECK(m.state().phase == TurnPhase::AwaitRoll);
    CHECK(!m.advance() && !m.submit(TurnAction::Accept));
    CHECK(!turn_submit(m.g, b, m.state().revision, TurnAction::Roll));
    CHECK(m.state().revision == 0);

    m.land(8);
    CHECK(m.state().phase == TurnPhase::BuyHouse);
    const auto prompt = m.state().revision;
    CHECK(!m.advance() && !m.submit(TurnAction::Roll));
    CHECK(!turn_submit(m.g, b, prompt, TurnAction::Accept));
    CHECK(!turn_submit(m.g, a, prompt - 1, TurnAction::Accept));
    CHECK(m.state().revision == prompt && player_get_cash(a) == 10000);
    CHECK(m.submit(TurnAction::Accept));
    CHECK(!turn_submit(m.g, a, prompt, TurnAction::Accept));
    CHECK(m.state().phase == TurnPhase::EndTurn && m.current() == a);
    CHECK(player_get_cash(a) == 9500 && player_get_count(a) == 1);
    CHECK(m.advance() && m.current() == b);
    CHECK(!m.advance() && m.state().phase == TurnPhase::AwaitRoll);

    m.land(9);
    CHECK(m.submit(TurnAction::Decline) && m.advance());
    CHECK(player_get_count(b) == 0 && player_get_cash(b) == 10000);
    m.land(8);
    CHECK(m.current() == a && m.state().phase == TurnPhase::UpgradeHouse);
    CHECK(!turn_submit(m.g, a, prompt, TurnAction::Accept));
    CHECK(m.submit(TurnAction::Accept));
    CHECK(player_get_cash(a) == 9200);
    CHECK(house_get_level(house_get_next(game_get_houses(m.g))) == 2);
}

static void unavailable_prompts() {
    Match m;
    player_set_cash(m.current(), 499);
    m.land(8);
    CHECK(m.state().phase == TurnPhase::EndTurn && m.advance());
    player_set_coin(m.current(), 49);
    m.land(17);
    CHECK(m.state().phase == TurnPhase::EndTurn && m.advance());
    m.land(6);
    CHECK(m.state().phase == TurnPhase::BuyLottery);
    CHECK(m.submit(TurnAction::Decline) && player_get_cash(m.current()) == 499);

    Match capped;
    player_set_x(capped.current(), 8 * 60);
    game_buy_house(capped.g);
    for (int i = 1; i < MaxHouseLevel; ++i) game_upgrade_house(capped.g);
    capped.land(8);
    CHECK(capped.state().phase == TurnPhase::EndTurn);
}

static void skip_and_use_card(bool prison) {
    Match m;
    player *a = m.current();
    m.land(prison ? 7 : 23);
    CHECK(m.state().notice == (prison ? TurnNotice::Prison : TurnNotice::Hospital));
    CHECK(m.advance());
    player *b = m.current();
    m.land(17);
    CHECK(m.state().phase == TurnPhase::BuyCard);
    CHECK(m.submit(TurnAction::Accept) && m.advance());
    CHECK(m.current() == a && player_get_card(b));

    const int x = player_get_x(a), y = player_get_y(a);
    for (int day = 3; day > 0; --day) {
        CHECK(m.submit(TurnAction::Roll));
        CHECK(m.state().phase == TurnPhase::EndTurn);
        CHECK(m.state().notice == (prison ? TurnNotice::SkipPrison : TurnNotice::SkipHospital));
        CHECK(player_get_x(a) == x && player_get_y(a) == y);
        CHECK(m.advance());
        CHECK((prison ? player_get_prison(a) : player_get_hospital(a)) == day - 1);
        CHECK(m.current() == b && m.state().phase == TurnPhase::UseCard);
        CHECK(!m.submit(TurnAction::Roll) && !m.advance());
        CHECK(m.submit(day == 1 ? TurnAction::Accept : TurnAction::Decline));
        CHECK((player_get_card(b) != nullptr) == (day != 1));
        CHECK(m.state().phase == TurnPhase::AwaitRoll && m.current() == b);
        m.land(13);
        CHECK(m.advance() && m.current() == a);
    }
    m.land(15);
    CHECK(player_get_coin(a) == 110);
}

static void bankruptcy_notice() {
    for (unsigned seed = 0; seed < 100; ++seed) {
        Match m;
        player_set_cash(m.current(), 0);
        m.land(10, seed);
        CHECK(m.state().notice == TurnNotice::News);
        CHECK(m.state().variant >= 1 && m.state().variant <= 15);
        if (!game_is_over(m.g)) continue;
        CHECK(m.state().phase == TurnPhase::GameOver);
        CHECK(!m.advance() && !m.submit(TurnAction::Roll) && !m.submit(TurnAction::Accept));
        CHECK(m.current() == game_get_player1(m.g));
        return;
    }
    CHECK(false);
}

int main() {
    validate_commands();
    unavailable_prompts();
    skip_and_use_card(true);
    skip_and_use_card(false);
    bankruptcy_notice();
    std::puts("Passed turn transitions, rejected commands, skip days, cards and terminal state");
}
