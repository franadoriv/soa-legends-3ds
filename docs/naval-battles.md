# Naval Battles: ship battles between people

A mode of the port's own: two captains, each with a New 3DS (or a PC build), fight one of the game's ship battles
against each other, over the internet or side by side. The title menu's third option opens it. The game's story is not
touched: nothing here writes the party, and a saved game is only read, to know which ships its captain has met and what they
may put on one.

This file is the design. "State" at the end says what is built and what was checked.

## What a match is

- Two captains, one ship each, prepared before the battle (below). Both plan a turn at the same time, without seeing the other's orders; then both watch the
  same turn happen, each from the deck of their own ship.
- A turn has four phases. In each phase each ship does one thing.
- A match lasts 5 to 10 minutes: at most 12 turns, and from the 8th on every hit does more damage.

### Orders

| Order | What it does | Cost |
|---|---|---|
| Cannon | one volley in its phase | spirit |
| Gun battery | fires in its phase and goes on for one to three phases more, as many as its captain says, into the next turn too | spirit, for each phase it fires in |
| Torpedo | leaves in its phase and hits in a later one the captain chooses, one to three after, in the next turn too; strong | spirit |
| Great cannon | one shot, very strong, never misses; only the six ships that have one in the story, only in a phase whose wind allows it | most of the spirit |
| Spell | a moon's harm, hull given back, or a state; never misses | spirit, and one of the officer's spells |
| Thing of the locker | a bomb, a repair kit, a tonic | none; each has its uses in a battle |
| Mate | what one of the crew can do | spirit; once in a battle |
| Guard | halves what hits in this phase | none |
| Focus | gives spirit | none |

This is the story's ship battle but for its luck and its weight: the same orders, the same things by their own names (read
from the disc), figures of the port's own so that two people meet as equals.

- **A gun fires once a turn.** Four guns are four orders at most; a battery that still fires from the turn before is busy.
- **Batteries are paid for each phase**, as in the story (`sbMenuStepWeaponBurstEndColumn`). A phase pays its own order
  first, then the batteries that go on; one that cannot be paid stays silent in that phase.
- **What comes in the next turn is seen.** A torpedo that hits in its own turn is a surprise; one for the next turn, and a
  battery that goes on into it, lie on both tables when that turn is planned. It buys a blow that costs the next turn no
  phase, and it makes the other captain guard where I say. In the last turn there is no next one.
- **Things never miss, guns may.** Guns do more for their spirit. Armour holds guns and plain bombs back, magic armour holds
  spells and the moons' bombs back, and each class takes more or less from each moon.
- **Officers.** Each phase is given by one of four officers, chosen before the battle: one shoots better, one casts better and
  more often, one covers the ship. Whose phase it is says which orders are best there.

### What lasts on a ship

A state lasts one to four turns, this one counted, and both captains see it. The figures are in `naval_rules.c`.

| State | What it does |
|---|---|
| Stronger, weaker | its hits do a quarter more and it takes a tenth less; the reverse. One takes the other's place |
| Silenced | it casts no spells; one ordered before it was silenced fails and costs nothing |
| Quick | it acts first in every phase and is harder to hit. If both are, the winds say who is first, as always |
| First blow | much more damage and aim, and less taken |
| Sharp | half its hits are critical |
| Thrifty | its orders cost half |
| Second wind | a turn gives it twice the spirit |
| Shell | guns and plain bombs do nothing to it |
| Ward | spells and the moons' bombs do nothing to it |

A guard, a shell and a ward protect from the start of the phase in which they are ordered, whoever acts first: nobody
loses one to the order of acting.

### Preparing the ship

Before a battle a captain chooses what the ship carries, in 23 places: four guns, a figurehead, an engine and a deck, four
things in the locker, four spells, four mates of different posts, and the officer of each phase. There are 117 pieces
(`port/host/naval_gear.c`): the story's guns, parts, ship items, spells that work on a ship, crew and officers.

**Every ship bears the same load, 20, whoever its captain is.** A piece weighs what it is worth: the figures of a piece are
the port's own, and its load comes from playing 720,000 matches between planners with fits drawn by lot and measuring how
much each piece moves the chance to win. So a captain at the end of the story has more to choose from, not more to fight
with, and there is no best fit to copy: each answers another. The cheats of the port's menu do not act in a match; the
equipment they give a saved game opens its pieces as any other would, under the same load. The great cannon weighs nothing: it is the
ship's own, and a ship that has none in the story has none here. Those without are paid for it in their guns.

- **What may be chosen** comes from the saved game, only read: guns, parts and things the captain has had, spells learned and
  officers and crew who have joined. Who has a piece has the lesser ones of its line. A guest has the common pieces, about a
  third. What is not known is not listed: nothing says how much is left.
- **Who does not want to prepare** takes one of the harbour's three fits, made of common pieces and of the whole load:
  *Steady*, *Guns* and *Magic*. A new captain begins with the first.
- **Each ship keeps its fit** in a small file beside the memory card (`naval-fits.txt`), written whole and then put in place of
  the old one. The memory card is never written.
- **The fit is secret until the battle begins.** It travels with the seed's promise (below), and is open to both from the first
  turn on: a touch on "You" or "Foe" shows all that a ship carries and what is left of it. A fit over its load, or with a
  piece in the wrong place, ends the match without a winner.

### The wind chart

Each turn has a chart: for each phase, how likely each side's shots hit and how much they hurt. It comes from the match's
common seed, so both consoles have the same one, and over a turn neither side is favoured (what one side gains in a phase
it gives back in another). Both captains see the whole chart while they plan. That is the game: the phases where I hit
well are the phases where a careful rival guards, and the phases where I am exposed are the ones where the rival fires.

The next turn's chart can be looked at too, by both, since a torpedo may be aimed there.

Torpedoes and batteries bind a phase to a later one, focus, guard and repairs cost a phase, and the great cannon needs spirit
saved over turns, which the rival can see. There is always something to read in the other captain.

### Ships, and what a captain may choose

- A ship is unlocked by meeting it in a saved game: the captain's own ships once they have sailed them, a rival ship once
  it has been beaten. A ship not met yet is a silhouette with "???" for a name. Nothing says how many are left or where.
- A guest (no saved game) gets a loan ship and the plain rival classes that the first hours of the game show.
- The captain is always the person who plays: the name is the console's user name, whatever the saved game. The saved game gives
  only the ships, the pieces and the people; the officers who give the orders keep their own names.
- A captain who does not mind can turn on "show every ship", behind a question that says it gives the story away.
- What the other captain chose is shown by its name only if this console's captain has met it; else as "unknown ship"
  until the battle starts, with a warning before a room that allows it.

All ships fight a **fair duel**: each class keeps its character (hull, armour, magic armour, dodge, spirit, the moons it fears,
the guns it bears) and a handicap on its guns' power, found by the test program's matches between planners, makes every ship
win about half of them. A pair can still be uneven, up to about 75 to 25: some ships are the answer to others, and both
captains see the other's ship before they prepare theirs. A **free battle** with the game's own figures is set aside.

## The two screens

The top screen is the window: what happens. The bottom screen is the captain's table: what I decide. Nothing that needs a
decision is only on the top screen, nothing that moves is only on the bottom one. Every action works by touch and by
buttons.

### Look

Two worlds of the game are used, each where the game uses it:

- **Menus**: the parchment sheet with its torn dark edge, cloth labels with stitches, gold plates with leaf corners, the
  tan box that explains what the cursor is on.
- **Battle**: riveted blue steel, copper rails, green gauges, orange digits.

What the disc has is taken from the disc at run time (the sheets, frames, letters, sounds, fades); what it has not
(the title's lettering, the modes' pictures, the moon stones, the order tokens) is the port's own art in
`port/3ds/naval/`, drawn in the same manner and the same palette. Touch targets are at least 32 x 32 pixels; text on the
bottom screen is at least 8 pixels high; colour is never the only sign (each moon stone has its own shape mark, a wind
colour its own arrow).

### Flow

```
Title:  New Game / Continue / Naval Battles
  Choose a saved game   its ships and pieces | none, a guest
  How to meet?    Harbour room | Direct course | Side by side | Practice
  Host or join    host: a code to say | join: the code to enter
  The dock        both captains' ships, the rules (host), ready
    Prepare       what the ship carries
  Battle
  Result          again | another ship | leave
```

B always goes back one step; leaving a room asks first. Practice is the same battle against a planner of the console's
own ("the harbour captain"), without a link: to learn the orders alone. It has three tempers. The calm one gives a third of its
orders without thinking; the able one takes the best order in each phase; the fierce one sets ten plans of its own against six
that the other captain might make and gives the one that fares best. It knows neither the other's orders nor the luck to come.

The rule is one for all the screens: **choose below, see above**. What can be pressed is on the bottom screen, by touch or
by buttons; the top one explains or shows what is chosen.

| Screen | Top (400 x 240) | Bottom (320 x 240) |
|---|---|---|
| Choose a saved game | the captain's name; the saved game's level, place and time, the ships to choose from | the saved games and "guest" as plates |
| How to meet? | a picture of the way and what it needs | four plates, each with its small picture |
| Host | the code, large; "waiting for a captain" | the same code; cancel; direct: "their code..." |
| Join | the stones or letters entered so far | the stones or letters to press; erase, sail |
| Dock | both ships over the clouds, names, readiness | the ship, its figures and guns; prepare, the rules or the rival's temper, phrases, ready |
| Prepare | the ship's figures and how they would change; what the piece is, in the port's words; the load | six drawers of places; for a place, the list of its pieces with their load; the fits; done |
| Battle, planning | the scene; a plate for each captain: name, hull, what lasts on the ship, orders in | the order table (below) |
| Battle, watching | the scene, whole | both hulls and what each ship did, by its name, written as it is seen |
| Result | who won, turns, hulls, damage | once more, another ship, phrases, leave |

### The order table

```
+----------------------------------------------------------+
| TURN 3        0:42        SPIRIT  ########----  18/30    |
|        |  I       |  II      |  III     |  IV      |     |
| you    |  ^ 90%   |  = 60%   |  v 40%   |  ^ 80% * |     |
| states | [cannon] | [guard]  | [torpedo  >IV]      |     |
| foe    |  v 40%   |  = 60%   |  ^ 90%   |  v 50%   |     |
|----------------------------------------------------------|
| (guns) (great) (guard) (focus) (magic) (locker) (crew)   |
| Guns, phase I (NAME): 4 ready                     [SEND] |
+----------------------------------------------------------+
```

A ship may have twenty orders to give, too many for one row. So the row holds the seven kinds, always in the same places,
and four of them are drawers: a touch opens one over the row and the foot, with four large plates.

```
|----------------------------------------------------------|
| [gun 1   82% about 1300  -4] [gun 2  79% about 1200  -5] |
| [gun 3   no spirit       -3] [gun 4  within 2 phases -8] |  (back)
+----------------------------------------------------------+
```

- A plate says what its order would do **in the phase chosen**, with what the orders before it change (a boost, a state, the
  officer), what it costs and what is left of it; or, in red, the one reason why it cannot be. The winds and the four phases
  stay in sight and can still be touched.
- Touch a phase, touch a kind, touch a plate: three touches at most, and the table goes on to the next empty phase. Or drag
  a plate, or a guard, onto a phase. A gun ordered already moves, since it has one order a turn, and its plate says from where.
- A torpedo then asks for the phase it hits in and a battery for the last it fires in, with the numbers of each: left and
  right go on into the next turn, whose winds take the columns' place on a blue ground; by touch the SEND plate becomes "Next
  turn" and "This turn". The spirit gauge follows.
- A phase that is chosen again tells what its order will do; touched once more, it gives it back.
- What comes from a phase before has the right side of its cell: torpedoes that hit, batteries that go on; this captain's in a
  green frame, the other's in a red one, blinking. A turn in which a torpedo comes begins with that at the foot, in red.
- An empty phase is Focus; the table shows it as a faint token with the officer's name.
- An order that has become impossible (its spirit went into an earlier one) is marked "?!", and SEND asks once before it goes.
- What lasts on each ship is at the left, own above, and on the captains' plates of the top screen.
- Buttons: left and right the phase, up and down the kind, A opens and places, B takes back or closes, X sends; L or R, or a
  touch on "Turn", looks at the next turn, and in a drawer goes to another phase. START and Y: phrases, both ships, surrender.

A turn's clock is 90 seconds.

### Quick phrases, not chat

Eight phrases, no typed text: nothing to moderate. Only the phrase's number is sent, and each captain reads it in the language of
their own console.

### Languages

The mode speaks the language the game runs in: English with the American text, and English, French, Spanish or German with the
European disc's pack. The names of ships, guns, things, spells and people are the disc's own in that language; the rest is the
port's:

- `port/3ds/naval/words.txt` has every text in the four languages, under the room it has on its screen (`@36x2`: two lines of 36
  letters). The code asks for a text by its English (`naval_word`, or `NAVAL_SAYS` in a table), whole sentences with their figures,
  never pieces of one.
- `tools/naval/words.py` checks it and makes the program's table at each build, which stops if a text is missing or no longer used,
  if a translation's figures differ from the English's, if it does not fit its room, or if it has a letter the port's font does not draw.
- The big letters come from the European disc's font when the pack is there. The result's word (`word-victory-es.png`...) and the
  title's option (`title-naval-es.png`...) are pictures, one for each language.

## Meeting

All three ways are offered, and the captain chooses.

| | Harbour room | Direct | Local wireless |
|---|---|---|---|
| What is said to the friend | 6 moon stones | 12 letters and digits | nothing: the ships near are listed |
| Goes through | a small relay | from console to console | the consoles' own radio |
| Works behind any router | yes | about 7 to 8 in 10 | not needed |
| Needs a service | the relay | a public STUN server, only to know one's address | none |

A failed direct meeting says so and offers the harbour room, keeping the ship and the rules.

### The link

`port/host/naval_link.h`: whatever the way, the match sees one thing, messages in order and none lost, of at most 1,000
bytes. Nothing blocks; it is polled once a retrace.

- **Relay** (`tools/naval/relay.py`): WebSocket, one binary frame a message, because that is what the cheap places to host
  it later speak. It knows rooms and forwards bytes; it does not know the game. A room lasts while someone is in it and at
  most two hours. No accounts, no names kept, nothing written to disk.
- **Direct**: UDP. Each side asks a STUN server for its address, which is the code: address, port and a check, 60 bits in
  12 characters of a 32-letter alphabet without I, L, O and U. The guest enters the host's code and both send until they
  hear each other; when only the guest's packets are refused, the host is asked for the guest's code too, which opens the
  host's router. Order and repetition are done here (a sequence number, the last one received, a repeat every 200 ms).
- **Local**: the 3DS's local wireless (`uds`), the same packets as direct. On a PC, broadcast on the local network.

### The harbour

The harbour room needs a relay that both consoles know. A build is given one (`make-cia --server HOST[:PORT]`, the same option in
`cia.py` and `run.py`, `tools/3ds/harbour.py`), else takes the first line of `port/3ds/naval/server.txt`: the project's own
public harbour, `soal-harbour.soa-legends-3ds.workers.dev`, which is `tools/naval/worker/` on Cloudflare's free plan
(`--server none`: no harbour). `SOAL_NAVAL_RELAY` in `sdmc:/3ds/soal/choices.txt` comes after both. The port may be left out:
7465, or 80 for an address with a scheme and at `.workers.dev`. A game with none shows the room's plate dimmed, "closed", and
says why above; the other ways do not need it.

`harbour.cmd` and `harbour.sh` open one; README.md says how to use them. Two programs speak the same protocol and pass the same tests:

- **`tools/naval/relay.py`**: Python's standard library only, on any computer. For the internet its TCP port must be reachable.
- **`tools/naval/worker/`**: a Cloudflare Worker with one Durable Object that holds every room in memory. The free plan takes
  it (no card asked for, December 2026): 100,000 requests a day, of which 20 messages received are one and a connection another, and 13,000
  GB-s. Two linked captains say something every four seconds each: a match of ten minutes is some 400 messages and 2
  connections, 22 requests, so about 4,500 such matches a day. One object awake all day takes 10,800 GB-s. Past the day's share
  it answers with an error until midnight UTC and nothing is charged. The consoles speak plain `ws://` to its port 80, which a `workers.dev`
  address takes; a domain of one's own may insist on `https`, which they do not speak.

| Limit | Value |
|---|---|
| Rooms open, and of one address | 500, 32 |
| Connections, and of one address | 1,000 (2,000 in `relay.py`), 32 |
| A room lasts | 2 hours |
| A lost captain's place is kept | 2 minutes |
| Wrong codes of one address | 10 a minute, 60 an hour |

What a harbour sees: the captains' names, ships and orders as they pass, and the consoles' addresses. It keeps none of
them. Nothing is encrypted.

### The match over the link

Every message starts with its kind. Figures are little-endian.

| Message | From | Holds |
|---|---|---|
| HELLO | both | the protocol's version, the rules' version, the captain's name |
| ROOM | host | whether ships and pieces not met may be shown |
| SHIP | both | the ship, ready or not |
| SEED_HASH, SEED | both | first the SHA-256 of 16 random bytes and the ship's fit, then those bytes: the match's seed is made from both sides' |
| ORDERS_HASH | both | the SHA-256 of this turn's orders and 16 random bytes |
| ORDERS | both | the orders and the bytes, sent only once the other's hash is here |
| STATE | both | the SHA-256 of the match's state after the turn |
| PHRASE | both | a quick phrase |
| AGAIN, LEAVE | both | |

Neither side can see the other's fit or orders before its own are fixed, or choose the luck. Both compute the whole turn from the
same orders with integers only (`port/host/naval_rules.c`), so nothing about results is ever sent, only compared: if the
two STATE messages differ the match ends without a winner and says why.

A captain whose connection drops has two minutes to come back; what was sent meanwhile arrives then. The log of a match
(seed, ships, orders) is a few hundred bytes and rebuilds all of it: what replays, spectators and a captain whose program
closed can be sent later (not built).

## In the game's engine

- The battle runs in one of the game's own ship battle scenes, its script and cameras included. What the engine asks its
  simulation for each phase (`sbPrepareExchangeResults`) is answered with the turn already computed. The game's own
  arithmetic, its random numbers and its writes to the party do not run.
- A spell, a thing or a mate is shown as the story shows it: the turn's result carries the game's own number of it, and the
  engine picks its animation, its name and its effect. Each phase of one's own is played by the officer chosen for it.
- **The great cannons.** The story tells each of the six in the script of the scene its ship fights in, and the engine only asks
  the running script for it. A match's scene knows one of them at most, so the scripts of both ships' own scenes are kept
  beside it (`port/guest/naval/naval_special.c`, at most 270 KB each) and what is asked for goes to the script of the ship
  that fires. Where a ship has changed sides, the numbers of the two ships and of their pieces are changed in its script and
  in its effects' file.
- **The guns** (`port/guest/naval/naval_guns.c`). The story lays a gun on the place where the rival is when it fires, and its
  shell on the one where the rival will be; one whose stops or fixed mount do not let it turn that far fires all the same. So
  half the shells of the story leave more than 13 to 30 degrees beside the barrel, some up to 125 (eight of its battles).
  In a match a gun follows the place where its shell and the rival will meet, only the guns of a battery that bear on it fire
  (at least the best one), a shell strikes the hull and not a corner of the box around it, and what misses passes near. The
  result is decided before and does not depend on any of it. Measured with every ship (20 matches): half the shells within 1
  to 9 degrees, 11 at most, and between two of the greatest side by side 15 and 20. The story's battles are as they were.
- What lasts on a ship is given to the engine's own state counters before each result, so its icons and glows are the game's.
- The scene's script decides its events by the hulls and the turn it is told. In a match it is told full hulls until the
  end, so that no scene of the story starts in the middle.
- All the game's ships are one kind of object (`sb_ship00`) with their guns, rudders and windows attached by number, the
  captain's with number 0 and the rival's with 9000. An arena can therefore hold any two: the ship's objects are taken
  from the scene that has it and renumbered. The captain's is the first the engine lists wherever it was loaded from
  (`sbRegisterShipTask`): guns, courses, cameras and shells go by that place, and with the rival first each gun stood on
  the other ship.
- What says who does what goes to the edges of the wider picture, 10 of the console's pixels from them, as the captains'
  plates: the ships' panels with their hulls and all that jumps on them, and the names of what each does, whose number
  stands beside the name instead of over its end (`sb_status_panel_and_impact.c`, `sb_hud_panels.c`). The story's own ship
  battles have it too.
- Each captain is number 0 on their own console. The rules know only side A (the host) and side B.

## More than two

The room and the relay take four captains and spectators from the start. The battles planned for them: fleets (two
against two, each pair sharing one ship: one steers the guns, the other the hull) and a ladder in one room (the winner
stays). Neither is built.

## State

Built, tried on the PC (two copies of the game against each other on one computer) and on a New 3DS (against the PC, on
one home network with a relay of its own).

| Part | Where | Checked how |
|---|---|---|
| Rules, 22 ships, 117 pieces | `port/host/naval_rules.c`, `naval_ships.c`, `naval_gear.c` | `tools/naval/rules_test.c`: 3,000 matches with fits made by lot, the same result in 32 and 64 bits and on an emulated ARM; what was sent into the next turn comes once, in its phase; hulls, spirit, uses and spells add up; the harbour's fits have the whole load and only common pieces. Between able planners every ship wins 46 to 54% (240 matches a pair), between fierce ones 44 to 57% (60 a pair; the ships with a great cannon above the half); the harbour's fits win 46 to 54% against each other |
| The practice rival | `naval_rules.c`, `naval_plan` | the calm one beats the able one 29 times in 100 and the fierce one 19; the able one beats the fierce one 35 (1,500 matches a pair) |
| Saved games: ships met, pieces had | `naval_saves.c` | `test_saves.sh`: damaged and noisy cards; a real save from the first hours. Not a save from late in the story |
| Link: relay, direct, near | `naval_link.c`, `relay.py` | `test_link.sh`: 19 cases with loss, repeats, cuts, restarts, wrong input; all on one computer, not across two routers |
| The harbours | `harbour.cmd`, `harbour.sh`, `relay.py`, `worker/relay.js` | a New 3DS opened a room in `harbour.cmd`'s, its address from the build and from `choices.txt`, and shows the room closed without one; the Docker way and Linux's answered a room. `relay.js` in Cloudflare's own engine on a PC: the link's 8 cases with rooms, and a match of three turns between two copies, the same states. The public one, on its account: a New 3DS and a PC, the same home, a whole match of six turns, the same states; a room opened from the console's menu in a build without `--server`. Not tried: `harbour.sh` on macOS |
| The match over the link | `naval_session.c` | `session_test.c`, and the game itself: up to five battles running in each of the three ways, the same states on both sides |
| The battle in the engine | `naval_battle.c`, `port/guest/naval/` | looked at, turn by turn; before the things and the magic, eight ship battles of the story, their turns played up to a defeat, drew the same pictures as without this work (not compared: the captain's own guns, a victory) |
| Title option, menus, preparing, order table | `naval_menu.c`, `naval_prepare.c`, `naval_table.c`, `naval_words.c`, `naval_screen.c` | every screen looked at; by touch and by buttons; from the title to a battle's end |
| What the things do in the scenes | `naval_battle.c`, `port/guest/naval/` | every item, spell and mate but two used on both sides and looked at: its name, its effect, whom it is on, what it did; shells and wards stopping shots, a silenced spell, a battery that goes on in the next turn |
| The texts in four languages | `words.txt`, `naval_ui.c` | every screen drawn in each language by itself, those of a match between two included, and compared by program: no text over another, past its plate or past the screen; all pieces on all ships (2,574): their figures fit a row of the list and their words the card; then looked at |
| The whole way | all of it | two copies that meet by "side by side" through the menus with buttons only: speaking, preparing, a battle, a surrender, the result, once more. With the European Spanish names the lists and the plates hold them |

The demo, the opening and the first rooms (168 pictures) and two ship battles of the story (52) are byte for byte as without
this work.

On the New 3DS, this version (2026-12-24), in stereo with the slider taken as fully up:

- Four practice matches of four turns each, in which both captains fire their great cannon (the six ships that have one, two
  of them from both sides), beside the same matches on the PC: the same shots, the same harm and the same state after every
  turn. Both eyes looked at every 320 retraces against the PC's pictures of the same moments: each cannon's scene with its
  own ship, the panels and names at the edges, the numbers beside the names. The flash of one of them was cut at the
  console's 4:3 edge: a flat draw that only adds light and lies over that edge now goes on in the wider picture
  (`gfx.h`, `GfxSpan.glow`); in the demo, the opening, the menus and the story's battles looked at, no other draw is such.
- Pace: 57 to 60 retraces a second between small ships, 46 to 60 between larger ones (51 in the mean between the two
  largest; the game's thread is the limit). The sound silent 13 to 70 ms in a match.
- About once a turn one retrace of 100 to 150 ms (once 200): a voice or a sound asked for the first time is looked up in the
  SD card's folders. Only where the disc's files lie on the card, not in the installed title; the story does the same.
- Duels against the PC, both captains by the planner, each with prepared ships: in the harbour room (four turns), by the direct
  course (three) and side by side (two), the console opening each; the same state on both sides after every turn. (The PC
  cannot open a direct course here: its program runs behind an address the console does not reach.)
- The menus by buttons, with a saved game and without: ways, ship, rival, preparing (a gun changed, the load lighter), the
  order table.
- The fierce rival takes 6 ms to give its orders.
- With the build before the great cannons' change: a practice battle to its end (seven turns, victory) and the result. The
  player's card was as before after all of it, byte for byte.

And before it (2026-12-23), with the rules before the preparing, the things, the magic, the crew and the states:

- A battle against the PC in each of the three ways, the console opening the room, and in the harbour room also the PC; one
  or two turns each, the two processors' states the same after every turn. "Side by side" went through a bridge on the PC,
  whose program ran where a broadcast does not reach.
- Torpedoes that hit in the next turn, in stereo, against the PC: four turns with one launched in each from III to II of the
  next, both programs' states the same after each. Three hit in their phase (two halved by a guard), and one of the PC's
  came with its warning and missed. Looked at: aiming into the next turn, both ships' torpedoes on the table, the hit on the
  scene, both eyes. A practice battle of the same build in stereo, without screenshots: 53 to 60 retraces a second, no silence.
- Practice in stereo to its end (7 turns, victory), the result, and once more: 55 to 60 retraces a second.
- The menus: no retrace over 100 ms from the title to the battle. The ships' portraits and the big letters are read by a
  thread while the menu comes in (`port_sys_reader`): on the game's thread they held it half a second, the sound silent.
  Entering the battle holds one of about 400 ms on a black screen, as the story's own ship battles do.
- The music: the crew's meeting (`m0312`) in the menus, the setting out (`m0370`) at the result, the title's own after
  leaving. Asked for once the portraits are read: at the same time, the look-up held the menu's opening 270 ms.
- The title with the European languages, and a player's own card listed and left as it was, byte for byte.
- In Spanish, with the console's user name as the captain's: the title's option, the menus, the ship's preparation, the order
  table, the phrases, a match to its end and its result.
- The dark clouds at the horizon went out for many frames at a time: layers closer together than a step of the PICA's
  depth. The depth is reversed in every ship battle now, the story's too, as on the sky map (`SOAL_PICA_SKY_DEPTH`). Every
  second frame recorded small in stereo, the old depth against the new: under one sky 282 of 1,601 frames without them, in a
  battle of the story (me554a) 30 of 1,351; with the new depth in none. The story's order menu and its layers are whole.
- One piece missing for one frame (a cloud, a rock, a ship's part), five times in the 12,000 frames recorded before with
  either depth: the PICA's fault that made islands vanish on the sky map (`SOAL_PICA_SETTLE`). Four recordings with that setting at 0
  against 8, 6,154 frames: without it a ship's stern broken in 121 frames of one match and a keel in 3 of the story's battle,
  with it both as on the PC.
- The guns: a volley of the two greatest warships, the flashes at the muzzles, the shells straight, the blast on the hull; the
  first two turns' states as the PC's.
- What differs from a PC's network: a connection on its way answers -26 to `SO_ERROR` (`relay_connected`), and addresses are
  8 bytes long (`udp_receive`).

Not tried on it: the texts in French and German (only on the PC), two consoles, two routers, the installed title, a console without Wi-Fi.

Not built: the free battle, the 3DS's local wireless (`uds`; the PC's form of "side by side" uses the local network), more
than two captains, coming back into a match after closing the program.

### Trying it on a PC

`bash tools/naval/two.sh [CARD]` opens two copies in two windows with a relay of their own; each keeps its
fits beside its card. Settings for one copy:

| Setting | Meaning |
|---|---|
| `SOAL_NAVAL_RELAY`, `SOAL_NAVAL_STUN` | HOST[:PORT] of the relay ("The harbour"; none: its room is closed) and of the STUN server |
| `SOAL_NAVAL_NAME` | the captain's name instead of the console's user name (a PC has none: "Captain") |
| `SOAL_NAVAL_MENU=0` | no third option in the title |
| `SOAL_NAVAL_SONG=NNN` | one song for every screen, the disc's bank `m0NNN` |
| `SOAL_NAVAL_PILOT=2`, `SOAL_NAVAL_SEED` | testing: orders by the planner, a fixed seed |
| `SOAL_NAVAL=practice`, `SOAL_NAVAL_SHIPS=MINE,THEIRS` | testing: with `SOAL_SCENE=naval`, a match without the menus; `host` or a code instead of `practice`: over `SOAL_NAVAL_WAY` |
| `SOAL_NAVAL_FITS=MINE,THEIRS` | testing: a harbour fit (0 to 2) or its 23 pieces' numbers joined by "." |
| `SOAL_NAVAL_ORDERS=...` | testing, with the pilot: the orders of each turn, `KIND.WHAT.PHASE` (`port/host/naval_battle.c`); after a "\|" the practice rival's |
