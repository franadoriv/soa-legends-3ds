/* A match between two captains (docs/naval-battles.md) in the game's ship battle: what its code calls under
 * PORT_GUEST. port_naval_scene and port_naval_on are port/host/naval_battle.c's, the rest port/guest/naval's. */
#ifndef PORT_NAVAL_H
#define PORT_NAVAL_H

int port_naval_scene(void); /* a match's scene is wanted or running: the battle's own arithmetic stands aside */
int port_naval_on(void);    /* the match has begun */
void port_naval_left(void); /* the match's scene has ended */

/* title.c, graphics_helpers.c */
int port_naval_offered(void);
int port_naval_returns(void);
void navalDrawPlates(void);   /* main.c: over the scene, before the frame's text */
void navalForgetPlates(void); /* map_scene.c: the scene is left */
void navalMenuOpen(void);
int navalMenuUpdate(void); /* 0 it goes on, 1 to the title, 2 the battle's scene is asked for */

/* mld_group.c, map_scene.c */
struct mldGroup;
void navalSortGroup(struct mldGroup *group, const char *path);
void navalForgetGroup(struct mldGroup *group);
void navalRequestModels(void);
int navalModelsLoaded(void);
void navalForgetSpecials(void);
/* rdt_scriptact.c */
void *navalCall(void *to);
/* sb_camera_selection.c */
int navalCameraTarget(int id);
/* sb_ship_actors.c */
void navalPoseShip(int side, float *at, int *angles);
struct sbGunActorState;
struct sbShipActorWork;
void navalReadyGun(struct sbGunActorState *gun);
void navalMeasureGun(struct sbGunActorState *gun, struct sbShipActorWork *work);
int navalGunBears(struct sbGunActorState *gun, struct sbShipActorWork *work);
void navalTurnGun(struct sbGunActorState *gun, struct sbShipActorWork *work, int lays);
/* actor_burst_and_ship_projectiles.c */
void navalPlaceShell(int target, int frames, int hits, const int *barrel, float *start, float *offset, float *end, int *rotation);
/* sb_menu_status.c */
void navalLoadShips(void);
/* sb_control.c */
void navalBeginOrders(void);
/* sb_scene.c */
void navalSetPhases(void);
int navalTempo(int frame);
void navalNextTurn(void);
void navalTellScript(void);
void navalWaitForOrders(void);
/* sb_exchange_presentation.c */
void navalSetCommands(void);
void navalSetResults(void);
void navalForgetBattle(void);
void navalSetStates(int side);

#endif
