// IEEE 1800-2023 package + import + function + casez + generate loop
package math_pkg;
    localparam int SCALE = 2;

    function automatic logic [7:0] double_plus(input logic [7:0] x);
        return (x * SCALE[7:0]) + 1;
    endfunction
endpackage

module sv2023_pkg_func (
    input  logic [7:0] x,
    input  logic [3:0] mask_in,
    output logic [7:0] y,
    output logic [1:0] prio
);
    import math_pkg::*;

    assign y = double_plus(x);

    always_comb begin
        casez (mask_in)
            4'b1???: prio = 2'd3;
            4'b01??: prio = 2'd2;
            4'b001?: prio = 2'd1;
            default: prio = 2'd0;
        endcase
    end
endmodule
