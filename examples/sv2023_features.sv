// IEEE 1800-2023 Feature Showcase: typedef enum, indexed part-select, reductions, XNOR
typedef enum logic [1:0] {
    IDLE = 2'd0,
    LOAD = 2'd1,
    RUN  = 2'd2,
    DONE = 2'd3
} mode_t;

module sv2023_features (
    input  logic [15:0] bus,
    input  logic [1:0]  sel,
    input  mode_t       mode,
    output logic [3:0]  nibble,
    output logic        all_ones,
    output logic        any_one,
    output logic        even_par,
    output logic        is_run
);
    assign nibble   = bus[sel * 4 +: 4];
    assign all_ones = &bus;
    assign any_one  = |bus;
    assign even_par = ~^bus;
    assign is_run   = (mode == RUN);
endmodule
