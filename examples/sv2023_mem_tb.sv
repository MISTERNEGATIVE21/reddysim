// IEEE 1800-2023 $readmemh + unpacked array + initial + assert testbench
module sv2023_mem_tb;
    logic [7:0] rom [0:3];
    logic [7:0] v0;
    logic [7:0] v3;

    initial begin
        $readmemh("init_mem.hex", rom);
        v0 = rom[0];
        v3 = rom[3];
        assert (v0 == 8'h11);
        assert (v3 == 8'h44);
        $display("ROM[0]=0x%h ROM[3]=0x%h", v0, v3);
        $finish;
    end
endmodule
