// Player.h -- inline accessors for a player's number and total score

#include "game.h"

/*
================
Player::GetPlayerNumber
================
*/
inline const unsigned int Player::GetPlayerNumber() const
{
    return m_playerNumber;
}

/*
================
Player::SetScoreTotal
================
*/
inline void Player::SetScoreTotal(const unsigned int value)
{
    m_scoreTotal = value;
}
