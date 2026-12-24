`default_nettype none


module framer
    import itch_pkg::*;
(
    input logic                     clk,
    input logic                     rst,
    input logic                     in_valid,
    input logic [DATA_WIDTH-1:0]    in_data,
    input logic [CONT_WIDTH-1:0]    counter,
    output logic                    body_valid,
    output logic [DATA_WIDTH-1:0]   body_data,
    output logic [CONT_WIDTH-1:0]   msg_len,
    output logic                    en_counter
);

    // Internal signals
    logic [CONT_WIDTH-1:0]  msg_len_int;

    // FSM signals
    typedef enum logic [1:0] {S_LEN_HI, S_LEN_LO, S_BODY} state_t;   // VHDL: type state_t is (IDLE, RUN, DONE);
    state_t state, next_state;

    // State register
    always_ff @( posedge clk ) begin : state_register
        if (rst)    state <= S_LEN_HI;
        else        state <= next_state; 
    end

    // Next state logic
    always_comb begin : next_state_logic
        next_state = state;  // Default to avoid latches

        case (state)
            S_LEN_HI:   if (in_valid) next_state = S_LEN_LO;
            S_LEN_LO:   if (in_valid) next_state = S_BODY;
            S_BODY:     if (counter == msg_len_int)    next_state = S_LEN_HI;

            default:    next_state = state;
        endcase
    end

    // Output logic

    // msg_len register
    always_ff @( posedge(clk) ) begin : msg_len_register
        if (rst) begin
            msg_len_int <= '0;
        end else begin
            if (state == S_LEN_HI && in_valid) msg_len_int[15:8] <= in_data;
            if (state == S_LEN_LO && in_valid) msg_len_int[7:0] <= in_data;    
        end 
    end
    assign msg_len = (state == S_BODY) ? msg_len_int : '0;

    // Combinational outputs logic
    assign body_data = (state == S_BODY) ? in_data : '0;

    always_comb begin : output_logic
        if (rst) begin
            body_valid  = 0;
            en_counter  = 0;
        end else begin
            case (state)
                S_LEN_HI:  begin   
                    body_valid = 0;
                    en_counter = 0;
                end
                S_LEN_LO:   begin   
                    body_valid = 0;
                    en_counter = 1; 
                end
                S_BODY:     begin
                    body_valid = 1;
                    en_counter = 1;
                end
        
                default:    begin
                    body_valid  = 0;
                    en_counter  = 0;
                end
            endcase
        end
    end

    
endmodule

`default_nettype wire
