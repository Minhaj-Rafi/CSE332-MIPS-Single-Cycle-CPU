module SingleCycleCPU #(
    parameter TEXT_FILE = "program.bin",
    parameter DATA_FILE = ""
)(input clk, input reset);
    reg  [31:0] PC;
    wire [31:0] nextPC;
    wire [31:0] instr;

    InstrMemory #(.TEXT_FILE(TEXT_FILE)) imem(.address(PC), .instruction(instr));

    wire [5:0]  opcode = instr[31:26];
    wire [4:0]  rs = instr[25:21];
    wire [4:0]  rt = instr[20:16];
    wire [4:0]  rd = instr[15:11];
    wire [15:0] imm = instr[15:0];
    wire [25:0] jimm = instr[25:0];

    wire [1:0] RegDst, MemtoReg;
    wire ALUSrc, ZeroExt, RegWrite, MemRead, MemWrite, Jump, JumpReg;
    wire [2:0] BranchType, ALUControl;

    ControlUnit cu(
        .OpCode(opcode), .Funct(instr[5:0]), .Rt(rt),
        .RegDst(RegDst), .ALUSrc(ALUSrc), .ZeroExt(ZeroExt),
        .MemtoReg(MemtoReg), .RegWrite(RegWrite),
        .MemRead(MemRead), .MemWrite(MemWrite),
        .BranchType(BranchType), .Jump(Jump),
        .JumpReg(JumpReg), .ALUControl(ALUControl)
    );

    wire [31:0] extImm = ZeroExt ? {16'b0, imm} : {{16{imm[15]}}, imm};
    wire [31:0] PCplus4 = PC + 4;
    wire [31:0] branchTarget = PCplus4 + ({{16{imm[15]}}, imm} << 2);
    wire [31:0] jumpTarget = {PCplus4[31:28], jimm, 2'b00};

    wire [4:0] writeReg = (RegDst == 2'b00) ? rt :
                          (RegDst == 2'b01) ? rd : 5'd31;

    wire [31:0] regData1, regData2, writeData;
    RegFile regfile(
        .clk(clk), .reset(reset), .RegWrite(RegWrite),
        .RS(rs), .RT(rt), .WriteReg(writeReg), .WriteData(writeData),
        .ReadData1(regData1), .ReadData2(regData2)
    );

    wire [31:0] aluInputB = ALUSrc ? extImm : regData2;
    wire [31:0] aluResult;
    wire aluZero;
    ALU alu(.A(regData1), .B(aluInputB), .ALUControl(ALUControl),
            .Result(aluResult), .Zero(aluZero));

    wire [31:0] memData;
    DataMemory #(.DATA_FILE(DATA_FILE)) dmem(
        .clk(clk), .MemWrite(MemWrite), .Address(aluResult),
        .WriteData(regData2), .ReadData(memData));

    assign writeData = (MemtoReg == 2'b00) ? aluResult :
                       (MemtoReg == 2'b01) ? memData : PCplus4;

    reg branchTaken;
    always @(*) begin
        case (BranchType)
            3'd1: branchTaken =  aluZero;          // beq
            3'd2: branchTaken = !aluZero;          // bne
            3'd3: branchTaken =  regData1[31];     // bltz
            3'd4: branchTaken = !regData1[31];     // bgez
            default: branchTaken = 1'b0;
        endcase
    end

    assign nextPC = JumpReg     ? regData1 :
                    branchTaken ? branchTarget :
                    Jump        ? jumpTarget : PCplus4;

    always @(posedge clk or posedge reset)
        if (reset) PC <= 32'd0;
        else       PC <= nextPC;
endmodule
