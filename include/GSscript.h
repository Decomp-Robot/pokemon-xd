#ifndef GS_SCRIPT_H
#define GS_SCRIPT_H

#include <types.h>
#include <GSgfx.h>
#include <GSres.h>
#include <GSBinStream.h>
#include <GSAPI/GSscript/chank.h>

class NullSequence;
class WazaSequence;

struct ScriptResultContext;
struct GSthread;
struct GSmtx;
struct Pokemon;
struct TPCCode {
    u8 opcode;
    u8 operand;
    u16 immediate;
};
struct TPCFunc {
    TPCCode* code;
    char* name;
};

namespace GSscript {
void tigaErrMessage(const char*);
int strcmpw(const char* string1, const char* string2);
class tigaArrayFixed;
class tigaCellMemory;
class Tiga;
class TigaObjManager {
public:
    GSresID* getResource(int);
    int getResourceIdx(GSresID*);
    GSresID* newResource();
    GSvec* newVector();
    void deleteVector(GSvec* vector);
    u8 mVectorReferences[128];
    u8 mResourceReferences[64];
    GSvec mVectors[128];
    GSresID mResources[64];
};
}


namespace GSscript {
enum MethodStatus {
    MethodContinue = 0,
    MethodStopPass
};

enum PresetVariableId {
    PresetVariableThreadHandle = 5,
    PresetVariableFirstPeople = 128,
    PresetVariableLastPeople = 288,
    PresetVariableFirstArray = 512,
    PresetVariableLastArray = 767
};

#define TIGA_COMMON_VARIANT_TYPES(TYPE) \
    TYPE(VariantEmpty, "type_nodef") \
    TYPE(VariantInteger, "type_integer") \
    TYPE(VariantSingle, "type_single") \
    TYPE(VariantString, "type_string") \
    TYPE(VariantVector, "type_vector") \
    TYPE(VariantMatrix, "type_matrix") \
    TYPE(VariantObject, "type_object") \
    TYPE(VariantArray, "type_tarray") \
    TYPE(VariantFunctionPointer, "type_funcptr")

#define TIGA_EXTENDED_VARIANT_TYPES(FIRST, TYPE) \
    FIRST(VariantCmpTask, 64, "cmp_task") \
    TYPE(VariantCmpFrame, "cmp_frame") \
    TYPE(VariantCmpModel, "cmp_model") \
    TYPE(VariantCmpLight, "cmp_light") \
    TYPE(VariantCmpTexture, "cmp_texture") \
    TYPE(VariantCmpSwitch, "cmp_switch") \
    TYPE(VariantCmpFrameMotion, "cmp_frame_motion") \
    TYPE(VariantCmpPad, "cmp_pad") \
    TYPE(VariantCmpPlayer, "cmp_player") \
    TYPE(VariantCmpMap, "cmp_map") \
    TYPE(VariantCmpEnemy, "cmp_enemy") \
    TYPE(VariantCmpCamera, "cmp_camera") \
    TYPE(VariantCmpChara, "cmp_chara") \
    TYPE(VariantCmpAdpcm, "cmp_adpcm") \
    TYPE(VariantCmpText, "cmp_text") \
    TYPE(VariantCmpFog, "cmp_fog") \
    TYPE(VariantCmpMenu, "cmp_menu") \
    TYPE(VariantCmpBlight, "cmp_blight") \
    TYPE(VariantCmpRadio, "cmp_radio") \
    TYPE(VariantCmpItem, "cmp_item") \
    TYPE(VariantCmpEffect, "cmp_effect") \
    TYPE(VariantCmpSound, "cmp_sound") \
    TYPE(VariantCmpLast, "cmp_last")

#define TIGA_VARIANT_ID(kind, name) kind,
#define TIGA_FIRST_VARIANT_ID(kind, first, name) kind = first,

enum VariantKind {
    TIGA_COMMON_VARIANT_TYPES(TIGA_VARIANT_ID)
    VariantResource = 35,
    VariantPeople = VariantResource,
    VariantPokemon = 37,
    VariantCodeAddress = 53,
    VariantUNK55 = 55,
    VariantWaza = 58,
    TIGA_EXTENDED_VARIANT_TYPES(TIGA_FIRST_VARIANT_ID, TIGA_VARIANT_ID)
};

#undef TIGA_FIRST_VARIANT_ID
#undef TIGA_VARIANT_ID
struct tigaWaza {
    NullSequence* sequence;
    WazaSequence* wazaSequence;
};
class tigaArrayFixed;
struct tigaVariant {
    s16 kind;
    s16 reserved;
    union {
        long value;
        float single;
        char* string;
        GSvec* vector;
        GSmtx* matrix;
        TPCCode* codeAddress;
        tigaWaza* waza;
        void* object;
        Pokemon* pokemon;
        GSresID* people;
        GSresID* resource;
        tigaArrayFixed* array;
    };
    long getInteger()
    {
        if (kind == VariantInteger)
            return value;
        if (kind == VariantSingle)
            return (long)single;
        return getCnvInteger();
    }
    float getSingle()
    {
        if (kind == VariantInteger)
            return (float)value;
        if (kind == VariantSingle)
            return single;
        return getCnvSingle();
    }
    void setInteger(long integer)
    {
        kind = VariantInteger;
        value = integer;
    }
    GSvec* getVector()
    {
        if (kind == VariantVector)
            return vector;
        return getCnvVector();
    }
    GSresID* getPeople()
    {
        if (kind == VariantPeople)
            return people;
        tigaErrMessage("people not access");
        return 0;
    }
    tigaArrayFixed* getArray()
    {
        if (kind == VariantArray)
            return array;
        tigaErrMessage("pokemon not access");
        return 0;
    }
    inline void setPeople(GSresID* people);
    void setSingle(float single)
    {
        kind = VariantSingle;
        this->single = single;
    }
    long getCnvInteger();
    float getCnvSingle();
    GSvec* getCnvVector();
    char* getCnvString(char* buffer);

    void restoreStateData(GSBinReadStream* stream);
    void makeStateData(GSBinWriteStream* stream);

    static char* getTypeString(int type);
    void setVectorIdx(int idx, tigaVariant* value);
    void condLe(tigaVariant* result, tigaVariant* other);
    void condLs(tigaVariant* result, tigaVariant* other);
    void condGe(tigaVariant* result, tigaVariant* other);
    void condGt(tigaVariant* result, tigaVariant* other);
    void condNot(tigaVariant* result, tigaVariant* other);
    void condEqu(tigaVariant* result, tigaVariant* other);
    void mod(tigaVariant* result, tigaVariant* other);
    void div(tigaVariant* result, tigaVariant* other);
    void mul(tigaVariant* result, tigaVariant* other);
    void sub(tigaVariant* result, tigaVariant* other);
    void add(tigaVariant* result, tigaVariant* other);
};

}

struct ScriptResultContext {
    enum { StringBufferSize = 256 };
    TPCCode* code;
    GSscript::tigaVariant* frame;
    GSscript::tigaVariant* stackPointer;
    GSscript::tigaVariant** frameStackPointer;
    GSscript::tigaVariant result;
    u8 variableState[24];
    GSscript::tigaVariant* stackBase;
    GSscript::tigaVariant** frameStackBase;
    char stringBuffer[StringBufferSize];
    GSvec vectorResult;
};

namespace GSscript {

class TigaThread {
public:
    u32 mState;
    u8 mUnknownStateAfterState[4];
    ScriptResultContext mExecution;
    int lineNumber;
    u8 mUnknownStateAfterLineNumber[0x18];
    u8 mWaitFlagKind;
    u8 mWaitFlagIndex;
    u8 mUnknownWaitFlag[2];
    long mWaitFlagValue;
    Tiga* mTiga;
    long mHandle;
    u32 mFloorGroupId;
    GSthread* mThread;

    void initTiga();
    bool restoreStateData(GSBinReadStream* stream);
    void makeStateData(GSBinWriteStream* stream);
    void setSaveFlag(bool flag);
};
class Tiga {
public:
    enum { LocalFlagCount = 16 };
    Tiga();
    CChankBlock mChank;
    u32 mChankSize;
    u32 mChankVersion;
    TigaObjManager mObjectManager;
    u32 mStateDataId;
    u32 mRunThreadCount;
    f32 mTimer[4];
    TigaThread* mThreadSlots[8];
    tigaCellMemory* mCellMemory;
    ScriptResultContext* mResultContext;
    u8 mLocalFlags[LocalFlagCount];
    int mNextThreadHandle;
    bool mSaveFlag;
    u32 mUnknownStateAfterSaveFlag;
    int mLiveWaza;
    tigaVariant* mResultVariant;
    int mCodeCount;
    u8* mHead;
    TPCCode* mCodeSection;
    int mVariantCount;
    tigaVariant* mVariants;
    int mStringCount;
    char* mStringBuffer;
    int mVectorCount;
    GSvec* mVectors;
    int mPeopleCount;
    GSresID* mPeople;
    int mArrayCount;
    tigaArrayFixed** mArrays;
    int mFuncCount;
    TPCFunc* mFuncTable;
    u32 mUnknownStateAfterFuncTable;
    u8 mUnknownFlagAfterFuncTable;
    TigaThread* mCurrentThread;

    void debugDump();
    unsigned long getStateSize();
    bool restoreStateData(void* data, unsigned long size);
    void makeStateData(GSBinWriteStream* stream);

    bool isMapping();
    int getNameToFuncId(const char* name);
    TPCCode* getIdToCodeAdress(int id);
    GSresID* searchResID(unsigned long groupID, unsigned long resourceID);
    long runParams(int functionID, tigaVariant* parameters, int count, bool newThread);
    long getResultValue(long threadHandle);
    bool isRunningThread(long threadHandle);
    void blockThread(long threadHandle);
    void unblockThread(long threadHandle);
    void blockThreadGroup(unsigned long groupID);
    void unblockThreadGroup(unsigned long groupID);
    void deleteThreadGroup(unsigned long groupID);
    void setRpVec(const GSvec*);
    bool runParamsWait(int, tigaVariant*, int, tigaVariant*);
    void getPresetVar(tigaVariant* variant, int variable, int index);
    void setPresetVar(tigaVariant* variant, int variable, int index);
    int cmpArray(int, tigaVariant*, tigaVariant*);
    int cmpVector(int, tigaVariant*, tigaVariant*);
    bool cmpThread(int, tigaVariant*, tigaVariant*);
    bool makeThread(TPCCode*, int&, long&);
    void deleteThread(long);
    virtual int execExtendMethod(int, int, tigaVariant*, tigaVariant*);
    virtual int execExtendGlobalFunction(int, tigaVariant*, tigaVariant*);
    virtual int getExtendVariable(tigaVariant*, int, int);
    virtual int setExtendVariable(tigaVariant*, int, int);
    virtual void mapping();
    virtual void unmapping();
    virtual ~Tiga();
    static Tiga* m_cpCurrentObject;
};
}


namespace GSscript {
inline void Tiga::setRpVec(const GSvec* vector)
{
    mResultContext->vectorResult = *vector;
    mResultContext->result.vector = &mResultContext->vectorResult;
    mResultContext->result.kind = VariantVector;
}

class tigaArrayFixed {
public:
    int mLength;
    unsigned int mCursor;
    bool mOmitStateData;
    u16 mArrayIndex;
    u8 mUnknownAfterArrayIndex[4];
    tigaVariant mValues[1];

    tigaVariant* get(int);
    void set(int, const tigaVariant*);
    void push_back(tigaVariant*);
    void resize(int);
    tigaVariant* fe_get();
};
class tigaCellMemory {
public:
    int mStringCount;
    int mUnknown;

    tigaCellMemory();
    virtual ~tigaCellMemory();
    void freeVariant(tigaVariant*);
    void dupVariant(tigaVariant*);
};
}


#endif
