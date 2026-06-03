/*
 * Conformance test: encode the shared fixture via the asn1c-generated
 * codec, byte-compare against the Java reference at
 * conformance/golden/dynamic-frame.bin. Byte-equal => mobile codec and
 * org.uic:barcode:1.4.20 produce identical UPER wire bytes for the same
 * logical input.
 *
 * Invoked by `make conformance` after the Maven harness generates the
 * golden file.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "DynamicFrame.h"
#include "fixture.h"

#define GOLDEN_PATH "conformance/golden/dynamic-frame.bin"

static int
write_to_buf(const void *buffer, size_t size, void *app_key)
{
    OCTET_STRING_t *out = (OCTET_STRING_t *)app_key;
    size_t new_len = out->size + size;
    uint8_t *grown = realloc(out->buf, new_len);
    if (!grown) return -1;
    memcpy(grown + out->size, buffer, size);
    out->buf = grown;
    out->size = new_len;
    return 0;
}

static int
read_file(const char *path, uint8_t **out, size_t *out_len)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "open %s: %s\n", path, strerror(errno));
        return -1;
    }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len < 0) { fclose(f); return -1; }
    uint8_t *buf = malloc((size_t)len);
    if (!buf) { fclose(f); return -1; }
    size_t n = fread(buf, 1, (size_t)len, f);
    fclose(f);
    if (n != (size_t)len) { free(buf); return -1; }
    *out = buf;
    *out_len = (size_t)len;
    return 0;
}

static void
hex_dump(const char *label, const uint8_t *buf, size_t len)
{
    fprintf(stderr, "%s (%zu bytes):\n", label, len);
    for (size_t i = 0; i < len; i++) {
        fprintf(stderr, "%02x%s", buf[i],
                ((i + 1) % 16 == 0) ? "\n" : " ");
    }
    if (len % 16) fprintf(stderr, "\n");
}

int main(void)
{
    DynamicFrame_t *frame = build_fixture();

    OCTET_STRING_t encoded = { 0 };
    asn_enc_rval_t enc = uper_encode(
        &asn_DEF_DynamicFrame, frame, write_to_buf, &encoded);
    if (enc.encoded == -1) {
        fprintf(stderr, "uper_encode failed on %s\n",
                enc.failed_type ? enc.failed_type->name : "?");
        return 1;
    }

    uint8_t *golden = NULL;
    size_t golden_len = 0;
    if (read_file(GOLDEN_PATH, &golden, &golden_len) != 0) {
        fprintf(stderr, "missing golden fixture at %s\n", GOLDEN_PATH);
        fprintf(stderr, "run `make fixture` first to regenerate it via Maven.\n");
        return 2;
    }

    int ok = (encoded.size == golden_len) &&
             (memcmp(encoded.buf, golden, golden_len) == 0);

    if (!ok) {
        fprintf(stderr, "CONFORMANCE FAILED — bytes differ\n");
        hex_dump("c-codec ", encoded.buf, encoded.size);
        hex_dump("java-ref", golden, golden_len);
        free(encoded.buf);
        free(golden);
        ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
        return 3;
    }

    printf("conformance OK — %zu bytes match\n", (size_t)encoded.size);

    free(encoded.buf);
    free(golden);
    ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
    return 0;
}
