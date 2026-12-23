# Naval Battles: ship battles between people

A mode of the port's own: two captains, each with a New 3DS (or a PC build), fight one of the game's ship battles
against each other, over the internet or side by side. The title menu's third option opens it. The game's story is not
touched: nothing here reads or writes the party, and a saved game is only read, to know which ships its captain has met.

This file is the design. "State" at the end says what is built and what was checked.

## What a match is

- Two captains, one ship each. Both plan a turn at the same time, without seeing the other's orders; then both watch the
  same turn happen, each from the deck of their own ship.
- A turn has four phases. In each phase each ship does one thing.
- A match lasts 5 to 10 minutes: at most 12 turns, and from the 8th on every hit does more damage.

### Orders

| Order | What it does | Cost |
|---|---|---|
| Cannon | fires in its phase | spirit, by the weapon |
| Gun battery | fires in its phase and again in each phase left of the turn, weaker each time | spirit, once |
| Torpedo | launched in its phase, hits in a later one the captain chooses, one to three phases after, in the next turn too; strong | spirit |
| Great cannon | one shot, very strong, only in a phase whose wind allows it | most of the spirit |
| Guard | halves what hits in this phase | none |
| Focus | gives spirit | none |
| Repair | gives hull back; three a match | spirit |

A ship has the weapons its class has in the game (one to four), so not every ship has every order.

A torpedo's reach is the story's: its table runs over two turns, and most of its torpedoes go two or three phases. One
launched near the end of a turn hits in the next, together with what its ship does in that phase. A torpedo that hits in
its own turn is a surprise; one for the next turn is seen: when that turn is planned, both captains know in which phase it
hits, and a guard there halves it. So it buys a strong blow that costs the next turn no spirit and no phase, and it makes
the other captain guard where I say. In the last turn there is no next one, and a torpedo has to hit in it.

What the story's battle has and this one does not: a battery may go on into the next turn and is paid for each phase it
fires (`sbMenuStepWeaponBurstEndColumn`); here it ends with its turn, is paid once and wears out. Nor are there magic,
items other than the repairs, or the crew's abilities.

### The wind chart

Each turn has a chart: for each phase, how likely each side's shots hit and how much they hurt. It comes from the match's
common seed, so both consoles have the same one, and over a turn neither side is favoured (what one side gains in a phase
it gives back in another). Both captains see the whole chart while they plan. That is the game: the phases where I hit
well are the phases where a careful rival guards, and the phases where I am exposed are the ones where the rival fires.

The next turn's chart can be looked at too, by both, since a torpedo may be aimed there.

Torpedoes and batteries bind a phase to a later one, focus and guard cost a phase, and the great cannon needs spirit saved
over turns, which the rival can see on the gauge. There is always something to read in the other captain.

### Ships, and what a captain may choose

- A ship is unlocked by meeting it in a saved game: the captain's own ships once they have sailed them, a rival ship once
  it has been beaten. A ship not met yet is a silhouette with "???" for a name. Nothing says how many are left or where.
- A guest (no saved game) gets a loan ship and the plain rival classes that the first hours of the game show.
- A captain who does not mind can turn on "show every ship", behind a question that says it gives the story away.
- What the other captain chose is shown by its name only if this console's captain has met it; else as "unknown ship"
  until the battle starts, with a warning before a room that allows it.

**Fair duel** (the default) brings all ships to one weight: hull, power and defence are drawn together (each figure to the
power 1/4 of its ratio to the middle ship), then a handicap on the hull, found by playing thousands of matches between
planners in the test program, makes every ship win about half. **Free battle**, with the game's own figures,
is designed and not built: the menus offer the fair duel only.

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
  Who sails?      a saved game (its ships) | a guest
  How to meet?    Harbour room | Direct course | Side by side | Practice
  Host or join    host: a code to say | join: the code to enter
  The dock        both captains' ships, the rules (host), ready
  Battle
  Result          again | another ship | leave
```

B always goes back one step; leaving a room asks first. Practice is the same battle against a planner of the console's
own ("the harbour captain", calm to fierce), without a link: to learn the orders alone.

The rule is one for all the screens: **choose below, see above**. What can be pressed is on the bottom screen, by touch or
by buttons; the top one explains or shows what is chosen.

| Screen | Top (400 x 240) | Bottom (320 x 240) |
|---|---|---|
| Who sails? | the captain's card: level, place, time, the ships to choose from | the saved games and "guest" as plates |
| How to meet? | a picture of the way and what it needs | four plates, each with its small picture |
| Host | the code, large; "waiting for a captain" | the same code; cancel; direct: "their code..." |
| Join | the stones or letters entered so far | the stones or letters to press; erase, sail |
| Dock | both ships over the clouds, names, readiness | the ship and its figures, the rules or the rival's temper, phrases, ready |
| Battle, planning | the scene; a plate for each captain: name, hull, orders in | the order table (below) |
| Battle, watching | the scene, whole | both hulls and what each ship did, written as it is seen |
| Result | who won, turns, hulls, damage | once more, another ship, phrases, leave |

### The order table

```
+----------------------------------------------------------+
| TURN 3        0:42        SPIRIT  ########----  18/30    |
|        |  I       |  II      |  III     |  IV      |     |
| wind   |  ^ 90%   |  = 60%   |  v 40%   |  ^ 80% ! |     |
| mine   | [cannon] | [guard]  | [torpedo--------->]       |
| threat |  v 40%   |  = 60%   |  ^ 90%   |  v 50%   |     |
|----------------------------------------------------------|
| (cannon) (battery) (torpedo) (great) (guard) (focus) (+) |
| Main cannon - 4 spirit - fires in this phase      [SEND] |
+----------------------------------------------------------+
```

Touch a phase, touch an order; or drag the order onto the phase. A torpedo then asks for the phase it hits in, with the
numbers of each: left and right go on into the next turn, whose winds then take the columns' place on a blue ground, and by
touch the SEND plate becomes "Next turn" and "This turn". The line at the foot always says what the thing under the stylus
does, with this turn's numbers. The spirit gauge shows what is left after the orders placed. Buttons: left and right the
phase, up and down the order, A places, B takes back, X sends; L or R, or a touch on "Turn", looks at the next turn.

A torpedo of the turn before has the right side of its phase's cell: this captain's in a green frame, the other's in a red
one, blinking, with a number when there are more. A turn in which one comes begins with that at the foot, in red.

A turn's clock is 60 seconds; phases left empty are Focus, which the table shows as a faint token in them.

### Quick phrases, not chat

Eight phrases, no typed text: nothing to moderate, nothing to translate, works in every language.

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

### The match over the link

Every message starts with its kind. Figures are little-endian.

| Message | From | Holds |
|---|---|---|
| HELLO | both | the protocol's version, the rules' version, the captain's name |
| ROOM | host | fair or free, the clock, which ships are allowed |
| SHIP | both | the ship, ready or not |
| SEED_HASH, SEED | both | first the SHA-256 of 16 random bytes, then the bytes: the match's seed is made from both |
| ORDERS_HASH | both | the SHA-256 of this turn's orders and 16 random bytes |
| ORDERS | both | the orders and the bytes, sent only once the other's hash is here |
| STATE | both | the SHA-256 of the match's state after the turn |
| PHRASE | both | a quick phrase |
| AGAIN, LEAVE | both | |

Neither side can see the other's orders before its own are fixed, or choose the luck. Both compute the whole turn from the
same orders with integers only (`port/host/naval_rules.c`), so nothing about results is ever sent, only compared: if the
two STATE messages differ the match ends without a winner and says why.

A captain whose connection drops has two minutes to come back; what was sent meanwhile arrives then. The log of a match
(seed, ships, orders) is a few hundred bytes and rebuilds all of it: what replays, spectators and a captain whose program
closed can be sent later (not built).

## In the game's engine

- The battle runs in one of the game's own ship battle scenes, its script and cameras included. What the engine asks its
  simulation for each phase (`sbPrepareExchangeResults`) is answered with the turn already computed. The game's own
  arithmetic, its random numbers and its writes to the party do not run.
- The scene's script decides its events by the hulls and the turn it is told. In a match it is told full hulls until the
  end, so that no scene of the story starts in the middle.
- All the game's ships are one kind of object (`sb_ship00`) with their guns, rudders and windows attached by number, the
  captain's with number 0 and the rival's with 9000. An arena can therefore hold any two: the ship's objects are taken
  from the scene that has it and renumbered.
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
| Rules, 22 ships | `port/host/naval_rules.c`, `naval_ships.c` | `tools/naval/rules_test.c`: 3,000 matches, the same result in 32 and 64 bits, each torpedo hitting or missing once, in its phase; between planners every ship wins 48 to 53% (240 matches a pair), and one that aims into the next turn 52% against one that does not |
| Saved games, which ships were met | `naval_saves.c` | `test_saves.sh`: damaged and noisy cards; a real save from the first hours. Not a save from late in the story |
| Link: relay, direct, near | `naval_link.c`, `relay.py` | `test_link.sh`: 19 cases with loss, repeats, cuts, restarts, wrong input; all on one computer, not across two routers |
| The match over the link | `naval_session.c` | `session_test.c`, and the game itself: up to five battles running in each of the three ways, the same states on both sides |
| The battle in the engine | `naval_battle.c`, `port/guest/naval/` | looked at, turn by turn; eight ship battles of the story, their turns played up to a defeat, and its demo, opening and first rooms draw the same pictures as before (not compared: the captain's own guns, a victory) |
| Title option, menus, order table | `naval_menu.c`, `naval_table.c`, `naval_screen.c` | every screen looked at; by touch and by buttons |

On the New 3DS (2026-12-23):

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
- What differs from a PC's network: a connection on its way answers -26 to `SO_ERROR` (`relay_connected`), and addresses are
  8 bytes long (`udp_receive`).

Not tried on it: two consoles, two routers, the installed title, a console without Wi-Fi.

Not built: the free battle, the 3DS's local wireless (`uds`; the PC's form of "side by side" uses the local network), a public relay, more
than two captains, coming back into a match after closing the program, translations of the mode's own text.

### Trying it on a PC

`bash tools/naval/two.sh [CARD]` opens two copies in two windows with a relay of their own. Settings for one copy:

| Setting | Meaning |
|---|---|
| `SOAL_NAVAL_RELAY`, `SOAL_NAVAL_STUN` | HOST:PORT of the relay and of the STUN server |
| `SOAL_NAVAL_NAME` | the captain's name; on the 3DS the console's owner |
| `SOAL_NAVAL_MENU=0` | no third option in the title |
| `SOAL_NAVAL_SONG=NNN` | one song for every screen, the disc's bank `m0NNN` |
| `SOAL_NAVAL_PILOT=2`, `SOAL_NAVAL_HULL=PERCENT`, `SOAL_NAVAL_SEED` | testing: orders by the planner, weaker hulls, a fixed seed |
