package io.github.foxaxewastaken.nowplayingpin.media

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class SpotifyIdTest {
    private val id = "4uLU6hMCjMI75M1A2tKUQC" // 22 characters, made up for the test

    @Test
    fun `a track or an episode id is accepted`() {
        assertEquals(SpotifyId(SpotifyId.Kind.TRACK, id), SpotifyId.parse("spotify:track:$id"))
        assertEquals(SpotifyId(SpotifyId.Kind.EPISODE, id), SpotifyId.parse("spotify:episode:$id"))
    }

    @Test
    fun `a malformed id is rejected`() {
        val rejected =
            listOf(
                null,
                "",
                id,
                "spotify:track:",
                "spotify:track:${id.dropLast(1)}",
                "spotify:track:${id}A",
                "spotify:track:${id.dropLast(1)}-",
                "spotify:track:${id.dropLast(1)}é",
                "spotify:track:$id:extra",
                " spotify:track:$id",
                "spotify:track:$id\n",
                "SPOTIFY:track:$id",
                "spotify:album:$id",
                "spotify:artist:$id",
                "spotify:show:$id",
                "https://open.spotify.com/track/$id",
                "javascript:track:$id",
            )
        for (uri in rejected) assertNull(uri, SpotifyId.parse(uri))
    }
}
