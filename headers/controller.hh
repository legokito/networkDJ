#pragma once 

#include "headers/action.hh"
#include "headers/playback.hh"
#include "headers/networking.hh"
#include <chrono>

class Controller {
private: 
    uint32_t seqno_;

    Role role_ = Role::UNSET; 

    /* combine structs */
    struct sockaddr_in master_addr_{}; /* ipv4 only */
    socklen_t master_addr_len_ = 0;

    /* combine structs */
    std::vector<struct sockaddr_in> peer_addrs_{}; 
    std::vector<socklen_t> peer_addrs_len_{};

    int64_t min_rtt_ = 10000000; /*high unrealistic value*/

    std::chrono::steady_clock::time_point last_broadcast_;
    bool is_changed = false;

public:
    int process_peer_input(Playback& playback, Networking& networking); /* called from main */
    int process_action(Playback& playback, Action action); /* only thing that affects  */

    int generate_action(Packet& p, sockaddr_in& sender, Playback& playback, Networking& networking);
    int generate_reply(Packet& p, sockaddr_in& sender, Playback& playback, Networking& networking);

    socklen_t& get_master_addr_len();
    struct sockaddr_in& get_master_addr(); 

    void set_role(Role r);
    Role get_role();

    uint32_t get_seqno();
    void update_seqno(uint32_t amt = 1);

    void tick(Playback& playback, Networking& networking);
};