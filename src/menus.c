#include <rp6502.h>
#include "xram.h"
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "constants.h"
#include "input.h"
#include "menus.h"
#include "sound.h"

#define BEST_FILE "COSMICAR.DAT"

static uint32_t best_score = 0;

// ---------------------------------------------------------------------------
// Text, 8x8 a character
// ---------------------------------------------------------------------------
#define RGB(r, g, b) ((b) << 11 | (g) << 6 | 0x20 | (r))

enum { COL_NONE, COL_PANEL, COL_BAR, COL_CHOSEN, COL_DIM, COL_GREY, COL_WHITE, COL_YELLOW, COL_AQUA };

static const uint16_t text_palette[16] = {
    0,
    RGB(1, 2, 6),   // back of the panel
    RGB(2, 10, 15), // back of its heading
    RGB(20, 5, 3),  // back of the chosen line
    RGB(11, 15, 20),
    RGB(20, 23, 26),
    RGB(31, 31, 31),
    RGB(31, 31, 12), // the title's
    RGB(18, 29, 23), // the score box's
};

static uint8_t cols;

static void text_at(uint8_t x, uint8_t y)
{
    RIA.addr0 = MENU_TEXT + ((unsigned)y * cols + x) * 2u;
    RIA.step0 = 1;
}

static void text_fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t back)
{
    back <<= 4;
    for (; h; h--, y++) {
        text_at(x, y);
        for (uint8_t i = w; i; i--) {
            RIA.rw0 = ' ';
            RIA.rw0 = back;
        }
    }
}

static void draw_text(uint8_t x, uint8_t y, const char *str, uint8_t color, uint8_t back)
{
    text_at(x, y);
    color |= back << 4;
    while (*str) {
        RIA.rw0 = *str++;
        RIA.rw0 = color;
    }
}

static void draw_score(uint8_t x, uint8_t y, uint32_t score)
{
    char buf[7];
    buf[6] = '\0';
    for (uint8_t i = 6; i; ) {
        buf[--i] = (char)('0' + score % 10);
        score /= 10;
    }
    draw_text(x, y, buf, COL_YELLOW, COL_PANEL);
}

static void open_panel(uint8_t w, uint8_t h, const char *heading)
{
    cols = w;
    text_fill(0, 0, w, 1, COL_BAR);
    text_fill(0, 1, w, h - 1, COL_PANEL);
    draw_text((w - (uint8_t)strlen(heading)) / 2, 0, heading, COL_YELLOW, COL_BAR);

    xram0_struct_set(MENU_CONFIG, mode1_config_t, x_wrap, false);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, y_wrap, false);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, x_pos_px, (SCREEN_WIDTH - w * 8) / 2);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, y_pos_px, MENU_Y);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, width_chars, w);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, height_chars, h);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, xram_data_ptr, MENU_TEXT);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, xram_palette_ptr, MENU_PALETTE);
    xram0_struct_set(MENU_CONFIG, mode1_config_t, xram_font_ptr, 0xFFFF);
    xregn(1, 0, 1, 6, 1, 2, MENU_CONFIG, 2, MENU_Y, MENU_Y + MENU_ROWS * 8);
}

void hide_menu(void)
{
    xregn(1, 0, 1, 6, 2, 3, MOTHERSHIP_CONFIG, 2, MENU_Y, MENU_Y + MENU_ROWS * 8);
}

// ---------------------------------------------------------------------------
// The best score
// ---------------------------------------------------------------------------
void init_menus(void)
{
    RIA.addr0 = MENU_PALETTE;
    RIA.step0 = 1;
    for (uint8_t i = 0; i < 16; i++) {
        RIA.rw0 = text_palette[i] & 0xFF;
        RIA.rw0 = text_palette[i] >> 8;
    }

    int fd = open(BEST_FILE, O_RDONLY);
    if (fd < 0) return;
    uint32_t score;
    if (read(fd, &score, sizeof(score)) == sizeof(score) && score <= 999999UL) best_score = score;
    close(fd);
}

bool note_score(uint32_t score)
{
    if (score <= best_score) return false;
    best_score = score;
    int fd = open(BEST_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd >= 0) {
        write(fd, &best_score, sizeof(best_score));
        close(fd);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Lists to choose from
// ---------------------------------------------------------------------------
#define FIRST_ROW 2
#define TITLE_LINES 3
#define PAUSE_LINES 2

static const char *const *lines;
static uint8_t line_count;
static uint8_t chosen;
static uint8_t blink;

static void draw_line(uint8_t i)
{
    uint8_t back = i == chosen ? COL_CHOSEN : COL_PANEL;
    text_fill(0, FIRST_ROW + i, cols, 1, back);
    draw_text(4, FIRST_ROW + i, lines[i], i == chosen ? COL_WHITE : COL_GREY, back);
}

static void draw_menu(const char *const *new_lines, uint8_t count, uint8_t first)
{
    lines = new_lines;
    line_count = count;
    chosen = first;
    blink = 0;
    for (uint8_t i = 0; i < line_count; i++) draw_line(i);
}

static void choose(uint8_t i)
{
    uint8_t before = chosen;
    chosen = i;
    blink = 0;
    draw_line(before);
    draw_line(chosen);
}

// True when the chosen line is wanted
static bool run_menu(void)
{
    if (pressed & PRESS_UP) choose(chosen ? chosen - 1 : line_count - 1);
    if (pressed & PRESS_DOWN) choose(chosen + 1 < line_count ? chosen + 1 : 0);
    if (!(blink & 15)) draw_text(2, FIRST_ROW + chosen, blink & 16 ? " " : "\x10", COL_YELLOW, COL_CHOSEN);
    blink++;
    return (pressed & (PRESS_FIRE | PRESS_PAUSE)) != 0;
}

// ---------------------------------------------------------------------------
// The title
// ---------------------------------------------------------------------------
static const char *const title_lines[TITLE_LINES] = {"START", "CONTROLS", "QUIT"};
enum { TITLE_START, TITLE_CONTROLS, TITLE_QUIT };
// QUIT is there only if a launcher started us: without one, exit() stops a MiSTer, a Pocket, RetroArch or a web page for good
static bool launched;

static bool controls_shown;

static void draw_title_menu(uint8_t first)
{
    controls_shown = false;
    open_panel(16, 7, "TO THE RESCUE");
    draw_menu(title_lines, launched ? TITLE_LINES : TITLE_QUIT, first);
    draw_text(2, 6, "BEST", COL_AQUA, COL_PANEL);
    draw_score(8, 6, best_score);
}

void show_title_menu(void)
{
    launched = ria_attr_get(RIA_ATTR_LAUNCHER) > 0;
    draw_title_menu(TITLE_START);
}

static void draw_controls(void)
{
    static const char *const text[] = {
        "LASER   STICK, D-PAD, ARROWS",
        "SHUTTLE DOWN: LAUNCH IT",
        "BEAM    A, SPACE: HOLD IT",
        "PAUSE   START, ENTER, ESC",
    };
    controls_shown = true;
    open_panel(30, 7, "CONTROLS");
    for (uint8_t i = 0; i < 4; i++) draw_text(1, 2 + i, text[i], COL_GREY, COL_PANEL);
}

MenuAnswer title_menu(void)
{
    if (controls_shown) {
        if (pressed) draw_title_menu(TITLE_CONTROLS);
        return MENU_NOTHING;
    }
    if (launched && (pressed & (PRESS_ESC | PRESS_BACK))) choose(TITLE_QUIT);
    if (!run_menu()) return MENU_NOTHING;
    if (chosen == TITLE_CONTROLS) {
        draw_controls();
        return MENU_NOTHING;
    }
    return chosen == TITLE_START ? MENU_START : MENU_QUIT;
}

// ---------------------------------------------------------------------------
// Pause
// ---------------------------------------------------------------------------
static const char *const pause_lines[PAUSE_LINES] = {"RESUME", "TITLE SCREEN"};

void show_pause(void)
{
    open_panel(18, 5, "PAUSED");
    draw_menu(pause_lines, PAUSE_LINES, 0);
}

MenuAnswer pause_menu(void)
{
    static const MenuAnswer answers[PAUSE_LINES] = {MENU_RESUME, MENU_TITLE};
    // Start goes on, whatever is chosen. (Enter is Start too, but here it chooses)
    if ((pressed & (PRESS_ESC | PRESS_BACK | PRESS_PAUSE)) && !(pressed & PRESS_FIRE)) return MENU_RESUME;
    return run_menu() ? answers[chosen] : MENU_NOTHING;
}
