#include <cstdint>
#include <fstream>
#include <iostream>
#include "itch.hpp"


int main(int argc, char* argv[]) {

    if (argc != 4) {
        std::cerr << "usage: " << argv[0] << " <itch_file> <bin_file_out> <csv_file_out>" << std::endl;
        return 1;
    }

    // Opening files
    std::ifstream file(argv[1], std::ios::binary);

    // Handles error if the file cannot be opened
    if (!file) {
        std::cerr << "Error opening file "<< argv[1] << std::endl;
        return 1;
    }

    std::ofstream bin(argv[2], std::ios::binary);
    std::ofstream csv(argv[3]);
    if (!bin) {
        std::cerr << "Error opening file "<< argv[2] << std::endl;
        return 1;
    }
    if (!csv) {
        std::cerr << "Error opening file "<< argv[3] << std::endl;
        return 1;
    }

    // CSV Header
    csv << "line,message_type,stock_locate,tracking_number,"
        << "timestamp,order_reference,buy_sell_indicator,"
        << "shares,stock,price,executed_shares,match_number,canceled"
        << std::endl;
    

    // Buffer to hold bytes read from the file. Big enough for any message.
    uint8_t buf[64];

    size_t n_messages   = 0;
    size_t n_skipped    = 0;
    size_t n_tot        = 0;
    uint16_t msg_len    = 0;
    

    // Each message is: [2-byte big-endian length][message body of that length].
    // The loop stops as soon as a read can't be completed (EOF or error).
    while (read_and_check(file, buf, 2)) {

        msg_len = read_be16(buf);

        if (msg_len == 0){
            std::cerr << "Invalid length after "
                      << n_messages + n_skipped << " messages"
                      << std::endl;
            return 1;
        } 

        if (msg_len > sizeof(buf)) {        // can't be A/E/X/D (max 36), and would overrun buf
            file.ignore(msg_len);  
            if (file.gcount() != msg_len){
                std::cerr << "Truncated message at end of file after "
                          << n_messages + n_skipped<< " messages." << std::endl;
                break;
            }         
            n_skipped++;
            continue;
        }
        
        if (!read_and_check(file, buf, msg_len)){
            std::cerr << "Truncated message at end of file after "
                      << n_messages + n_skipped<< " messages." << std::endl;
            break; 
        }

        ItchMessage m{};

        if (decode(buf,msg_len, m)){
            n_messages++;

            // Right now stock to be decoded is hardcoded
            if (m.stock_locate == TOT_LOCATE){ // stock 'TOT' = locate 7876

                // Write bin
                uint8_t pre[2];

                /* Message length is no longer in the buffer
                so we must take it from msg_len and 
                convert it to be_16 */
                write_be16(pre, msg_len);
                bin.write(reinterpret_cast<const char*>(pre), 2); 
                bin.write(reinterpret_cast<const char*>(buf), msg_len);               

                // Write CSV
                /* Start counting from 1 so number of message
                lines up to line of the file*/
                n_tot++;

                /*Bear in mind in csv we write strings*/
                csv << n_tot   << ','
                    << unsigned(m.message_type) << ',' << m.stock_locate       << ','
                    << m.tracking_number << ',' << m.timestamp          << ','
                    << m.order_reference << ',' << unsigned(m.buy_sell_indicator) << ','
                    << m.shares          << ',' << m.stock              << ','
                    << m.price           << ',' << m.executed_shares    << ','
                    << m.match_number    << ',' << m.canceled           << '\n';
                
                
            }   

        }else{
            n_skipped++;
        }
    }

    bin.close();
    if(!bin) {
        std::cerr<<"Binary file write failed"<<std::endl;
        return 1;
    }

    csv.close();
    if(!csv) {
        std::cerr<<"CSV file write failed"<<std::endl;
        return 1;
    }


    std::cout   << "Parsed "  << n_messages << " messages.\n" 
                << "Skipped " << n_skipped  << " messages.\n"
                << "TOT "     << n_tot      << " messages.\n"
                << std::endl;
    return 0;

}