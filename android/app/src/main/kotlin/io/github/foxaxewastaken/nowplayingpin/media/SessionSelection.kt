package io.github.foxaxewastaken.nowplayingpin.media

// The apps whose sessions are shown on the pin (ADR-0015). V1: Spotify only.
val CHOSEN_APPS = listOf("com.spotify.music")

// A media session as the selection sees it, in the order of priority the system gives.
data class SessionInfo(
    val packageName: String,
    val playing: Boolean,
)

// The index of the session to show, or null when no chosen app has one: a playing session
// first, then the order of the chosen list, then the system's order of priority.
fun selectSession(
    sessions: List<SessionInfo>,
    chosen: List<String> = CHOSEN_APPS,
): Int? =
    sessions.indices
        .filter { sessions[it].packageName in chosen }
        .minWithOrNull(
            compareBy<Int>({ !sessions[it].playing }, { chosen.indexOf(sessions[it].packageName) }, { it }),
        )
