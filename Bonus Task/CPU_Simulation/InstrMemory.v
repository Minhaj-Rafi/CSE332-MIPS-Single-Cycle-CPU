module InstrMemory #(parameter TEXT_FILE = "program.bin") (
    input  [31:0] address,
    output [31:0] instruction
);
    reg [31:0] memory [0:1023];               // 1K words = 4 KB
    integer i;

    assign instruction = memory[address[11:2]];

    initial begin
        for (i = 0; i < 1024; i = i + 1) memory[i] = 32'd0;
        $display("Loading program from %0s", TEXT_FILE);
        $readmemb(TEXT_FILE, memory);
    end
endmodule
