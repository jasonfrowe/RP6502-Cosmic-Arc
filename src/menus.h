#ifndef MENUS_H
#define MENUS_H

#include <stdbool.h>
#include <stdint.h>

// What a menu answers
typedef enum {
    MENU_NOTHING,
    MENU_START,
    MENU_RESUME,
    MENU_END_GAME,
    MENU_QUIT
} MenuAnswer;

void init_menus(void); // with the best score, from the drive

// Each has a function that draws it, and one for every frame that it's there. They take the place of the Ark's plane on the
// lines under the Ark; hide_menu() gives those back.
void show_title_menu(void);
MenuAnswer title_menu(void);

void show_pause(void);
MenuAnswer pause_menu(void);

void hide_menu(void);

// True if it's a new best, which is then on the drive
bool note_score(uint32_t score);

#endif // MENUS_H
