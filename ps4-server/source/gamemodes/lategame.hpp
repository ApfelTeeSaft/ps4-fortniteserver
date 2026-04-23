#pragma once
#include "base.hpp"

class GameModeLateGame : public AbstractGameModeBase {
public:
    GameModeLateGame()
        : AbstractGameModeBase(
            "FortPlaylistAthena Playlist_DefaultSolo.Playlist_DefaultSolo",
            true, // respawn enabled
            1)
    {}

    void OnPlayerJoined(AFortPlayerControllerAthena* ctrl) override {
        Teams->AddPlayerToRandomTeam(ctrl);
    }
};
