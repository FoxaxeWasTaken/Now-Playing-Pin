package io.github.foxaxewastaken.nowplayingpin.media

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class SessionSelectionTest {
    private val spotify = "com.spotify.music"
    private val other = "org.example.music"
    private val video = "org.example.video"

    @Test
    fun `V1 shows Spotify only`() {
        assertEquals(listOf(spotify), CHOSEN_APPS)
    }

    @Test
    fun `the playing session wins over the order of priority`() {
        val sessions = listOf(SessionInfo(spotify, playing = false), SessionInfo(other, playing = true))
        assertEquals(1, selectSession(sessions, chosen = listOf(spotify, other)))
    }

    @Test
    fun `an app that is not on the list is ignored, even when it plays`() {
        val sessions = listOf(SessionInfo(video, playing = true), SessionInfo(spotify, playing = false))
        assertEquals(1, selectSession(sessions))
        assertNull(selectSession(listOf(SessionInfo(video, playing = true))))
        assertNull(selectSession(emptyList()))
    }

    @Test
    fun `with nothing playing, the order of the list, then the order of priority`() {
        val sessions =
            listOf(
                SessionInfo(video, playing = false),
                SessionInfo(other, playing = false),
                SessionInfo(spotify, playing = false),
                SessionInfo(spotify, playing = false),
            )
        assertEquals(2, selectSession(sessions, chosen = listOf(spotify, other)))
    }

    @Test
    fun `when several chosen apps play, the order of the list decides`() {
        val sessions = listOf(SessionInfo(other, playing = true), SessionInfo(spotify, playing = true))
        assertEquals(1, selectSession(sessions, chosen = listOf(spotify, other)))
    }
}
