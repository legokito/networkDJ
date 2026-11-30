# networkDJ
DJ together with your friends from anywhere!  

## How it works
Every friend/peer has the same music library installed locally. One peer acts as the master to make decisions and maintain correct state - it broadcasts this state to peers periodically. Other peers send changes as "intents" that are reconciled by the master.  

The master broadcasts a tiny packet containing state information/meta-data. Each peer (including master) has their own local beat-grid to interpret the packet against and play audio locally. This way the network is used for lightweight data transfers and audio output is handled by each peer independently.  

## MVP scope
- controls: play/pause, cue, volume fader, (maybe EQ bands if time permits)
- fixed BPM (128), and each track must start on the downbeat. 
- playback quantized to local grid (for clean/smooth sounding mixes)
- tracks must be 48 kHz WAV 
- max 10 songs with avg file name sizes (networking byte size limit for syncing tracklists in 1 message)
- linux and macOS only.  

## Notes 
- used miniaudio to process audio https://miniaud.io/docs/examples/simple_mixing.html was helpful
- used ncurses for simple tui
- used https://beej.us/guide/bgnet/pdf/bgnet_usl_c_2.pdf for re-learning how to write application level networking code. copied a good chunk from there to modify for my use cases. 
