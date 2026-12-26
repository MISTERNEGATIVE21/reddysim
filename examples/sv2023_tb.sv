// IEEE 1800-2023 Self-checking testbench (run with: reddysim run examples/sv2023_tb.sv)
`define EXPECT(cond) assert (cond);

module sv2023_tb;
    int sum;
    int i;
    int pow_val;

    initial begin
        sum = 0;
        for (i = 1; i <= 10; i++) begin
            sum += i;
        end
        `EXPECT(sum == 55)
        pow_val = 2 ** 8;
        `EXPECT(pow_val == 256)
        `EXPECT($clog2(16) == 4)
        $display("SV-2023 TB: sum=%d pow=%d clog2(16)=%d", sum, pow_val, $clog2(16));
        $finish;
    end
endmodule
