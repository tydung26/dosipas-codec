package io.github.tydung26.dosipas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * JVM-only unit tests. The `libuicasn1.so` library is NOT available under
 * `:android:testReleaseUnitTest` (no Android runtime; no native libraries
 * loaded by the host JVM), so these tests must NOT trigger
 * `System.loadLibrary`. The wrapper's `NativeLoader` lazy-holder pattern
 * keeps class-loading + reflection safe; only methods that actually call
 * JNI would attempt the native load.
 *
 * End-to-end conformance (including JNI exec) is covered by the iOS Swift
 * test (`ios/Tests/UicL2FrameBuilderTests.swift`) and the host C tests
 * under `host-tests/` that share the same bridge. Source-app integration
 * in Phase 9 exercises the Kotlin wrapper on a real device.
 */
class UicL2FrameBuilderTest {

    @Test
    fun `prepare is exposed as a static method via JvmStatic`() {
        val klass = Class.forName(
            "io.github.tydung26.dosipas.UicL2FrameBuilder",
            false,
            javaClass.classLoader,
        )
        val prepare = klass.declaredMethods.find { it.name == "prepare" }
        assertNotNull("prepare method missing from compiled class", prepare)
    }

    @Test
    fun `native externs match the expected JNI symbol names`() {
        val klass = Class.forName(
            "io.github.tydung26.dosipas.UicL2FrameBuilder",
            false,
            javaClass.classLoader,
        )
        val externs = klass.declaredMethods.map { it.name }.toSet()
        assertTrue(
            "nativeBuildLevel2ToSign missing — JNI symbol Java_io_github_tydung26_dosipas_UicL2FrameBuilder_nativeBuildLevel2ToSign would not resolve",
            externs.contains("nativeBuildLevel2ToSign"),
        )
        assertTrue(
            "nativeAssembleFinalFrame missing — JNI symbol Java_io_github_tydung26_dosipas_UicL2FrameBuilder_nativeAssembleFinalFrame would not resolve",
            externs.contains("nativeAssembleFinalFrame"),
        )
    }

    @Test
    fun `prepare signature matches the cross-platform contract`() {
        val klass = Class.forName(
            "io.github.tydung26.dosipas.UicL2FrameBuilder",
            false,
            javaClass.classLoader,
        )
        // @JvmOverloads also synthesises a (staticBytes, appId) overload that
        // defaults `date` to Date(); pick the explicit 3-arg one.
        val prepare = klass.declaredMethods.first {
            it.name == "prepare" && it.parameterCount == 3
        }
        val params = prepare.parameterTypes
        assertEquals("param 0 staticBytes", ByteArray::class.java, params[0])
        assertEquals("param 1 appId", String::class.java, params[1])
        assertEquals("param 2 date", java.util.Date::class.java, params[2])

        // The synthesised 2-arg overload must also be present.
        val twoArg = klass.declaredMethods.firstOrNull {
            it.name == "prepare" && it.parameterCount == 2
        }
        assertNotNull("@JvmOverloads should synthesise a 2-arg overload", twoArg)
    }

    @Test
    fun `prepare rejects empty static frame before touching native code`() {
        // Calls into the wrapper's Kotlin-side require(), which throws
        // before any native dispatch. ensureNativeLoaded() also runs but
        // only after require() succeeds — so empty staticBytes never
        // reaches System.loadLibrary on the host JVM.
        val ex = assertThrows(IllegalArgumentException::class.java) {
            UicL2FrameBuilder.prepare(ByteArray(0), "DOSI")
        }
        assertEquals("empty static frame", ex.message)
    }

    @Test
    fun `prepare rejects empty appId before touching native code`() {
        val ex = assertThrows(IllegalArgumentException::class.java) {
            UicL2FrameBuilder.prepare(byteArrayOf(0x01), "")
        }
        assertEquals("empty appId", ex.message)
    }
}
