package io.github.tydung26.dosipas

import java.util.Calendar
import java.util.Date
import java.util.TimeZone

/**
 * UIC IRS 90918-9 conformant DOSIPAS Level-2 frame builder for Android.
 * Bit-equal to the Swift companion via the shared C bridge in `bridge/`.
 */
class UicL2FrameBuilder private constructor(
    val level2DataToSign: ByteArray,
    private val staticBytes: ByteArray,
    private val appId: String,
    private val day: Long,
    private val secondOfDay: Long,
) {
    /** Embeds the device signature into the L2 slot; returns wire bytes. */
    fun finalize(signature: ByteArray): ByteArray {
        require(signature.isNotEmpty()) { "empty signature" }
        ensureNativeLoaded()
        return nativeAssembleFinalFrame(staticBytes, appId, day, secondOfDay, signature)
    }

    companion object {
        /**
         * Lazy holder for `libuicasn1.so`. The library only loads on first
         * call to `ensureNativeLoaded()`; class-loading + reflection-only
         * use (e.g. JVM unit tests under `:android:testReleaseUnitTest`)
         * does NOT trigger `UnsatisfiedLinkError`.
         */
        private object NativeLoader {
            init { System.loadLibrary("uicasn1") }
        }

        /** Force-init the native loader before any JNI call. */
        internal fun ensureNativeLoaded() {
            // Referencing the object's class triggers its `init`.
            @Suppress("UNUSED_VARIABLE") val touch = NativeLoader
        }

        /**
         * Decodes the caller-supplied U2 envelope, attaches a fresh FDC1 inner
         * payload (timestamp + app-id), and returns a builder carrying the
         * UPER-encoded `level2DataToSign` bytes the signer must sign externally.
         *
         * @param staticBytes UPER bytes of a `DynamicFrame` with the L2 slot empty.
         * @param appId 4-character IA5 application identifier (FDC1 `appId`).
         * @param date Reference clock used to derive UTC day-of-year + second-of-day.
         *             Defaults to `Date()`.
         */
        @JvmStatic
        @JvmOverloads
        fun prepare(
            staticBytes: ByteArray,
            appId: String,
            date: Date = Date(),
        ): UicL2FrameBuilder {
            require(staticBytes.isNotEmpty()) { "empty static frame" }
            require(appId.isNotEmpty()) { "empty appId" }
            ensureNativeLoaded()
            val (day, secondOfDay) = utcDayAndSecond(date)
            val l2ToSign = nativeBuildLevel2ToSign(
                staticBytes, appId, day, secondOfDay,
            )
            return UicL2FrameBuilder(
                level2DataToSign = l2ToSign,
                staticBytes = staticBytes,
                appId = appId,
                day = day,
                secondOfDay = secondOfDay,
            )
        }

        private fun utcDayAndSecond(date: Date): Pair<Long, Long> {
            val cal = Calendar.getInstance(TimeZone.getTimeZone("UTC"))
            cal.time = date
            val day = cal.get(Calendar.DAY_OF_YEAR).toLong()
            val sec = (cal.get(Calendar.HOUR_OF_DAY) * 3600 +
                cal.get(Calendar.MINUTE) * 60 +
                cal.get(Calendar.SECOND)).toLong()
            return day to sec
        }

        @JvmStatic external fun nativeBuildLevel2ToSign(
            staticBytes: ByteArray,
            appId: String,
            day: Long,
            secondOfDay: Long,
        ): ByteArray

        @JvmStatic external fun nativeAssembleFinalFrame(
            staticBytes: ByteArray,
            appId: String,
            day: Long,
            secondOfDay: Long,
            signature: ByteArray,
        ): ByteArray
    }
}
