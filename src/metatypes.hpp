#pragma once

#include "lib/logmessage.hpp"
#include "lib/spotify/album.hpp"
#include "lib/spotify/artist.hpp"
#include "lib/spotify/playlist.hpp"
#include "lib/spotify/savedalbum.hpp"
#include "lib/spotify/show.hpp"
#include "lib/spotify/track.hpp"

#include <QMetaType>

Q_DECLARE_METATYPE(LogMessage)

Q_DECLARE_METATYPE(lib::spt::track)
Q_DECLARE_METATYPE(lib::spt::playlist)
Q_DECLARE_METATYPE(lib::spt::album)
Q_DECLARE_METATYPE(lib::spt::saved_album)
Q_DECLARE_METATYPE(lib::spt::show)
Q_DECLARE_METATYPE(lib::spt::entity)
Q_DECLARE_METATYPE(lib::spt::artist)
