# Standalone PSP GU test

This is an isolated PSPSDK GU test. It does not use OpenMelty's engine, audio,
renderer, game code, or CMake configuration.

Build it from this directory in a shell with the PSPSDK toolchain configured:

```sh
make
```

Copy `EBOOT.PBP` to a new directory under `/PSP/GAME/` on the PSP and launch it.

Expected result: a solid bright-green 480x272 screen.

- **Green screen:** the PSP GU path works; investigate OpenMelty's startup,
  frame loop, or integration.
- **Black screen:** the failure is reproducible without the engine; investigate
  the PSPSDK build/link configuration, executable, or device environment.

Press Home to exit.
