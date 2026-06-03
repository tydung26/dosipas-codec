/*
 * JNI shim that exposes uic_bridge_* to Kotlin's
 * io.github.tydung26.dosipas.UicL2FrameBuilder.
 *
 * Two static native methods are declared in the Kotlin companion object;
 * @JvmStatic flattens the symbol to the standard `Java_<pkg>_<cls>_<m>`
 * form. Both throw a Kotlin RuntimeException on any bridge error so the
 * Kotlin layer never has to inspect status codes.
 */

#include <jni.h>
#include <stdlib.h>
#include <string.h>

#include "uic-bridge.h"

static void
throw_runtime(JNIEnv *env, const char *msg)
{
    jclass cls = (*env)->FindClass(env, "java/lang/RuntimeException");
    if (cls) (*env)->ThrowNew(env, cls, msg);
}

static jbyteArray
copy_to_jbyteArray(JNIEnv *env, const uint8_t *bytes, size_t len)
{
    jbyteArray arr = (*env)->NewByteArray(env, (jsize)len);
    if (!arr) return NULL;
    (*env)->SetByteArrayRegion(env, arr, 0, (jsize)len, (const jbyte *)bytes);
    return arr;
}

JNIEXPORT jbyteArray JNICALL
Java_io_github_tydung26_dosipas_UicL2FrameBuilder_nativeBuildLevel2ToSign(
    JNIEnv *env, jclass cls,
    jbyteArray jStaticBytes,
    jstring jAppId,
    jlong jDay,
    jlong jSecondOfDay)
{
    (void)cls;

    jsize staticLen = (*env)->GetArrayLength(env, jStaticBytes);
    jbyte *staticBuf = (*env)->GetByteArrayElements(env, jStaticBytes, NULL);
    if (!staticBuf) { throw_runtime(env, "GetByteArrayElements failed"); return NULL; }

    const char *appId = (*env)->GetStringUTFChars(env, jAppId, NULL);
    if (!appId) {
        (*env)->ReleaseByteArrayElements(env, jStaticBytes, staticBuf, JNI_ABORT);
        throw_runtime(env, "GetStringUTFChars failed");
        return NULL;
    }

    uint8_t *out = NULL;
    size_t outLen = 0;
    uic_bridge_status st = uic_bridge_build_level2_to_sign(
        (const uint8_t *)staticBuf, (size_t)staticLen,
        appId, (long)jDay, (long)jSecondOfDay,
        &out, &outLen);

    (*env)->ReleaseStringUTFChars(env, jAppId, appId);
    (*env)->ReleaseByteArrayElements(env, jStaticBytes, staticBuf, JNI_ABORT);

    if (st != UIC_BRIDGE_OK) {
        char buf[64];
        snprintf(buf, sizeof(buf), "uic_bridge_build_level2_to_sign status=%d", st);
        throw_runtime(env, buf);
        return NULL;
    }

    jbyteArray result = copy_to_jbyteArray(env, out, outLen);
    free(out);
    return result;
}

JNIEXPORT jbyteArray JNICALL
Java_io_github_tydung26_dosipas_UicL2FrameBuilder_nativeAssembleFinalFrame(
    JNIEnv *env, jclass cls,
    jbyteArray jStaticBytes,
    jstring jAppId,
    jlong jDay,
    jlong jSecondOfDay,
    jbyteArray jSignature)
{
    (void)cls;

    jsize staticLen = (*env)->GetArrayLength(env, jStaticBytes);
    jbyte *staticBuf = (*env)->GetByteArrayElements(env, jStaticBytes, NULL);
    if (!staticBuf) { throw_runtime(env, "GetByteArrayElements failed"); return NULL; }

    jsize sigLen = (*env)->GetArrayLength(env, jSignature);
    jbyte *sigBuf = (*env)->GetByteArrayElements(env, jSignature, NULL);
    if (!sigBuf) {
        (*env)->ReleaseByteArrayElements(env, jStaticBytes, staticBuf, JNI_ABORT);
        throw_runtime(env, "GetByteArrayElements failed");
        return NULL;
    }

    const char *appId = (*env)->GetStringUTFChars(env, jAppId, NULL);
    if (!appId) {
        (*env)->ReleaseByteArrayElements(env, jSignature, sigBuf, JNI_ABORT);
        (*env)->ReleaseByteArrayElements(env, jStaticBytes, staticBuf, JNI_ABORT);
        throw_runtime(env, "GetStringUTFChars failed");
        return NULL;
    }

    uint8_t *out = NULL;
    size_t outLen = 0;
    uic_bridge_status st = uic_bridge_assemble_final_frame(
        (const uint8_t *)staticBuf, (size_t)staticLen,
        appId, (long)jDay, (long)jSecondOfDay,
        (const uint8_t *)sigBuf, (size_t)sigLen,
        &out, &outLen);

    (*env)->ReleaseStringUTFChars(env, jAppId, appId);
    (*env)->ReleaseByteArrayElements(env, jSignature, sigBuf, JNI_ABORT);
    (*env)->ReleaseByteArrayElements(env, jStaticBytes, staticBuf, JNI_ABORT);

    if (st != UIC_BRIDGE_OK) {
        char buf[64];
        snprintf(buf, sizeof(buf), "uic_bridge_assemble_final_frame status=%d", st);
        throw_runtime(env, buf);
        return NULL;
    }

    jbyteArray result = copy_to_jbyteArray(env, out, outLen);
    free(out);
    return result;
}
