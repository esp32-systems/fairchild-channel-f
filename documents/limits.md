# What it doesn't do

- **No real one was here to compare it with.** It is made from what the ROMs do, the chips' manuals, and other emulators' notes : `development/hardware.md`.
- **The interrupts and timers in the ROM chips aren't there.** Nothing known uses them.
- A tone's start is at whatever point the line counter has got to, as in the real one. So a very short sound can be silent.
- The tones are steady ones. The real one's counter starts again with each field, which may add a buzz.
- The colours are MAME's, which were matched to a real one.
- What isn't seen on a television, at the edges, isn't shown.
- The European console's clock is 2MHz, as MAME has it.
- Memory is all zeros when it is turned on, and a real one's wasn't.
- There is no turbo, as programs measure time by how long their instructions take. "Speed" makes all of it faster.
