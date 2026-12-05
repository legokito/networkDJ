#pragma once

#include "headers/packet.hh"
#include "third_party/miniaudio.h"
#include <atomic>
#include <string>
#include <vector>

class Playback; // circular dependency forward declaration

class Deck {
private:
    std::atomic<int64_t> volume_ = 0;
    std::atomic<int64_t> local_anchor_ = 0;
    std::atomic<int64_t> grid_anchor_ = -1; // -1 means not playing
    std::atomic<int64_t> song_index_ = -1;

    // std::atomic<ma_uint64> local_total_frames_ = 0;

public:
    bool is_playing();
    const bool is_playing() const;

    void play_pause(Playback& playback);
    void reset();

    void set_volume(int64_t val);
    void update_volume(int64_t delta);
    const int64_t get_volume() const;

    // ma_uint64 get_local_total_frames();
    // void update_local_total_frames(ma_uint32 frameCount);

    void set_song_index(int64_t song_index);
    const int64_t get_song_index() const;

    int64_t get_grid_anchor();
    int64_t get_local_anchor();

    int64_t update_deck(int64_t v, int64_t l_a, int64_t g_a, int64_t s_i);
};