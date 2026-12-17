#ifndef INCLUDE_APP_FLOOR_FLOORSCRIPT_H
#define INCLUDE_APP_FLOOR_FLOORSCRIPT_H

static const unsigned long ScriptGroupMask = 0xFFFF0000;
static const int ScriptGroupShift = 16;
static const unsigned long CommonScriptGroupID = 1430;

static const unsigned long COMMON_SCRIPT_FADE_IN_FUNCTION = 8;
static const long COMMON_SCRIPT_FADE_IN =
    (CommonScriptGroupID << ScriptGroupShift) | COMMON_SCRIPT_FADE_IN_FUNCTION;

#endif
