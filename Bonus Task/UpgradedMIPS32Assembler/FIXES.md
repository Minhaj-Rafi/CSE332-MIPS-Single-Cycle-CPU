# Changes made by CSE332 Group 01

**Branch offset fix (finalassembler.cpp).** The original assembler wrote the
*absolute* word address of the label into the 16-bit field of `beq`, `bne`,
`bltz` and `bgez`. Real MIPS (and our CPU) treats that field as a PC-relative
offset: `offset = (target - (PC + 4)) / 4`, as a signed 16-bit number.
The helper `branchOffset16()` now computes it, so backward loops get negative
offsets (e.g. `bne ... store_loop` -> `0xFFFB`).

Build and run:

    g++ -std=c++17 -I. finalassembler.cpp -o finalassembler
    ./finalassembler ../main.s ../output.txt log.txt

Outputs: `../output.txt.no_address.text.bin` (code) and
`../output.txt.no_address.data.bin` (data). Copy them to
`../CPU_Simulation/text.bin` and `../CPU_Simulation/data.bin`.
