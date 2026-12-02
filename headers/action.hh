#pragma once

#include <cstdint>

/*
Local and peer inputs/intents get translated to this "action"
which gets processed by controller.process_action()

This is the minimal struct that informs how Deck state should be updated
*/
 enum class ActionType {
    None,
    LOAD_DECK,
    PLAY_PAUSE,
    RESET,
    UPDATE_VOLUME,
};
    
enum class ActionDeck {
    None,
    LEFT,
    RIGHT
};

struct Action {
    ActionType type_ = ActionType::None;
    ActionDeck deck_ = ActionDeck::None;
    int64_t selected_song_index_;
    int64_t volume_change_;
};

/*
values should've probably been made optional or better architecture
could've been defined for less invariants.

with the time I have left I'm committing to this.
*/