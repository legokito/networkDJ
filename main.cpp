#include "third_party/miniaudio.h"
#include "headers/tui.hh"
#include "headers/networking.hh"
#include "headers/deck.hh"
#include "headers/playback.hh"
#include <ncurses.h>
#include <vector>
#include <unordered_map>
#include <string>
#include <vector>
#include <filesystem>
#include <iostream>

#define SAMPLE_FORMAT   ma_format_f32
#define CHANNEL_COUNT   2
#define SAMPLE_RATE     48000

namespace fs = std::filesystem;

void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
    auto pb = static_cast<Playback*>(pDevice->pUserData);
    float* pOutputF32 = static_cast<float*>(pOutput);

    pb->process_output(pOutputF32, frameCount);
}

int main(int argc, char* argv[])
{
    Tui tui;
    Networking networking;
    Controller controller;
    Playback playback(CHANNEL_COUNT, SAMPLE_RATE);

    /* determine role */
    int status = 1;
    if (argc == 1) { /* master */
        status = networking.setup_master(controller);
    }
    else if (argc == 2) { /* peer */
        status = networking.setup_peer(controller, argv[1]);
    }
    else {
        std::cerr << "invalid number of arguments";
        return 0;
    }

    if (status == 0) {
        std::cerr << "error in setting up networking";
        return 0;
    }

    /* setup audio callback and output device */
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format   = SAMPLE_FORMAT;   // Set to ma_format_unknown to use the device's native format.
    config.playback.channels = CHANNEL_COUNT;               // Set to 0 to use the device's native channel count.
    config.sampleRate        = SAMPLE_RATE;           // Set to 0 to use the device's native sample rate.
    config.dataCallback      = data_callback;   // This function will be called when miniaudio needs more data.
    config.pUserData         = &playback;   // Can be accessed from the device object (device.pUserData).

    ma_device device;
    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS) {
        return -1;  // Failed to initialize the device.
    }

    /* decode and load every song into memory */
    ma_decoder_config decoder_config = ma_decoder_config_init(SAMPLE_FORMAT, CHANNEL_COUNT, SAMPLE_RATE);

    const fs::path song_folder("./songs");
    if (!fs::exists(song_folder) || !fs::is_directory(song_folder)) {
        std::cerr << "invalid folder";
        return 0;
    }

    SongMap& song_samples_map = playback.get_song_samples_map();
    std::vector<std::string>& song_names_ = playback.get_song_names();
    for (auto const& song : fs::directory_iterator{song_folder}) {
        if (song.path().extension() != ".wav" && song.path().extension() != ".mp3") { continue; }

        ma_decoder decoder;
        ma_result result; 

        result = ma_decoder_init_file(song.path().c_str(), &decoder_config, &decoder);
        if (result != MA_SUCCESS) {
            std::cerr << "error in initializing decoder";
            return -1;
        } 
   
        ma_uint64 total_frames;
        result = ma_decoder_get_length_in_pcm_frames(&decoder, &total_frames);
        if (result != MA_SUCCESS) {
            std::cerr << "error in getting total frame length";
            return -1;
        }

        std::string song_name = song.path().filename().string();

        /* only master will fill out its own vector. peer will receive it in welcome */
        if (controller.get_role() == Role::MASTER) {
            song_names_.push_back(song_name); 
        }

        song_samples_map[song_name].resize(total_frames * CHANNEL_COUNT);

        ma_uint64 frames_read;
        result = ma_decoder_read_pcm_frames(&decoder, song_samples_map[song_name].data(), total_frames, &frames_read); 
        song_samples_map[song_name].resize(frames_read * CHANNEL_COUNT);
        if (result != MA_SUCCESS) {
            std::cerr << "error in reading in pcm frames into map";
            return -1;
        }

        ma_decoder_uninit(&decoder);
    }


    

    /* main loop */
    ma_device_start(&device);    /* start audio callback */ 

    /*
    let peer connect to master before entering main loop
    */
    if (controller.get_role() == Role::PEER) {
        networking.peer_connecting(controller, playback);
        networking.peer_ping_pong(controller, playback);
    }

    struct pollfd pfds[2];
    pfds[0].fd = STDIN_FILENO;
    pfds[0].events = POLLIN;

    pfds[1].fd = networking.get_socket_fd();
    pfds[1].events = POLLIN;


    while (true) {
        int num_events = poll(pfds, 2, 33); /* 30 FPS time */
        
        /* gets local input and processes it */
        while (tui.get_key(playback, controller) != -1) {
            // should send a 'on change' message broadcast/intent
        } 

        /* process peer input */
        if (num_events > 0) {
            if (pfds[1].revents & POLLIN) {
                controller.process_peer_input(playback, networking);
            }
        }

        /* broadcast state */

        controller.tick(playback, networking);
        tui.redraw_ui(playback);
    }

    ma_device_uninit(&device); /* end audio callback */

    return 0;
}