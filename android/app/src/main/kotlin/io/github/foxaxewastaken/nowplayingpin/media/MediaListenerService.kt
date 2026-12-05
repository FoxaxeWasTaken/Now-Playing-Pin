package io.github.foxaxewastaken.nowplayingpin.media

import android.content.BroadcastReceiver
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.media.MediaMetadata
import android.media.session.MediaController
import android.media.session.MediaSession
import android.media.session.MediaSessionManager
import android.media.session.PlaybackState
import android.service.notification.NotificationListenerService

// Follows the active media sessions and Spotify's metadata broadcast (docs/android-app.md,
// "Data sources"). For now it only logs what arrives, in debug builds, for spike 0002.
class MediaListenerService : NotificationListenerService() {
    private val followed = mutableMapOf<MediaSession.Token, Pair<MediaController, MediaController.Callback>>()
    private var manager: MediaSessionManager? = null
    private val sessionsChanged = MediaSessionManager.OnActiveSessionsChangedListener { follow(it.orEmpty()) }

    // Not trusted: any app can send this broadcast. Only the shape of its id is checked here.
    private val spotify =
        object : BroadcastReceiver() {
            override fun onReceive(
                context: Context,
                intent: Intent,
            ) {
                val id = SpotifyId.parse(intent.getStringExtra("id"))
                EventLog.log("spotify", "metadata", "id=${id?.kind ?: "rejected"} keys=${intent.extras?.keySet()}")
            }
        }

    override fun onListenerConnected() {
        val sessions = getSystemService(MediaSessionManager::class.java)
        val component = ComponentName(this, MediaListenerService::class.java)
        sessions.addOnActiveSessionsChangedListener(sessionsChanged, component)
        manager = sessions
        follow(sessions.getActiveSessions(component))
        // Exported: the broadcast comes from another app.
        registerReceiver(spotify, IntentFilter(SPOTIFY_METADATA), RECEIVER_EXPORTED)
    }

    override fun onListenerDisconnected() = stop()

    override fun onDestroy() {
        stop()
        super.onDestroy()
    }

    private fun stop() {
        val sessions = manager ?: return
        manager = null
        sessions.removeOnActiveSessionsChangedListener(sessionsChanged)
        unregisterReceiver(spotify)
        follow(emptyList())
    }

    private fun follow(controllers: List<MediaController>) {
        val tokens = controllers.map { it.sessionToken }.toSet()
        for (token in followed.keys - tokens) {
            followed.remove(token)?.let { (controller, callback) -> controller.unregisterCallback(callback) }
        }
        for (controller in controllers) {
            if (controller.sessionToken in followed) continue
            val callback = SessionLogger(controller.packageName)
            controller.registerCallback(callback)
            followed[controller.sessionToken] = controller to callback
        }
        val selected =
            selectSession(
                controllers.map { SessionInfo(it.packageName, it.playbackState?.state == PlaybackState.STATE_PLAYING) },
            )
        EventLog.log(
            "sessions",
            "changed",
            "apps=${controllers.map { it.packageName }} shown=${selected?.let { controllers[it].packageName }}",
        )
    }

    // Logs the keys each event carries, and a hash of the title to group the events of one
    // track: never the title itself.
    private class SessionLogger(
        private val app: String,
    ) : MediaController.Callback() {
        override fun onMetadataChanged(metadata: MediaMetadata?) {
            val title = metadata?.getString(MediaMetadata.METADATA_KEY_TITLE)?.hashCode()
            EventLog.log(app, "metadata", "title#=$title keys=${metadata?.keySet()}")
        }

        override fun onPlaybackStateChanged(state: PlaybackState?) {
            EventLog.log(app, "playback", "state=${state?.state}")
        }

        override fun onSessionDestroyed() {
            EventLog.log(app, "destroyed", "")
        }
    }

    private companion object {
        const val SPOTIFY_METADATA = "com.spotify.music.metadatachanged"
    }
}
