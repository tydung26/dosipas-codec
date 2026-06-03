# UicDynamicFrame UPER codec — developer-side regen + host smoke +
# Java-reference conformance.
#
# Targets:
#   make regen        — re-run asn1c on schema/UicDynamicFrame.asn
#   make test-host    — compile + run the host round-trip C test
#   make fixture      — regenerate conformance/golden/dynamic-frame.bin
#                       via org.uic:barcode:1.4.20 (requires Maven + JDK 17+)
#   make conformance  — byte-compare C codec output vs the golden file.
#                       Auto-runs `fixture` if the golden file is missing.
#   make test-ios     — cross-compile the C codec for iOS device + simulator
#                       slices using xcrun (proves the podspec sources build
#                       cleanly in the iOS toolchain). No linking, .o only.
#   make all          — regen + test-host + conformance
#   make clean        — remove host build artifacts (NOT generated/ or golden/)
#
# Generated C lives under generated/ and is committed; CI does not need
# asn1c installed. Maven is required for fixture regen only — in CI, the
# golden file can be checked in once and revalidated when the schema or
# upstream lib version changes.

SCHEMA   := schema/UicDynamicFrame.asn
GENDIR   := generated
HOSTDIR  := host-tests
BRIDGEDIR := bridge
BUILDDIR := build
CONFDIR  := conformance
GOLDEN   := $(CONFDIR)/golden/dynamic-frame.bin
STATIC_GOLDEN := $(CONFDIR)/golden/static-frame.bin

ASN1C    := asn1c
CC       := cc
CFLAGS   := -Wall -Wno-parentheses-equality -O0 -g -I$(GENDIR) -I$(BRIDGEDIR)
LDFLAGS  :=

GEN_SOURCES    := $(filter-out $(GENDIR)/converter-sample.c,$(wildcard $(GENDIR)/*.c))
BRIDGE_SOURCES := $(wildcard $(BRIDGEDIR)/*.c)

.PHONY: all regen test-host fixture conformance bridge-conformance test-ios sync-spm-header ci regen-fixtures clean

# Keep the SPM public-header copy in lockstep with the canonical bridge header.
# Run after editing bridge/uic-bridge.h; CI guard diffs the two files.
sync-spm-header:
	@cp $(BRIDGEDIR)/uic-bridge.h $(BRIDGEDIR)/include/uic-bridge.h

# Host-side gate run by CI on every PR. Chains the three C tests; the
# Maven harness inside `conformance` re-uses committed goldens, it does
# NOT regenerate them. To bump goldens after a schema change, run
# `make regen-fixtures` explicitly (separate target, see below).
ci: test-host bridge-conformance conformance
	@echo "All host-side tests passed."

# Explicit, opt-in regeneration of `conformance/golden/*.bin` via the
# Java reference encoder (org.uic:barcode:1.4.20). Run only when the
# schema or upstream lib version changes; commit the new goldens
# alongside the change so CI re-validates byte equality.
regen-fixtures: fixture
	@echo "Regenerated golden fixtures. Inspect conformance/golden/*.bin"
	@echo "before committing; CI runs against the committed bytes."

# iOS cross-compile (.o only) — proves the codec builds in the iOS toolchain.
# Skipped silently if xcrun / Xcode is not available (e.g. CI on Linux).
IOS_CFLAGS  := -Wall -Wno-uninitialized-const-pointer -I$(GENDIR) -fno-common
IOS_MIN     := 15.1

all: test-host conformance bridge-conformance

regen:
	@rm -f $(GENDIR)/*.c $(GENDIR)/*.h $(GENDIR)/Makefile.am.sample
	@cd $(GENDIR) && $(ASN1C) -fcompound-names -gen-PER ../$(SCHEMA)
	@rm -f $(GENDIR)/converter-sample.c $(GENDIR)/Makefile.am.sample

test-host: $(BUILDDIR)/round-trip
	@$(BUILDDIR)/round-trip

$(BUILDDIR)/round-trip: $(HOSTDIR)/round-trip.c $(HOSTDIR)/fixture.c $(GEN_SOURCES)
	@mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

fixture:
	@cd $(CONFDIR) && mvn -B -ntp exec:java

conformance: $(BUILDDIR)/conformance $(GOLDEN)
	@$(BUILDDIR)/conformance

$(GOLDEN) $(STATIC_GOLDEN):
	$(MAKE) fixture

$(BUILDDIR)/conformance: $(HOSTDIR)/conformance.c $(HOSTDIR)/fixture.c $(GEN_SOURCES)
	@mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

bridge-conformance: $(BUILDDIR)/bridge-conformance $(STATIC_GOLDEN) $(GOLDEN)
	@$(BUILDDIR)/bridge-conformance

$(BUILDDIR)/bridge-conformance: $(HOSTDIR)/bridge-conformance.c $(BRIDGE_SOURCES) $(GEN_SOURCES)
	@mkdir -p $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

test-ios:
	@command -v xcrun >/dev/null 2>&1 || { echo "xcrun not found — skipping iOS cross-compile (macOS-only)"; exit 0; }
	@for slice in iphoneos iphonesimulator; do \
	  sdk=$$(xcrun --sdk $$slice --show-sdk-path 2>/dev/null) || { echo "$$slice SDK not installed — skipping"; continue; }; \
	  out=$(BUILDDIR)/ios-$$slice; \
	  rm -rf $$out && mkdir -p $$out; \
	  xcrun --sdk $$slice clang -arch arm64 -isysroot $$sdk -mios-version-min=$(IOS_MIN) -Wall -Wno-uninitialized-const-pointer -I$(GENDIR) -fno-common -c $(GEN_SOURCES) || exit 1; \
	  mv -f *.o $$out/; \
	  count=$$(ls $$out/*.o | wc -l | tr -d ' '); \
	  echo "ios/$$slice: $$count objects compiled"; \
	done

clean:
	@rm -rf $(BUILDDIR)
