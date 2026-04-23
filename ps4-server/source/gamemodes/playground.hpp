#pragma once
#include "base.hpp"

class GameModePlayground : public AbstractGameModeBase {
public:
    GameModePlayground()
        : AbstractGameModeBase(
            "FortPlaylistAthena Playlist_Playground.Playlist_Playground",
            true,  // respawn enabled
            1,
            true,  // health regen enabled
            true)  // rejoin enabled
    {}

    void OnPlayerJoined(AFortPlayerControllerAthena* ctrl) override {
        Teams->AddPlayerToRandomTeam(ctrl);
    }
};
