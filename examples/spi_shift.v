// 8-bit SPI-style shift register (MSB first)
module spi_shift (
    input  wire       clk,
    input  wire       rst_n,
    input  wire       load,
    input  wire       shift_en,
    input  wire [7:0] tx_data,
    input  wire       miso,
    output wire       mosi,
    output reg  [7:0] rx_reg
);
    assign mosi = rx_reg[7];

    always_ff @(posedge clk or negedge rst_n) begin
        if (!rst_n)
            rx_reg <= 8'h00;
        else if (load)
            rx_reg <= tx_data;
        else if (shift_en)
            rx_reg <= {rx_reg[6:0], miso};
    end
endmodule
