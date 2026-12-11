`timescale 1ns/1ps
module CPU_tb;
    reg clk, reset;
    integer cycles;

    SingleCycleCPU #(.TEXT_FILE("text.bin"), .DATA_FILE("data.bin")) CPU(.clk(clk), .reset(reset));

    initial begin clk = 0; forever #5 clk = ~clk; end

    initial begin
        reset = 1; #10; reset = 0;
        // Run until the program reaches its "end_loop: j end_loop" halt
        // (an instruction that jumps to itself), or give up after 10000 cycles.
        cycles = 0;
        while (!(CPU.Jump && CPU.jumpTarget == CPU.PC) && cycles < 10000) begin
            @(posedge clk); cycles = cycles + 1;
        end
        #1;
        $display("---- Register Dump (after %0d cycles) ----", cycles);
        $display("$t0 (MAX)  = %0d", CPU.regfile.registers[8]);
        $display("$t1 (MIN)  = %0d", CPU.regfile.registers[9]);
        $display("$t2 (MEAN) = %0d", CPU.regfile.registers[10]);
        if (CPU.regfile.registers[8] == 10 && CPU.regfile.registers[9] == 1 && CPU.regfile.registers[10] == 5)
            $display("PASS: max/min/mean are correct");
        else
            $display("FAIL: expected MAX=10 MIN=1 MEAN=5");
        $stop;
    end
endmodule
