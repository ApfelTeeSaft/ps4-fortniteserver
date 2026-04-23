#pragma once
#include "base.hpp"

class GameMode50v50 : public AbstractGameModeBase {
public:
    GameMode50v50()
        : AbstractGameModeBase(
            "FortPlaylistAthena Playlist_ShowdownAlt_50v50.Playlist_ShowdownAlt_50v50",
            false, // no respawn
            50)    // 50 players per team
    {}

    void OnPlayerJoined(AFortPlayerControllerAthena* ctrl) override {
        Teams->AddPlayerToRandomTeam(ctrl);
    }
};
