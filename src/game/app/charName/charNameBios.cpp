#include <app/charName/charNameBios.h>
#include <GSlog.h>

struct CharNameData {
    u16 hearFlag;
    u16 reserved;
    u32 nameID;
};

extern "C" {

extern u32* char_name_number;
extern CharNameData* char_name;

static inline CharNameData* charNameBiosGetPtr(u16 index) {
    if (index >= *char_name_number) {
        GSlogWrite("[%s]: テーブルインデックスが範囲外です\n", __FUNCTION__);
        return 0;
    }
    return &char_name[index];
}

u16 charNameBiosSearchIndex(u32 nameID) {
    u16 index;

    for (index = 0; index < *char_name_number; index++) {
        if (nameID == char_name[index].nameID) {
            return index;
        }
    }
    return 0;
}

u32 charNameBiosGetNameID(u16 index) {
    CharNameData* data = charNameBiosGetPtr(index);

    if (data == 0) {
        return 0;
    }
    return data->nameID;
}

u16 charNameBiosGetHearFlag(u16 index) {
    CharNameData* data = charNameBiosGetPtr(index);

    if (data == 0) {
        return 0;
    }
    return data->hearFlag;
}

}
