#pragma once

/*

probably extremely unsafe application level protocol
for every type of message I have to send. 

but it (hopefully) works!

*/


/* first 3 are only used by peer,
 * next 3 are only used by master and pair with peer's messages
 * broadcast is only used by master and send to every peer
 */
enum struct PacketType : uint32_t {
    HELLO, 
    PING, 
    INTENT,

    WELCOME, 
    PONG, 
    REPLY, 

    BROADCAST,
};


/* little endian */
struct Packet {
    std::array<uint8_t, 8> magic_word_ = {'d', 'j', 'd', 'j', 'd', 'j', 'd', 'j'};

    PacketType packet_type_;
    uint32_t seqno_;

    int64_t cur_grid_value_;

    int64_t volume_left_;
    int64_t local_anchor_left_;
    int64_t grid_anchor_left_;
    int64_t song_index_left_;

    int64_t volume_right_;
    int64_t local_anchor_right_;
    int64_t grid_anchor_right_;
    int64_t song_index_right_;

    uint64_t data_amt_used_;  
    std::array<uint8_t, 1000> data_;
};

/* sending full array when basically everytime its gonna be empty 
    is a clear optimization to do.
*/