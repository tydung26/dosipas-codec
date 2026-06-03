package io.github.tydung26.conformance;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.List;

import org.uic.barcode.asn1.datatypesimpl.OctetString;
import org.uic.barcode.asn1.uper.UperEncoder;
import org.uic.barcode.dynamicContent.fdc1.TimeStamp;
import org.uic.barcode.dynamicContent.fdc1.UicDynamicContentDataFDC1;
import org.uic.barcode.dynamicFrame.v2.DataType;
import org.uic.barcode.dynamicFrame.v2.DynamicFrame;
import org.uic.barcode.dynamicFrame.v2.Level1DataType;
import org.uic.barcode.dynamicFrame.v2.Level2DataType;
import org.uic.barcode.dynamicFrame.v2.SequenceOfDataType;

/**
 * Encodes a deterministic V2 DynamicFrame fixture via
 * {@code org.uic:barcode:1.4.20} and writes the UPER bytes to
 * {@code golden/dynamic-frame.bin}. The C codec's output for the same
 * logical fixture MUST be byte-equal to this file.
 *
 * <p>FDC1 inner payload: a fixed {@code appId} + a fixed-clock
 * {@code TimeStamp}.
 *
 * <p>Field values must stay in lockstep with the fixture in
 * {@code host-tests/fixture.c}. Any change requires updating both
 * files in the same commit.
 */
public final class FixtureGenerator {

    private static final String DYNAMIC_CONTENT_APP_ID = "DOSI";
    /** Deterministic clock: 2026-06-02 (day 153) at 10:00:00 UTC. */
    private static final long FIXTURE_DAY_OF_YEAR = 153L;
    private static final long FIXTURE_SECOND_OF_DAY = 36000L;

    private static final byte[] FCB_BYTES =
            "fcb-bytes-placeholder".getBytes(StandardCharsets.US_ASCII);
    private static final byte[] L1_SIGNATURE_BYTES =
            "l1-signature-bytes".getBytes(StandardCharsets.US_ASCII);
    private static final byte[] L2_SIGNATURE_BYTES =
            "device-l2-sig-der".getBytes(StandardCharsets.US_ASCII);

    public static void main(String[] args) throws IOException {
        // Final frame — L2 fully filled. Reference output the bridge must match.
        DynamicFrame full = buildFixture();
        byte[] fullBytes = UperEncoder.encode(full);
        writeFile("golden/dynamic-frame.bin", fullBytes);

        // Static frame with the L2 slot empty. Used as `staticBytes` input
        // to the bridge; bridge fills L2 + signature and must reproduce the
        // full frame above byte-for-byte.
        DynamicFrame staticOnly = buildStaticFixture();
        byte[] staticBytes = UperEncoder.encode(staticOnly);
        writeFile("golden/static-frame.bin", staticBytes);
    }

    private static void writeFile(String relativePath, byte[] bytes) throws IOException {
        Path out = Paths.get(relativePath);
        if (out.getParent() != null) Files.createDirectories(out.getParent());
        Files.write(out, bytes);
        System.out.printf("[fixture] wrote %d bytes -> %s%n",
                bytes.length, out.toAbsolutePath());
    }

    /** Static frame — L1 filled, L2 slot empty. */
    static DynamicFrame buildStaticFixture() {
        DynamicFrame frame = buildFixture();
        Level2DataType l2 = frame.getLevel2SignedData();
        l2.setLevel2Data(null);
        frame.setLevel2Signature(null);
        return frame;
    }

    static DynamicFrame buildFixture() {
        Level1DataType l1 = new Level1DataType();
        l1.securityProviderNum = 30000L;
        l1.keyId = 3L;

        DataType fcb = new DataType();
        fcb.format = "FCB3";
        fcb.data = new OctetString(FCB_BYTES);
        l1.data = new SequenceOfDataType(List.of(fcb));

        Level2DataType l2 = new Level2DataType();
        l2.setLevel1Data(l1);
        l2.setLevel1Signature(L1_SIGNATURE_BYTES);

        // FDC1 inner payload — appId + TimeStamp.
        UicDynamicContentDataFDC1 fdc1 = new UicDynamicContentDataFDC1();
        fdc1.setAppId(DYNAMIC_CONTENT_APP_ID);
        TimeStamp ts = new TimeStamp();
        ts.day = FIXTURE_DAY_OF_YEAR;
        ts.secondOfDay = FIXTURE_SECOND_OF_DAY;
        fdc1.setTimeStamp(ts);
        byte[] fdc1Bytes = UperEncoder.encode(fdc1);

        DataType l2inner = new DataType();
        l2inner.format = "FDC1";
        l2inner.data = new OctetString(fdc1Bytes);
        l2.setLevel2Data(l2inner);

        DynamicFrame frame = new DynamicFrame();
        frame.format = "DT2";
        frame.setLevel2SignedData(l2);
        frame.setLevel2Signature(new OctetString(L2_SIGNATURE_BYTES));
        return frame;
    }
}
