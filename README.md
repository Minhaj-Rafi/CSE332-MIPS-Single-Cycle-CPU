# CSE332 – 32-bit Single-Cycle MIPS CPU

CSE332 (Computer Organization and Architecture), Group 01, Section 06.

A single-cycle MIPS CPU in Verilog, a C++ assembler for it, and a test program that finds the
max, min and mean of the numbers 1–10. For the bonus, an upgraded assembler with `.data` support
runs the same program on the CPU with its array in the data segment.

Expected result for both programs: **$t0 = 10 (max), $t1 = 1 (min), $t2 = 5 (mean)**.

## Layout

| Path | Contents |
|---|---|
| `Main Project/MIPS_CPU_Project/` | Verilog CPU, `assembler.cpp`, `main.s`, assembled `program.bin`, ModelSim project and `run.do` |
| `Bonus Task/UpgradedMIPS32Assembler/` | Upgraded assembler (from [RoySRC/UpgradedMIPS32Assembler](https://github.com/RoySRC/UpgradedMIPS32Assembler)) with our branch-offset fix, see `FIXES.md` |
| `Bonus Task/CPU_Simulation/` | Same CPU, loading `text.bin` (code) and `data.bin` (`.data` section) |
| `Bonus Task/main.s` | Bonus program using `.data` and `la` |
| `report/` | Project report and bonus report (Word) |

## Supported instructions

R-type: `add addu sub subu and or slt jr` · I-type: `addi addiu andi ori slti lui lw sw beq bne bltz bgez` · J-type: `j jal` · pseudo: `li move` (and `la` in the bonus assembler).

## Running the main project

```bash
cd "Main Project/MIPS_CPU_Project"
g++ assembler.cpp -o assembler
./assembler main.s            # writes no_address.bin, program.hex, output.txt
cp no_address.bin program.bin
```

ModelSim: change to this folder and run `do run.do`.
Icarus Verilog:

```bash
iverilog -o sim SingleCycleCPU.v Control.v ALU.v RegFile.v DataMemory.v InstrMemory.v CPU_tb.v
vvp sim
```

The testbench runs until the program reaches `end_loop`, prints `$t0`–`$t2` and reports PASS or FAIL.

## Running the bonus

```bash
cd "Bonus Task/UpgradedMIPS32Assembler"
g++ -std=c++17 -I. finalassembler.cpp -o finalassembler
./finalassembler ../main.s ../output.txt log.txt
cp ../output.txt.no_address.text.bin ../CPU_Simulation/text.bin
cp ../output.txt.no_address.data.bin ../CPU_Simulation/data.bin
cd ../CPU_Simulation   # then: do run.do (ModelSim) or the iverilog commands above
```

## Fixes in this version

- Testbench stopped after 200 ps (no `timescale`), before the program ran: it now runs until the program halts.
- `bne` (and `bltz`, `bgez`) were not decoded, so loops ran once: added to the control unit.
- The assembler expands `move` to `addu`, which the CPU lacked: added `addu`, `subu`, `addiu`.
- `find_mean` lost its return address when calling `divide`, and `divide` overwrote `$t0`–`$t2`: fixed in `main.s`.
- The max/min loops checked only 9 of the 10 numbers: fixed.
- The upgraded assembler encoded branches with absolute addresses instead of PC-relative offsets: fixed (`Bonus Task/UpgradedMIPS32Assembler/FIXES.md`).
- Bonus: the CPU now supports `lui`/`ori` (used by `la`) and can preload data memory from the `.data` section.
