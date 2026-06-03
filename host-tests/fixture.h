/*
 * Shared deterministic fixture for the round-trip and conformance tests.
 * The fixture must stay in lockstep with the Java reference at
 * `conformance/src/main/java/io/github/tydung26/conformance/FixtureGenerator.java`.
 * Any change requires updating both files in the same commit.
 */
#ifndef DOSIPAS_CODEC_FIXTURE_H_
#define DOSIPAS_CODEC_FIXTURE_H_

#include "DynamicFrame.h"

DynamicFrame_t *build_fixture(void);

#endif /* DOSIPAS_CODEC_FIXTURE_H_ */
