// 256-word data memory. If DATA_FILE is set, it is preloaded from that
// file (the .data section produced by the upgraded assembler).
module DataMemory #(parameter DATA_FILE = "") (
    input clk,
    input MemWrite,
    input  [31:0] Address,
    input  [31:0] WriteData,
    output [31:0] ReadData
);
    reg [31:0] memory [0:255];
    integer i;

    initial begin
        for (i = 0; i < 256; i = i + 1) memory[i] = 32'd0;
        if (DATA_FILE != "") begin
            $display("Loading data section from %0s", DATA_FILE);
            $readmemb(DATA_FILE, memory);
        end
    end

    always @(posedge clk)
        if (MemWrite) memory[Address[9:2]] <= WriteData;

    assign ReadData = memory[Address[9:2]];
endmodule
