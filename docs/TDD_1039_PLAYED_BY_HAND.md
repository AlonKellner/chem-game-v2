# TDD 1039: played by hand, by text (Stage 1039)

The user (2026-12-23, 19:15): "I want to add screen gestures to
the headless CLI. This way, we can let sub-agents playtest stuff which interacts with actual screen gestures rather than
high level actions. This is more realistic and tests our accessibility capabilities, because I expect that by using the
CLI, all expected visual interactions and gestures will be accessible enough to correctly play the game without actually
seeing it."

The design was asked of the inbox before it was built (question 877): yes, and the first choice in each of four. Internal
names are never told; painted words in no element are not told, and are counted for the makers; the hand moves as a
person's; and the order of section 6. It added that what the pointer reaches and the keys do not is a finding too.

## 1. What it is

A second way to play by text (GAME_SPEC §13.21), beside the named one, which stays as it is: `chem_tool play ID --hand`,
`tools/play.py open ID --hand`. The player sends what a hand does, at places on the screen, and is told what a screen
reader would tell. There is no name to act on.

What the named player does for its player, and the hand does not:

- it finds an element by its internal name (`report:3:0`, `valve:burner@0.5`);
- it goes by a shut panel's booknote to a control behind it (`TextPlayer::reach`);
- it gives the words painted on the screen (`read`), which are in no element.

## 2. The commands

Places are pixels of the 1920 x 1080 screen, 0,0 its top left.

| Line | What the hand does |
|---|---|
| `move X,Y [X,Y ...] [in S]` | the pointer to a place, or along a path through places; S seconds, or a hand's own time for the distance |
| `press [right]`, `release` | the button down, or up, where the pointer is |
| `click [right]` | `press`, a tenth of a second, `release`: where the pointer is, with no place of its own |
| `wheel up\|down [N]` | N notches where the pointer is |
| `pan DX,DY` | two fingers on the pad (or the middle button held): the bench's view moves |
| `type TEXT`, `key NAME` | the keys, as in the named mode; `menu` and `view` added to both, which the game's keyboard has |
| `wait S` | the hand still, the clock running; ends early at a step passed or a notice |
| `screen [X,Y,W,H]` | every element of the tree, or those in a part of the screen |
| `here` | what is under the pointer |
| `report KIND: TEXT`, `help`, `quit` | as in the named mode |

A drag is `press`, `move ... in S`, `release`: three things a hand does, and each is answered, so a player can stop halfway.

## 3. The answers

An element is told as a screen reader tells it (`a11y::spoken`: its label, role, value and state), then its place:

    button "light", at 1532,410, 96 by 28
    slider "valve", 50 % open, at 1480,366, 220 by 18
    item "jar, beaker", in your hand, at 640,512, 80 by 96
    button (no name), at 1500,700, 40 by 24

The place is the element's middle, of the part of it on the screen.

- **No internal name is ever said.** An element with nothing to call it is told as "(no name)": for the player what it is
  to a blind one, for us a finding.
- **After each gesture**: what the screen said aloud, its notice or refusal, what came, changed and went (each with its
  place), and last the pointer: `The pointer is at 1532,410, over button "light".`
- **`screen` begins with what does not move**: the step's card in full, then the regions from the top left. The bench is
  told by its place, its squares across and down and a square's size in pixels.
- **What is painted and in no element is not told.** The report for the makers counts it (section 5).

## 4. The hand

- **One way in**: `Ui::pointer`, `Ui::key`, `Ui::zoom` and `Ui::frame`, a frame a sixtieth: the calls the Godot host makes.
  Its journal replays as any play's (D9).
- **Its reaches** are those of Stage 779's test hand (`native/tests/game/test_card_hand.cpp`): a minimum-jerk reach, a small
  overshoot and back, a slight bow, ending on the place asked. The time is Fitts's law of the distance and the size of what is there,
  or the player's `in S`. The same play is the same frames: the bow and the overshoot come from the count of actions.
- The path is put in the lab (`lab/hand.hpp`: places in, a pointer a frame out), so the test hand can use it too once 779 is
  on main. This stage takes nothing from 779's branch.

## 5. The makers' side

The player's report says what the player told. The game can say more by itself, with no player: at each step of an
experiment, what a hand mode could not tell.

- an element with no label but its internal name's words;
- a slider with no value, a chip whose choice has no state;
- words painted on the screen that no element holds;
- a place where a press does something and the tree has no element.

`chem_tool play ID --gaps` lists them; a ctest holds the count, so it only falls. Each kind has its self-test.

## 6. Stages

| Stage | What | Its tests |
|---|---|---|
| 1039 | the hand's paths, the mode, its commands and answers, `play.py --hand` | a robot that reads only the answers' text plays `fizz` to its end; no answer holds an internal name; the element told under the pointer is the one a press there reaches; the journal replays |
| next | the gaps, listed and held | a tree with a label, a value or a state taken out, each found |
| then | a round of plays: the same weak player on the same experiments, named and by hand | each place the hand fails and the name does not is a finding, sent to the inbox |

No behaviour of the lab changes and no record moves.

## 7. The size of the screen

The inbox asked for the screen's size as an option, since layout bugs hide at other sizes. There is none to choose: the
game lays itself out on 1920 x 1080 always, and the host stretches that picture to its window
(`engines/godot/project.godot`, `window/stretch/mode`). Another size would only multiply the player's numbers. The option
is left out until the layout itself depends on the size.

## 8. Who else

- **Screen** owns the element tree. Its next stages mend the wrong names and the report chips' missing state: this
  stage shows such things and mends none.
- **Dev**: Stage 1025 changed `text_player.cpp` (a plunger by value). The hand goes in its own file.

## 9. What was found building it

- `fizz` is played to its end from the answers' text alone (`test_hand_player.cpp`).
- `Ui::name_at` names what a tutorial's gesture can name, so nothing in the menus. Where it names nothing, or no bench is
  on the screen, the player is told the smallest element the pointer is in. Held to the buttons, things and rows of
  `titration`'s bench and of the experiments' list (30 of each at most), each pointed at in its middle.
- Two gaps of the element tree, met in the first four gestures, for the next stage's list: the clock's slider has no label
  ("slider (no name), 1x"), and a thing in the hand is told at the place it was taken from, not at the pointer.
