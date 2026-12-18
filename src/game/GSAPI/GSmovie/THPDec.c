#include <dolphin/os.h>
#include <dolphin/os/OSCache.h>
#include <dolphin/base/PPCArch.h>
#include <dolphin/os/OSFastCast.h>

#include <GSAPI/GSmovie/THPDec.h>

typedef u8 THPSample;
typedef s16 THPCoeff;
typedef f32 THPQuantTab[64];

enum THPError {
    THP_ERR_BAD_SYNTAX = 3,
    THP_ERR_BAD_PRECISION = 10,
    THP_ERR_UNSUPPORTED_MARKER = 11,
    THP_ERR_BAD_COMPONENT_COUNT = 12,
    THP_ERR_BAD_HUFFMAN_TABLE = 15,
    THP_ERR_BAD_SAMPLING_FACTOR = 19,
    THP_ERR_NO_INPUT = 25,
    THP_ERR_NO_WORK_BUFFER = 26,
    THP_ERR_NO_OUTPUT = 27,
    THP_ERR_LC_NOT_ENABLED = 28,
    THP_ERR_NOT_INITIALIZED = 29
};

enum THPJpegMarker {
    THP_JPEG_SOF0 = 192,
    THP_JPEG_DHT = 196,
    THP_JPEG_RST7 = 215,
    THP_JPEG_SOI = 216,
    THP_JPEG_SOS = 218,
    THP_JPEG_DQT = 219,
    THP_JPEG_DRI = 221,
    THP_JPEG_STANDALONE_END = 223,
    THP_JPEG_APP0 = 224,
    THP_JPEG_APP15 = 239,
    THP_JPEG_COMMENT = 254,
    THP_JPEG_PREFIX = 255
};

static const u32 THP_BIT_STREAM_EMPTY = 33;
static const u8 THP_JPEG_TABLE_SELECTOR_MASK = 0x0F;
static const u16 THP_HUFFMAN_SIZE_TABLE_CAPACITY = 256 + 1;
static const s32 THP_HUFFMAN_MAX_CODE_SENTINEL = 0x000FFFFFL;
static const u8 THP_HUFFMAN_QUICK_MISS = 255;

#define THP_MCU_LUMA_SIZE 16

enum THPColorPlane {
    THP_PLANE_Y,
    THP_PLANE_U,
    THP_PLANE_V,
    THP_PLANE_COUNT
};

enum THPSamplingFactor {
    THP_SAMPLING_LUMA = (2 << 4) | 2,
    THP_SAMPLING_CHROMA = (1 << 4) | 1
};

typedef struct THPHuffmanTab {
    u8 quick[32];
    u8 increment[32];
    u8* Vij;
    s32 maxCode[18];
    s32 valPtr[18];
    u8 Vij1;
    u8 pad[11];
} THPHuffmanTab;

typedef struct THPComponent {
    u8 quantizationTableSelector;
    u8 DCTableSelector;
    u8 ACTableSelector;
    THPCoeff predDC;
} THPComponent;

typedef struct THPFileInfo {
    THPQuantTab quantTabs[3];
    THPHuffmanTab huffmanTabs[4];
    THPComponent components[3];
    u16 xPixelSize;
    u16 yPixelSize;
    u16 MCUsPerRow;
    u16 decompressedY;
    u8* c;
    u32 currByte;
    u32 cnt;
    u8 validHuffmanTabs;
    u8 RST;
    u16 nMCU;
    u16 currMCU;
    THPSample* dLC[THP_PLANE_COUNT];
} THPFileInfo;

const u8 THPZigzagOrder[80] = {
    0, 1, 8, 16, 9, 2, 3, 10,
    17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63,
    63, 63, 63, 63, 63, 63, 63, 63,
    63, 63, 63, 63, 63, 63, 63, 63
};

const f64 THPQuantScaleFactors[8] = {
    1.0f, 1.387039845f, 1.306562965f, 1.175875602f,
    1.0f, 0.785694958f, 0.541196100f, 0.275899379f
};

const char* __THPVersion = "<< Dolphin SDK - THP\trelease build: Jan  9 2004 13:06:55 (0x2301) >>";

extern THPCoeff* __THPMCUBuffer[6];
extern u8* __THPLCWork672[3];
extern u8* __THPLCWork512[3];
extern f32 __THPIDCTWorkspace[64];

s32 __THPInitFlag;
THPFileInfo* __THPInfo;
u8* __THPWorkArea;
u32 __THPOldGQR6;
u32 __THPOldGQR5;
f32* Gq ATTRIBUTE_ALIGN(32);
u32 Gwid ATTRIBUTE_ALIGN(32);
u8* Gbase ATTRIBUTE_ALIGN(32);
u16* __THPHuffmanCodeTab;
u8* __THPHuffmanSizeTab;
u8* __THPHuffmanBits;
THPHuffmanTab* Vachuff ATTRIBUTE_ALIGN(32);
THPHuffmanTab* Uachuff ATTRIBUTE_ALIGN(32);
THPHuffmanTab* Yachuff ATTRIBUTE_ALIGN(32);
THPHuffmanTab* Vdchuff ATTRIBUTE_ALIGN(32);
THPHuffmanTab* Udchuff ATTRIBUTE_ALIGN(32);
THPHuffmanTab* Ydchuff ATTRIBUTE_ALIGN(32);

void __THPSetupBuffers(void);
u8 __THPReadFrameHeader(void);
u8 __THPReadScaneHeader(void);
u8 __THPReadQuantizationTable(void);
u8 __THPReadHuffmanTableSpecification(void);
void __THPHuffGenerateSizeTable(void);
void __THPHuffGenerateCodeTable(void);
void __THPHuffGenerateDecoderTables(u8);
void __THPRestartDefinition(void);
void __THPPrepBitStream(void);

void __THPDecompressiMCURow512x448(void);
void __THPDecompressiMCURow640x480(void);
void __THPDecompressiMCURowNxN(void);

void __THPDecompressYUV(THPSample* y, THPSample* u, THPSample* v);
void __THPHuffDecodeDCTCompY(THPFileInfo* info, THPCoeff* coef);
void __THPHuffDecodeDCTCompU(THPFileInfo* info, THPCoeff* coef);
void __THPHuffDecodeDCTCompV(THPFileInfo* info, THPCoeff* coef);

s32 THPVideoDecode(void* src, void* yBuffer, void* uBuffer, void* vBuffer, void* workBuffer)
{
    u8 all_done, status;

    if (src) {
        if (!yBuffer || !uBuffer || !vBuffer) {
            goto _err_no_output;
        }
        if (!workBuffer) {
            goto _err_no_work;
        }
        if (!(PPCMfhid2() & HID2_LCE)) {
            goto _err_lc_not_enabled;
        }
        if (__THPInitFlag == FALSE) {
            goto _err_not_initialized;
        }

        __THPWorkArea = (u8*)workBuffer;
        __THPInfo = (THPFileInfo*)OSRoundUp32B(__THPWorkArea);
        __THPWorkArea = (u8*)OSRoundUp32B(__THPWorkArea) + sizeof(THPFileInfo);
        DCZeroRange(__THPInfo, sizeof(THPFileInfo));
        __THPInfo->cnt = THP_BIT_STREAM_EMPTY;
        __THPInfo->decompressedY = 0;
        __THPInfo->c = (u8*)src;
        all_done = FALSE;

        do {
            if (*__THPInfo->c++ != THP_JPEG_PREFIX) {
                goto _err_bad_syntax;
            }
            while (*__THPInfo->c == THP_JPEG_PREFIX) {
                __THPInfo->c++;
            }

            status = *__THPInfo->c++;
            if (status <= THP_JPEG_RST7) {
                if (status == THP_JPEG_DHT) {
                    status = __THPReadHuffmanTableSpecification();
                    if (status != 0) {
                        goto _err_bad_status;
                    }
                } else if (status == THP_JPEG_SOF0) {
                    status = __THPReadFrameHeader();
                    if (status != 0) {
                        goto _err_bad_status;
                    }
                } else {
                    goto _err_unsupported_marker;
                }
            } else if (THP_JPEG_SOI <= status && status <= THP_JPEG_STANDALONE_END) {
                if (status == THP_JPEG_DRI) {
                    __THPRestartDefinition();
                } else if (status == THP_JPEG_DQT) {
                    status = __THPReadQuantizationTable();
                    if (status != 0) {
                        goto _err_bad_status;
                    }
                } else if (status == THP_JPEG_SOS) {
                    status = __THPReadScaneHeader();
                    if (status != 0) {
                        goto _err_bad_status;
                    }
                    all_done = TRUE;
                } else if (status == THP_JPEG_SOI) {
                } else {
                    goto _err_unsupported_marker;
                }
            } else if (THP_JPEG_APP0 <= status) {
                if ((THP_JPEG_APP0 <= status && status <= THP_JPEG_APP15) || status == THP_JPEG_COMMENT) {
                    __THPInfo->c += __THPInfo->c[0] << 8 | __THPInfo->c[1];
                } else {
                    goto _err_unsupported_marker;
                }
            }

        } while (!all_done);

        __THPSetupBuffers();
        __THPDecompressYUV(yBuffer, uBuffer, vBuffer);
        return 0;
    }

    return THP_ERR_NO_INPUT;

_err_no_output:
    return THP_ERR_NO_OUTPUT;

_err_no_work:
    return THP_ERR_NO_WORK_BUFFER;

_err_unsupported_marker:
    return THP_ERR_UNSUPPORTED_MARKER;

_err_bad_syntax:
    return THP_ERR_BAD_SYNTAX;

_err_bad_status:
    return status;

_err_lc_not_enabled:
    return THP_ERR_LC_NOT_ENABLED;

_err_not_initialized:
    return THP_ERR_NOT_INITIALIZED;
}

void __THPSetupBuffers(void)
{
    u8 i;
    THPCoeff* buffer;

    buffer = (THPCoeff*)OSRoundUp32B(__THPWorkArea);

    for (i = 0; i < 6; i++) {
        __THPMCUBuffer[i] = &buffer[i * 64];
    }
}

u8 __THPReadFrameHeader(void)
{
    u8 i, precision, componentCount, sampling;

    __THPInfo->c += 2;

    precision = *__THPInfo->c++;
    if (precision != 8) {
        return THP_ERR_BAD_PRECISION;
    }

    __THPInfo->yPixelSize = __THPInfo->c[0] << 8 | __THPInfo->c[1];
    __THPInfo->c += 2;
    __THPInfo->xPixelSize = __THPInfo->c[0] << 8 | __THPInfo->c[1];
    __THPInfo->c += 2;

    componentCount = *__THPInfo->c++;
    if (componentCount != 3) {
        return THP_ERR_BAD_COMPONENT_COUNT;
    }

    for (i = 0; i < 3; i++) {
        __THPInfo->c++;
        sampling = *__THPInfo->c++;
        if ((i == 0 && sampling != THP_SAMPLING_LUMA) || (i > 0 && sampling != THP_SAMPLING_CHROMA)) {
            return THP_ERR_BAD_SAMPLING_FACTOR;
        }

        __THPInfo->components[i].quantizationTableSelector = *__THPInfo->c++;
    }

    return 0;
}

u8 __THPReadScaneHeader(void)
{
    u8 i, componentCount, sampling;

    __THPInfo->c += 2;

    componentCount = *__THPInfo->c++;
    if (componentCount != 3) {
        return THP_ERR_BAD_COMPONENT_COUNT;
    }

    for (i = 0; i < 3; i++) {
        __THPInfo->c++;

        sampling = *__THPInfo->c++;
        __THPInfo->components[i].DCTableSelector = sampling >> 4;
        __THPInfo->components[i].ACTableSelector = sampling & THP_JPEG_TABLE_SELECTOR_MASK;

        if ((__THPInfo->validHuffmanTabs & (1 << (sampling >> 4))) == 0) {
            return THP_ERR_BAD_HUFFMAN_TABLE;
        }

        if ((__THPInfo->validHuffmanTabs & (1 << ((sampling & THP_JPEG_TABLE_SELECTOR_MASK) + 1))) == 0) {
            return THP_ERR_BAD_HUFFMAN_TABLE;
        }
    }

    __THPInfo->c += 3;
    __THPInfo->MCUsPerRow = (__THPInfo->xPixelSize + THP_MCU_LUMA_SIZE - 1) / THP_MCU_LUMA_SIZE;
    __THPInfo->components[0].predDC = 0;
    __THPInfo->components[1].predDC = 0;
    __THPInfo->components[2].predDC = 0;

    return 0;
}

u8 __THPReadQuantizationTable(void)
{
    u16 length, id, i, row, col;
    f32 q_temp[64];

    length = __THPInfo->c[0] << 8 | __THPInfo->c[1];
    __THPInfo->c += 2;
    length -= 2;

    do {
        id = *__THPInfo->c++;

        for (i = 0; i < 64; i++) {
            q_temp[THPZigzagOrder[i]] = *__THPInfo->c++;
        }

        i = 0;
        for (row = 0; row < 8; row++) {
            for (col = 0; col < 8; col++) {
                __THPInfo->quantTabs[id][i] = q_temp[i] * THPQuantScaleFactors[row] * THPQuantScaleFactors[col];
                i++;
            }
        }

        length -= 65;
    } while (length != 0);

    return 0;
}

u8 __THPReadHuffmanTableSpecification(void)
{
    u8 tableClass, id, i, tableIndex;
    u16 length, num_Vij;

    __THPHuffmanSizeTab = __THPWorkArea;
    __THPHuffmanCodeTab = (u16*)(__THPWorkArea + THP_HUFFMAN_SIZE_TABLE_CAPACITY);
    length = __THPInfo->c[0] << 8 | __THPInfo->c[1];
    __THPInfo->c += 2;
    length -= 2;

    do {
        i = *__THPInfo->c++;
        id = i & THP_JPEG_TABLE_SELECTOR_MASK;
        tableClass = i >> 4;
        __THPHuffmanBits = __THPInfo->c;
        tableIndex = (id << 1) + tableClass;
        num_Vij = 0;

        for (i = 0; i < 16; i++) {
            num_Vij += *__THPInfo->c++;
        }

        __THPInfo->huffmanTabs[tableIndex].Vij = __THPInfo->c;
        __THPInfo->c += num_Vij;
        __THPHuffGenerateSizeTable();
        __THPHuffGenerateCodeTable();
        __THPHuffGenerateDecoderTables(tableIndex);
        __THPInfo->validHuffmanTabs |= 1 << tableIndex;
        length -= 17 + num_Vij;
    } while (length != 0);

    return 0;
}

void __THPHuffGenerateSizeTable(void)
{
    s32 p, l, i;

    p = 0;
    for (l = 1; l <= 16; l++) {
        i = __THPHuffmanBits[l - 1];
        while (i--) {
            __THPHuffmanSizeTab[p++] = l;
        }
    }

    __THPHuffmanSizeTab[p] = 0;
}

void __THPHuffGenerateCodeTable(void)
{
    u8 si;
    u16 p, code;

    p = 0;
    code = 0;
    si = __THPHuffmanSizeTab[0];

    while (__THPHuffmanSizeTab[p]) {
        while (__THPHuffmanSizeTab[p] == si) {
            __THPHuffmanCodeTab[p++] = code;
            code++;
        }

        code <<= 1;
        si++;
    }
}

void __THPHuffGenerateDecoderTables(u8 tabIndex)
{
    s32 p, l;
    THPHuffmanTab* h;

    p = 0;
    h = &__THPInfo->huffmanTabs[tabIndex];
    for (l = 1; l <= 16; l++) {
        if (__THPHuffmanBits[l - 1]) {
            h->valPtr[l] = p - __THPHuffmanCodeTab[p];
            p += __THPHuffmanBits[l - 1];
            h->maxCode[l] = __THPHuffmanCodeTab[p - 1];
        } else {
            h->maxCode[l] = -1;
            h->valPtr[l] = -1;
        }
    }

    h->maxCode[17] = THP_HUFFMAN_MAX_CODE_SENTINEL;
}

void __THPRestartDefinition(void)
{
    __THPInfo->RST = TRUE;
    __THPInfo->c += 2;
    __THPInfo->nMCU = __THPInfo->c[0] << 8 | __THPInfo->c[1];
    __THPInfo->c += 2;
    __THPInfo->currMCU = __THPInfo->nMCU;
}

void __THPPrepBitStream(void)
{
    u32 i, j, k;
    s32 code;
    u32 offset;
    u32* ptr;
    s32 YdcTab, UdcTab, VdcTab, YacTab, UacTab, VacTab;

    ptr = (u32*)((u32)__THPInfo->c & 0xFFFFFFFC);
    offset = (u32)__THPInfo->c & 3;

    if (__THPInfo->cnt != THP_BIT_STREAM_EMPTY) {
        __THPInfo->cnt -= (3 - offset) * 8;
    } else {
        __THPInfo->cnt = offset * 8 + 1;
    }

    __THPInfo->c = (u8*)ptr;
    __THPInfo->currByte = *ptr;

    for (i = 0; i < 4; i++) {
        if (__THPInfo->validHuffmanTabs & (1 << i)) {
            for (j = 0; j < 32; j++) {
                __THPInfo->huffmanTabs[i].quick[j] = THP_HUFFMAN_QUICK_MISS;

                for (k = 0; k < 5; k++) {
                    code = j >> (4 - k);
                    if (code <= __THPInfo->huffmanTabs[i].maxCode[k + 1]) {
                        offset = code + __THPInfo->huffmanTabs[i].valPtr[k + 1];
                        __THPInfo->huffmanTabs[i].quick[j] = __THPInfo->huffmanTabs[i].Vij[offset];
                        __THPInfo->huffmanTabs[i].increment[j] = k + 1;
                        k = 99;
                    }
                }
            }
        }
    }

    YdcTab = __THPInfo->components[0].DCTableSelector << 1;
    UdcTab = __THPInfo->components[1].DCTableSelector << 1;
    VdcTab = __THPInfo->components[2].DCTableSelector << 1;
    YacTab = (__THPInfo->components[0].ACTableSelector << 1) + 1;
    UacTab = (__THPInfo->components[1].ACTableSelector << 1) + 1;
    VacTab = (__THPInfo->components[2].ACTableSelector << 1) + 1;

    Ydchuff = &__THPInfo->huffmanTabs[YdcTab];
    Udchuff = &__THPInfo->huffmanTabs[UdcTab];
    Vdchuff = &__THPInfo->huffmanTabs[VdcTab];
    Yachuff = &__THPInfo->huffmanTabs[YacTab];
    Uachuff = &__THPInfo->huffmanTabs[UacTab];
    Vachuff = &__THPInfo->huffmanTabs[VacTab];
}

#define THP_GQR_SCALE_SHIFT 8
#define THP_IDCT_OUTPUT_SCALE (-3)
#define THP_IDCT_GQR_MODE \
    (OS_GQR_TYPE_U8 | ((THP_IDCT_OUTPUT_SCALE & (GQR_STORE_SCALE_MASK >> THP_GQR_SCALE_SHIFT)) << THP_GQR_SCALE_SHIFT))

static inline void __THPSetGQR5Val(register u32 val)
{
    asm {
        mtspr GQR5, val
    }
}

static inline void __THPSetGQR6Val(register u32 val)
{
    asm {
        mtspr GQR6, val
    }
}

static inline void __THPSetGQR5S16(void)
{
    asm {
        li r3, OS_GQR_TYPE_S16
        oris r3, r3, OS_GQR_TYPE_S16
        mtspr GQR5, r3
    }
}

static inline void __THPSetGQR6U8(void)
{
    asm {
        li r3, THP_IDCT_GQR_MODE
        oris r3, r3, THP_IDCT_GQR_MODE
        mtspr GQR6, r3
    }
}

void __THPDecompressYUV(THPSample* y, THPSample* u, THPSample* v)
{
    register u32 oldGQR6;
    register u32 oldGQR5;
    u16 decompressedY;
    u16 yPixelSize;

    __THPInfo->dLC[THP_PLANE_Y] = y;
    __THPInfo->dLC[THP_PLANE_U] = u;
    __THPInfo->dLC[THP_PLANE_V] = v;
    decompressedY = __THPInfo->decompressedY;
    yPixelSize = __THPInfo->yPixelSize;
    asm {
        mfspr oldGQR5, GQR5
        mfspr oldGQR6, GQR6
    }
    __THPOldGQR5 = oldGQR5;
    __THPOldGQR6 = oldGQR6;
    __THPSetGQR5S16();
    __THPSetGQR6U8();
    __THPPrepBitStream();
    if (__THPInfo->xPixelSize == 512 && yPixelSize == 448) {
        while (decompressedY < yPixelSize) {
            __THPDecompressiMCURow512x448();
            decompressedY += THP_MCU_LUMA_SIZE;
        }
    } else if (__THPInfo->xPixelSize == 640 && yPixelSize == 480) {
        while (decompressedY < yPixelSize) {
            __THPDecompressiMCURow640x480();
            decompressedY += THP_MCU_LUMA_SIZE;
        }
    } else {
        while (decompressedY < yPixelSize) {
            __THPDecompressiMCURowNxN();
            decompressedY += THP_MCU_LUMA_SIZE;
        }
    }
    oldGQR5 = __THPOldGQR5;
    oldGQR6 = __THPOldGQR6;
    __THPSetGQR5Val(oldGQR5);
    __THPSetGQR6Val(oldGQR6);
}

THPCoeff* __THPMCUBuffer[6];
u8* __THPLCWork672[3];
u8* __THPLCWork512[3];
f32 __THPIDCTWorkspace[64] ATTRIBUTE_ALIGN(32);
