
module RegFile(
    input clk,
    input reset,
    input RegWrite,
    input [4:0] RS,
    input [4:0] RT,
    input [4:0] WriteReg,
    input [31:0] WriteData,
    output [31:0] ReadData1,
    output [31:0] ReadData2
);
    reg [31:0] registers [0:31];
    integer i;

    always @(posedge clk or posedge reset) begin
        if (reset)
            for (i = 0; i < 32; i = i + 1)
                registers[i] <= 0;
        else if (RegWrite && WriteReg != 0)
            registers[WriteReg] <= WriteData;
    end

    assign ReadData1 = registers[RS];
    assign ReadData2 = registers[RT];
endmodule
