/* First person on foot with the party walking (tools/3ds/README.md, "First person"). The game's own view through the
 * party's eyes (Y) only looks around, standing still; with this it walks too: the main stick moves, the C stick looks.
 * Read by the game's code too (under PORT_GUEST): plain types only. port/host/first_person.c keeps the choice and the
 * C stick, port/guest/game/first_person.c is the way it works. */
#ifndef PORT_FIRST_PERSON_H
#define PORT_FIRST_PERSON_H

/* port/host/first_person.c */
int port_first_person(void);          /* SOAL_FIRST_PERSON: 1 it walks, 0 the game's own */
void port_first_person_set(int on);
int port_look(int axis);              /* the C stick, -100..100: 0 across (right positive), 1 up and down (up positive) */
void port_look_set(int x, int y);     /* pad.c, at each read of the controller */

/* port/guest/game/first_person.c, called from fld_player.c... */
int portFirstPersonWalks(void);       /* looking through its eyes, free to walk and act */
int portFirstPersonWalked(void);      /* the same, or on the way out of it */
int portFirstPersonButton(int pressed, int state, int yaw);
void portFirstPersonBefore(int *yaw);
void portFirstPersonAfter(int *yaw);
void portFirstPersonSceneBegins(void);
/* ...and from the camera's code */
struct CameraState;
int portFirstPersonTurn(struct CameraState *camera);
void portFirstPersonPlace(struct CameraState *camera);
int portFirstPersonLeave(struct CameraState *camera);
void portFirstPersonCameraKept(struct CameraState *camera);

#endif
