#ifndef FLOOR_LOAD_H
#define FLOOR_LOAD_H

#include <HSDArchive.h>

extern "C" void loadCamera(HSD_Archive* archive, unsigned long group,
                           unsigned long resource);
extern "C" void loadModel(void* archiveData, unsigned long group,
                          unsigned long modelIndex, unsigned long resource);

#endif
