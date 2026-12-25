# Changelog
There are no prebuilt NROs in any release: each release holds the source and the build scripts. You build the NRO
yourself, from your own copy of the game ([docs/HOW_TO_BUILD.md](docs/HOW_TO_BUILD.md)).

scct-nx starts from [scda-nx](https://github.com/itouchdennis/scda-nx) v0.4.9; its changelog has the history of the
shared code.

## v0.6.0
The render thread has less to do, and the GPU starts on a frame earlier.
- **Vertices go to the GPU once a frame.** A level draws the same buffer again for every light and pass, and each draw
  copied it anew. In the cargo ship's corridor 330 of 2,487 copies a frame are left. A copy is made again as soon as the
  game locks the buffer or waits for a fence, which it does before it writes over anything it has drawn.
- **Less checking of textures.** One that has not changed for a while is looked at in samples, and as a whole every
  eighth frame; before, all of them were read every frame. Constants a draw shares with the one before it are not sent
  again.
- **The GPU gets the scene before the port asks the display for an image,** not after it.
- **How much it brings:** on a Switch OLED the render thread takes 13% less time for each draw (10.8 to 9.4
  microseconds, both ways in turn in one session over several scenes). That helps where the render thread is what
  limits the frame rate. In the heaviest scenes it is the GPU, and those run about as before.
- **Checked** by comparing every copy used again with the game's memory: about 23 million over eleven missions, none of
  them wrong.
- **For testing:** the log of a run with `profiling` on has the GPU's time for each frame, what it waited for, and the
  clocks. `SCDA_REUSE=0` (Linux) turns the reuse off.

## v0.5.0
The speed work of Double Agent v0.5.0, carried over to Chaos Theory.
- **Faster game code.** The game's own code is what limits the frame rate in busy scenes, and the reworked recompiler
  makes it cheaper to run.
  - The game's registers and its floating point stack are plain local variables now, instead of memory written and read
    back around every step. The recompiler follows them through all 30,000 functions of the game and passes on only what
    a function really uses: about 104,000 of 158,000 register saves are gone.
  - The game's vector arithmetic runs four lanes at once instead of one after the other.
  - The lock around the Direct3D calls costs far less, and waits for something that is free no longer allocate memory.
- **Dense smoke, fog and snow cost less.** While a frame has many layers of them over one another they are drawn at half
  the resolution and laid over the picture along the edges of what stands in them; everything else stays at the full
  resolution (seen and measured in Double Agent's snow storms).
- **No more stops for the exposure.** The game reads the picture's brightness back to adapt to it. With the GPU busy the
  port could stop everything until the GPU was done; now a finished copy is always there.
- **How much it brings:** in the cargo ship's corridor from v0.4.1 the game's thread has 4% less to do a frame on the PC
  (6.42 to 6.19 ms). On the Switch it was played on an OLED and ran smoothly, in a build with a recorded profile (next
  point); there is no like for like measurement of the Switch yet.
- **For your own builds:**
  - The first build after this update makes all of the game code again and takes as long as a first one.
  - `SCDA_PGO` (`switch/build.sh`, `cmake/portable.cmake`) optimizes the game code with a profile you record on Linux. It
    is off by default, and no profile is shared: it is made from the game.
- **For testing** (Linux): `SCDA_CONSOLE="6:open 07_Battery"` runs a console command six seconds after the start,
  `SCDA_DRAW_PIXELS=n` logs the pixels each draw paints in every nth frame, and `SCDA_SOFT=0` turns the half resolution
  layer off.

## v0.4.1
Higher frame rates where a scene draws a lot.
- Rooms and corridors with many lights run faster on the Switch: a corridor on the cargo ship with about 2700 draws a
  frame went from 28 fps to 32-33 fps (Switch OLED, CPU above 1600 MHz).
- Each draw now sends only the shader constants it reads instead of about 5 KB every time, and the memory they are
  streamed through is twice as large (64 MB): it was full in less than two frames, and the renderer stopped to wait for
  the GPU in the middle of a frame.
- Handing the game's graphics state to the render thread takes less work for each draw.
- What limits the frame rate in such scenes now is the CPU speed. If you use an overclocking tool, a higher CPU clock
  helps there.

## v0.4.0
Faster level loads, the dialogue easier to hear, the clocks left to you and the fourth core.
- Level loads about three times faster on the Switch (the cargo ship 65 s, now about 20 s): the loading screen's
  frames no longer wait for the frame rate cap while they hold the lock the loading thread needs for each piece it
  loads.
- The game's look ups of its text files (thousands while a level loads, most of them missing) no longer each ask the
  SD card: the answers are kept until the game makes, renames or deletes a file.
- DIALOGUE BOOST in RECOMP OPTIONS (`dialogue_boost` in `scct.toml`): the dialogue, which the game plays on the
  centre channel alone, raised by 0 to 12 dB, +6 dB by default; interrogations were drowned by the ambience.
- The clocks are left to the system or your overclocking tool by default (`cpu_clock = 0`, CPU CLOCK "SYSTEM"); before
  the port held the CPU at 1020 MHz. A `scct.toml` from an older version keeps its `cpu_clock = 1020`: set it to `0`.
- Started through a HOME menu forwarder, the threads without a core of their own also run on core 3
  (`SCDA_CORE3=0` keeps cores 0 to 2); started from the Homebrew Menu it stays at cores 0 to 2.

## v0.3.0
The port's settings in the game's own options menu, and gyro aiming.
- The settings in the game's options menu, as in Double Agent: Options > Recomp Options and Options > Controller,
  each with its sections, A lists a row's values (B goes back), Left and Right step them, a button row rebinds.
- The overlay's rows change with the D-pad's left and right, and A lists their values. The overlay is off now that
  the game's menu has the settings: `settings_overlay = true` in `scct.toml` turns it on.
- Gyro aiming and the stick's horizontal and vertical sensitivity, on the player camera as in Double Agent, and
  while aiming (the gun raised, the sniper scope) their own sensitivities and, if asked for, the gyro alone.
- The options list's entry is RECOMP OPTIONS, one line in each language.

## v0.1.1
The first release (v0.1.0 was never released). On the Switch the game runs from the menus through the briefing into
the first mission.
- `sc3.xbe`, the campaign, recompiled: the XDK functions and data the host replaces or reads found by their code in
  Double Agent's, which uses the same XDK.
- Boots on Linux with Vulkan to the title screen.
- Kernel: a set auto-reset event goes to the thread waiting for it, as on the Xbox; Chaos Theory's loading screen
  otherwise kept the level from ever loading.
- Its own folder on the Switch, `sdmc:/switch/scct/` (`scct.nro`, `scct.toml`), beside Double Agent's.
- The builders (Docker for Windows and Linux, `build-nro.sh` for Arch) and the guides for Chaos Theory.
- Files: the SD card's open files no longer run out: the handles of one file share one stream (the autosave after
  the briefing crashed).
- The settings panel as an overlay: L + R + D-pad right on a controller (F10 on a keyboard) opens it, B closes it.
  Display, graphics, general and controller settings as Double Agent's, the frame rate counter, and the controller's
  buttons rebound by the Xbox controls; what needs Double Agent's game patches (field of view, gyro look, stick
  sensitivity) waits for Chaos Theory's own.
