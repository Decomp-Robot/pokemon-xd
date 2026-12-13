#ifndef MEMCARD_H
#define MEMCARD_H

#include <types.h>

/* Requests memcardTaskCall() hands to the memcard task thread, and the
   results it reports back once a task is done. The thread knows further
   request codes for the same card work; a load request leaves the save data
   in memory and reports MEMCARD_RESULT_LOADED, a write request writes the
   current save block and reports MEMCARD_RESULT_WRITTEN, a save request
   (debug-menu save) also writes through the task, and a delete request
   removes the save file and leaves it deleted. */
enum MemcardTaskRequest {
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
    MEMCARD_TASK_SAVE_RULES
};

enum MemcardTaskResult {
    MEMCARD_RESULT_FAILED = -1,
    MEMCARD_RESULT_PENDING,
    MEMCARD_RESULT_NO_SAVE_DATA,
    MEMCARD_RESULT_CREATED,
    MEMCARD_RESULT_LOADED,
    MEMCARD_RESULT_WRITTEN,
    MEMCARD_RESULT_CONTINUE_WITHOUT_SAVE
};

#ifdef __cplusplus
extern "C" {
#endif
void memcardInitialize(void);
/* msgType is the window kind from <winMsg.h> the task opens its messages in;
   the memcard message routine passes it through to winMsgOpen(). Zero selects
   WINMSG_WINDOW_MENU. */
u8 memcardIsMemCardValid(void);
s32 memcardTaskCall(s32 task, s32 msgType, s32 argument);
void memcardSetupTask(long task, long msgType, long argument);
u8 memcardCheckTaskWaitGBA();
void memcardUnlockWaitGBA(u8 abort);
long memcardGetTaskResult();
void memcardFinalizeTask();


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
