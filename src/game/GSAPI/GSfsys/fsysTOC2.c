#include <dolphin/os.h>

#include <GSAPI/GSfsys/fsys.h>
#include <GSmem.h>

u8 _fsysInitTOC(void)
{
    u32 length;
    GSdvdFile* file;
    FsysGroup* group;
    u32 index;

    file = GSdvdOpen(fsysTOCFilename);
    if (file == NULL) {
        return 0;
    }
    length = OSRoundUp32B(GSdvdGetLength(file));
    _fsysTOC = _fsysDoMalloc(length);
    if (_fsysTOC == NULL) {
        return 0;
    }
    if (GSdvdRead(file, _fsysTOC, length, 0) < 0) {
        GSdvdClose(file);
        return 0;
    }
    GSdvdClose(file);

    group = (FsysGroup*)((u8*)_fsysTOC + _fsysTOC->groupTableOffset);
    for (index = 0; index < _fsysTOC->groupCount; index++) {
        group->path += (u32)_fsysTOC;
        group->expandFlags = 0;
        group++;
    }
    return 1;
}

void* _fsysDoMalloc(u32 size)
{
    return GSmemAllocAlign(size, DOLPHIN_ALIGNMENT);
}
