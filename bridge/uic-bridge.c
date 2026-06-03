#include "uic-bridge.h"

#include <stdlib.h>
#include <string.h>

#include "DynamicFrame.h"
#include "Level2DataType.h"
#include "DataType.h"
#include "TimeStamp.h"
#include "UicDynamicContentDataFDC1.h"
#include "IA5String.h"
#include "OCTET_STRING.h"

/* Growing-buffer sink used by uper_encode. */
struct sink {
    uint8_t *buf;
    size_t   len;
};

static int
sink_write(const void *data, size_t size, void *app_key)
{
    struct sink *s = (struct sink *)app_key;
    uint8_t *grown = realloc(s->buf, s->len + size);
    if (!grown) return -1;
    memcpy(grown + s->len, data, size);
    s->buf = grown;
    s->len += size;
    return 0;
}

/* Builds the inner FDC1 payload (appId + timestamp), UPER-encoded.
 * On success: *out is malloc'd, caller owns. */
static uic_bridge_status
build_fdc1_bytes(const char *appId, long day, long secondOfDay,
                 uint8_t **out, size_t *outLen)
{
    if (!appId || day < 1 || day > 366 || secondOfDay < 0 || secondOfDay > 86399) {
        return UIC_BRIDGE_ERR_BAD_ARGUMENT;
    }

    UicDynamicContentDataFDC1_t fdc1 = { 0 };
    TimeStamp_t ts = { 0 };

    fdc1.appId = OCTET_STRING_new_fromBuf(
        &asn_DEF_IA5String, appId, (int)strlen(appId));
    if (!fdc1.appId) return UIC_BRIDGE_ERR_ALLOC;

    ts.day = day;
    ts.secondOfDay = secondOfDay;
    fdc1.timeStamp = &ts;

    struct sink sink = { NULL, 0 };
    asn_enc_rval_t enc = uper_encode(
        &asn_DEF_UicDynamicContentDataFDC1, &fdc1, sink_write, &sink);

    /* Stack-allocated `ts` must not be freed by ASN_STRUCT_FREE_CONTENTS_ONLY. */
    fdc1.timeStamp = NULL;
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_UicDynamicContentDataFDC1, &fdc1);

    if (enc.encoded == -1) {
        free(sink.buf);
        return UIC_BRIDGE_ERR_ENCODE;
    }
    *out = sink.buf;
    *outLen = sink.len;
    return UIC_BRIDGE_OK;
}

/* Decode the caller-supplied static frame, attach a freshly-built FDC1
 * payload to the L2 slot, and return the parsed frame ready for L2
 * encoding. Caller frees via ASN_STRUCT_FREE(asn_DEF_DynamicFrame, *outFrame). */
static uic_bridge_status
parse_and_attach_l2(const uint8_t *staticBytes, size_t staticBytesLen,
                    const char *appId, long day, long secondOfDay,
                    DynamicFrame_t **outFrame)
{
    DynamicFrame_t *frame = NULL;
    asn_dec_rval_t dec = uper_decode_complete(
        NULL, &asn_DEF_DynamicFrame, (void **)&frame,
        staticBytes, staticBytesLen);
    if (dec.code != RC_OK) {
        if (frame) ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
        return UIC_BRIDGE_ERR_DECODE;
    }

    /* Drop any pre-existing L2 data + signature on the static frame —
     * the bridge is authoritative for the L2 slot. */
    if (frame->level2SignedData.level2Data) {
        ASN_STRUCT_FREE(asn_DEF_DataType, frame->level2SignedData.level2Data);
        frame->level2SignedData.level2Data = NULL;
    }
    if (frame->level2Signature) {
        ASN_STRUCT_FREE(asn_DEF_OCTET_STRING, frame->level2Signature);
        frame->level2Signature = NULL;
    }

    uint8_t *fdc1Bytes = NULL;
    size_t   fdc1Len   = 0;
    uic_bridge_status st = build_fdc1_bytes(appId, day, secondOfDay,
                                            &fdc1Bytes, &fdc1Len);
    if (st != UIC_BRIDGE_OK) {
        ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
        return st;
    }

    DataType_t *l2inner = calloc(1, sizeof(*l2inner));
    if (!l2inner) {
        free(fdc1Bytes);
        ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
        return UIC_BRIDGE_ERR_ALLOC;
    }
    OCTET_STRING_fromString(&l2inner->format, "FDC1");
    /* Hand the malloc'd fdc1Bytes buffer to the OCTET_STRING shell. */
    l2inner->data.buf = fdc1Bytes;
    l2inner->data.size = (int)fdc1Len;
    frame->level2SignedData.level2Data = l2inner;

    *outFrame = frame;
    return UIC_BRIDGE_OK;
}

uic_bridge_status
uic_bridge_build_level2_to_sign(
    const uint8_t *staticBytes, size_t staticBytesLen,
    const char *appId, long day, long secondOfDay,
    uint8_t **outBytes, size_t *outLen)
{
    if (!staticBytes || !outBytes || !outLen) return UIC_BRIDGE_ERR_BAD_ARGUMENT;

    DynamicFrame_t *frame = NULL;
    uic_bridge_status st = parse_and_attach_l2(
        staticBytes, staticBytesLen, appId, day, secondOfDay, &frame);
    if (st != UIC_BRIDGE_OK) return st;

    struct sink sink = { NULL, 0 };
    asn_enc_rval_t enc = uper_encode(
        &asn_DEF_Level2DataType, &frame->level2SignedData, sink_write, &sink);
    ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);

    if (enc.encoded == -1) {
        free(sink.buf);
        return UIC_BRIDGE_ERR_ENCODE;
    }
    *outBytes = sink.buf;
    *outLen = sink.len;
    return UIC_BRIDGE_OK;
}

uic_bridge_status
uic_bridge_assemble_final_frame(
    const uint8_t *staticBytes, size_t staticBytesLen,
    const char *appId, long day, long secondOfDay,
    const uint8_t *signature, size_t signatureLen,
    uint8_t **outBytes, size_t *outLen)
{
    if (!staticBytes || !signature || !outBytes || !outLen) {
        return UIC_BRIDGE_ERR_BAD_ARGUMENT;
    }

    DynamicFrame_t *frame = NULL;
    uic_bridge_status st = parse_and_attach_l2(
        staticBytes, staticBytesLen, appId, day, secondOfDay, &frame);
    if (st != UIC_BRIDGE_OK) return st;

    frame->level2Signature = OCTET_STRING_new_fromBuf(
        &asn_DEF_OCTET_STRING, (const char *)signature, (int)signatureLen);
    if (!frame->level2Signature) {
        ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);
        return UIC_BRIDGE_ERR_ALLOC;
    }

    struct sink sink = { NULL, 0 };
    asn_enc_rval_t enc = uper_encode(
        &asn_DEF_DynamicFrame, frame, sink_write, &sink);
    ASN_STRUCT_FREE(asn_DEF_DynamicFrame, frame);

    if (enc.encoded == -1) {
        free(sink.buf);
        return UIC_BRIDGE_ERR_ENCODE;
    }
    *outBytes = sink.buf;
    *outLen = sink.len;
    return UIC_BRIDGE_OK;
}
