#include "window.h"
#include "game.h"
#include "session.h"
#include <easyx.h>
#include <map>
#include <new>
#include <string>
#include <utility>

struct window {
    controller* controls = nullptr;
    game* board = nullptr;
    HWND handle = nullptr;
    std::map<std::wstring, IMAGE> images;
};

namespace {
const COLORREF navy = RGB(21, 31, 54);
const COLORREF panel = RGB(36, 50, 79);
const COLORREF muted = RGB(182, 199, 223);
const COLORREF gold = RGB(255, 206, 90);
const COLORREF mint = RGB(97, 227, 201);
const RECT diceButton = {820, 348, 1060, 450};
const int tile = 60;
const int margin = 20;

std::wstring player_name(player* p) {
    wchar_t name[50] = {};
    MultiByteToWideChar(CP_UTF8, 0, player_get_name(p), -1, name, 50);
    return name;
}

IMAGE& image(window* w, const std::wstring& id) {
    auto it = w->images.find(id);
    if (it != w->images.end()) return it->second;
    IMAGE& img = w->images[id];
    loadimage(&img, L"GAME_IMAGE", id.c_str());
    return img;
}

IMAGE& portrait(window* w, player* p, const wchar_t* pose) {
    return image(w, L"player_" + std::to_wstring(player_get_number(p)) + L"_" + pose);
}

// The PNG sprites have transparent margins. Keep the tile visible underneath.
void sprite(IMAGE& img, int x, int y, int width, int height) {
    const BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    AlphaBlend(GetImageHDC(), x, y, width, height, GetImageHDC(&img),
               0, 0, img.getwidth(), img.getheight(), blend);
}

void label(int x, int y, const std::wstring& text, int height, COLORREF color,
           int weight = FW_NORMAL, bool centered = false) {
    settextstyle(-height, 0, L"Microsoft YaHei UI", 0, 0, weight, false, false, false,
                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                 ANTIALIASED_QUALITY, DEFAULT_PITCH);
    settextcolor(color);
    if (centered) x -= textwidth(text.c_str()) / 2;
    outtextxy(x, y, text.c_str());
}

void box(int left, int top, int right, int bottom, COLORREF color) {
    setfillcolor(color);
    solidroundrect(left, top, right, bottom, 22, 22);
}

void draw_tiles(window* w) {
    auto* map = game_get_map(w->board);
    int** cells = map_get_data(map);
    IMAGE& tiles = image(w, L"window_land");
    for (int row = 0; row < map_get_row(map); ++row) {
        for (int col = 0; col < map_get_col(map); ++col) {
            if (cells[row][col] == LandEmpty) continue;
            putimage(margin + col * tile, margin + row * tile, tile, tile,
                     &tiles, (cells[row][col] - 1) * tile, 0);
        }
    }
    for (house* h = house_get_next(game_get_houses(w->board)); h; h = house_get_next(h)) {
        const bool first = house_get_player(h) == game_get_player1(w->board);
        IMAGE& buildings = image(w, first ? L"building_house01" : L"building_house02");
        const int x = margin + house_get_x(h);
        const int y = margin + house_get_y(h);
        putimage(x, y, tile, tile, &buildings, (house_get_level(h) - 1) * tile, 40);
        setfillcolor(navy);
        solidrectangle(x, y, x + tile - 1, y + 16);
        label(x + tile / 2, y, player_name(house_get_player(h)), 14,
              first ? gold : mint, FW_BOLD, true);
    }
}

void draw_tokens(window* w) {
    player* first = game_get_player1(w->board);
    player* second = game_get_player2(w->board);
    const bool together = player_get_x(first) == player_get_x(second) &&
                          player_get_y(first) == player_get_y(second);
    for (player* p : {first, second}) {
        const bool active = p == game_get_nowplayer(w->board);
        const int offset = together ? (p == first ? 0 : 28) : 14;
        sprite(portrait(w, p, active ? L"mini_01_on" : L"mini_01"),
               margin + player_get_x(p) + offset, margin + player_get_y(p) + 26, 32, 32);
    }
}

void draw_turn(window* w, bool paused) {
    GameSession& session = game_session(w->board);
    player* current = game_get_nowplayer(w->board);
    const COLORREF accent = current == game_get_player1(w->board) ? gold : mint;
    IMAGE& scene = image(w, L"background_bg_03");
    SetStretchBltMode(GetImageHDC(), HALFTONE);
    SetBrushOrgEx(GetImageHDC(), 0, 0, nullptr);
    StretchBlt(GetImageHDC(), 80, 80, 660, 360, GetImageHDC(&scene),
               0, 65, scene.getwidth(), 520, SRCCOPY);
    box(108, 166, 388, 314, navy);
    label(248, 181, L"第 " + std::to_wstring(session.turn_number()) + L" 回合",
          19, muted, FW_NORMAL, true);
    label(248, 208, paused ? L"游戏暂停" : player_name(current),
          40, accent, FW_BOLD, true);
    const wchar_t* hint = turn_state(w->board).phase == TurnPhase::AwaitRoll
        ? L"点击骰子或按空格掷骰" : L"等待回合结算";
    label(248, 269, paused ? L"按 P 继续游戏" : hint, 18, WHITE, FW_NORMAL, true);
}

void draw_score(window* w, player* p, int y, COLORREF accent) {
    const bool active = p == game_get_nowplayer(w->board);
    if (active) box(820, y, 1060, y + 150, accent);
    box(822, y + 2, 1058, y + 148, panel);
    sprite(portrait(w, p, L"mini_02"), 836, y + 12, 52, 52);
    label(900, y + 22, player_name(p), 25, accent, FW_BOLD);
    if (active) label(992, y + 28, L"当前", 16, accent);
    label(839, y + 77, L"现金", 18, muted);
    label(900, y + 70, std::to_wstring(player_get_cash(p)), 28, WHITE, FW_BOLD);
    label(839, y + 111, L"点券  " + std::to_wstring(player_get_coin(p)), 17, muted);
    label(957, y + 111, L"房屋  " + std::to_wstring(player_get_count(p)), 17, muted);
}

void draw_dice(window* w, bool paused) {
    const int point = dice_get_point(game_get_dice(w->board));
    const int x = diceButton.left;
    const int y = diceButton.top;
    box(x, y, diceButton.right, diceButton.bottom, paused ? panel : gold);
    sprite(image(w, L"dice_point_" + std::to_wstring(point)), x + 10, y + 7, 88, 88);
    label(x + 112, y + 33, paused ? L"已暂停" : L"掷骰子", 28,
          paused ? muted : navy, FW_BOLD);
    label(940, 471, paused ? L"P  继续      Esc  退出" : L"P  暂停      Esc  退出",
          17, muted, FW_NORMAL, true);
}

void event_image(window* w, const wchar_t* prefix, int number) {
    IMAGE& img = image(w, prefix + std::to_wstring(number));
    putimage(410 - img.getwidth() / 2, 260 - img.getheight() / 2, &img);
    Sleep(1000);
}

bool dialog(window* w, const std::wstring& text, UINT buttons = MB_OK) {
    const auto title = player_name(game_get_nowplayer(w->board));
    return MessageBoxW(w->handle, text.c_str(), title.c_str(), buttons) == IDOK;
}
} // namespace

window* window_create(int width, int height) {
    window* w = new (std::nothrow) window;
    if (!w) return nullptr;
    w->handle = initgraph(width, height);
    if (!w->handle) {
        delete w;
        return nullptr;
    }
    SetWindowTextW(w->handle, L"EasyX Monopoly  ·  双人大富翁");
    setbkcolor(navy);
    setbkmode(TRANSPARENT);
    return w;
}

void window_destroy(window* w) {
    if (!w) return;
    delete w;
    closegraph();
}

controller* window_get_controller(window* w) { return w->controls; }
game* window_get_game(window* w) { return w->board; }
void window_set_controller(window* w, controller* c) { w->controls = c; }
void window_set_game(window* w, game* g) { w->board = g; }

void window_show(window* w) {
    RECT bounds;
    GetWindowRect(w->handle, &bounds);
    const int x = (GetSystemMetrics(SM_CXSCREEN) - (bounds.right - bounds.left)) / 2;
    const int y = (GetSystemMetrics(SM_CYSCREEN) - (bounds.bottom - bounds.top)) / 2;
    SetWindowPos(w->handle, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void window_fresh(window* w) {
    const bool paused = game_session(w->board).phase() == GamePhase::Paused;
    BeginBatchDraw();
    cleardevice();
    draw_tiles(w);
    draw_turn(w, paused);
    draw_tokens(w);
    draw_score(w, game_get_player1(w->board), 20, gold);
    draw_score(w, game_get_player2(w->board), 184, mint);
    draw_dice(w, paused);
    EndBatchDraw();
}

bool window_isDiceButtonClicked(window*, int x, int y) {
    return PtInRect(&diceButton, POINT{x, y}) != 0;
}

void window_show_news(window* w, int n) { event_image(w, L"event_news_", n); }
void window_show_park(window* w, int n) { event_image(w, L"event_park_", n); }
void window_show_hospital(window* w, int n) { event_image(w, L"event_hospital_", n); }

void window_show_bank(window* w) {
    dialog(w, L"银行发放了 1000 现金。");
}

void window_show_prison(window* w, int n) {
    static const wchar_t* tips[] = {
        L"因扰乱治安，入狱 3 天。请遵守游戏规则！",
        L"因违反规定，入狱反省 3 天。",
        L"为了你的安全，先在监狱里躲 3 天，等大家冷静下来。"
    };
    if (n >= 1 && n <= 3) dialog(w, tips[n - 1]);
}

void window_show_hospitalday(window* w, int days) {
    dialog(w, L"本回合休息。还需住院 " + std::to_wstring(days) + L" 天。");
}

void window_show_prisonday(window* w, int days) {
    dialog(w, L"本回合休息。还需服刑 " + std::to_wstring(days) + L" 天。");
}

void window_show_point(window* w, int state) {
    const int points[] = {0, 10, 30, 50};
    if (state >= 1 && state <= 3)
        dialog(w, L"获得 " + std::to_wstring(points[state]) + L" 点券！");
}

bool window_show_isUpgradeHouseMessage(window* w) {
    return dialog(w, L"花费 " + std::to_wstring(UpgradePrice) + L" 现金升级房屋？", MB_OKCANCEL);
}

bool window_show_isBuyHouseMessage(window* w) {
    return dialog(w, L"花费 " + std::to_wstring(HousePrice) + L" 现金购买房屋？", MB_OKCANCEL);
}

bool window_show_isBuyLotteryMessage(window* w) {
    return dialog(w, L"花费 " + std::to_wstring(LotteryPrice) + L" 现金购买一张彩票？", MB_OKCANCEL);
}

bool window_show_isBuyCardMessage(window* w) {
    return dialog(w, L"花费 50 点券抽取一张卡片？", MB_OKCANCEL);
}

bool window_show_isUseCardMessage(window* w) {
    card* held = player_get_card(game_get_nowplayer(w->board));
    if (!held) return false;
    switch (card_get_number(held)) {
    case ExchangeCard: return dialog(w, L"使用换位卡，与对手交换位置？", MB_OKCANCEL);
    case RobCard: return dialog(w, L"使用抢夺卡，取得对手的全部房屋？", MB_OKCANCEL);
    case AverageCard: return dialog(w, L"使用均富卡，平分双方的现金？", MB_OKCANCEL);
    case UpgradeCard: return dialog(w, L"使用升级卡，升级自己的全部房屋？", MB_OKCANCEL);
    default: return false;
    }
}

void window_show_over(window* w) {
    player* winner = game_get_player1(w->board);
    player* loser = game_get_player2(w->board);
    if (player_get_cash(winner) < 0) std::swap(winner, loser);

    BeginBatchDraw();
    cleardevice();
    IMAGE& win = image(w, L"effect_win_13");
    IMAGE& lose = image(w, L"effect_lose_12");
    sprite(win, 300 - win.getwidth() / 2, 12, win.getwidth(), win.getheight());
    sprite(lose, 780 - lose.getwidth() / 2, 12, lose.getwidth(), lose.getheight());
    sprite(portrait(w, winner, L"smile"), 236, 270, 128, 128);
    sprite(portrait(w, loser, L"sad"), 716, 270, 128, 128);
    label(300, 404, player_name(winner) + L" 获胜", 28, gold, FW_BOLD, true);
    label(780, 404, player_name(loser) + L" 破产", 28, muted, FW_BOLD, true);
    label(540, 464, L"Enter  再来一局        Esc  退出", 20, WHITE, FW_BOLD, true);
    EndBatchDraw();
}
