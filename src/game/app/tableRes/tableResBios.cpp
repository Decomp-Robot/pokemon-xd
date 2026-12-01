#include <app/tableRes/tableResBios.h>
#include <GSlog.h>

extern "C" {

extern u32* table_res_number;
extern void** table_res;

void* tableResBiosGetResPtr(u32 index) {
    if (index >= *table_res_number) {
        GSlogWrite("[%s]: テーブルインデックスが範囲外です\n", __FUNCTION__);
        return 0;
    }
    return table_res[index];
}

}
