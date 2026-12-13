`default_nettype none

module byte_counter #(
    parameter int WIDTH = 6
) (
    input logic                 clk,
    input logic                 rst,
    input logic                 in_valid,
    input logic                 in_last,
    output logic [WIDTH-1:0]    byte_idx
);

    // Internal signals
    logic [WIDTH-1:0]    byte_idx_int;


    always_ff @( posedge clk ) begin : register
        if (rst) begin
            byte_idx_int <= '0;
        end else if (in_valid) begin
            if (in_last) begin
                    byte_idx_int <= '0;
            end else begin
                    byte_idx_int <= byte_idx_int + 1;
            end
        end else begin
            byte_idx_int <= byte_idx_int; // Only for readability
        end 
    end

    // Combinational Output Logic
    assign byte_idx = byte_idx_int;
    
endmodule

`default_nettype wire
