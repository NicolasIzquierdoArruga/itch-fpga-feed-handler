#include "itch.hpp" 


bool read_and_check(std::ifstream& file, uint8_t* buf, size_t size){
    file.read(reinterpret_cast<char*>(buf), size);
    return static_cast<size_t>(file.gcount()) == size;
}

// const bc decode never writes to buf
bool decode(const uint8_t* buf, uint16_t len, ItchMessage& out){

    out = ItchMessage{};

    // Check message length is correct
    switch (buf[0])
    {
    case itch::add::TYPE:
        if (len != itch::add::LEN) return false;
        break;
    case itch::exe::TYPE:
        if (len != itch::exe::LEN) return false;
        break;
    case itch::del::TYPE:
        if (len != itch::del::LEN) return false;
        break;
    case itch::can::TYPE:
        if (len != itch::can::LEN) return false;
        break;
    default:
        return false;
    }

    out.message_type = buf[itch::OFF_TYPE];
    out.stock_locate = read_be16(buf + itch::OFF_LOCATE);
    out.tracking_number = read_be16(buf + itch::OFF_TRACKING);
    out.timestamp = read_be48(buf + itch::OFF_TIMESTAMP);
    out.order_reference = read_be64(buf + itch::OFF_ORDER_REF);

    switch (buf[0])
    {
    case itch::add::TYPE:
        out.buy_sell_indicator = buf[itch::add::OFF_SIDE];
        out.shares = read_be32(buf + itch::add::OFF_SHARES);
        out.stock = read_be64(buf + itch::add::OFF_STOCK);
        out.price = read_be32(buf + itch::add::OFF_PRICE);
        return true;

    case itch::exe::TYPE:
        out.executed_shares = read_be32(buf + itch::exe::OFF_EXSHARES);
        out.match_number = read_be64(buf + itch::exe::OFF_MATCHN);
        return true;

    case itch::can::TYPE: 
        out.canceled = read_be32(buf + itch::can::OFF_CANCEL);
        return true;

    case itch::del::TYPE:
        return true;
    default:
            return false;
    }  

}