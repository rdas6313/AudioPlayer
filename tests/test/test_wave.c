#include "unity.h"
#include "wave.c"

/* Capture wave.c enum values before stdlib.h -> endian.h defines BIG_ENDIAN / LITTLE_ENDIAN macros */
static const Endianess WAVE_ENUM_BIG_ENDIAN = BIG_ENDIAN;
static const Endianess WAVE_ENUM_LITTLE_ENDIAN = LITTLE_ENDIAN;

#include <stdio.h>
#include <stdlib.h>

void setUp(void)
{
}

void tearDown(void)
{
}

/* 1. Tests for getCpuEndian */

void test_getCpuEndian_ShouldMatchHostCpuByteOrder(void)
{
    uint32_t probe = 0x12345678U;
    uint8_t firstByte = *((uint8_t*)&probe);

    if (firstByte == 0x12U)
    {
        TEST_ASSERT_EQUAL(WAVE_ENUM_BIG_ENDIAN, getCpuEndian());
    }
    else
    {
        TEST_ASSERT_EQUAL(WAVE_ENUM_LITTLE_ENDIAN, getCpuEndian());
    }
}

/* 2. Tests for convertEndianess */

void test_convertEndianess_ShouldReturnNull_WhenPointerIsNull(void)
{
    TEST_ASSERT_NULL(convertEndianess(NULL, 4U));
}

void test_convertEndianess_ShouldReverse4Bytes_AndNotTouchAdjacentMemory(void)
{
    uint8_t buffer[5] = {0x12U, 0x34U, 0x56U, 0x78U, 0xAAU};
    uint8_t expected[5] = {0x78U, 0x56U, 0x34U, 0x12U, 0xAAU};

    uint8_t* ret = convertEndianess(buffer, 4U);

    TEST_ASSERT_EQUAL_PTR(buffer, ret);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, buffer, 5U);
}

void test_convertEndianess_ShouldReverse2Bytes_AndNotTouchAdjacentMemory(void)
{
    uint8_t buffer[3] = {0x12U, 0x34U, 0xFFU};
    uint8_t expected[3] = {0x34U, 0x12U, 0xFFU};

    uint8_t* ret = convertEndianess(buffer, 2U);

    TEST_ASSERT_EQUAL_PTR(buffer, ret);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, buffer, 3U);
}

void test_convertEndianess_ShouldKeepSingleByteUnchanged(void)
{
    uint8_t buffer[2] = {0xABU, 0xCDU};
    uint8_t expected[2] = {0xABU, 0xCDU};

    uint8_t* ret = convertEndianess(buffer, 1U);

    TEST_ASSERT_EQUAL_PTR(buffer, ret);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, buffer, 2U);
}

void test_convertEndianess_ShouldLeaveBufferUnchanged_WhenSizeIsZero(void)
{
    uint8_t buffer[2] = {0xABU, 0xCDU};
    uint8_t expected[2] = {0xABU, 0xCDU};

    uint8_t* ret = convertEndianess(buffer, 0U);

    TEST_ASSERT_EQUAL_PTR(buffer, ret);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, buffer, 2U);
}

void test_convertEndianess_ShouldRestoreOriginalBytes_WhenCalledTwice(void)
{
    uint8_t buffer[5] = {0x52U, 0x49U, 0x46U, 0x46U, 0xEEU};
    uint8_t original[5] = {0x52U, 0x49U, 0x46U, 0x46U, 0xEEU};

    convertEndianess(buffer, 4U);
    convertEndianess(buffer, 4U);

    TEST_ASSERT_EQUAL_HEX8_ARRAY(original, buffer, 5U);
}

/* 3. Tests for getChunkId (stored big-endian in WAVE file) */

void test_getChunkId_ShouldReturnRiffId_InHostValueForm(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_HEX32(0x52494646U, getChunkId(chunk));
}

void test_getChunkId_ShouldReturnFmtId_ForSubchunkAtOffset(void)
{
    _Alignas(uint32_t) uint8_t buffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_HEX32(0x666D7420U, getChunkId(&buffer[12]));
}

void test_getChunkId_ShouldReturnDataId_InHostValueForm(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        'd', 'a', 't', 'a',
        0x00U, 0x9AU, 0x08U, 0x00U
    };

    TEST_ASSERT_EQUAL_HEX32(0x64617461U, getChunkId(chunk));
}

void test_getChunkId_ShouldDecodeArbitraryBigEndian4Bytes(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        0x12U, 0x34U, 0x56U, 0x78U,
        0x00U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_HEX32(0x12345678U, getChunkId(chunk));
}

/* 4. Tests for getChunkSize (stored little-endian in WAVE file) */

void test_getChunkSize_ShouldReturnZero_WhenSizeBytesAreZero(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_UINT32(0U, getChunkSize(chunk));
}

void test_getChunkSize_ShouldReturn16_ForPcmFmtChunk(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_UINT32(16U, getChunkSize(chunk));
}

void test_getChunkSize_ShouldDecodeMultiByteLittleEndianSize(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x9AU, 0x08U, 0x00U
    };

    TEST_ASSERT_EQUAL_UINT32(0x00089A24U, getChunkSize(chunk));
}

/* 5. Tests for getChunk */

void test_getChunk_ShouldReturnPayloadPointerEightBytesAfterChunkStart(void)
{
    _Alignas(uint32_t) uint8_t chunk[] = {
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U, 0x02U, 0x00U
    };

    uint8_t* payload = getChunk(chunk);

    TEST_ASSERT_EQUAL_PTR(&chunk[8], payload);
    TEST_ASSERT_EQUAL_UINT8(0x01U, payload[0]);
    TEST_ASSERT_EQUAL_UINT8(0x02U, payload[2]);
}

void test_getChunk_ShouldReturnPayloadPointer_ForSubchunkAtOffset(void)
{
    _Alignas(uint32_t) uint8_t buffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };

    uint8_t* dataPayload = getChunk(&buffer[12]);

    TEST_ASSERT_EQUAL_PTR(&buffer[20], dataPayload);
    TEST_ASSERT_EQUAL_HEX8(0xAAU, dataPayload[0]);
    TEST_ASSERT_EQUAL_HEX8(0xDDU, dataPayload[3]);
}

/* 6. Tests for isValidContainer */

void test_isValidContainer_ShouldReturnTrue_ForValidRiffWaveHeader(void)
{
    _Alignas(uint32_t) uint8_t validWave[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' '
    };

    TEST_ASSERT_EQUAL_UINT8(TRUE, isValidContainer(validWave));
}

void test_isValidContainer_ShouldPreserveSubsequentBytesAndRemainValidOnRepeatedCalls(void)
{
    _Alignas(uint32_t) uint8_t validWave[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' '
    };

    TEST_ASSERT_EQUAL_UINT8(TRUE, isValidContainer(validWave));
    TEST_ASSERT_EQUAL_UINT8(TRUE, isValidContainer(validWave));
    TEST_ASSERT_EQUAL_HEX8('f', validWave[12]);
}

void test_isValidContainer_ShouldReturnFalse_WhenChunkIdIsNotRiff(void)
{
    _Alignas(uint32_t) uint8_t invalidChunkId[] = {
        'R', 'I', 'F', 'X',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        0x00U
    };

    TEST_ASSERT_EQUAL_UINT8(FALSE, isValidContainer(invalidChunkId));
}

void test_isValidContainer_ShouldReturnFalse_WhenFormatIsNotWave(void)
{
    _Alignas(uint32_t) uint8_t invalidFormat[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'A', 'V', 'I', ' ',
        0x00U
    };

    TEST_ASSERT_EQUAL_UINT8(FALSE, isValidContainer(invalidFormat));
}

/* 7. Tests for getFmtSubChunk */

void test_getFmtSubChunk_ShouldReturnFmtChunkPointer_WhenFmtFollowsWaveHeader(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U, /* RIFF size = 36 -> total 44 bytes */
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U, /* fmt size = 16 */
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x44U, 0xACU, 0x00U, 0x00U, /* 44100 Hz */
        0x10U, 0xB1U, 0x02U, 0x00U, /* Byte rate */
        0x04U, 0x00U,               /* Block align */
        0x10U, 0x00U,               /* 16 bits/sample */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_PTR(&wavBuffer[12], getFmtSubChunk(wavBuffer));
}

void test_getFmtSubChunk_ShouldSkipPrecedingChunkAndReturnFmtChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U, /* RIFF size = 48 -> total 56 bytes */
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',         /* offset 12 */
        0x04U, 0x00U, 0x00U, 0x00U, /* JUNK payload size = 4 */
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,
        0x80U, 0x3EU, 0x00U, 0x00U,
        0x00U, 0x7DU, 0x00U, 0x00U,
        0x02U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_PTR(&wavBuffer[24], getFmtSubChunk(wavBuffer));
}

void test_getFmtSubChunk_ShouldSkipMultiplePrecedingChunksAndReturnFmtChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x3CU, 0x00U, 0x00U, 0x00U, /* RIFF size = 60 -> total 68 bytes */
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',         /* offset 12 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x11U, 0x22U, 0x33U, 0x44U,
        'L', 'I', 'S', 'T',         /* offset 24 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x55U, 0x66U, 0x77U, 0x88U,
        'f', 'm', 't', ' ',         /* offset 36 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_EQUAL_PTR(&wavBuffer[36], getFmtSubChunk(wavBuffer));
}

void test_getFmtSubChunk_ShouldReturnNull_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U
    };

    TEST_ASSERT_NULL(getFmtSubChunk(invalidBuffer));
}

void test_getFmtSubChunk_ShouldReturnNull_WhenFmtChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x10U, 0x00U, 0x00U, 0x00U, /* RIFF size = 16 -> total 24 bytes */
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U
    };

    TEST_ASSERT_NULL(getFmtSubChunk(noFmtBuffer));
}

void test_getFmtSubChunk_ShouldReturnNull_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U, /* RIFF size = 4 -> total 12 bytes */
        'W', 'A', 'V', 'E'
    };

    TEST_ASSERT_NULL(getFmtSubChunk(headerOnlyBuffer));
}

/* 8. Tests for getDataSubChunk */

void test_getDataSubChunk_ShouldReturnDataChunkPointer_WhenDataFollowsFmtChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x28U, 0x00U, 0x00U, 0x00U, /* RIFF size = 40 -> total 48 bytes */
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U, /* fmt size = 16 */
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x44U, 0xACU, 0x00U, 0x00U, /* 44100 Hz */
        0x10U, 0xB1U, 0x02U, 0x00U, /* Byte rate */
        0x04U, 0x00U,               /* Block align */
        0x10U, 0x00U,               /* 16 bits/sample */
        'd', 'a', 't', 'a',         /* offset 36 */
        0x04U, 0x00U, 0x00U, 0x00U, /* data size = 4 */
        0x11U, 0x22U, 0x33U, 0x44U
    };

    TEST_ASSERT_EQUAL_PTR(&wavBuffer[36], getDataSubChunk(wavBuffer));
}

void test_getDataSubChunk_ShouldReturnDataChunkPointer_WhenDataImmediatelyFollowsWaveHeader(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x10U, 0x00U, 0x00U, 0x00U, /* RIFF size = 16 -> total 24 bytes */
        'W', 'A', 'V', 'E',
        'd', 'a', 't', 'a',         /* offset 12 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };

    TEST_ASSERT_EQUAL_PTR(&wavBuffer[12], getDataSubChunk(wavBuffer));
}

void test_getDataSubChunk_ShouldSkipMultipleSubchunksAndReturnDataChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x40U, 0x00U, 0x00U, 0x00U, /* RIFF size = 64 -> total 72 bytes */
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',         /* offset 12 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,
        0x80U, 0x3EU, 0x00U, 0x00U,
        0x00U, 0x7DU, 0x00U, 0x00U,
        0x02U, 0x00U,
        0x10U, 0x00U,
        'L', 'I', 'S', 'T',         /* offset 48 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x55U, 0x66U, 0x77U, 0x88U,
        'd', 'a', 't', 'a',         /* offset 60 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U
    };

    TEST_ASSERT_EQUAL_PTR(&wavBuffer[60], getDataSubChunk(wavBuffer));
}

void test_getDataSubChunk_ShouldReturnNull_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x10U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U
    };

    TEST_ASSERT_NULL(getDataSubChunk(invalidBuffer));
}

void test_getDataSubChunk_ShouldReturnNull_WhenDataChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noDataBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U, /* RIFF size = 28 -> total 36 bytes */
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U
    };

    TEST_ASSERT_NULL(getDataSubChunk(noDataBuffer));
}

void test_getDataSubChunk_ShouldReturnNull_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U, /* RIFF size = 4 -> total 12 bytes */
        'W', 'A', 'V', 'E'
    };

    TEST_ASSERT_NULL(getDataSubChunk(headerOnlyBuffer));
}

/* 9. Tests for getAudioFormats (little-endian 16-bit field in WAVE fmt chunk) */

void test_getAudioFormats_ShouldReturnPcm_ForValidPcmWave(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U, /* fmt size = 16 */
        0x01U, 0x00U,               /* audioFormat = 1 (PCM, little-endian) */
        0x02U, 0x00U,               /* channels = 2 */
        0x44U, 0xACU, 0x00U, 0x00U, /* sampleRate = 44100 */
        0x10U, 0xB1U, 0x02U, 0x00U, /* byteRate */
        0x04U, 0x00U,               /* blockAlign */
        0x10U, 0x00U,               /* bitsPerSample = 16 */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t audioFormat = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioFormats(wavBuffer, &audioFormat));
    TEST_ASSERT_EQUAL_UINT16(PCM, audioFormat);
}

void test_getAudioFormats_ShouldDecodeMultiByteLittleEndianFormat(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0xFEU, 0xFFU,               /* 0xFFFE (WAVE_FORMAT_EXTENSIBLE) in little-endian */
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t audioFormat = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioFormats(wavBuffer, &audioFormat));
    TEST_ASSERT_EQUAL_HEX16(0xFFFEU, audioFormat);
}

void test_getAudioFormats_ShouldReturnFormat_WhenFmtFollowsPrecedingChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x03U, 0x00U,               /* IEEE float format (3) in little-endian */
        0x01U, 0x00U,
        0x80U, 0x3EU, 0x00U, 0x00U,
        0x00U, 0x7DU, 0x00U, 0x00U,
        0x04U, 0x00U,
        0x20U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t audioFormat = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioFormats(wavBuffer, &audioFormat));
    TEST_ASSERT_EQUAL_UINT16(3U, audioFormat);
}

void test_getAudioFormats_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U
    };
    uint16_t audioFormat = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioFormats(invalidBuffer, &audioFormat));
}

void test_getAudioFormats_ShouldReturnError_WhenFmtSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U, /* RIFF size = 28 -> total 36 bytes */
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U,
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };
    uint16_t audioFormat = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioFormats(noFmtBuffer, &audioFormat));
}

void test_getAudioFormats_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U, /* RIFF size = 4 -> total 12 bytes */
        'W', 'A', 'V', 'E'
    };
    uint16_t audioFormat = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioFormats(headerOnlyBuffer, &audioFormat));
}

/* 10. Tests for getSampleRate (little-endian 32-bit field at fmtChunkPtr + 12) */

void test_getSampleRate_ShouldReturn44100_ForStandardWave(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x44U, 0xACU, 0x00U, 0x00U, /* sampleRate = 44100 (little-endian) */
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t sampleRate = 0U;

    TEST_ASSERT_EQUAL(OK, getSampleRate(wavBuffer, &sampleRate));
    TEST_ASSERT_EQUAL_UINT32(44100U, sampleRate);
}

void test_getSampleRate_ShouldReturn48000_WhenFmtFollowsPrecedingChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x80U, 0xBBU, 0x00U, 0x00U, /* sampleRate = 48000 (little-endian) */
        0x00U, 0xEEU, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t sampleRate = 0U;

    TEST_ASSERT_EQUAL(OK, getSampleRate(wavBuffer, &sampleRate));
    TEST_ASSERT_EQUAL_UINT32(48000U, sampleRate);
}

void test_getSampleRate_ShouldDecodeAllFourLittleEndianBytes(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,
        0x78U, 0x56U, 0x34U, 0x12U, /* 0x12345678 in little-endian */
        0x00U, 0x00U, 0x00U, 0x00U,
        0x02U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t sampleRate = 0U;

    TEST_ASSERT_EQUAL(OK, getSampleRate(wavBuffer, &sampleRate));
    TEST_ASSERT_EQUAL_HEX32(0x12345678U, sampleRate);
}

void test_getSampleRate_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U
    };
    uint32_t sampleRate = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getSampleRate(invalidBuffer, &sampleRate));
}

void test_getSampleRate_ShouldReturnError_WhenFmtSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U,
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };
    uint32_t sampleRate = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getSampleRate(noFmtBuffer, &sampleRate));
}

void test_getSampleRate_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint32_t sampleRate = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getSampleRate(headerOnlyBuffer, &sampleRate));
}

/* 11. Tests for getByteRate (little-endian 32-bit field at fmtChunkPtr + 16) */

void test_getByteRate_ShouldReturn176400_ForStandardCdQualityStereo16BitWave(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x44U, 0xACU, 0x00U, 0x00U, /* sampleRate = 44100 */
        0x10U, 0xB1U, 0x02U, 0x00U, /* byteRate = 176400 (0x0002B110, little-endian) */
        0x04U, 0x00U,               /* blockAlign = 4 */
        0x10U, 0x00U,               /* bitsPerSample = 16 */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t byteRate = 0U;

    TEST_ASSERT_EQUAL(OK, getByteRate(wavBuffer, &byteRate));
    TEST_ASSERT_EQUAL_UINT32(176400U, byteRate);
}

void test_getByteRate_ShouldReturn192000_WhenFmtFollowsPrecedingChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x80U, 0xBBU, 0x00U, 0x00U, /* sampleRate = 48000 */
        0x00U, 0xEEU, 0x02U, 0x00U, /* byteRate = 192000 (0x0002EE00, little-endian) */
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t byteRate = 0U;

    TEST_ASSERT_EQUAL(OK, getByteRate(wavBuffer, &byteRate));
    TEST_ASSERT_EQUAL_UINT32(192000U, byteRate);
}

void test_getByteRate_ShouldDecodeAllFourLittleEndianBytes(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x78U, 0x56U, 0x34U, 0x12U, /* 0x12345678 in little-endian */
        0x02U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t byteRate = 0U;

    TEST_ASSERT_EQUAL(OK, getByteRate(wavBuffer, &byteRate));
    TEST_ASSERT_EQUAL_HEX32(0x12345678U, byteRate);
}

void test_getByteRate_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U
    };
    uint32_t byteRate = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getByteRate(invalidBuffer, &byteRate));
}

void test_getByteRate_ShouldReturnError_WhenFmtSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U,
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };
    uint32_t byteRate = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getByteRate(noFmtBuffer, &byteRate));
}

void test_getByteRate_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint32_t byteRate = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getByteRate(headerOnlyBuffer, &byteRate));
}

/* 12. Tests for getBlockAligned (little-endian 16-bit field at fmtChunkPtr + 20) */

void test_getBlockAligned_ShouldReturn4_ForStereo16BitWave(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x44U, 0xACU, 0x00U, 0x00U, /* sampleRate = 44100 */
        0x10U, 0xB1U, 0x02U, 0x00U, /* byteRate = 176400 */
        0x04U, 0x00U,               /* blockAlign = 4 (little-endian) */
        0x10U, 0x00U,               /* bitsPerSample = 16 */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t blockAlign = 0U;

    TEST_ASSERT_EQUAL(OK, getBlockAligned(wavBuffer, &blockAlign));
    TEST_ASSERT_EQUAL_UINT16(4U, blockAlign);
}

void test_getBlockAligned_ShouldReturn2_WhenFmtFollowsPrecedingChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x01U, 0x00U,               /* Mono */
        0x80U, 0x3EU, 0x00U, 0x00U, /* sampleRate = 16000 */
        0x00U, 0x7DU, 0x00U, 0x00U, /* byteRate = 32000 */
        0x02U, 0x00U,               /* blockAlign = 2 (little-endian) */
        0x10U, 0x00U,               /* bitsPerSample = 16 */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t blockAlign = 0U;

    TEST_ASSERT_EQUAL(OK, getBlockAligned(wavBuffer, &blockAlign));
    TEST_ASSERT_EQUAL_UINT16(2U, blockAlign);
}

void test_getBlockAligned_ShouldDecodeBothLittleEndianBytes(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x34U, 0x12U,               /* 0x1234 in little-endian */
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t blockAlign = 0U;

    TEST_ASSERT_EQUAL(OK, getBlockAligned(wavBuffer, &blockAlign));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, blockAlign);
}

void test_getBlockAligned_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U
    };
    uint16_t blockAlign = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getBlockAligned(invalidBuffer, &blockAlign));
}

void test_getBlockAligned_ShouldReturnError_WhenFmtSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U,
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };
    uint16_t blockAlign = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getBlockAligned(noFmtBuffer, &blockAlign));
}

void test_getBlockAligned_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint16_t blockAlign = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getBlockAligned(headerOnlyBuffer, &blockAlign));
}

/* 13. Tests for getBitsPerSample (little-endian 16-bit field at fmtChunkPtr + 22) */

void test_getBitsPerSample_ShouldReturn16_For16BitPcmWave(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x44U, 0xACU, 0x00U, 0x00U, /* sampleRate = 44100 */
        0x10U, 0xB1U, 0x02U, 0x00U, /* byteRate = 176400 */
        0x04U, 0x00U,               /* blockAlign = 4 */
        0x10U, 0x00U,               /* bitsPerSample = 16 (little-endian) */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t bitsPerSample = 0U;

    TEST_ASSERT_EQUAL(OK, getBitsPerSample(wavBuffer, &bitsPerSample));
    TEST_ASSERT_EQUAL_UINT16(16U, bitsPerSample);
}

void test_getBitsPerSample_ShouldReturn24_WhenFmtFollowsPrecedingChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* Stereo */
        0x80U, 0xBBU, 0x00U, 0x00U, /* sampleRate = 48000 */
        0x00U, 0x65U, 0x04U, 0x00U, /* byteRate = 288000 */
        0x06U, 0x00U,               /* blockAlign = 6 */
        0x18U, 0x00U,               /* bitsPerSample = 24 (little-endian) */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t bitsPerSample = 0U;

    TEST_ASSERT_EQUAL(OK, getBitsPerSample(wavBuffer, &bitsPerSample));
    TEST_ASSERT_EQUAL_UINT16(24U, bitsPerSample);
}

void test_getBitsPerSample_ShouldDecodeBothLittleEndianBytes(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x34U, 0x12U,               /* 0x1234 in little-endian */
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t bitsPerSample = 0U;

    TEST_ASSERT_EQUAL(OK, getBitsPerSample(wavBuffer, &bitsPerSample));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, bitsPerSample);
}

void test_getBitsPerSample_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U
    };
    uint16_t bitsPerSample = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getBitsPerSample(invalidBuffer, &bitsPerSample));
}

void test_getBitsPerSample_ShouldReturnError_WhenFmtSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U,
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };
    uint16_t bitsPerSample = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getBitsPerSample(noFmtBuffer, &bitsPerSample));
}

void test_getBitsPerSample_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint16_t bitsPerSample = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getBitsPerSample(headerOnlyBuffer, &bitsPerSample));
}

/* 14. Tests for getAudioDataSize (little-endian 32-bit size in data subchunk) */

void test_getAudioDataSize_ShouldReturn4_ForStandardWaveWithDataSubchunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x28U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',         /* offset 36 */
        0x04U, 0x00U, 0x00U, 0x00U, /* data size = 4 (little-endian) */
        0x11U, 0x22U, 0x33U, 0x44U
    };
    uint32_t dataSize = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioDataSize(wavBuffer, &dataSize));
    TEST_ASSERT_EQUAL_UINT32(4U, dataSize);
}

void test_getAudioDataSize_ShouldReturnSize_WhenDataFollowsMultipleSubchunks(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x40U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',         /* offset 12 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,
        0x80U, 0x3EU, 0x00U, 0x00U,
        0x00U, 0x7DU, 0x00U, 0x00U,
        0x02U, 0x00U,
        0x10U, 0x00U,
        'L', 'I', 'S', 'T',         /* offset 48 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x55U, 0x66U, 0x77U, 0x88U,
        'd', 'a', 't', 'a',         /* offset 60 */
        0x00U, 0x9AU, 0x08U, 0x00U, /* data size = 563712 (0x00089A00, little-endian) */
        0x01U, 0x02U, 0x03U, 0x04U
    };
    uint32_t dataSize = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioDataSize(wavBuffer, &dataSize));
    TEST_ASSERT_EQUAL_UINT32(0x00089A00U, dataSize);
}

void test_getAudioDataSize_ShouldDecodeAllFourLittleEndianBytes(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x10U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'd', 'a', 't', 'a',
        0x78U, 0x56U, 0x34U, 0x12U, /* 0x12345678 in little-endian */
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint32_t dataSize = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioDataSize(wavBuffer, &dataSize));
    TEST_ASSERT_EQUAL_HEX32(0x12345678U, dataSize);
}

void test_getAudioDataSize_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x10U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U
    };
    uint32_t dataSize = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioDataSize(invalidBuffer, &dataSize));
}

void test_getAudioDataSize_ShouldReturnError_WhenDataSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noDataBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U
    };
    uint32_t dataSize = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioDataSize(noDataBuffer, &dataSize));
}

void test_getAudioDataSize_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint32_t dataSize = 0xFFFFFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioDataSize(headerOnlyBuffer, &dataSize));
}

/* 15. Tests for getAudioData (returns pointer to audio samples in data subchunk) */

void test_getAudioData_ShouldReturnPayloadPointer_ForStandardWaveWithDataSubchunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x28U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',         /* offset 36 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x11U, 0x22U, 0x33U, 0x44U  /* audio data payload starts at offset 44 */
    };
    uint8_t status = ERROR;

    uint8_t* audioData = getAudioData(wavBuffer, &status);

    TEST_ASSERT_EQUAL_UINT8(OK, status);
    TEST_ASSERT_EQUAL_PTR(&wavBuffer[44], audioData);
    TEST_ASSERT_EQUAL_HEX8(0x11U, audioData[0]);
    TEST_ASSERT_EQUAL_HEX8(0x44U, audioData[3]);
}

void test_getAudioData_ShouldReturnPayloadPointer_WhenDataFollowsMultipleSubchunks(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x40U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',         /* offset 12 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,
        0x80U, 0x3EU, 0x00U, 0x00U,
        0x00U, 0x7DU, 0x00U, 0x00U,
        0x02U, 0x00U,
        0x10U, 0x00U,
        'L', 'I', 'S', 'T',         /* offset 48 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0x55U, 0x66U, 0x77U, 0x88U,
        'd', 'a', 't', 'a',         /* offset 60 */
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU  /* audio data payload starts at offset 68 */
    };
    uint8_t status = ERROR;

    uint8_t* audioData = getAudioData(wavBuffer, &status);

    TEST_ASSERT_EQUAL_UINT8(OK, status);
    TEST_ASSERT_EQUAL_PTR(&wavBuffer[68], audioData);
    TEST_ASSERT_EQUAL_HEX8(0xAAU, audioData[0]);
    TEST_ASSERT_EQUAL_HEX8(0xDDU, audioData[3]);
}

void test_getAudioData_ShouldReturnNullAndError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x10U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U
    };
    uint8_t status = OK;

    uint8_t* audioData = getAudioData(invalidBuffer, &status);

    TEST_ASSERT_NULL(audioData);
    TEST_ASSERT_EQUAL_UINT8(ERROR, status);
}

void test_getAudioData_ShouldReturnNullAndError_WhenDataSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noDataBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U,
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U
    };
    uint8_t status = OK;

    uint8_t* audioData = getAudioData(noDataBuffer, &status);

    TEST_ASSERT_NULL(audioData);
    TEST_ASSERT_EQUAL_UINT8(ERROR, status);
}

void test_getAudioData_ShouldReturnNullAndError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint8_t status = OK;

    uint8_t* audioData = getAudioData(headerOnlyBuffer, &status);

    TEST_ASSERT_NULL(audioData);
    TEST_ASSERT_EQUAL_UINT8(ERROR, status);
}

/* 16. Integration test using real WAV file sample/sample-3s.wav */

void test_RealSampleWaveFile_ShouldParseAndPrintAllMetadata(void)
{
    FILE* fp = fopen("../sample/sample-3s.wav", "rb");
    if (fp == NULL)
    {
        fp = fopen("sample/sample-3s.wav", "rb");
    }
    if (fp == NULL)
    {
        fp = fopen("/home/rdas6313/Documents/embedded/AudioPlayer/sample/sample-3s.wav", "rb");
    }
    TEST_ASSERT_NOT_NULL_MESSAGE(fp, "Failed to open sample/sample-3s.wav");

    TEST_ASSERT_EQUAL_INT(0, fseek(fp, 0L, SEEK_END));
    long fileSize = ftell(fp);
    TEST_ASSERT_GREATER_THAN_INT32(44, (int32_t)fileSize);
    rewind(fp);

    uint8_t* wavData = (uint8_t*)malloc((size_t)fileSize);
    TEST_ASSERT_NOT_NULL(wavData);

    size_t bytesRead = fread(wavData, 1U, (size_t)fileSize, fp);
    fclose(fp);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)fileSize, (uint32_t)bytesRead);

    uint16_t audioFormat = 0U;
    uint32_t sampleRate = 0U;
    uint32_t byteRate = 0U;
    uint16_t blockAlign = 0U;
    uint16_t bitsPerSample = 0U;
    uint32_t audioDataSize = 0U;
    uint8_t audioDataStatus = ERROR;

    TEST_ASSERT_EQUAL(OK, getAudioFormats(wavData, &audioFormat));
    TEST_ASSERT_EQUAL(OK, getSampleRate(wavData, &sampleRate));
    TEST_ASSERT_EQUAL(OK, getByteRate(wavData, &byteRate));
    TEST_ASSERT_EQUAL(OK, getBlockAligned(wavData, &blockAlign));
    TEST_ASSERT_EQUAL(OK, getBitsPerSample(wavData, &bitsPerSample));
    TEST_ASSERT_EQUAL(OK, getAudioDataSize(wavData, &audioDataSize));

    uint8_t* audioDataPtr = getAudioData(wavData, &audioDataStatus);
    TEST_ASSERT_EQUAL_UINT8(OK, audioDataStatus);
    TEST_ASSERT_EQUAL_PTR(&wavData[44], audioDataPtr);

    char msg[256];
    snprintf(msg,
             sizeof(msg),
             "sample-3s.wav -> AudioFormat=%u, SampleRate=%lu Hz, ByteRate=%lu B/s, BlockAlign=%u B, BitsPerSample=%u, DataSize=%lu B",
             (unsigned int)audioFormat,
             (unsigned long)sampleRate,
             (unsigned long)byteRate,
             (unsigned int)blockAlign,
             (unsigned int)bitsPerSample,
             (unsigned long)audioDataSize);
    TEST_MESSAGE(msg);

    printf("sample-3s.wav metadata:\n"
           "  Audio Format   : %u\n"
           "  Sample Rate    : %lu Hz\n"
           "  Byte Rate      : %lu B/s\n"
           "  Block Aligned  : %u bytes\n"
           "  Bits Per Sample: %u\n"
           "  Audio Data Size: %lu bytes\n",
           (unsigned int)audioFormat,
           (unsigned long)sampleRate,
           (unsigned long)byteRate,
           (unsigned int)blockAlign,
           (unsigned int)bitsPerSample,
           (unsigned long)audioDataSize);

    TEST_ASSERT_EQUAL_UINT16(PCM, audioFormat);
    TEST_ASSERT_EQUAL_UINT32(44100U, sampleRate);
    TEST_ASSERT_EQUAL_UINT32(176400U, byteRate);
    TEST_ASSERT_EQUAL_UINT16(4U, blockAlign);
    TEST_ASSERT_EQUAL_UINT16(16U, bitsPerSample);
    TEST_ASSERT_EQUAL_UINT32(563712U, audioDataSize);

    free(wavData);
}

/* 17. Tests for getAudioChannel (little-endian 16-bit field at fmtChunkPtr + 10) */

void test_getAudioChannel_ShouldReturnStereo_ForStereoWave(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',         /* offset 12 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,               /* PCM */
        0x02U, 0x00U,               /* channels = 2 (STEREO, little-endian) */
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t channel = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioChannel(wavBuffer, &channel));
    TEST_ASSERT_EQUAL_UINT16(STEREO, channel);
}

void test_getAudioChannel_ShouldReturnMono_WhenFmtFollowsPrecedingChunk(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x30U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x00U, 0x00U,
        'f', 'm', 't', ' ',         /* offset 24 */
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x01U, 0x00U,               /* channels = 1 (MONO, little-endian) */
        0x80U, 0x3EU, 0x00U, 0x00U,
        0x00U, 0x7DU, 0x00U, 0x00U,
        0x02U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t channel = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioChannel(wavBuffer, &channel));
    TEST_ASSERT_EQUAL_UINT16(MONO, channel);
}

void test_getAudioChannel_ShouldDecodeBothLittleEndianBytes(void)
{
    _Alignas(uint32_t) uint8_t wavBuffer[] = {
        'R', 'I', 'F', 'F',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x34U, 0x12U,               /* 0x1234 in little-endian */
        0x44U, 0xACU, 0x00U, 0x00U,
        0x10U, 0xB1U, 0x02U, 0x00U,
        0x04U, 0x00U,
        0x10U, 0x00U,
        'd', 'a', 't', 'a',
        0x00U, 0x00U, 0x00U, 0x00U
    };
    uint16_t channel = 0U;

    TEST_ASSERT_EQUAL(OK, getAudioChannel(wavBuffer, &channel));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, channel);
}

void test_getAudioChannel_ShouldReturnError_WhenContainerIsInvalid(void)
{
    _Alignas(uint32_t) uint8_t invalidBuffer[] = {
        'N', 'O', 'P', 'E',
        0x24U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        0x10U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x00U,
        0x02U, 0x00U
    };
    uint16_t channel = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioChannel(invalidBuffer, &channel));
}

void test_getAudioChannel_ShouldReturnError_WhenFmtSubChunkIsMissing(void)
{
    _Alignas(uint32_t) uint8_t noFmtBuffer[] = {
        'R', 'I', 'F', 'F',
        0x1CU, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E',
        'J', 'U', 'N', 'K',
        0x04U, 0x00U, 0x00U, 0x00U,
        0x01U, 0x02U, 0x03U, 0x04U,
        'd', 'a', 't', 'a',
        0x04U, 0x00U, 0x00U, 0x00U,
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };
    uint16_t channel = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioChannel(noFmtBuffer, &channel));
}

void test_getAudioChannel_ShouldReturnError_WhenRiffHasNoSubchunks(void)
{
    _Alignas(uint32_t) uint8_t headerOnlyBuffer[] = {
        'R', 'I', 'F', 'F',
        0x04U, 0x00U, 0x00U, 0x00U,
        'W', 'A', 'V', 'E'
    };
    uint16_t channel = 0xFFFFU;

    TEST_ASSERT_EQUAL(ERROR, getAudioChannel(headerOnlyBuffer, &channel));
}
