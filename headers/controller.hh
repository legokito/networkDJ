#pragma once 

#include "headers/action.hh"
#include "headers/networking.hh"
#include "headers/playback.hh"

class Controller {
private: 


    // helpers for process peer input 
    void generate_reply();
    void generate_action(); /* convert peer's message into actions */
public:
    void process_peer_input(Playback& playback, Networking& networking); /* called from main */

    void process_action(Playback& playback, Action action); /* only thing that affects  */

};