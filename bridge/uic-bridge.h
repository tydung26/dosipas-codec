/*
 * Platform-agnostic C bridge for the UicL2FrameBuilder. Both iOS (via
 * Swift bridging header) and Android (via thin JNI wrapper in the same
 * dir) call into these two functions; no other parts of the asn1c
 * codec are exposed to platform code.
 *
 * Workflow:
 *   1. uic_bridge_build_level2_to_sign  -> bytes the KeychainSigner /
 *      AndroidKeystoreSigner signs.
 *   2. caller signs those bytes (ECDSA-SHA256 over P-256).
 *   3. uic_bridge_assemble_final_frame  -> the final DOSIPAS U2 wire
 *      bytes with the L2 signature embedded.
 *
 * Stateless across the two calls — caller re-supplies `staticBytes` +
 * fdc1 inputs. The asn1c encoder is deterministic, so both calls
 * reconstruct the same Level2DataType encoding.
 */
#ifndef DOSIPAS_CODEC_BRIDGE_H_
#define DOSIPAS_CODEC_BRIDGE_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UIC_BRIDGE_OK                = 0,
    UIC_BRIDGE_ERR_DECODE        = 1,  /* staticBytes is not a valid UPER DynamicFrame */
    UIC_BRIDGE_ERR_ENCODE        = 2,  /* internal encoder error */
    UIC_BRIDGE_ERR_ALLOC         = 3,  /* malloc failure */
    UIC_BRIDGE_ERR_BAD_ARGUMENT  = 4,  /* null pointer or out-of-range */
} uic_bridge_status;

/* Builds the UPER-encoded Level2DataType bytes the signer must sign.
 * On success: *outBytes is malloc'd, caller frees with free(). */
uic_bridge_status
uic_bridge_build_level2_to_sign(
    const uint8_t *staticBytes, size_t staticBytesLen,
    const char *appId,        /* IA5 ASCII; FDC1 application identifier */
    long day,                 /* 1..366 */
    long secondOfDay,         /* 0..86399 */
    uint8_t **outBytes, size_t *outLen);

/* Embeds the signature into a copy of the parsed frame and re-encodes.
 * staticBytes + appId + timestamp must match the prior `build_*` call.
 * On success: *outBytes is malloc'd, caller frees with free(). */
uic_bridge_status
uic_bridge_assemble_final_frame(
    const uint8_t *staticBytes, size_t staticBytesLen,
    const char *appId,
    long day,
    long secondOfDay,
    const uint8_t *signature, size_t signatureLen,
    uint8_t **outBytes, size_t *outLen);

#ifdef __cplusplus
}
#endif

#endif /* DOSIPAS_CODEC_BRIDGE_H_ */
