/* First person on foot (port_first_person.h): the choice, kept by the menu, and the C stick as the controller has it. */
#include "port_first_person.h"
#include "port_host.h"

static int walks = -1;
static int look[2];

int port_first_person(void)
{
    if (walks < 0) walks = port_setting_number("SOAL_FIRST_PERSON", 1) != 0;
    return walks;
}

void port_first_person_set(int on) { walks = on != 0; }

int port_look(int axis) { return look[axis & 1]; }

void port_look_set(int x, int y) { look[0] = x, look[1] = y; }
