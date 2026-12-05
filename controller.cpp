#include "headers/controller.hh"
#include "headers/action.hh"
#include "headers/packet.hh"

constexpr std::array<uint8_t, 8> magic_word = {'d', 'j', 'd', 'j', 'd', 'j', 'd', 'j'};

int Controller::process_peer_input(Playback& playback, Networking& networking) {
    Packet p;
    sockaddr_in sender;
    networking.get_packet(&p, &sender);

    if (p.magic_word_ != magic_word) { return 0; }

    int err_check = 1;
    err_check = generate_action(p, sender, playback, networking);
    if (err_check == 0) { return 0; }

    err_check = generate_reply(p, sender, playback, networking);
    if (err_check == 0) { return 0; }

    return 1;
}

int Controller::generate_action(Packet& p, sockaddr_in& sender, Playback& playback, Networking& networking) {
    /* 
    master stores new peer as an official one in its vector 
    */
    if (p.packet_type_ == PacketType::HELLO) {
        peer_addrs_.push_back(sender);
        peer_addrs_len_.push_back(sizeof(sockaddr_in));
    }

    /*
    peer stores the songs mappings so both sides know which
    index refers to which song. 
    i'm just trusting each bound is within logical 
    range and not doing any checks - so it is inherently buggy for arbitrary input.
    */
    else if (p.packet_type_ == PacketType::WELCOME) {
        // copy the strings into my own vector
        std::vector<std::string>& vec = playback.get_song_names();
        
        int index = 0;
        int num_songs = p.data_[index++];

        vec.resize(num_songs);
        for (int song = 0; song < num_songs; song++) {
            int name_len = p.data_[index++];
            for (int i = 0; i < name_len; i++) {
                vec[song] += p.data_[index++];
            }
        }
    }
    
    else if (p.packet_type_ == PacketType::PONG) {
        int64_t cur_frame = playback.get_grid().get_total_frame_counter();
        int64_t offset = p.pong_frame_ - ((cur_frame + p.ping_frame_) / 2);

        int64_t rtt = cur_frame - p.ping_frame_;
        if (rtt < min_rtt_) {
            min_rtt_ = rtt;

            playback.get_grid().set_frame_offset(offset);
        }
        return 1;
    }

    else if (p.packet_type_ == PacketType::BROADCAST || p.packet_type_ == PacketType::INTENT) {
        playback.get_deck(0).update_deck(p.volume_left_, p.local_anchor_left_, p.grid_anchor_left_, p.song_index_left_);
        playback.get_deck(1).update_deck(p.volume_right_, p.local_anchor_right_, p.grid_anchor_right_, p.song_index_right_);
    }

    // else if (p.packet_type_ == PacketType::INTENT) {
    //     playback.get_deck(0).update_deck(p.volume_left_, p.local_anchor_left_, p.grid_anchor_left_, p.song_index_left_);
    //     playback.get_deck(1).update_deck(p.volume_right_, p.local_anchor_right_, p.grid_anchor_right_, p.song_index_right_);
    // }

    return 1;
}

int Controller::generate_reply(Packet& p, sockaddr_in& sender, Playback& playback, Networking& networking) {
    Packet p_out;

    /*
    serialize the vector containing song names. 
    send it out with welcome.
    current implementation assumes not more than 255 songs
    and that each song title is less than 255 chars. 
    so it's inherently buggy in that sense
    */
    if (p.packet_type_ == PacketType::HELLO) {
        std::vector<std::string>& vec = playback.get_song_names();
        uint64_t index = 0;
        p_out.data_[index++] = vec.size();

        for (int song_i = 0; song_i < vec.size(); song_i++) {
            std::string& song = vec[song_i]; 
            p_out.data_[index++] = song.size();

            for (int i = 0; i < song.size(); i++) {
                p_out.data_[index++] = song[i];                
            }
        }
        p_out.data_amt_used_ = index;
        p_out.packet_type_ = PacketType::WELCOME;
        p_out.seqno_ = seqno_++;

        networking.send_packet(&p_out, &sender);
        return 1;
    }

    /*
    do nothing
    */
    else if (p.packet_type_ == PacketType::WELCOME) {
    }

    /*
    ping
    */
    else if (p.packet_type_ == PacketType::PING) {
        p_out.packet_type_ = PacketType::PONG;
        p_out.ping_frame_ = p.ping_frame_;
        p_out.pong_frame_ = playback.get_grid().get_total_frame_counter();
        p_out.seqno_ = seqno_++;
        networking.send_packet(&p_out, &sender);
        return 1;
    }

    /*
    do nothing
    */
    else if (p.packet_type_ == PacketType::PONG) {
    }




    return 1; 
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
    is_changed = true;
    return 1;
}

socklen_t& Controller::get_master_addr_len() {
    return master_addr_len_;
}

struct sockaddr_in& Controller::get_master_addr() {
    return master_addr_;
}

void Controller::set_role(Role r) {
    role_ = r;
}

Role Controller::get_role() {
    return role_;
}

uint32_t Controller::get_seqno() {
    return seqno_;
}

void Controller::update_seqno(uint32_t amt) {
    seqno_ += amt;

}

/* timer based broadcasting */
void Controller::tick(Playback& playback, Networking& networking) {
    auto now_chrono = std::chrono::steady_clock::now();
    if (is_changed || (now_chrono - last_broadcast_ > std::chrono::milliseconds(300) && role_ == Role::MASTER)) {
        Packet p;
        if (role_ == Role::MASTER) {
            p.packet_type_ = PacketType::BROADCAST;
        }
        else {
            p.packet_type_ = PacketType::INTENT;
        }
        p.seqno_ = seqno_++;

        p.cur_grid_value_ = playback.get_grid().get_total_frame_counter();

        Deck& l = playback.get_deck(0);
        p.volume_left_ = l.get_volume();
        p.local_anchor_left_ = l.get_local_anchor();
        p.grid_anchor_left_ = l.get_grid_anchor();
        p.song_index_left_ = l.get_song_index();

        Deck& r = playback.get_deck(1);
        p.volume_right_ = r.get_volume();
        p.local_anchor_right_ = r.get_local_anchor();
        p.grid_anchor_right_ = r.get_grid_anchor();
        p.song_index_right_ = r.get_song_index();

        if (role_ == Role::MASTER) {
            for (struct sockaddr_in& peer : peer_addrs_) {
                networking.send_packet(&p, &peer);
            }
        }
        else {
            networking.send_packet(&p, &master_addr_);
        }

        is_changed = false;
        last_broadcast_ = now_chrono;
    }
}

