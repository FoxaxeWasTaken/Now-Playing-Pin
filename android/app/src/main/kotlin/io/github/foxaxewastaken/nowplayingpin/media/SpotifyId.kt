package io.github.foxaxewastaken.nowplayingpin.media

// The id carried by Spotify's metadata broadcast. Any app can send that broadcast, so only the
// exact shape of a track or an episode id is accepted (docs/android-app.md, "Spotify broadcast").
data class SpotifyId(
    val kind: Kind,
    val id: String,
) {
    enum class Kind { TRACK, EPISODE }

    companion object {
        // 22 base-62 characters: the length gives the 53-byte track link of docs/protocol.md.
        private val SHAPE = Regex("spotify:(track|episode):([0-9A-Za-z]{22})")

        fun parse(uri: String?): SpotifyId? {
            val match = SHAPE.matchEntire(uri ?: return null) ?: return null
            val kind = if (match.groupValues[1] == "track") Kind.TRACK else Kind.EPISODE
            return SpotifyId(kind, match.groupValues[2])
        }
    }
}
