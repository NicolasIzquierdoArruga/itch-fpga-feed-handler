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
    std::ofstream bin(argv[2], std::ios::binary);
    std::ofstream csv(argv[3]);

    // Handles error if the file cannot be opened
    if (!file) {
        std::cerr << "Error opening file "<< argv[1] << std::endl;
        return 1;
    }
    if (!bin) {
        std::cerr << "Error opening file "<< argv[2] << std::endl;
        return 1;
    }
    if (!csv) {
        std::cerr << "Error opening file "<< argv[3] << std::endl;
        return 1;
    }

    // Buffer to hold bytes read from the file. Big enough for any message.
    uint8_t buf[64];


    size_t n_messages   = 0;
    size_t n_skipped    = 0;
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


    std::cout   << "Parsed " << n_messages << " messages.\n" 
                << "Skipped " << n_skipped  << " messages.\n"
                << std::endl;
    return 0;

}