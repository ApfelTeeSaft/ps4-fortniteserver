#pragma once

#include "../sdk/sdk.h"
#include "../platform/platform.h"

class Team {
public:
    Team(EFortTeam pos, int maxSize) : TeamPosition(pos), maxTeamSize(maxSize) {}

    void AddPlayer(AFortPlayerController* member) {
        if (Num() >= maxTeamSize) return;
        Members.Add(member);
        InitializePlayer(member);
    }

    void Kick() {
        for (int i = 0; i < Members.Num(); i++)
            Members[i]->ServerKickPlayer(Members[i]->GetGameAccountId(), FText{});
    }

    int Num() const { return Members.Num(); }

    ~Team() { Members.Count = 0; }

private:
    void InitializePlayer(AFortPlayerController* member) {
        auto* ps = static_cast<AFortPlayerStateAthena*>(member->PlayerState);
        uint32_t idx = static_cast<uint32_t>(TeamPosition) - 2;

        Platform::Log("[PS4GS][Teams] Initializing %s on team %u\n",
                      ps->GetPlayerName().ToNarrow(), idx);

        ps->TeamIndex = TeamPosition;
        ps->PlayerTeam->Team = TeamPosition;
        ps->SquadId = idx + 1;

        for (int i = 0; i < Members.Num(); i++)
            ps->PlayerTeam->TeamMembers.Add(Members[i]);

        ps->OnRep_SquadId();
        ps->OnRep_PlayerTeam();
    }

    int        maxTeamSize;
    EFortTeam  TeamPosition;
    TArray<AFortPlayerController*> Members;
};

class PlayerTeams {
public:
    explicit PlayerTeams(int maxTeamSize) : maxTeamSize(maxTeamSize) {}

    ~PlayerTeams() {
        for (int i = 0; i < Teams.Num(); i++)
            delete Teams[i];
    }

    EFortTeam GetNextSlot() const {
        return static_cast<EFortTeam>(Teams.Num() + 2);
    }

    Team* FindAvailableSpot() {
        if (maxTeamSize > 0) {
            for (int i = 0; i < Teams.Num(); i++)
                if (Teams[i]->Num() < maxTeamSize) return Teams[i];
            return nullptr;
        } else {
            int nTeams = static_cast<int>(-maxTeamSize);
            if (Teams.Num() < nTeams) return nullptr;
            Team* t = Teams[lastAssigned];
            lastAssigned = (lastAssigned + 1) % nTeams;
            return t;
        }
    }

    void AddPlayerToRandomTeam(AFortPlayerController* member) {
        Team* spot = FindAvailableSpot();
        if (!spot) {
            Platform::Log("[PS4GS][Teams] No spot for %s – creating new team\n",
                          member->PlayerState->GetPlayerName().ToNarrow());
            Team* t = new Team(GetNextSlot(), maxTeamSize);
            Teams.Add(t);
            t->AddPlayer(member);
            return;
        }
        spot->AddPlayer(member);
    }

private:
    int maxTeamSize;
    int lastAssigned = 0;
    TArray<Team*> Teams;
};
