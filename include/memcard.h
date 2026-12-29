#ifndef MEMCARD_H
#define MEMCARD_H

#include <bool.h>
#include <types.h>

#define MEMCARD_WINDOW_DEFAULT 0

typedef enum MemcardTaskRequest {
    MEMCARD_TASK_NONE,
    MEMCARD_TASK_TITLE_LOAD,
    MEMCARD_TASK_LOAD,
    MEMCARD_TASK_CHECK_OVERWRITE,
    MEMCARD_TASK_WRITE,
    MEMCARD_TASK_UNK5,
    MEMCARD_TASK_UNK6,
    MEMCARD_TASK_SAVE_OPTIONS,
    MEMCARD_TASK_TRADE_SAVE,
    MEMCARD_TASK_FIRST_SAVE,
    MEMCARD_TASK_UNK10,
    MEMCARD_TASK_SAVE,
    MEMCARD_TASK_DELETE,
    MEMCARD_TASK_SAVE_RULES,
    MEMCARD_TASK_WRITE_WITHOUT_WORLD
} MemcardTaskRequest;

typedef enum MemcardTaskResult {
    MEMCARD_RESULT_FAILED = -1,
    MEMCARD_RESULT_PENDING,
    MEMCARD_RESULT_NO_SAVE_DATA,
    MEMCARD_RESULT_CREATED,
    MEMCARD_RESULT_LOADED,
    MEMCARD_RESULT_WRITTEN,
    MEMCARD_RESULT_CONTINUE_WITHOUT_SAVE
} MemcardTaskResult;

#ifdef __cplusplus
extern "C" {
#endif
void memcardInitialize(void);
u8 memcardIsMemCardValid(void);
// Runs a card job to completion. WRITE_WITHOUT_WORLD runs WRITE without saving the world state.
MemcardTaskResult memcardTaskCall(MemcardTaskRequest task, s32 windowKind, s32 channel);
// Waits for the previous card job before starting a new one. MEMCARD_WINDOW_DEFAULT uses the menu window.
void memcardSetupTask(MemcardTaskRequest task, s32 windowKind, s32 channel);
bool memcardCheckTaskWaitGBA(void);
void memcardUnlockWaitGBA(u8 resume);
MemcardTaskResult memcardGetTaskResult(void);
void memcardFinalizeTask(void);

void *memcardMemAllocForSavedata(void);
void *memcardMemFreeForSavedata(void *save);

// Debug menu transfers of a save image through the memcard task.
void memcard_debug_Load(void *save);
void memcard_debug_Load2(void);
void memcard_debug_Save(void *save);

#ifdef __cplusplus
}
#endif

#endif
