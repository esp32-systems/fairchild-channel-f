# F8

`source/components/cpuf8`

A Fairchild F8 (3850, and the program counters of the 3853 and 3851), with a disassembler and a debugger.

## Usage

One C file of the machine includes it, after saying how memory and ports are read and written, so that is compiled into it :

```c
#define CPU_READ8(a)            _Read(a)
#define CPU_FETCH8(a)           _Fetch(a)       // An instruction's bytes (as CPU_READ8 if not given)
#define CPU_WRITE8(a,d)         _Write(a,d)
#define CPU_IN(port)            _In(port)
#define CPU_OUT(port,d)         _Out(port,d)
#define CPU_INTERRUPT_VECTOR()  _Vector()       // The interrupting device's, which then stops asking
#include "cpu_execute.h"
```

Then `CPUReset()`, `CPUExecute(clocks)`, `CPUSetINT(on)`, `CPUWait(clocks)` if the memory keeps it waiting, `CPUEndSoon()` if a device will now do something sooner, and `CPUCyclesNow()`. Its state is in `cpuf8`.

## Details

- **Time is in the clock's cycles.** A short cycle is 4 and a long one 6. The manual counts in short ones, so its 2.5 is 10 here.
- **S in W is 1 for a positive number**, as the chip has it.
- **No interrupt is taken** after `ei`, `pi`, `pk`, `pop`, `jmp`, `out`, `outs` 4-15 or `lr w,j`.
- **An instruction is fetched as it begins**, and not as the last one ends. It takes the same time.
- There is no test program for an F8 to be had. `make -C source/components/cpuf8/test` compares its arithmetic with another way of working it out, for every pair of bytes, and its times with the manual's : 141,557 checks.

## The debugger

`debugger/`, compiled if `CPU_DEBUGGER` is defined. `DBGSetMachine()` gives it a function that reads memory, a line to show, and the machine's reset. `DBGIsStopped()` says when the keys are its own. It steps over `pi` and `pk`.
