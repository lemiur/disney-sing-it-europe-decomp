// LeaderboardData.h -- two-way mapping between song IDs and leaderboard IDs

#include "game.h"

namespace Data
{
/*
================
LeaderboardData::LeaderboardData
================
*/
inline LeaderboardData::LeaderboardData()
{
}

/*
================
LeaderboardData::AddSongMapping

Records a song ID and its leaderboard ID in both lookup maps
================
*/
inline void LeaderboardData::AddSongMapping(std::string song_id, std::string lead_id)
{
    m_mappings.insert(std::pair<const std::string, std::string>(song_id, lead_id));
    m_revert_mappings.insert(std::pair<const std::string, std::string>(lead_id, song_id));
}
}
