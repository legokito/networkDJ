#include "headers/controller.hh"
#include "headers/action.hh"
#include "headers/packet.hh"

int Controller::process_peer_input(Playback& playback, Networking& networking) {
    Packet p;
    sockaddr_in sender;
    networking.get_packet(&p, &sender);

    generate_action(p, sender, playback);
    generate_reply(p, sender, networking);
}

int Controller::generate_action(Packet& p, sockaddr_in& sender, Playback& playback) {
    // compare against playback state and directly modify 

}

int Controller::generate_reply(Packet& p, sockaddr_in& sender, Networking& networking) {
    // depends on what p holds think from both master and peer perspective. 

}


int Controller::process_action(Playback& playback, Action action) {
    if (action.type_ == ActionType::None) {
        return 0;
    }        

    int deck_num;
    if (action.deck_ == ActionDeck::LEFT) { deck_num = 0; }
    else if (action.deck_ == ActionDeck::RIGHT) { deck_num = 1; }

    if (action.type_ == ActionType::LOAD_DECK) {
        playback.get_deck(deck_num).set_song_index(action.selected_song_index_);
    }
    else if (action.type_ == ActionType::PLAY_PAUSE) {
        playback.get_deck(deck_num).play_pause(playback);
    }
    else if (action.type_ == ActionType::RESET) {
        playback.get_deck(deck_num).reset();
    }
    else if (action.type_ == ActionType::UPDATE_VOLUME) {
        playback.get_deck(deck_num).update_volume(action.volume_change_);
    }
    else {
        return 0; 
    }
    return 1;
}