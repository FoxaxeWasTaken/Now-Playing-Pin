package io.github.foxaxewastaken.nowplayingpin.media

// Release builds log nothing (docs/android-app.md, "Privacy").
object EventLog {
    @Suppress("UNUSED_PARAMETER")
    fun log(
        source: String,
        event: String,
        detail: String,
    ) = Unit
}
