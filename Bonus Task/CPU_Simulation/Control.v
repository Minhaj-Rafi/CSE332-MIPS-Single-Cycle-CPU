// Control unit: decodes opcode/funct (and rt for REGIMM branches)
// BranchType: 0 none, 1 beq, 2 bne, 3 bltz, 4 bgez
module ControlUnit(
    input  [5:0] OpCode,
    input  [5:0] Funct,
    input  [4:0] Rt,
    output reg [1:0] RegDst,
    output reg ALUSrc,
    output reg ZeroExt,
    output reg [1:0] MemtoReg,
    output reg RegWrite,
    output reg MemRead,
    output reg MemWrite,
    output reg [2:0] BranchType,
    output reg Jump,
    output reg JumpReg,
    output reg [2:0] ALUControl
);
    always @(*) begin
        RegDst = 2'b00; ALUSrc = 0; ZeroExt = 0; MemtoReg = 2'b00;
        RegWrite = 0; MemRead = 0; MemWrite = 0;
        BranchType = 3'd0; Jump = 0; JumpReg = 0; ALUControl = 3'b010;

        case (OpCode)
            6'b000000: begin                              // R-type
                if (Funct == 6'b001000) JumpReg = 1;      // jr
                else begin
                    RegDst = 2'b01; RegWrite = 1;
                    case (Funct)
                        6'b100000: ALUControl = 3'b010;   // add
                        6'b100001: ALUControl = 3'b010;   // addu (used by move)
                        6'b100010: ALUControl = 3'b011;   // sub
                        6'b100011: ALUControl = 3'b011;   // subu
                        6'b100100: ALUControl = 3'b000;   // and
                        6'b100101: ALUControl = 3'b001;   // or
                        6'b101010: ALUControl = 3'b100;   // slt
                        default:   RegWrite = 0;          // unsupported: no-op
                    endcase
                end
            end
            6'b001000: begin RegWrite = 1; ALUSrc = 1; ALUControl = 3'b010; end               // addi
            6'b001001: begin RegWrite = 1; ALUSrc = 1; ALUControl = 3'b010; end               // addiu
            6'b001100: begin RegWrite = 1; ALUSrc = 1; ZeroExt = 1; ALUControl = 3'b000; end  // andi
            6'b001101: begin RegWrite = 1; ALUSrc = 1; ZeroExt = 1; ALUControl = 3'b001; end  // ori
            6'b001010: begin RegWrite = 1; ALUSrc = 1; ALUControl = 3'b100; end               // slti
            6'b001111: begin RegWrite = 1; ALUSrc = 1; ALUControl = 3'b101; end               // lui
            6'b100011: begin RegWrite = 1; ALUSrc = 1; MemRead = 1; MemtoReg = 2'b01; end     // lw
            6'b101011: begin ALUSrc = 1; MemWrite = 1; end                                    // sw
            6'b000100: begin BranchType = 3'd1; ALUControl = 3'b011; end                      // beq
            6'b000101: begin BranchType = 3'd2; ALUControl = 3'b011; end                      // bne
            6'b000001: BranchType = (Rt == 5'b00001) ? 3'd4 : 3'd3;                           // bgez / bltz
            6'b000010: Jump = 1;                                                              // j
            6'b000011: begin Jump = 1; RegWrite = 1; RegDst = 2'b10; MemtoReg = 2'b10; end    // jal
        endcase
    end
endmodule
