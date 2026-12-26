// Moore FSM detecting sequence 1011
module moore1011 (
    input  wire clk,
    input  wire rst_n,
    input  wire din,
    output wire det
);
    localparam S0 = 3'd0;
    localparam S1 = 3'd1;
    localparam S2 = 3'd2;
    localparam S3 = 3'd3;
    localparam S4 = 3'd4;

    reg [2:0] state;

    assign det = (state == S4);

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            state <= S0;
        else begin
            case (state)
                S0: state <= din ? S1 : S0;
                S1: state <= din ? S1 : S2;
                S2: state <= din ? S3 : S0;
                S3: state <= din ? S4 : S2;
                S4: state <= din ? S1 : S2;
                default: state <= S0;
            endcase
        end
    end
endmodule
