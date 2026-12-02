#pragma once 

#include "headers/action.hh"
#include "headers/playback.hh"
#include "headers/networking.hh"

class Controller {
private: 

public:
    int process_peer_input(Playback& playback, Networking& networking); /* called from main */
    int process_action(Playback& playback, Action action); /* only thing that affects  */

    int generate_action(Packet& p, sockaddr_in& sender, Playback& playback);
    int generate_reply(Packet& p, sockaddr_in& sender, Networking& networking);
};