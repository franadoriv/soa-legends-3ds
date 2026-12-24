/* The menu opened by L, R and START (menu_3ds.c) and the panel it is drawn in (screens_3ds.c). */
#ifndef MENU_3DS_H
#define MENU_3DS_H

#include <stdint.h>

/* One page of the menu, its texts in UTF-8. A row that is dimmed cannot be used now. */
typedef struct PortMenuPage {
    const char *title;
    const char *const *labels, *const *values;
    int count, selected;
    uint32_t dimmed;        /* a bit a row */
    const char *help, *note; /* the two lines at the foot; the note may be NULL */
} PortMenuPage;

enum { PORT_MENU_LETTERS = 38 }; /* a row's room: its label, a space and its value */

int port_3ds_modal_begin(int eyes);
void port_3ds_modal_draw(const PortMenuPage *page);
void port_3ds_modal_end(void);
int port_3ds_letters(const char *text); /* how many letters a UTF-8 text shows */

/* menu_3ds.c: the menu opened when the buttons ask for it; whether the game gets no buttons this retrace. */
int port_3ds_menu_keys(uint32_t held, uint32_t down);
uint32_t port_3ds_keys_of(unsigned buttons); /* the console's button bits (PADStatus) as the 3DS's keys */

/* live_3ds.c: the sound held while the game waits, and the pace taken up again after. */
void port_3ds_hold(int on);

#endif
