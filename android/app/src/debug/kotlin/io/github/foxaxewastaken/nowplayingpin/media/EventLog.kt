package io.github.foxaxewastaken.nowplayingpin.media

import android.os.SystemClock
import android.util.Log

// Debug builds only: the media events, timestamped, to the phone's own log. What was played
// is a listening history: it stays on the phone (docs/android-app.md, "Privacy").
object EventLog {
    fun log(
        source: String,
        event: String,
        detail: String,
    ) {
        Log.d("NowPlayingPin", "${SystemClock.elapsedRealtime()} $source $event $detail")
    }
}
