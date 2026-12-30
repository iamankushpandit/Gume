# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Teach wasm3 0.5.0 to stop a loop, to count the memory it moves and to stop
before it runs out of stack: the one set of changes Braino makes to it.

One call into a game from a card may take three seconds and no longer
(src/wasm/WasmGuard.h, LIMIT_MS). wasm3 asks its hook m3_Yield() before
every call a game makes, and Braino answers it; but a loop that calls
nothing never reaches that hook, so before this it held the console until a
board's watchdog restarted it, or for good on Linux. wasm3's own source says
where the check belongs -- a TODO in op_ContinueLoop -- and this puts it
there: every branch back to the top of a loop (op_ContinueLoop, which `br`
and `br_table` use, and op_ContinueLoopIf, which `br_if` uses) asks
m3_Yield() too. A wasm function that neither loops nor calls runs to its end
in a bounded number of steps, and all but two of those steps are short.

The two are memory.copy and memory.fill: one step that moves up to the whole
of a game's memory. The guard reads the clock once in 256 questions, so a
loop with a hundred big copies in its body turned 256 times before anybody
looked, and on a board that is longer than its watchdog waits. So both ask
m3_Yield() as well, once and then once more for every BYTES_PER_QUESTION
they are about to move: 256 questions are then never more than 256 KB moved,
about 12 ms on an ESP32. An ordinary loop costs what it did.

memory.grow clears what it adds, which would be a third, but for memory only
ever growing: then each byte is cleared once in a game's life. wasm3 added
the pages asked for to the pages there are in 32 bits, so memory.grow(-1)
took one page to none, and the memory.grow(1) after it allocated and cleared
the whole of it again, as often as a game liked. It now answers -1 when the
sum wraps, as it does for more than the most a game may have.

With all of these, nothing a game does inside the interpreter can outlast
the limit. That holds for the start function and the init expressions wasm3
runs while loading a module as well as for init() and frame().

THE STACK. wasm3 goes from one instruction to the next by calling it, and
relies on the compiler to make those calls jumps. An ESP32's compiler cannot,
so there every instruction a function runs keeps 48 bytes of stack until the
function returns, and one long function costs more than many short ones. A
game that went past the end of the stack restarted the whole console. A look
as a function is entered would not do: it cannot know how long the way
through the function will be. So every instruction looks, on its way to the
next: m3_BrainoStackFloor is the lowest address the interpreter may reach
(src/wasm/WasmStack.h, which keeps room below it for what an instruction or a
host function still needs), and below it the game ends with wasm3's own
stack overflow trap. It costs three machine instructions beside a call.
The floor is read as a game's memory is made, so it is set before that and
stays until the game closes.
Compiling recurses too, once for each block inside a block, so CompileBlock
looks as well. A floor of null, which it is until somebody sets it, is never
reached. Where the calls do become jumps, only calls inside calls go deep:
wasm3 bounds those by its own value stack, but a function with no arguments
and no locals takes none of that, and could call itself until the program
died.

The change is made to the source in place, and only to the version every
build pins (platformio.ini, host/cmake/BrainoSources.cmake, braino-wasm3.mk):
the text it replaces is matched exactly, so a different wasm3 fails here,
loudly, rather than building without the check. Running it twice changes
nothing, and a copy an older version of this script patched gets the rest.
Three builds use it, so there is one definition:

  * PlatformIO, as a pre-build script (platformio.ini, [esp32_common]): it
    patches .pio/libdeps/<env>/Wasm3/src when the environment has it.
  * braino_card_games() in host/cmake/BrainoSources.cmake, which runs it on
    the fetched source -- or on Buildroot's braino-wasm3, which it is given --
    before compiling it. The PC build, the card images and the Android build
    all go through that function.
  * By hand:  python tools/wasm3_patch.py <wasm3 source folder>
"""

import os
import sys

MARK = "/* Braino: asked at every loop back-edge (tools/wasm3_patch.py). */"

CONTINUE_LOOP_OLD = """\
d_m3Op  (ContinueLoop)
{
    m3StackCheck();

    // TODO: this is where execution can "escape" the M3 code and callback to the client / fiber switch
    // OR it can go in the Loop operation. I think it's best to do here. adding code to the loop operation
    // has the potential to increase its native-stack usage. (don't forget ContinueLoopIf too.)

    void * loopId = immediate (void *);
    return loopId;
}
"""

CONTINUE_LOOP_NEW = """\
d_m3Op  (ContinueLoop)
{
    m3StackCheck();

    """ + MARK + """
    m3ret_t possible_trap = m3_Yield ();
    if (UNLIKELY(possible_trap)) return possible_trap;

    void * loopId = immediate (void *);
    return loopId;
}
"""

CONTINUE_LOOP_IF_OLD = """\
d_m3Op  (ContinueLoopIf)
{
    i32 condition = (i32) _r0;
    void * loopId = immediate (void *);

    if (condition)
    {
        return loopId;
    }
    else nextOp ();
}
"""

CONTINUE_LOOP_IF_NEW = """\
d_m3Op  (ContinueLoopIf)
{
    i32 condition = (i32) _r0;
    void * loopId = immediate (void *);

    if (condition)
    {
        """ + MARK + """
        m3ret_t possible_trap = m3_Yield ();
        if (UNLIKELY(possible_trap)) return possible_trap;
        return loopId;
    }
    else nextOp ();
}
"""

# One question more for each of these a copy or a fill moves.
BYTES_PER_QUESTION = 1024

# A function of its own, never inlined, so the two operations keep the native
# stack they had: every operation run without a return stays on it.
MEM_COPY_OLD = """\
d_m3Op  (MemCopy)
{
"""

MEM_COPY_NEW = """\
/* Braino: the limit on a call counts the bytes a game moves (tools/wasm3_patch.py). */
static __attribute__((noinline, unused)) m3ret_t  BrainoAskToMove  (u32 i_size)
{
    u32 more = i_size / %du;
    m3ret_t possible_trap;
    do possible_trap = m3_Yield ();
    while (not possible_trap and more--);
    return possible_trap;
}

d_m3Op  (MemCopy)
{
""" % BYTES_PER_QUESTION

COPY_MOVE_OLD = """\
            memmove (dst, src, size);
"""

COPY_MOVE_NEW = """\
            m3ret_t possible_trap = BrainoAskToMove (size);
            if (UNLIKELY(possible_trap)) return possible_trap;
            memmove (dst, src, size);
"""

FILL_OLD = """\
        memset (mem8, (u8) byte, size);
"""

FILL_NEW = """\
        m3ret_t possible_trap = BrainoAskToMove (size);
        if (UNLIKELY(possible_trap)) return possible_trap;
        memset (mem8, (u8) byte, size);
"""

# The sum in 32 bits; ResizeMemory() refuses more than the maximum itself.
GROW_OLD = """\
        M3Result r = ResizeMemory (runtime, requiredPages);
"""

GROW_NEW = """\
        /* Braino: a sum that wraps would shrink the memory (tools/wasm3_patch.py). */
        M3Result r = requiredPages < numPagesToGrow ? m3Err_wasmMemoryOverflow
                                                    : ResizeMemory (runtime, requiredPages);
"""

# What an instruction asks before it goes on to the next. a1 is the stack
# pointer of an Xtensa chip; the frame's own address is near enough elsewhere.
NEXT_OP_OLD = """\
#define nextOpImpl()                ((IM3Operation)(* _pc))(_pc + 1, d_m3OpArgs)
#define jumpOpImpl(PC)              ((IM3Operation)(*  PC))( PC + 1, d_m3OpArgs)
"""

NEXT_OP_NEW = """\
/* Braino: the lowest address the interpreter may reach (tools/wasm3_patch.py). */
extern const char * m3_BrainoStackFloor;

#if defined (__XTENSA__)
static inline __attribute__((always_inline)) const char *  BrainoStackAt  (void)
{
    const char * at;
    __asm__ ("mov %0, a1" : "=r" (at));
    return at;
}
#else
#   define BrainoStackAt()          ((const char *) __builtin_frame_address (0))
#endif

#define BrainoTooDeep(FLOOR)        UNLIKELY(BrainoStackAt () < (FLOOR))
#define BrainoGo(OP)                (BrainoTooDeep (_mem->brainoFloor) ? (m3ret_t) _mem->brainoTooDeep : (OP))

#define nextOpImpl()                BrainoGo (((IM3Operation)(* _pc))(_pc + 1, d_m3OpArgs))
#define jumpOpImpl(PC)              BrainoGo (((IM3Operation)(*  PC))( PC + 1, d_m3OpArgs))
"""

# The floor is in the header of the game's memory, whose address every
# instruction is handed: read from a global it costs an ESP32 image twice the
# flash, once for each of wasm3's five hundred instructions.
HEADER_OLD = """\
    void *          maxStack;
    size_t          length;
}
M3MemoryHeader;
"""

HEADER_NEW = """\
    void *          maxStack;
    size_t          length;
    const char *    brainoFloor;        /* Braino: tools/wasm3_patch.py */
    const char *    brainoTooDeep;
}
M3MemoryHeader;
"""

RESIZE_OLD = """\
        memory->mallocated->runtime = io_runtime;
"""

RESIZE_NEW = """\
        memory->mallocated->runtime = io_runtime;
        /* Braino: where the stack ends, and what to say there (tools/wasm3_patch.py). */
        memory->mallocated->brainoFloor = m3_BrainoStackFloor;
        memory->mallocated->brainoTooDeep = m3Err_trapStackOverflow;
"""

# An init expression runs before there is a memory, and was handed none.
EXPRESSION_OLD = """\
            m3ret_t r = Call (m3code, stack, NULL, d_m3OpDefaultArgs);
"""

EXPRESSION_NEW = """\
            /* Braino: every instruction reads the header (tools/wasm3_patch.py). */
            static M3MemoryHeader noMemory;
            m3ret_t r = Call (m3code, stack, & noMemory, d_m3OpDefaultArgs);
"""

FLOOR_OLD = """\
void *  m3_CopyMem  (const void * i_from, size_t i_size)
{
"""

FLOOR_NEW = """\
/* Braino: set by src/wasm/WasmStack*.cpp for the life of a game (tools/wasm3_patch.py). */
const char * m3_BrainoStackFloor = NULL;

void *  m3_CopyMem  (const void * i_from, size_t i_size)
{
"""

BLOCK_OLD = """\
_try {
    // validate and dealloc params ----------------------------
"""

BLOCK_NEW = """\
_try {
    /* Braino: a block inside a block is a call inside a call (tools/wasm3_patch.py). */
    _throwif (m3Err_trapStackOverflow, BrainoTooDeep (m3_BrainoStackFloor));

    // validate and dealloc params ----------------------------
"""

# With no memory for one more, the list was lost, and freeing the module then
# walked it by the count already raised: a crash, where the game is to be ended.
FUNCTIONS_OLD = """\
    u32 index = io_module->numFunctions++;
    io_module->functions = m3_ReallocArray (M3Function, io_module->functions, io_module->numFunctions, index);

    _throwifnull (io_module->functions);
"""

FUNCTIONS_NEW = """\
    /* Braino: the list is kept when there is no memory for one more (tools/wasm3_patch.py). */
    u32 index = io_module->numFunctions;
    IM3Function functions = m3_ReallocArray (M3Function, io_module->functions, index + 1, index);
    _throwifnull (functions);
    io_module->functions = functions;
    io_module->numFunctions = index + 1;

"""

GLOBALS_OLD = """\
    u32 index = io_module->numGlobals++;
    io_module->globals = m3_ReallocArray (M3Global, io_module->globals, io_module->numGlobals, index);
    _throwifnull(io_module->globals);
"""

GLOBALS_NEW = """\
    /* Braino: the list is kept when there is no memory for one more (tools/wasm3_patch.py). */
    u32 index = io_module->numGlobals;
    M3Global * globals = m3_ReallocArray (M3Global, io_module->globals, index + 1, index);
    _throwifnull(globals);
    io_module->globals = globals;
    io_module->numGlobals = index + 1;
"""

TABLE_OLD = """\
                io_module->table0 = m3_ReallocArray (IM3Function, io_module->table0, endElement, io_module->table0Size);
"""

TABLE_NEW = """\
                /* Braino: the table is kept when there is no memory for a larger one (tools/wasm3_patch.py). */
                IM3Function * table0 = m3_ReallocArray (IM3Function, io_module->table0, endElement, io_module->table0Size);
                _throwifnull(table0);
                io_module->table0 = table0;
"""

# A name there was no memory for was no name, and no error.
UTF8_OLD = """\
                    * o_utf8 = utf8;
                }

"""

UTF8_NEW = """\
                    * o_utf8 = utf8;
                }
                else result = m3Err_mallocFailed;   /* Braino: tools/wasm3_patch.py */

"""

EDITS = (
    ("m3_exec.h", "op_ContinueLoop", CONTINUE_LOOP_OLD, CONTINUE_LOOP_NEW),
    ("m3_exec.h", "op_ContinueLoopIf", CONTINUE_LOOP_IF_OLD, CONTINUE_LOOP_IF_NEW),
    ("m3_exec.h", "op_MemCopy", MEM_COPY_OLD, MEM_COPY_NEW),
    ("m3_exec.h", "op_MemCopy's move", COPY_MOVE_OLD, COPY_MOVE_NEW),
    ("m3_exec.h", "op_MemFill's fill", FILL_OLD, FILL_NEW),
    ("m3_exec.h", "op_MemGrow's sum", GROW_OLD, GROW_NEW),
    ("m3_exec_defs.h", "nextOpImpl", NEXT_OP_OLD, NEXT_OP_NEW),
    ("m3_core.h", "M3MemoryHeader", HEADER_OLD, HEADER_NEW),
    ("m3_env.c", "ResizeMemory", RESIZE_OLD, RESIZE_NEW),
    ("m3_env.c", "EvaluateExpression", EXPRESSION_OLD, EXPRESSION_NEW),
    ("m3_core.c", "m3_CopyMem", FLOOR_OLD, FLOOR_NEW),
    ("m3_compile.c", "CompileBlock", BLOCK_OLD, BLOCK_NEW),
    ("m3_module.c", "Module_AddFunction", FUNCTIONS_OLD, FUNCTIONS_NEW),
    ("m3_module.c", "Module_AddGlobal", GLOBALS_OLD, GLOBALS_NEW),
    ("m3_env.c", "InitElements", TABLE_OLD, TABLE_NEW),
    ("m3_core.c", "Read_utf8", UTF8_OLD, UTF8_NEW),
)


def patch(source_dir):
    """Patch wasm3's files in `source_dir`. Returns 'patched' or 'already';
    raises RuntimeError when one is not wasm3 0.5.0's, and then writes none."""
    texts, changed = {}, []
    for name, what, old, new in EDITS:
        path = os.path.join(source_dir, name)
        if name not in texts:
            with open(path, "r", encoding="utf-8", newline="") as f:
                texts[name] = f.read()
        crlf = "\r\n" in texts[name]
        text = texts[name].replace("\r\n", "\n")
        # The new text first: it may hold the old one inside it.
        if text.count(new) == 1:
            continue
        if text.count(old) != 1:
            raise RuntimeError("%s is not the wasm3 0.5.0 this patch is for: %s not found once"
                               % (path, what))
        text = text.replace(old, new)
        texts[name] = text.replace("\n", "\r\n") if crlf else text
        if name not in changed:
            changed.append(name)
    for name in changed:
        with open(os.path.join(source_dir, name), "w", encoding="utf-8", newline="") as f:
            f.write(texts[name])
    return "patched" if changed else "already"


def _platformio():
    Import("env")  # noqa: F821  (PlatformIO injects it)
    libdeps = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"))  # noqa: F821
    src = os.path.join(libdeps, "Wasm3", "src")
    if not os.path.isfile(os.path.join(src, "m3_exec.h")):
        return   # this environment does not run games from a card
    try:
        if patch(src) == "patched":
            print("wasm3: loops, big copies and calls too deep now end the game (tools/wasm3_patch.py)")
    except RuntimeError as e:
        sys.stderr.write("wasm3_patch: %s\n" % e)
        env.Exit(1)  # noqa: F821


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.stderr.write("usage: python tools/wasm3_patch.py <wasm3 source folder>\n")
        sys.exit(2)
    try:
        print("wasm3_patch: %s" % patch(sys.argv[1]))
    except (RuntimeError, OSError) as e:
        sys.stderr.write("wasm3_patch: %s\n" % e)
        sys.exit(1)
elif "Import" in globals():   # run by PlatformIO: SCons gives a script Import()
    _platformio()
