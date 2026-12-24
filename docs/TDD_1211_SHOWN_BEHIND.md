# TDD 1211: a shown window opens behind and out of focus

The user, 2026-12-24, through the inbox: "Someone is running tests which pop up windows. [...] This is fine if this is
temporary, but I don't want routine tests which pop up windows into focus and disrupt my work." The inbox: put the
no-focus default in the shared launcher, so every windowed Godot run gets it; a real window, where one is needed, opens
unfocused and behind the user's work.

## What already held, and what did not

Since Stage 516 every Godot a tool runs under `tools/slots.py gpu` is `tools/quiet_godot.py`'s: `quiet_godot.m`, loaded
into it, never puts its window on the screen and stops every activation. The windows the user saw were Stage 1193's
minimise probe: run by hand outside `slots.py` (the rule's one way past it), and asking System Events to show the game
and bring it and Finder to the front, which no library inside Godot can stop. Those were one-offs, and are named so
(`make minimise-probe`, never a gate's).

What did not hold was `GPU_WINDOW=1`, the shown one-off: it was the real Godot, whose macOS host activates the
application whenever it shows its main window (`DisplayServerMacOS::show_window` calls `activateIgnoringOtherApps:YES`
whatever `display/window/size/no_focus` says; `no_focus` only keeps the window from being key; no argument nor `open -g`
stops it; read from Godot's source).

## The change

`GPU_WINDOW=1` loads the library in a second way (`QUIET_GODOT_SHOWN=1`, set by the shim): the window put on the screen
and presented as a player's, but every way to the front (`makeKeyAndOrderFront:`, `orderFront:`,
`orderFrontRegardless`) is `orderBack:`, `makeKeyWindow` does nothing and the application never activates itself. Its
Dock icon stands for a person who wants it. `GPU_WINDOW=front` is the window in front as before, for a person watching
at their asking.

## Tests

`quiet_godot.py --self-test` (ctest `quiet_godot_self_test`) reads the shim: headless first, then `front`, then the
library, then `QUIET_GODOT_SHOWN` for `1`; and `GPU_WINDOW=1` is quieted. It opens no window (a routine test opens none,
behind or not). `--self-test --shown`, a one-off, opens the probe application behind: run once for this stage:

    quiet_godot: shown behind: policy 0 shown 1 active 0 key 0 inherited 0 pictures held arg --audio-driver Dummy --path x

the app in front (VS Code) the same before and after. Its pictures come at the display's pace ("held"), as a player's.
