#include "game.h"
#include "turn.h"
#include <cstdio>
#include <cstdlib>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #condition); \
    std::abort(); } } while (false)

// No controller, window or mocked UI is linked into this executable.
struct Match {
    GamePtr storage = game_create();
    game* g = storage.get();
    Match() { CHECK(g); }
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
        game_get_dice(g).seed(seed);
        const int n = (target + BoardSize - game_get_dice(g).random(6)) % BoardSize;
        CHECK(current()->place(n));
        game_get_dice(g).seed(seed);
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
    CHECK(m.state().revision == prompt && a->cash == 10000);
    CHECK(m.submit(TurnAction::Accept));
    CHECK(!turn_submit(m.g, a, prompt, TurnAction::Accept));
    CHECK(m.state().phase == TurnPhase::EndTurn && m.current() == a);
    CHECK(a->cash == 9500 && game_get_houses(m.g).count(a->id) == 1);
    CHECK(m.advance() && m.current() == b);
    CHECK(!m.advance() && m.state().phase == TurnPhase::AwaitRoll);

    m.land(9);
    CHECK(m.submit(TurnAction::Decline) && m.advance());
    CHECK(game_get_houses(m.g).count(b->id) == 0 && b->cash == 10000);
    m.land(8);
    CHECK(m.current() == a && m.state().phase == TurnPhase::UpgradeHouse);
    CHECK(!turn_submit(m.g, a, prompt, TurnAction::Accept));
    CHECK(m.submit(TurnAction::Accept));
    CHECK(a->cash == 9200);
    CHECK(game_get_houses(m.g).at(8) && game_get_houses(m.g).at(8)->level == 2);
}

static void unavailable_prompts() {
    Match m;
    m.current()->cash = 499;
    m.land(8);
    CHECK(m.state().phase == TurnPhase::EndTurn && m.advance());
    m.current()->points = 49;
    m.land(17);
    CHECK(m.state().phase == TurnPhase::EndTurn && m.advance());
    m.land(6);
    CHECK(m.state().phase == TurnPhase::BuyLottery);
    CHECK(m.submit(TurnAction::Decline) && m.current()->cash == 499);

    Match capped;
    CHECK(capped.current()->place(8));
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
    CHECK(m.current() == a && b->card);

    const int position = a->position();
    for (int day = 3; day > 0; --day) {
        CHECK(m.submit(TurnAction::Roll));
        CHECK(m.state().phase == TurnPhase::EndTurn);
        CHECK(m.state().notice == (prison ? TurnNotice::SkipPrison : TurnNotice::SkipHospital));
        CHECK(a->position() == position);
        CHECK(m.advance());
        CHECK((prison ? a->prison_days : a->hospital_days) == day - 1);
        CHECK(m.current() == b && m.state().phase == TurnPhase::UseCard);
        CHECK(!m.submit(TurnAction::Roll) && !m.advance());
        CHECK(m.submit(day == 1 ? TurnAction::Accept : TurnAction::Decline));
        CHECK((b->card != NoCard) == (day != 1));
        CHECK(m.state().phase == TurnPhase::AwaitRoll && m.current() == b);
        m.land(13);
        CHECK(m.advance() && m.current() == a);
    }
    m.land(15);
    CHECK(a->points == 110);
}

static void bankruptcy_notice() {
    for (unsigned seed = 0; seed < 100; ++seed) {
        Match m;
        m.current()->cash = 0;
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
