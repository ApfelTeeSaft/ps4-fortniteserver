#pragma once
#include "base.hpp"

class GameModeSolos : public AbstractGameModeBase {
public:
    GameModeSolos()
        : AbstractGameModeBase(
            "FortPlaylistAthena Playlist_DefaultSolo.Playlist_DefaultSolo",
            false, // no respawn
            1)     // 1 player per team
    {}

    void OnPlayerJoined(AFortPlayerControllerAthena* ctrl) override {
        Teams->AddPlayerToRandomTeam(ctrl);
    }
};
