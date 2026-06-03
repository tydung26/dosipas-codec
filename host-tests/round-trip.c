/*
 * Host-side round-trip smoke test for the UicDynamicFrame UPER codec.
 *
 * Encodes the shared fixture, decodes back, and asserts field-by-field
 * equality on the fields mobile actually mutates. Not a conformance
 * oracle — see conformance.c for that.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "DynamicFrame.h"
#include "fixture.h"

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
    printf("uper_encode: %zd bits -> %zu bytes\n",
           (ssize_t)enc.encoded, (size_t)encoded.size);

    DynamicFrame_t *decoded = NULL;
    asn_dec_rval_t dec = uper_decode_complete(
        NULL, &asn_DEF_DynamicFrame, (void **)&decoded,
        encoded.buf, encoded.size);
    if (dec.code != RC_OK) {
        fprintf(stderr, "uper_decode failed: code=%d consumed=%zu\n",
                dec.code, dec.consumed);
        return 1;
    }

    assert(decoded->format.size == 3 &&
           memcmp(decoded->format.buf, "DT2", 3) == 0);
    assert(decoded->level2SignedData.level1Data.securityProviderNum &&
           *decoded->level2SignedData.level1Data.securityProviderNum == 30000L);
    assert(decoded->level2SignedData.level1Data.keyId &&
           *decoded->level2SignedData.level1Data.keyId == 3L);
    assert(decoded->level2Signature &&
           decoded->level2Signature->size == 17 &&
           memcmp(decoded->level2Signature->buf,
                  "device-l2-sig-der", 17) == 0);

    printf("round-trip OK\n");

    ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
    ASN_STRUCT_FREE(asn_DEF_DynamicFrame, decoded);
    free(encoded.buf);
    return 0;
}
