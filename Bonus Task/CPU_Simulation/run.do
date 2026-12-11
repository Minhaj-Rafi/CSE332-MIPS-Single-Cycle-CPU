# ModelSim: File > Change Directory to this folder, then:  do run.do   (loads text.bin + data.bin)
vlib work
vlog SingleCycleCPU.v Control.v ALU.v RegFile.v DataMemory.v InstrMemory.v CPU_tb.v
vsim work.CPU_tb
add wave /CPU_tb/CPU/PC /CPU_tb/CPU/instr
add wave -radix decimal /CPU_tb/CPU/regfile/registers(8) /CPU_tb/CPU/regfile/registers(9) /CPU_tb/CPU/regfile/registers(10)
run -all
