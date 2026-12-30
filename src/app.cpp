#include "app.h"
#include "controller.h"
#include "game.h"
#include "session.h"
#include "window.h"
#include <easyx.h>
#include <memory>
#include <utility>

struct app {
    GamePtr board;
    std::unique_ptr<controller, decltype(&controller_destroy)> controls{controller_create(), controller_destroy};
    std::unique_ptr<window, decltype(&window_destroy)> view{window_create(1080, 520), window_destroy};

    bool new_game() {
        GamePtr next = game_create();
        if (!next) return false;
        controller_set_game(controls.get(), next.get());
        window_set_game(view.get(), next.get());
        board = std::move(next);
        return true;
    }
};

static void play(app& a) {
    window_show(a.view.get());
    controller_start(a.controls.get());
    for (;;) {
        const ExMessage msg = getmessage(EX_MOUSE | EX_KEY);
        const bool key = msg.message == WM_KEYDOWN && !msg.prevdown;
        if (key && msg.vkcode == VK_ESCAPE) return;

        const GamePhase phase = game_session(a.board.get()).phase();
        if (phase == GamePhase::Finished) {
            if (key && msg.vkcode == VK_RETURN && a.new_game())
                controller_start(a.controls.get());
            continue;
        }
        if (key && msg.vkcode == 'P') {
            GameSession& session = game_session(a.board.get());
            if (phase == GamePhase::Paused) session.resume();
            else session.pause();
            window_fresh(a.view.get());
            continue;
        }
        if (phase != GamePhase::Playing) continue;
        if ((key && msg.vkcode == VK_SPACE) ||
            (msg.message == WM_LBUTTONDOWN && window_isDiceButtonClicked(a.view.get(), msg.x, msg.y))) {
            click_dice_event(a.controls.get());
            // Don't replay input queued while a notice or a dialog was visible.
            flushmessage(EX_MOUSE | EX_KEY);
        }
    }
}

int app_run() {
    app a;
    if (!a.controls || !a.view || !a.new_game()) return 1;
    controller_set_window(a.controls.get(), a.view.get());
    window_set_controller(a.view.get(), a.controls.get());
    play(a);
    return 0;
}
