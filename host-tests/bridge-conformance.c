/*
 * Bridge conformance: read `static-frame.bin` (the Java reference frame
 * with the L2 slot empty), drive it through `uic_bridge_*` exactly the
 * way iOS / Android will, and assert the final bytes are byte-identical
 * to the Java reference `dynamic-frame.bin` (L2 filled).
 *
 * Signature payload uses the same 17-byte placeholder as the Java
 * fixture so the assembled frame round-trips against the dynamic-frame
 * golden.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uic-bridge.h"

#define STATIC_PATH  "conformance/golden/static-frame.bin"
#define DYNAMIC_PATH "conformance/golden/dynamic-frame.bin"

/* Must stay in lockstep with FixtureGenerator.java. */
#define FIXTURE_APP_ID        "DOSI"
#define FIXTURE_DAY           153L
#define FIXTURE_SEC_OF_DAY    36000L
static const char FIXTURE_SIGNATURE[] = "device-l2-sig-der"; /* 17 bytes */

static int
read_file(const char *path, uint8_t **out, size_t *out_len)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "open %s: %s\n", path, strerror(errno)); return -1; }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len < 0) { fclose(f); return -1; }
    uint8_t *buf = malloc((size_t)len);
    size_t n = buf ? fread(buf, 1, (size_t)len, f) : 0;
    fclose(f);
    if (!buf || n != (size_t)len) { free(buf); return -1; }
    *out = buf;
    *out_len = (size_t)len;
    return 0;
}

static void
hex_dump(const char *label, const uint8_t *buf, size_t len)
{
    fprintf(stderr, "%s (%zu bytes):\n", label, len);
    for (size_t i = 0; i < len; i++) {
        fprintf(stderr, "%02x%s", buf[i], ((i + 1) % 16 == 0) ? "\n" : " ");
    }
    if (len % 16) fprintf(stderr, "\n");
}

int main(void)
{
    uint8_t *staticBytes = NULL;
    size_t   staticLen   = 0;
    if (read_file(STATIC_PATH, &staticBytes, &staticLen) != 0) {
        fprintf(stderr, "missing %s — run `make fixture` first.\n", STATIC_PATH);
        return 2;
    }

    /* Phase 1: build the level2 bytes the signer would sign. */
    uint8_t *l2ToSign = NULL;
    size_t   l2ToSignLen = 0;
    uic_bridge_status st = uic_bridge_build_level2_to_sign(
        staticBytes, staticLen,
        FIXTURE_APP_ID, FIXTURE_DAY, FIXTURE_SEC_OF_DAY,
        &l2ToSign, &l2ToSignLen);
    if (st != UIC_BRIDGE_OK) {
        fprintf(stderr, "uic_bridge_build_level2_to_sign failed: %d\n", st);
        free(staticBytes);
        return 1;
    }
    printf("[bridge] level2DataToSign: %zu bytes\n", l2ToSignLen);

    /* Phase 2: emulate the signer with the same deterministic bytes the
     * Java fixture pins as level2Signature. (No actual ECDSA here — the
     * point is byte-equality against the golden, not cryptographic
     * verification.) */
    const size_t sigLen = sizeof(FIXTURE_SIGNATURE) - 1;

    uint8_t *finalBytes = NULL;
    size_t   finalLen   = 0;
    st = uic_bridge_assemble_final_frame(
        staticBytes, staticLen,
        FIXTURE_APP_ID, FIXTURE_DAY, FIXTURE_SEC_OF_DAY,
        (const uint8_t *)FIXTURE_SIGNATURE, sigLen,
        &finalBytes, &finalLen);
    if (st != UIC_BRIDGE_OK) {
        fprintf(stderr, "uic_bridge_assemble_final_frame failed: %d\n", st);
        free(staticBytes); free(l2ToSign);
        return 1;
    }
    printf("[bridge] finalFrame:       %zu bytes\n", finalLen);

    /* Compare against the Java reference. */
    uint8_t *golden = NULL;
    size_t   goldenLen = 0;
    if (read_file(DYNAMIC_PATH, &golden, &goldenLen) != 0) {
        fprintf(stderr, "missing %s.\n", DYNAMIC_PATH);
        return 2;
    }

    int ok = (finalLen == goldenLen) && (memcmp(finalBytes, golden, goldenLen) == 0);
    if (!ok) {
        fprintf(stderr, "BRIDGE CONFORMANCE FAILED — bytes differ\n");
        hex_dump("bridge ", finalBytes, finalLen);
        hex_dump("java-ref", golden, goldenLen);
        free(staticBytes); free(l2ToSign); free(finalBytes); free(golden);
        return 3;
    }

    printf("bridge conformance OK — %zu bytes match Java reference\n", finalLen);

    free(staticBytes); free(l2ToSign); free(finalBytes); free(golden);
    return 0;
}
