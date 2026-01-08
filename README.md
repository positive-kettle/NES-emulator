This is a NES emulator written in C. When finished, it will accurately emulate the 6502 CPU, PPU and APU, and be able to run classic NEs games.

Currently, the emulator is midway through opcode implementation - CPU instructions and accurate cycle behavior.

___

HOW TO BUILD

- Clone repo

```git clone https://github.com/positivekettle/NES-emulator.git```
- Build project

```gcc main.h main.c```
- Run

```a.exe```
___

USAGE

- Load NES ROM file (.nes)
- Set "FILENAME" in main.c to nes file name
- Complile and run

___

DEVELOPMENT ROADMAP

✅ CPU core and memory bus

🔄 Complete opcode set

⏳ PPU

⏳ APU

⏳ Save states and debugging tools

