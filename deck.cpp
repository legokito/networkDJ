#include "headers/deck.hh"
#include "headers/playback.hh" //circular dependency 

#include <algorithm>

bool Deck::is_playing() {
    return grid_anchor_ != -1;
}

const bool Deck::is_playing() const {
    return grid_anchor_ != -1;
}

void Deck::play_pause(Playback& playback) {
    /* use grid to resolve where the anchors should go */
    Grid& grid = playback.get_grid();
    int sample_rate = playback.get_sample_rate();
    // int64_t channel_count = playback.get_channel_count(); 
    int bpm = grid.get_BPM();

    int64_t beat_frame_len = (sample_rate * 60) / bpm;
    int64_t cur_grid_frames = grid.get_total_frame_counter(); 

    if (this->is_playing()) {
        int64_t stored_grid_anchor = grid_anchor_;
        grid_anchor_ = -1;

        if (cur_grid_frames > stored_grid_anchor) {
            local_anchor_ += cur_grid_frames - stored_grid_anchor; 
            local_anchor_ -= local_anchor_ % beat_frame_len;
        }
    }
    else {
        cur_grid_frames = std::max(static_cast<int64_t>(0), cur_grid_frames-1000); /* 1000 is num of frames grace period for quantizing backward */

        grid_anchor_ = cur_grid_frames + beat_frame_len - (cur_grid_frames % beat_frame_len);
    }
}

void Deck::reset() {
    local_anchor_ = 0;
    grid_anchor_ = -1;
}

void Deck::set_volume(int64_t val){
    volume_ = std::clamp<int64_t>(val, 0, 10);
}

void Deck::update_volume(int64_t delta) {
    this->set_volume(volume_ + delta);
}

const int64_t Deck::get_volume() const {
    return volume_;
}

void Deck::set_song_index(int64_t song_index) {
    song_index_ = song_index;
    reset();
}

const int64_t Deck::get_song_index() const {
    return song_index_;
}

int64_t Deck::get_local_anchor() {
    return local_anchor_;
}

int64_t Deck::get_grid_anchor() {
    return grid_anchor_;
}

int64_t Deck::update_deck(int64_t v, int64_t l_a, int64_t g_a, int64_t s_i) {
    volume_ = v;
    local_anchor_ = l_a;
    grid_anchor_ = g_a;
    song_index_ = s_i;
}

// ma_uint64 Deck::get_local_total_frames() {
//     return local_total_frames_;
// }

// void Deck::update_local_total_frames(ma_uint32 frameCount) {
//     local_total_frames_ += frameCount;
// }