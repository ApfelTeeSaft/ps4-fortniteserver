#pragma once
#include "base.hpp"

class GameModeDuos : public AbstractGameModeBase {
public:
    GameModeDuos()
        : AbstractGameModeBase(
            "FortPlaylistAthena Playlist_DefaultDuo.Playlist_DefaultDuo",
            false, // no respawn
            2)     // 2 players per team
    {}

    void OnPlayerJoined(AFortPlayerControllerAthena* ctrl) override {
        Teams->AddPlayerToRandomTeam(ctrl);
    }
};
