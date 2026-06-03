#include "fixture.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "Level1DataType.h"
#include "Level2DataType.h"
#include "DataType.h"
#include "OCTET_STRING.h"
#include "TimeStamp.h"
#include "UicDynamicContentDataFDC1.h"
#include "IA5String.h"

/* Deterministic clock — must match FixtureGenerator.java. */
#define FIXTURE_DAY_OF_YEAR   153L
#define FIXTURE_SECOND_OF_DAY 36000L
#define FIXTURE_APP_ID        "DOSI"

/* Streaming sink that grows an OCTET_STRING_t buffer. */
struct grow_sink {
    uint8_t *buf;
    size_t   size;
};

static int
grow_sink_write(const void *buffer, size_t size, void *app_key)
{
    struct grow_sink *s = (struct grow_sink *)app_key;
    uint8_t *grown = realloc(s->buf, s->size + size);
    if (!grown) return -1;
    memcpy(grown + s->size, buffer, size);
    s->buf = grown;
    s->size += size;
    return 0;
}

/* Build + UPER-encode the FDC1 inner payload — `UicDynamicContentDataFDC1`
 * with `appId` + `TimeStamp` set. */
static OCTET_STRING_t *
build_fdc1_payload(void)
{
    UicDynamicContentDataFDC1_t fdc1 = { 0 };
    fdc1.appId = OCTET_STRING_new_fromBuf(
        &asn_DEF_IA5String, FIXTURE_APP_ID, (int)strlen(FIXTURE_APP_ID));

    TimeStamp_t ts = { 0 };
    ts.day = FIXTURE_DAY_OF_YEAR;
    ts.secondOfDay = FIXTURE_SECOND_OF_DAY;
    fdc1.timeStamp = &ts;

    struct grow_sink sink = { NULL, 0 };
    asn_enc_rval_t enc = uper_encode(
        &asn_DEF_UicDynamicContentDataFDC1, &fdc1,
        grow_sink_write, &sink);
    assert(enc.encoded != -1);

    OCTET_STRING_t *out = OCTET_STRING_new_fromBuf(
        &asn_DEF_OCTET_STRING, (const char *)sink.buf, (int)sink.size);
    free(sink.buf);

    /* Detach the stack-only `ts` pointer before letting `fdc1`'s
     * stack storage go out of scope; asn_OCTET_STRING members allocated
     * via OCTET_STRING_fromString live on heap and will leak per-run —
     * acceptable for the smoke/conformance test. */
    fdc1.timeStamp = NULL;
    return out;
}

DynamicFrame_t *
build_fixture(void)
{
    DynamicFrame_t *frame = calloc(1, sizeof(*frame));
    assert(frame);

    OCTET_STRING_fromString(&frame->format, "DT2");

    Level1DataType_t *l1 = &frame->level2SignedData.level1Data;

    long *secProv = calloc(1, sizeof(long));
    assert(secProv);
    *secProv = 30000L;
    l1->securityProviderNum = secProv;

    long *keyIdVal = calloc(1, sizeof(long));
    assert(keyIdVal);
    *keyIdVal = 3L;
    l1->keyId = keyIdVal;

    DataType_t *fcb = calloc(1, sizeof(*fcb));
    assert(fcb);
    OCTET_STRING_fromString(&fcb->format, "FCB3");
    OCTET_STRING_fromBuf(&fcb->data, "fcb-bytes-placeholder", 21);
    ASN_SEQUENCE_ADD(&l1->data.list, fcb);

    frame->level2SignedData.level1Signature = OCTET_STRING_new_fromBuf(
        &asn_DEF_OCTET_STRING, "l1-signature-bytes", 18);

    /* level2Data wraps the UPER-encoded FDC1 payload with format="FDC1". */
    OCTET_STRING_t *fdc1Bytes = build_fdc1_payload();
    DataType_t *l2inner = calloc(1, sizeof(*l2inner));
    assert(l2inner);
    OCTET_STRING_fromString(&l2inner->format, "FDC1");
    l2inner->data = *fdc1Bytes;
    free(fdc1Bytes); /* shell only — buf was transferred. */
    frame->level2SignedData.level2Data = l2inner;

    frame->level2Signature = OCTET_STRING_new_fromBuf(
        &asn_DEF_OCTET_STRING, "device-l2-sig-der", 17);

    return frame;
}
