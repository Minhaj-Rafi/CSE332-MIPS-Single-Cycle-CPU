module ALU(
    input  [31:0] A,
    input  [31:0] B,
    input  [2:0]  ALUControl,
    output reg [31:0] Result,
    output Zero
);
    always @(*) begin
        case (ALUControl)
            3'b000: Result = A & B;
            3'b001: Result = A | B;
            3'b010: Result = A + B;
            3'b011: Result = A - B;
            3'b100: Result = ($signed(A) < $signed(B)) ? 32'd1 : 32'd0;
            3'b101: Result = {B[15:0], 16'b0};            // lui
            default: Result = 32'd0;
        endcase
    end
    assign Zero = (Result == 32'd0);
endmodule
