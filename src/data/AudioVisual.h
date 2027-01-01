// AudioVisual.h -- an audiovisual entry: its ID, video filename and thumbnail filename

#include "game.h"

namespace Data
{
/*
================
AudioVisual::AudioVisual

Stores the entry's ID, video filename and thumbnail filename
================
*/
inline AudioVisual::AudioVisual(const std::string &id, const std::string &video_filename, const std::string &thumb_filename)
    : m_id(id), m_video_filename(video_filename), m_thumb_filename(thumb_filename)
{
}

/*
================
AudioVisual::GetID
================
*/
inline const std::string &AudioVisual::GetID() const
{
    return m_id;
}

/*
================
AudioVisual::GetVideoFilename
================
*/
inline const std::string &AudioVisual::GetVideoFilename() const
{
    return m_video_filename;
}

/*
================
AudioVisual::GetThumbFilename
================
*/
inline const std::string &AudioVisual::GetThumbFilename() const
{
    return m_thumb_filename;
}
}
