#include <GSscript.h>
#include <GSAPI/GSvec/GSvec.h>
#include <GSBinStreamImpl.h>
#include <GSmem.h>
#include <GSmtx.h>
#include <dolphin/os.h>
#include <math.h>
#include <stdio.h>

#include "../../../libc/string.h"
#include "../../../libc/strtold.h"
#include "../../../libc/strtoul.h"

namespace GSscript {

static const int STRING_BUFFER_SIZE = 256;
static const int EXTENDED_KIND_BASE = VariantCmpTask;
static const long STRING_ARITHMETIC_PRIORITY = 32;
static const unsigned int MAX_REPEATED_STRING_LENGTH = 250;
static const float VECTOR_COMPARE_TOLERANCE = 1e-5f;

struct varPool_t {
    void* slots[256];
};

void** checkAllocedMemory(varPool_t* pool, void* memory);
void** varPoolSearchFree(varPool_t* pool);

GSvec nullVec;
static varPool_t l_stringPool;
static varPool_t l_vectorPool;
static char _tempString[STRING_BUFFER_SIZE];
static tigaVariant _dummyValue;

static inline void dupComplexVariant(tigaVariant* variant)
{
    if (variant->kind != VariantInteger && variant->kind != VariantSingle) {
        Tiga::m_cpCurrentObject->mCellMemory->dupVariant(variant);
    }
}

static inline float getVectorX(tigaVariant* variant)
{
    if (variant->kind == VariantVector) {
        return variant->vector->x;
    }
    tigaErrMessage("vec.vx not access");
    return 0.0f;
}

static inline float getVectorY(tigaVariant* variant)
{
    if (variant->kind == VariantVector) {
        return variant->vector->y;
    }
    tigaErrMessage("vec.vy not access");
    return 0.0f;
}

static inline float getVectorZ(tigaVariant* variant)
{
    if (variant->kind == VariantVector) {
        return variant->vector->z;
    }
    tigaErrMessage("vec.vz not access");
    return 0.0f;
}

#define TIGA_VARIANT_NAME(kind, name) name,
#define TIGA_FIRST_VARIANT_NAME(kind, first, name) name,

char* tigaVariant::getTypeString(int type)
{
    static char* commType[] = {
        TIGA_COMMON_VARIANT_TYPES(TIGA_VARIANT_NAME)
    };
    static char* extendType[] = {
        TIGA_EXTENDED_VARIANT_TYPES(TIGA_FIRST_VARIANT_NAME, TIGA_VARIANT_NAME)
    };

    if (type < 0) {
        return "type_unknown";
    }
    if (type <= VariantCodeAddress) {
        return commType[type];
    }
    if (type >= VariantUNK55 && type < VariantUNK55 + 1) {
        return extendType[type - EXTENDED_KIND_BASE];
    }
    return "type_unknown";
}

#undef TIGA_FIRST_VARIANT_NAME
#undef TIGA_VARIANT_NAME

static inline GSresID* findPeople(Tiga* currentObject, unsigned long groupId, unsigned long resourceId)
{
    for (int index = 0; index < currentObject->mPeopleCount; index++) {
        if (groupId == currentObject->mPeople[index].groupId &&
            resourceId == currentObject->mPeople[index].resourceId) {
            return currentObject->mPeople + index;
        }
    }
    return 0;
}

void tigaVariant::restoreStateData(GSBinReadStream* stream)
{
    kind = VariantInteger;
    value = 0;
    kind = (s16)stream->readU16();

    switch (kind) {
    case VariantCodeAddress: {
        unsigned long codeIndex = stream->readU32();
        if (codeIndex != 0) {
            codeAddress = &Tiga::m_cpCurrentObject->mCodeSection[codeIndex];
        } else {
            codeAddress = (TPCCode*)codeIndex;
        }
        break;
    }
    case VariantInteger:
        value = (long)stream->readU32();
        break;
    case VariantSingle:
        single = stream->readFloat();
        break;
    case VariantArray: {
        Tiga* currentObject = Tiga::m_cpCurrentObject;
        int index = (int)stream->readU32();
        tigaArrayFixed* arrayValue;
        if (index < 0 || index >= currentObject->mArrayCount) {
            arrayValue = 0;
        } else {
            arrayValue = currentObject->mArrays[index];
        }
        array = arrayValue;
        if (array == 0) {
            kind = VariantInteger;
            value = 0;
        }
        break;
    }
    case VariantVector: {
        GSvec* newVector = Tiga::m_cpCurrentObject->mObjectManager.newVector();
        if (newVector != 0) {
            newVector->x = stream->readFloat();
            newVector->y = stream->readFloat();
            newVector->z = stream->readFloat();
            vector = newVector;
        } else {
            stream->skip(3 * sizeof(float));
        }
        break;
    }
    case VariantMatrix:
        stream->read(matrix, sizeof(*matrix));
        break;
    case VariantPeople: {
        unsigned long groupId = stream->readU32();
        unsigned long resourceId = stream->readU32();
        people = findPeople(Tiga::m_cpCurrentObject, groupId, resourceId);
        if (people == 0) {
            kind = VariantInteger;
            value = 0;
        }
        break;
    }
    case VariantString: {
        unsigned short length = stream->readU16();
        stream->read(_tempString, length);
        string = _tempString;
        dupComplexVariant(this);
        break;
    }
    default:
        break;
    }
}

void tigaVariant::makeStateData(GSBinWriteStream* stream)
{
    s16 type = kind;
    stream->writeU16(type);

    switch (kind) {
    case VariantCodeAddress:
        if (codeAddress != 0) {
            stream->writeU32(((unsigned long)codeAddress -
                              (unsigned long)Tiga::m_cpCurrentObject->mCodeSection) / sizeof(TPCCode));
        } else {
            stream->writeU32(0);
        }
        break;
    case VariantInteger:
        stream->writeU32((unsigned long)value);
        break;
    case VariantSingle:
        stream->writeFloat(single);
        break;
    case VariantArray:
        stream->writeU32(array->mArrayIndex);
        break;
    case VariantVector:
        stream->writeFloat(vector->x);
        stream->writeFloat(vector->y);
        stream->writeFloat(vector->z);
        break;
    case VariantMatrix:
        stream->write(matrix, sizeof(*matrix));
        break;
    case VariantPeople:
        stream->writeU32(people->groupId);
        stream->writeU32(people->resourceId);
        break;
    case VariantString: {
        unsigned long length = strlen(string) + 1;
        stream->writeU16((unsigned short)length);
        stream->write(string, length);
        break;
    }
    default:
        break;
    }
}

void tigaVariant::setVectorIdx(int idx, tigaVariant* value)
{
    if (kind == VariantEmpty || kind == VariantInteger || kind == VariantSingle) {
        GSvec tempVector;
        tempVector.set(0.0f, 0.0f, 0.0f);
        kind = VariantVector;
        reserved = 0;
        vector = &tempVector;
        dupComplexVariant(this);
    }
    if (kind != VariantVector) {
        tigaErrMessage("vector set error");
        return;
    }
    GSvec* destVector = vector;
    if (destVector == 0) {
        tigaErrMessage("vector error");
        return;
    }
    if (idx < 0 || idx >= 4) {
        tigaErrMessage("vector index error");
        return;
    }
    float singleValue = value->getSingle();
    ((float*)destVector)[idx] = singleValue;
}

void tigaVariant::condLe(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;

    result->kind = VariantInteger;
    result->value = 0;
    int maxKind;
    if (kind > other->kind) {
        maxKind = kind;
    } else {
        maxKind = other->kind;
    }

    switch (maxKind) {
    case VariantInteger: {
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        if (thisValue <= otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantSingle: {
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        if (thisValue <= otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantString:
        if (sameKind && strlen(string) <= strlen(other->string)) {
            result->value = 1;
        }
        break;
    default:
        tigaErrMessage("le convert error");
        break;
    }
}

void tigaVariant::condLs(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;

    result->kind = VariantInteger;
    result->value = 0;
    int maxKind;
    if (kind > other->kind) {
        maxKind = kind;
    } else {
        maxKind = other->kind;
    }

    switch (maxKind) {
    case VariantInteger: {
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        if (thisValue < otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantSingle: {
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        if (thisValue < otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantString:
        if (sameKind && strlen(string) < strlen(other->string)) {
            result->value = 1;
        }
        break;
    default:
        tigaErrMessage("ls convert error");
        break;
    }
}

void tigaVariant::condGe(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;

    result->kind = VariantInteger;
    result->value = 0;
    int maxKind;
    if (kind > other->kind) {
        maxKind = kind;
    } else {
        maxKind = other->kind;
    }

    switch (maxKind) {
    case VariantInteger: {
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        if (thisValue >= otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantSingle: {
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        if (thisValue >= otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantString:
        if (sameKind && strlen(string) >= strlen(other->string)) {
            result->value = 1;
        }
        break;
    default:
        tigaErrMessage("Ge convert error");
        break;
    }
}

void tigaVariant::condGt(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;

    result->kind = VariantInteger;
    result->value = 0;
    int maxKind;
    if (kind > other->kind) {
        maxKind = kind;
    } else {
        maxKind = other->kind;
    }

    switch (maxKind) {
    case VariantInteger: {
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        if (thisValue > otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantSingle: {
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        if (thisValue > otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantString:
        if (sameKind && strlen(string) > strlen(other->string)) {
            result->value = 1;
        }
        break;
    default:
        tigaErrMessage("gt convert error");
        break;
    }
}

void tigaVariant::condNot(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;

    result->kind = VariantInteger;
    result->value = 0;
    int maxKind;
    if (kind > other->kind) {
        maxKind = kind;
    } else {
        maxKind = other->kind;
    }

    switch (maxKind) {
    case VariantInteger: {
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        if (thisValue != otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantSingle: {
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        if (thisValue != otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantString:
        if (sameKind && strcmp(string, other->string) != 0) {
            result->value = 1;
        }
        break;
    case VariantVector: {
        GSvec* otherVector = other->getVector();
        GSvec* thisVector = getVector();
        GSvec difference;
        PSVECSubtract(thisVector, otherVector, &difference);
        difference.x = difference.x >= 0.0f ? difference.x : -difference.x;
        difference.y = difference.y >= 0.0f ? difference.y : -difference.y;
        difference.z = difference.z >= 0.0f ? difference.z : -difference.z;
        bool equal;
        if (difference.x < VECTOR_COMPARE_TOLERANCE && difference.x > -VECTOR_COMPARE_TOLERANCE &&
            difference.y < VECTOR_COMPARE_TOLERANCE && difference.y > -VECTOR_COMPARE_TOLERANCE &&
            difference.z < VECTOR_COMPARE_TOLERANCE && difference.z > -VECTOR_COMPARE_TOLERANCE) {
            equal = true;
        } else {
            equal = false;
        }
        if (!equal) {
            result->value = 1;
        }
        break;
    }
    default:
        tigaErrMessage("not convert error");
        break;
    }
}

void tigaVariant::condEqu(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;

    result->kind = VariantInteger;
    result->value = 0;
    int maxKind;
    if (kind > other->kind) {
        maxKind = kind;
    } else {
        maxKind = other->kind;
    }

    switch (maxKind) {
    case VariantInteger: {
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        if (thisValue == otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantSingle: {
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        if (thisValue == otherValue) {
            result->value = 1;
        }
        break;
    }
    case VariantString:
        if (sameKind && strcmpw(string, other->string) == 0) {
            result->value = 1;
        }
        break;
    case VariantVector: {
        GSvec* otherVector = other->getVector();
        GSvec* thisVector = getVector();
        GSvec difference;
        PSVECSubtract(thisVector, otherVector, &difference);
        difference.x = difference.x >= 0.0f ? difference.x : -difference.x;
        difference.y = difference.y >= 0.0f ? difference.y : -difference.y;
        difference.z = difference.z >= 0.0f ? difference.z : -difference.z;
        bool equal;
        if (difference.x < VECTOR_COMPARE_TOLERANCE && difference.x > -VECTOR_COMPARE_TOLERANCE &&
            difference.y < VECTOR_COMPARE_TOLERANCE && difference.y > -VECTOR_COMPARE_TOLERANCE &&
            difference.z < VECTOR_COMPARE_TOLERANCE && difference.z > -VECTOR_COMPARE_TOLERANCE) {
            equal = true;
        } else {
            equal = false;
        }
        if (equal) {
            result->value = 1;
        }
        break;
    }
    default:
        tigaErrMessage("equ convert error");
        break;
    }
}

int strcmpw(const char* string1, const char* string2)
{
    while (*string1 != '\0' && *string2 != '\0') {
        if (*string1 != *string2 && *string1 != '?' && *string2 != '?') {
            if (*string1 == '*' || *string2 == '*') {
                return 0;
            }
            return 1;
        }
        string1++;
        string2++;
    }
    if (*string1 == '\0' && *string2 == '\0') {
        return 0;
    }
    if (*string1 != '\0') {
        return 1;
    }
    return -1;
}

static inline GSvec* convertToVector(tigaVariant* variant)
{
    static GSvec vTemp;
    if (variant->kind == VariantVector) {
        return variant->vector;
    }
    float singleValue = variant->getSingle();
    vTemp.x = singleValue;
    vTemp.y = singleValue;
    vTemp.x = singleValue;
    return &vTemp;
}

static inline char* concatenateStrings(tigaVariant* leftVariant, tigaVariant* rightVariant)
{
    static char szDest[STRING_BUFFER_SIZE];
    char buffer[STRING_BUFFER_SIZE];
    char* thisString;
    if (leftVariant->kind == VariantString) {
        thisString = leftVariant->string;
    } else {
        thisString = leftVariant->getCnvString(buffer);
    }
    strcpy(szDest, thisString);
    char* otherString;
    if (rightVariant->kind == VariantString) {
        otherString = rightVariant->string;
    } else {
        otherString = rightVariant->getCnvString(buffer);
    }
    strcat(szDest, otherString);
    return szDest;
}

static inline long arithmeticKind(tigaVariant* leftVariant, tigaVariant* rightVariant, tigaVariant*& minorVariant)
{
    s16 rightKind = rightVariant->kind;
    s16 leftKind = leftVariant->kind;
    if (leftKind == rightKind) {
        minorVariant = rightVariant;
        return leftKind;
    }
    long leftPriority = leftKind >= EXTENDED_KIND_BASE ? VariantString : leftKind;
    long rightPriority = rightKind >= EXTENDED_KIND_BASE ? VariantString : rightKind;
    if (leftPriority == VariantString) {
        leftPriority = STRING_ARITHMETIC_PRIORITY;
    }
    if (rightPriority == VariantString) {
        rightPriority = STRING_ARITHMETIC_PRIORITY;
    }
    if (leftPriority > rightPriority) {
        minorVariant = rightVariant;
        if (leftPriority == STRING_ARITHMETIC_PRIORITY) {
            return VariantString;
        }
        return leftPriority;
    }
    minorVariant = leftVariant;
    if (rightPriority == STRING_ARITHMETIC_PRIORITY) {
        return VariantString;
    }
    return rightPriority;
}

void tigaVariant::mod(tigaVariant* result, tigaVariant* other)
{
    tigaVariant* minorVariant;
    long dominantKind = arithmeticKind(this, other, minorVariant);
    switch (dominantKind) {
    case VariantInteger:
    case VariantSingle: {
        long otherValue = other->getInteger();
        if (otherValue == 0) {
            tigaErrMessage("integer mod 0");
        }
        long thisValue = getInteger();
        result->kind = VariantInteger;
        result->value = thisValue % otherValue;
        break;
    }
    default:
        tigaErrMessage("mod convert error");
        break;
    }
}

void tigaVariant::div(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;
    tigaVariant* minorVariant;
    long dominantKind = arithmeticKind(this, other, minorVariant);
    switch (dominantKind) {
    case VariantInteger: {
        result->kind = VariantInteger;
        long otherValue = other->getInteger();
        if (otherValue == 0) {
            tigaErrMessage("integer div 0");
            result->value = 0;
            return;
        }
        long thisValue = getInteger();
        result->value = thisValue / otherValue;
        break;
    }
    case VariantSingle: {
        result->kind = VariantSingle;
        float otherValue = other->getSingle();
        if (otherValue == 0.0f) {
            tigaErrMessage("single div 0");
            result->single = 0.0f;
            return;
        }
        float thisValue = getSingle();
        result->single = thisValue / otherValue;
        break;
    }
    case VariantVector: {
        result->kind = VariantVector;
        GSvec workspace;
        if (sameKind) {
            workspace.x = getVectorX(this) / getVectorX(other);
            workspace.y = getVectorY(this) / getVectorY(other);
            workspace.z = getVectorZ(this) / getVectorZ(other);
            result->vector = &workspace;
            dupComplexVariant(result);
        } else {
            float scalarValue = minorVariant->getSingle();
            GSvec* thisVector = vector;
            if (scalarValue != 0.0f) {
                float reciprocal = 1.0f / scalarValue;
                PSVECScale(thisVector, &workspace, reciprocal);
            }
            result->vector = &workspace;
            dupComplexVariant(result);
        }
        break;
    }
    default:
        tigaErrMessage("div convert error");
        break;
    }
}

void tigaVariant::mul(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;
    tigaVariant* majorVariant;
    tigaVariant* minorVariant;
    long dominantKind;

    if (kind == other->kind) {
        majorVariant = this;
        minorVariant = other;
        dominantKind = kind;
    } else {
        long leftPriority = kind >= EXTENDED_KIND_BASE ? VariantString : kind;
        dominantKind = other->kind;
        dominantKind = dominantKind >= EXTENDED_KIND_BASE ? VariantString : dominantKind;
        if (leftPriority == VariantString) {
            leftPriority = STRING_ARITHMETIC_PRIORITY;
        }
        if (dominantKind == VariantString) {
            dominantKind = STRING_ARITHMETIC_PRIORITY;
        }
        if (leftPriority > dominantKind) {
            majorVariant = this;
            minorVariant = other;
            if (leftPriority == STRING_ARITHMETIC_PRIORITY) {
                dominantKind = VariantString;
            } else {
                dominantKind = leftPriority;
            }
        } else {
            minorVariant = this;
            majorVariant = other;
            if (dominantKind == STRING_ARITHMETIC_PRIORITY) {
                dominantKind = VariantString;
            }
        }
    }
    switch (dominantKind) {
    case VariantInteger: {
        result->kind = VariantInteger;
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        result->value = thisValue * otherValue;
        break;
    }
    case VariantSingle: {
        result->kind = VariantSingle;
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        result->single = thisValue * otherValue;
        break;
    }
    case VariantString: {
        static char szDest[1024];
        char buffer[STRING_BUFFER_SIZE];
        szDest[0] = '\0';
        char* stringValue;
        if (majorVariant->kind == VariantString) {
            stringValue = majorVariant->string;
        } else {
            stringValue = majorVariant->getCnvString(buffer);
        }
        int count;
        if (minorVariant->kind == VariantInteger) {
            count = minorVariant->value;
        } else if (minorVariant->kind == VariantSingle) {
            count = (int)minorVariant->single;
        } else {
            count = minorVariant->getCnvInteger();
        }
        if (count * strlen(stringValue) > MAX_REPEATED_STRING_LENGTH) {
            result->kind = VariantString;
            result->string = "null";
            dupComplexVariant(result);
            break;
        }
        for (int i = 0; i < count; i++) {
            strcat(szDest, stringValue);
        }
        result->kind = VariantString;
        result->string = szDest;
        dupComplexVariant(result);
        break;
    }
    case VariantVector: {
        result->kind = VariantVector;
        GSvec workspace;
        if (sameKind) {
            GSvec* otherVector = other->vector;
            workspace.x = vector->x * otherVector->x;
            workspace.y = vector->y * otherVector->y;
            workspace.z = vector->z * otherVector->z;
            result->vector = &workspace;
            dupComplexVariant(result);
        } else {
            workspace.x = getVectorX(this) * minorVariant->getSingle();
            workspace.y = getVectorY(this) * minorVariant->getSingle();
            workspace.z = getVectorZ(this) * minorVariant->getSingle();
            result->vector = &workspace;
            dupComplexVariant(result);
        }
        break;
    }
    default:
        tigaErrMessage("mul convert error");
        break;
    }
}

void tigaVariant::sub(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;
    tigaVariant* minorVariant;
    long dominantKind = arithmeticKind(this, other, minorVariant);
    switch (dominantKind) {
    case VariantInteger: {
        result->kind = VariantInteger;
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        result->value = thisValue - otherValue;
        break;
    }
    case VariantSingle: {
        result->kind = VariantSingle;
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        result->single = thisValue - otherValue;
        break;
    }
    case VariantVector: {
        result->kind = VariantVector;
        GSvec workspace;
        if (sameKind) {
            PSVECSubtract(vector, other->vector, &workspace);
            result->vector = &workspace;
            dupComplexVariant(result);
        } else {
            workspace.x = getVectorX(this) - minorVariant->getSingle();
            workspace.y = getVectorY(this) - minorVariant->getSingle();
            workspace.z = getVectorZ(this) - minorVariant->getSingle();
            result->vector = &workspace;
            dupComplexVariant(result);
        }
        break;
    }
    default:
        tigaErrMessage("sub convert error");
        result->kind = VariantInteger;
        result->value = 0;
        break;
    }
}

void tigaVariant::add(tigaVariant* result, tigaVariant* other)
{
    bool sameKind = other->kind == kind;
    tigaVariant* minorVariant;
    long dominantKind = arithmeticKind(this, other, minorVariant);

    switch (dominantKind) {
    case VariantInteger: {
        result->kind = VariantInteger;
        long thisValue = getInteger();
        long otherValue = other->getInteger();
        result->value = thisValue + otherValue;
        break;
    }
    case VariantSingle: {
        result->kind = VariantSingle;
        float thisValue = getSingle();
        float otherValue = other->getSingle();
        result->single = thisValue + otherValue;
        break;
    }
    case VariantString: {
        char* concatenatedString = concatenateStrings(this, other);
        result->kind = VariantString;
        result->string = concatenatedString;
        dupComplexVariant(result);
        break;
    }
    case VariantVector: {
        result->kind = VariantVector;
        GSvec workspace;
        if (sameKind) {
            PSVECAdd(vector, other->vector, &workspace);
            result->vector = &workspace;
            dupComplexVariant(result);
        } else {
            workspace.x = getVectorX(this) + minorVariant->getSingle();
            workspace.y = getVectorY(this) + minorVariant->getSingle();
            workspace.z = getVectorZ(this) + minorVariant->getSingle();
            result->vector = &workspace;
            dupComplexVariant(result);
        }
        break;
    }
    default:
        tigaErrMessage("add convert error");
        break;
    }
}

char* tigaVariant::getCnvString(char* buffer)
{
    if (kind == VariantInteger) {
        sprintf(buffer, "%d", (int)value);
        return buffer;
    } else if (kind == VariantSingle) {
        sprintf(buffer, "%.3f", single);
        return buffer;
    } else if (kind == VariantVector) {
        sprintf(buffer, "<%.3f,%.3f,%.3f>", vector->x, vector->y, vector->z);
        return buffer;
    }
    tigaErrMessage("string convert error");
    buffer[0] = '\0';
    return buffer;
}

GSvec* tigaVariant::getCnvVector()
{
    return convertToVector(this);
}

float tigaVariant::getCnvSingle()
{
    if (kind == VariantString) {
        return (float)atof(string);
    }
    tigaErrMessage("single convert error");
    return 0.0f;
}

long tigaVariant::getCnvInteger()
{
    if (kind == VariantString) {
        return atoi(string);
    }
    tigaErrMessage("integer convert error");
    return 0;
}

void tigaArrayFixed::push_back(tigaVariant* variant)
{
}

void tigaArrayFixed::resize(int size)
{
}

static inline void reportArrayIndexError(int index, bool foreach)
{
    if (!foreach) {
        const char indexError[] = "over index (%d)";
        OSReport(indexError, index);
    } else {
        const char foreachIndexError[] = "foreach over index (%d)";
        OSReport(foreachIndexError, index);
    }
}

tigaVariant* tigaArrayFixed::fe_get()
{
    if (mCursor >= mLength) {
#ifndef NDEBUG
        reportArrayIndexError(mCursor, true);
#endif
        _dummyValue.kind = VariantInteger;
        _dummyValue.value = 0;
        return &_dummyValue;
    }
    mCursor++;
    tigaVariant* base = mValues;
    return base + mCursor - 1;
}

void tigaArrayFixed::set(int index, const tigaVariant* value)
{
    if (index < 0 || index >= mLength) {
        return;
    }
    mValues[index] = *value;
}

tigaVariant* tigaArrayFixed::get(int index)
{
    if (index < 0 || index >= mLength) {
#ifndef NDEBUG
        reportArrayIndexError(index, false);
#endif
        _dummyValue.kind = VariantInteger;
        _dummyValue.value = 0;
        return &_dummyValue;
    }
    tigaVariant* base = mValues;
    return base + index;
}

static inline void freePooledString(void*& slot)
{
    if (slot != 0) {
        GSmemFree(slot);
        slot = 0;
    }
}

void tigaCellMemory::freeVariant(tigaVariant* variant)
{
    if (variant->kind == VariantString) {
        void** slot = checkAllocedMemory(&l_stringPool, variant->string);
        if (slot != 0) {
            *slot = 0;
        } else {
            variant->string = 0;
            variant->kind = VariantEmpty;
            return;
        }
        if (variant->string != 0) {
            mStringCount--;
            GSmemFree(variant->string);
        }
        variant->string = 0;
        variant->kind = VariantEmpty;
        return;
    }
    if (variant->kind == VariantArray) {
        return;
    }
    if (variant->kind == VariantVector) {
        Tiga::m_cpCurrentObject->mObjectManager.deleteVector(variant->vector);
        variant->vector = 0;
        variant->kind = VariantEmpty;
    }
}

void tigaCellMemory::dupVariant(tigaVariant* variant)
{
    if (variant->kind == VariantString) {
        mStringCount++;
        char* buffer = (char*)GSmemAlloc(STRING_BUFFER_SIZE);
        strncpy(buffer, variant->string, STRING_BUFFER_SIZE - 1);
        variant->string = buffer;
        *varPoolSearchFree(&l_stringPool) = buffer;
    } else if (variant->kind == VariantArray) {
    } else if (variant->kind == VariantVector) {
        GSvec* vector = Tiga::m_cpCurrentObject->mObjectManager.newVector();
        if (vector != 0) {
            *vector = *variant->vector;
            variant->vector = vector;
        }
    }
}

tigaCellMemory::~tigaCellMemory()
{
    if (mStringCount != 0 || mUnknown != 0) {
        if (mStringCount != 0) {
            for (int i = 0; i < 256; i++) {
                if (l_stringPool.slots[i] != 0) {
                    freePooledString(l_stringPool.slots[i]);
                }
            }
        }
    }
}

tigaCellMemory::tigaCellMemory()
{
    nullVec.set(0.0f, 0.0f, 0.0f);
    mStringCount = 0;
    mUnknown = 0;
    memset(&l_stringPool, 0, sizeof(l_stringPool));
    memset(&l_vectorPool, 0, sizeof(l_vectorPool));
}

void** checkAllocedMemory(varPool_t* pool, void* memory)
{
    for (int i = 0; i < 256; i++) {
        if (pool->slots[i] == memory) {
            return &pool->slots[i];
        }
    }
    return 0;
}

void** varPoolSearchFree(varPool_t* pool)
{
    for (int i = 0; i < 256; i++) {
        if (pool->slots[i] == 0) {
            return &pool->slots[i];
        }
    }
    return 0;
}

}
