# The tests

`python3 source/tests/channelf/run.py` needs `build/channelf`, and nothing else. It takes about 10 seconds, and GitHub runs it too.

**It makes ROMs and cartridges of its own**, which are small F8 programs, and has nothing of Fairchild's. With them :

- Pixels, in all sixteen of the colours, and at the edges of what is seen, for each console.
- Every switch, with the controllers on and off, and that ports keep what is written.
- What memory can be read and written, with 2K and 16K cartridges, a multi-cartridge's banks, and none.
- The 2102, each bit of its address, at both pairs of ports.
- Each tone's pitch, how loud it is and how it dies away, and silence.
- How much an F8 does in two seconds.
- Files that aren't cartridges.

`python3 source/tests/mame/compare.py <cartridge, directory or none>` compares the memory of the picture with MAME's. It needs MAME, and the real ROMs.

`make -C source/components/cpuf8/test` : the F8, 141,557 checks.
