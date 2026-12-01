#include <math.h>
#include <dolphin/os.h>
#include <hsd/assert.h>
#include <hsd/bytecode.h>
#include <hsd/debug.h>
#include <hsd/list.h>
#include <hsdRandom.h>

#define HSD_BYTECODE_PI 3.14159265358979323846
static inline f32 HSD_ByteCodeDegToRad(f32 deg)
{
    return (HSD_BYTECODE_PI / 180.0) * deg;
}

static inline f32 HSD_ByteCodeRadToDeg(f32 rad)
{
    return (180.0 / HSD_BYTECODE_PI) * rad;
}

#define HSD_BYTECODE_HALF_PI ((f32) (HSD_BYTECODE_PI / 2.0))

typedef enum HSD_ByteCodeOpcode {
    HSD_BYTECODE_NOP,
    HSD_BYTECODE_RETURN,
    HSD_BYTECODE_PUSH_ARG,
    HSD_BYTECODE_JUMP_IF,
    HSD_BYTECODE_JUMP,
    HSD_BYTECODE_POP,
    HSD_BYTECODE_PUSH_IMM,
    HSD_BYTECODE_TO_INT,
    HSD_BYTECODE_TO_FLOAT,
    HSD_BYTECODE_NEG_FLOAT,
    HSD_BYTECODE_NEG_INT,
    HSD_BYTECODE_RAND_INT,
    HSD_BYTECODE_RAND_FLOAT,
    HSD_BYTECODE_SIN,
    HSD_BYTECODE_COS,
    HSD_BYTECODE_TAN,
    HSD_BYTECODE_ASIN,
    HSD_BYTECODE_ACOS,
    HSD_BYTECODE_ATAN,
    HSD_BYTECODE_LOG,
    HSD_BYTECODE_EXP,
    HSD_BYTECODE_ABS_FLOAT,
    HSD_BYTECODE_SQRT,
    HSD_BYTECODE_ADD_FLOAT,
    HSD_BYTECODE_SUB_FLOAT,
    HSD_BYTECODE_MUL_FLOAT,
    HSD_BYTECODE_DIV_FLOAT,
    HSD_BYTECODE_MOD_FLOAT,
    HSD_BYTECODE_ADD_INT,
    HSD_BYTECODE_SUB_INT,
    HSD_BYTECODE_MUL_INT,
    HSD_BYTECODE_DIV_INT,
    HSD_BYTECODE_MOD_INT,
    HSD_BYTECODE_POW,
    HSD_BYTECODE_MIN_FLOAT,
    HSD_BYTECODE_MAX_FLOAT,
    HSD_BYTECODE_MIN_INT,
    HSD_BYTECODE_MAX_INT,
    HSD_BYTECODE_ATAN2,
    HSD_BYTECODE_RAND_RANGE,
    HSD_BYTECODE_ABS_INT,
    HSD_BYTECODE_LESS_INT,
    HSD_BYTECODE_GREATER_INT,
    HSD_BYTECODE_LESS_EQUAL_INT,
    HSD_BYTECODE_GREATER_EQUAL_INT,
    HSD_BYTECODE_EQUAL_INT,
    HSD_BYTECODE_NOT_EQUAL_INT,
    HSD_BYTECODE_LOGICAL_AND,
    HSD_BYTECODE_LOGICAL_OR,
    HSD_BYTECODE_LOGICAL_NOT,
    HSD_BYTECODE_LOGICAL_XOR,
    HSD_BYTECODE_LESS_FLOAT,
    HSD_BYTECODE_GREATER_FLOAT,
    HSD_BYTECODE_LESS_EQUAL_FLOAT,
    HSD_BYTECODE_GREATER_EQUAL_FLOAT,
    HSD_BYTECODE_EQUAL_FLOAT,
    HSD_BYTECODE_NOT_EQUAL_FLOAT,
    HSD_BYTECODE_AND_INT,
    HSD_BYTECODE_OR_INT,
    HSD_BYTECODE_XOR_INT,
    HSD_BYTECODE_PICK,
    HSD_BYTECODE_UNIMPLEMENTED = 255
} HSD_ByteCodeOpcode;

typedef union {
    f32 number;
    void *data;
} HSD_ByteCodeFloatWord;

static inline f32 HSD_ByteCodeTopFloat(const HSD_SList *stack)
{
    const HSD_ByteCodeFloatWord *word = (const HSD_ByteCodeFloatWord *) &stack->data;
    return word->number;
}

static inline void *HSD_ByteCodePackFloat(const f32 *value)
{
    const HSD_ByteCodeFloatWord *word = (const HSD_ByteCodeFloatWord *) value;
    return word->data;
}

static inline void *HSD_ByteCodePackInt(s32 value)
{
    return (void *) value;
}

f32 HSD_ByteCodeEval(u8 *bytecode, f32 *args, s32 nb_args)
{
    HSD_SList *stack = NULL;
    f32 value;
    f32 lhs;
    f32 arg;
    s32 rhs;
    s32 lower;
    s32 operand_bytes = 0;
    u8 op;
    u32 operand;

    if (bytecode == NULL) {
        return 0.0F;
    }

    while (1) {
        if (operand_bytes > 0) {
            operand = operand << 8 | *bytecode++;
            if (--operand_bytes) {
                continue;
            }

            switch (op) {
            case HSD_BYTECODE_PUSH_ARG:
                HSD_ASSERTLINE(281, operand < nb_args);
                stack = HSD_SListPrepend(stack, HSD_ByteCodePackFloat(&args[operand]));
                continue;

            case HSD_BYTECODE_POP:
                {
                    u32 index;
                    for (index = 0; index < operand; ++index) {
                        stack = HSD_SListRemove(stack);
                    }
                }
                continue;

            case HSD_BYTECODE_PICK:
                {
                    HSD_SList *node = stack;

                    lower = 0;
                    while (node != NULL && lower < operand) {
                        node = node->next;
                        lower++;
                    }

                    if (node == NULL) {
                        OSReport("specified stack doesn't exist (%d).\n", operand);
                        HSD_Panic(__FILE__, 299, "");
                        continue;
                    }

                    stack = HSD_SListPrepend(stack, node->data);
                }
                continue;

            case HSD_BYTECODE_JUMP_IF:
                HSD_ASSERTLINE(307, stack);
                if ((s32) stack->data != 0) {
                    bytecode += operand;
                }
                stack = HSD_SListRemove(stack);
                continue;

            case HSD_BYTECODE_JUMP:
                bytecode += operand;
                continue;

            case HSD_BYTECODE_PUSH_IMM:
                stack = HSD_SListPrepend(stack, (void *) operand);
                continue;

            case HSD_BYTECODE_UNIMPLEMENTED:
                HSD_Panic(__FILE__, 323, "not yet implemented.\n");

            default:
                HSD_Panic(__FILE__, 326, "unexpected byte code.\n");
                continue;
            }
        }

        op = *bytecode++;

        switch (op) {
        case HSD_BYTECODE_NOP:
            break;

        case HSD_BYTECODE_RETURN:
            HSD_ASSERTLINE(339, stack);
            arg = HSD_ByteCodeTopFloat(stack);
            while (stack != NULL) {
                stack = HSD_SListRemove(stack);
            }
            return arg;

        case HSD_BYTECODE_POP:
        case HSD_BYTECODE_PICK:
        case HSD_BYTECODE_UNIMPLEMENTED:
            operand_bytes = 1;
            operand = 0;
            break;

        case HSD_BYTECODE_PUSH_ARG:
        case HSD_BYTECODE_JUMP_IF:
        case HSD_BYTECODE_JUMP:
            operand_bytes = 2;
            operand = 0;
            break;

        case HSD_BYTECODE_PUSH_IMM:
            operand_bytes = 4;
            operand = 0;
            break;

        case HSD_BYTECODE_TO_INT:
            HSD_ASSERTLINE(376, stack);
            stack->data = HSD_ByteCodePackInt((s32) HSD_ByteCodeTopFloat(stack));
            break;

        case HSD_BYTECODE_TO_FLOAT:
            HSD_ASSERTLINE(381, stack);
            value = (s32) stack->data;
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_NEG_FLOAT:
            HSD_ASSERTLINE(387, stack);
            value = -HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_NEG_INT:
            HSD_ASSERTLINE(393, stack);
            stack->data = HSD_ByteCodePackInt(-(s32) stack->data);
            break;

        case HSD_BYTECODE_RAND_INT:
            HSD_ASSERTLINE(399, stack);
            stack->data = HSD_ByteCodePackInt(HSD_Randi(2));
            break;

        case HSD_BYTECODE_RAND_FLOAT:
            HSD_ASSERTLINE(405, stack);
            value = HSD_Randf();
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_SIN:
            HSD_ASSERTLINE(411, stack);
            value = sin(HSD_ByteCodeDegToRad(HSD_ByteCodeTopFloat(stack)));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_COS:
            HSD_ASSERTLINE(417, stack);
            value = cos(HSD_ByteCodeDegToRad(HSD_ByteCodeTopFloat(stack)));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_TAN:
            HSD_ASSERTLINE(423, stack);
            value = tan(HSD_ByteCodeDegToRad(HSD_ByteCodeTopFloat(stack)));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_ASIN:
            HSD_ASSERTLINE(429, stack);
            value = HSD_ByteCodeRadToDeg(asin(HSD_ByteCodeTopFloat(stack)));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_ACOS:
            HSD_ASSERTLINE(435, stack);
            value = HSD_ByteCodeRadToDeg(acos(HSD_ByteCodeTopFloat(stack)));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_ATAN:
            HSD_ASSERTLINE(441, stack);
            value = HSD_ByteCodeRadToDeg(atan(HSD_ByteCodeTopFloat(stack)));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_LOG:
            HSD_ASSERTLINE(447, stack);
            value = log(HSD_ByteCodeTopFloat(stack));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_EXP:
            HSD_ASSERTLINE(453, stack);
            value = exp(HSD_ByteCodeTopFloat(stack));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_ABS_FLOAT:
            HSD_ASSERTLINE(459, stack);
            if (HSD_ByteCodeTopFloat(stack) < 0.0F) {
                value = -HSD_ByteCodeTopFloat(stack);
                stack->data = HSD_ByteCodePackFloat(&value);
            }
            break;

        case HSD_BYTECODE_ABS_INT:
            HSD_ASSERTLINE(467, stack);
            rhs = (s32) stack->data;
            if (rhs < 0) {
                stack->data = HSD_ByteCodePackInt(-rhs);
            }
            break;

        case HSD_BYTECODE_SQRT:
            HSD_ASSERTLINE(474, stack);
            value = sqrtf(HSD_ByteCodeTopFloat(stack));
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_LOGICAL_NOT:
            HSD_ASSERTLINE(480, stack);
            stack->data = HSD_ByteCodePackInt(!(s32) stack->data);
            break;

        case HSD_BYTECODE_ADD_FLOAT:
            HSD_ASSERTLINE(501, stack);
            HSD_ASSERTLINE(501, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            value = lhs + arg;
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_SUB_FLOAT:
            HSD_ASSERTLINE(507, stack);
            HSD_ASSERTLINE(507, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            value = lhs - arg;
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_MUL_FLOAT:
            HSD_ASSERTLINE(513, stack);
            HSD_ASSERTLINE(513, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            value = lhs * arg;
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_DIV_FLOAT:
            HSD_ASSERTLINE(519, stack);
            HSD_ASSERTLINE(519, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            value = lhs / arg;
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_MOD_FLOAT:
            HSD_ASSERTLINE(525, stack);
            HSD_ASSERTLINE(525, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            value = fmod(lhs, arg);
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_ADD_INT:
            HSD_ASSERTLINE(531, stack);
            HSD_ASSERTLINE(531, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data + rhs);
            break;

        case HSD_BYTECODE_SUB_INT:
            HSD_ASSERTLINE(536, stack);
            HSD_ASSERTLINE(536, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data - rhs);
            break;

        case HSD_BYTECODE_MUL_INT:
            HSD_ASSERTLINE(541, stack);
            HSD_ASSERTLINE(541, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data * rhs);
            break;

        case HSD_BYTECODE_DIV_INT:
            HSD_ASSERTLINE(546, stack);
            HSD_ASSERTLINE(546, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data / rhs);
            break;

        case HSD_BYTECODE_MOD_INT:
            HSD_ASSERTLINE(551, stack);
            HSD_ASSERTLINE(551, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data % rhs);
            break;

        case HSD_BYTECODE_POW:
            HSD_ASSERTLINE(556, stack);
            HSD_ASSERTLINE(556, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            value = pow(lhs, arg);
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_MIN_FLOAT:
            HSD_ASSERTLINE(562, stack);
            HSD_ASSERTLINE(562, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            if (lhs > arg) {
                stack->data = HSD_ByteCodePackFloat(&arg);
            }
            break;

        case HSD_BYTECODE_MAX_FLOAT:
            HSD_ASSERTLINE(569, stack);
            HSD_ASSERTLINE(569, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            if (lhs < arg) {
                stack->data = HSD_ByteCodePackFloat(&arg);
            }
            break;

        case HSD_BYTECODE_MIN_INT:
            HSD_ASSERTLINE(576, stack);
            HSD_ASSERTLINE(576, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            if ((s32) stack->data > rhs) {
                stack->data = HSD_ByteCodePackInt(rhs);
            }
            break;

        case HSD_BYTECODE_MAX_INT:
            HSD_ASSERTLINE(583, stack);
            HSD_ASSERTLINE(583, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            if ((s32) stack->data < rhs) {
                stack->data = HSD_ByteCodePackInt(rhs);
            }
            break;

        case HSD_BYTECODE_ATAN2:
            HSD_ASSERTLINE(590, stack);
            HSD_ASSERTLINE(590, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            {
                f32 y = HSD_ByteCodeTopFloat(stack);
                f32 x = arg;

                value = HSD_ByteCodeRadToDeg(x == 0.0F
                                                 ? (y >= 0.0F ? HSD_BYTECODE_HALF_PI
                                                              : -HSD_BYTECODE_HALF_PI)
                                                 : (f32) atan2(y, x));
            }
            stack->data = HSD_ByteCodePackFloat(&value);
            break;

        case HSD_BYTECODE_LESS_FLOAT:
            HSD_ASSERTLINE(596, stack);
            HSD_ASSERTLINE(596, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackInt(lhs < arg);
            break;

        case HSD_BYTECODE_GREATER_FLOAT:
            HSD_ASSERTLINE(601, stack);
            HSD_ASSERTLINE(601, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackInt(lhs > arg);
            break;

        case HSD_BYTECODE_LESS_EQUAL_FLOAT:
            HSD_ASSERTLINE(606, stack);
            HSD_ASSERTLINE(606, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackInt(lhs <= arg);
            break;

        case HSD_BYTECODE_GREATER_EQUAL_FLOAT:
            HSD_ASSERTLINE(611, stack);
            HSD_ASSERTLINE(611, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackInt(lhs >= arg);
            break;

        case HSD_BYTECODE_EQUAL_FLOAT:
            HSD_ASSERTLINE(616, stack);
            HSD_ASSERTLINE(616, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackInt(lhs == arg);
            break;

        case HSD_BYTECODE_NOT_EQUAL_FLOAT:
            HSD_ASSERTLINE(621, stack);
            HSD_ASSERTLINE(621, stack->next);
            arg = HSD_ByteCodeTopFloat(stack);
            stack = HSD_SListRemove(stack);
            lhs = HSD_ByteCodeTopFloat(stack);
            stack->data = HSD_ByteCodePackInt(lhs != arg);
            break;

        case HSD_BYTECODE_LESS_INT:
            HSD_ASSERTLINE(626, stack);
            HSD_ASSERTLINE(626, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data < rhs);
            break;

        case HSD_BYTECODE_GREATER_INT:
            HSD_ASSERTLINE(631, stack);
            HSD_ASSERTLINE(631, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data > rhs);
            break;

        case HSD_BYTECODE_LESS_EQUAL_INT:
            HSD_ASSERTLINE(636, stack);
            HSD_ASSERTLINE(636, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data <= rhs);
            break;

        case HSD_BYTECODE_GREATER_EQUAL_INT:
            HSD_ASSERTLINE(641, stack);
            HSD_ASSERTLINE(641, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data >= rhs);
            break;

        case HSD_BYTECODE_EQUAL_INT:
            HSD_ASSERTLINE(646, stack);
            HSD_ASSERTLINE(646, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data == rhs);
            break;

        case HSD_BYTECODE_NOT_EQUAL_INT:
            HSD_ASSERTLINE(651, stack);
            HSD_ASSERTLINE(651, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data != rhs);
            break;

        case HSD_BYTECODE_LOGICAL_AND:
            HSD_ASSERTLINE(656, stack);
            HSD_ASSERTLINE(656, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data && rhs);
            break;

        case HSD_BYTECODE_LOGICAL_OR:
            HSD_ASSERTLINE(661, stack);
            HSD_ASSERTLINE(661, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data || rhs);
            break;

        case HSD_BYTECODE_LOGICAL_XOR:
            HSD_ASSERTLINE(666, stack);
            HSD_ASSERTLINE(666, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            {
                s32 lhs = (s32) stack->data;
                stack->data = HSD_ByteCodePackInt((lhs == 0 && rhs != 0) ||
                                                 (lhs != 0 && rhs == 0));
            }
            break;

        case HSD_BYTECODE_AND_INT:
            HSD_ASSERTLINE(671, stack);
            HSD_ASSERTLINE(671, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data & rhs);
            break;

        case HSD_BYTECODE_OR_INT:
            HSD_ASSERTLINE(676, stack);
            HSD_ASSERTLINE(676, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data | rhs);
            break;

        case HSD_BYTECODE_XOR_INT:
            HSD_ASSERTLINE(681, stack);
            HSD_ASSERTLINE(681, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            stack->data = HSD_ByteCodePackInt((s32) stack->data ^ rhs);
            break;

        case HSD_BYTECODE_RAND_RANGE:
            HSD_ASSERTLINE(687, stack);
            HSD_ASSERTLINE(687, stack->next);
            rhs = (s32) stack->data;
            stack = HSD_SListRemove(stack);
            lower = (s32) stack->data;
            stack->data = HSD_ByteCodePackInt(lower + HSD_Randi(rhs - lower + 1));
            break;

        default:
            OSReport("unexpected opcode 0x%x.\n", op);
            HSD_Panic(__FILE__, 693, "");
            break;
        }
    }
}
