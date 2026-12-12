/* The kinds of work whose time the console's status gives (port_host.h, remote.py status), for host and
 * guest code alike: guest code (port_shim.h) charges its own with port_time_guest_push and
 * port_time_guest_pop, which do nothing where nothing is timed. */
#ifndef PORT_TIME_H
#define PORT_TIME_H

enum { PORT_TIME_GAME, PORT_TIME_DRAW, PORT_TIME_SOUND, PORT_TIME_STATE, PORT_TIME_TEXTURE, PORT_TIME_GPU_WAIT,
       PORT_TIME_PRESENT, PORT_TIME_PACE, PORT_TIME_GX_WAIT, PORT_TIME_DRAW_LIST, PORT_TIME_STATE_LIST,
       /* the game's thread, in Ninja (extern/ninja): a model's drawing (fn_802873BC) but for what follows,
        * its vertex transforms, its strips, its material's GX state, its textures' GX state; a node's
        * motion (fn_802954EC); display lists (fn_802A8AE4) */
       PORT_TIME_MODEL, PORT_TIME_VERTICES, PORT_TIME_STRIPS, PORT_TIME_MATERIAL, PORT_TIME_TEXTURE_STATE,
       PORT_TIME_MOTION, PORT_TIME_LISTS,
       /* the game's thread: a disc read due by the drive's time not made yet (dvd.c) */
       PORT_TIME_IO_WAIT,
       /* the game's thread, in Ninja: the other drawer's (fn_80287C14) poly lists, and its vertex chunks */
       PORT_TIME_TREE, PORT_TIME_TREE_VERTICES,
       /* the game's thread: the game's LZSS decoder of files read in the background (akFIO.c), timed always */
       PORT_TIME_DECODE,
       /* the game's thread: looking up a disc file on the SD card (dvd.c), which waits for the file service */
       PORT_TIME_FILES,
       PORT_TIME_BOTTOM_HOOK, PORT_TIME_BOTTOM_WAIT, PORT_TIME_BOTTOM_WORK,
       PORT_TIME_KINDS };

void port_time_guest_push(int kind);
void port_time_guest_pop(void);

#endif
