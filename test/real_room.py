#!/usr/bin/env python3
"""The memory for the full 4K picture (core/room.c, as it is in src/room_image.h) in the game's own memory code.

Usage: real_room.py eboot.bin [part of 3]        your own decrypted 1.32; needs `pip install unicorn capstone`

The game's start-up code sets up its main memory and its pool for the graphics chip in an emulator, and its own
functions hand memory out. Only the console's part is made up. Then the targets of a checkerboard and of a full
4K picture are asked for, in the sizes the game gives them.
"""
import random
import re
import struct
import sys
from pathlib import Path

import capstone
from unicorn import (UC_ARCH_X86, UC_HOOK_CODE, UC_HOOK_INSN_INVALID, UC_HOOK_INTR, UC_HOOK_MEM_UNMAPPED, UC_MODE_64,
                     Uc, UcError)
from unicorn import x86_const as x86

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from eboot import IMAGE_BASE, Eboot, nid  # noqa: E402

HEADER = (ROOT / "src" / "room.h").read_text() + (ROOT / "src" / "room_image.h").read_text()
NUM = {n: int(v, 0) for n, v in re.findall(r"#define ROOM_(\w+) (0x\w+|\d+)u", HEADER)}
CODE = bytes(int(b, 16) for b in re.findall(r"0x(\w\w)\b", HEADER[HEADER.index("ROOM_CODE["):]))
ENTRIES = {"take": 0x20, "give": 0x30, "size": 0x58}
OURS = {"take": NUM["ALLOC"], "give": NUM["FREE"], "size": NUM["SIZE"]}
MAIN, MAIN_TABLE = 0x7F5CDA8, 0x7BE9008
POOL, POOL_TABLE = NUM["POOL"] + IMAGE_BASE, NUM["TABLE"] + IMAGE_BASE
STATE = NUM["STATE"] + IMAGE_BASE
MAIN_START, POOL_START = (0x57AA0D, 0x57AC71), (0x584B9B1, 0x584BBCE)  # their part of the start-up code
STUBS = (0x6F5C800, 0x6F61800)  # the calls into the console's libraries
STACK, RETURN, STAND_INS, SETTINGS = 0x20360000, 0x40F00000, 0x40000000, 0x40700000
MB, PAGE = 1 << 20, 0x10000
FOR_THE_CHIP = (0x33, 3)  # protection and type of the pool's memory

# The targets, in pages of 64 KB, as the game's own functions for them say (the last number: all the small ones)
CHECKERBOARD = """644 516*10 322*3 258*17 254 161*2 138*4 130 129*14 127 119 87*3 86 69*10 65*12 44*2 37*4 35*2 33*7 23 22*7
    21 19*9 17*8 11*7 9*4 6*9 5*10 4*7 1*100"""
FULL = """1031*6 644*2 516*17 258*8 254 161*3 130 129*25 127 119 87*3 69 65*9 44*2 37*9 33*7 23 22*7 21 19*4 17*8 11*15
    10 9*4 7*3 6 5*9 4*5 1*98"""
# The same as a PS5 had them, with "quality" graphics in the story: what the game's own pool held, and the piece we lend.
# The largest is the block of all the short-lived targets, which the game makes last.
SHORT_LIVED = 10816
ON_PS5 = """768 324 255*2 172 135*2 128*4 117*2 100 80*2 69*2 64*8 58 49 43 40 36*2 32*10 30*2 29*2 28 22*2 21 20*3 18*4 16*15
    1*2017 1022 1020*3 648 576 510*3 342 255 135 128*3 86 74 64"""
SYSTEM = """sceKernelAllocateDirectMemory sceKernelMapDirectMemory sceKernelMapNamedDirectMemory sceKernelBatchMap
    sceKernelMtypeprotect sceKernelMapFlexibleMemory sceKernelMapNamedFlexibleMemory sceKernelGetDirectMemorySize
    sceKernelIsNeoMode scePthreadMutexLock scePthreadMutexUnlock scePthreadMutexInit scePthreadMutexattrInit
    scePthreadMutexattrSettype memset memcpy memmove __cxa_guard_acquire __cxa_guard_release __cxa_atexit""".split()
REG = {n: getattr(x86, "UC_X86_REG_" + n.upper())
       for n in "rax rbx rcx rdx rsi rdi rbp rsp r8 r9 r10 r11 r12 r13 r14 r15".split()}


class Stopped(Exception):
    """the game would have stopped here"""


class Game:
    def __init__(self, eboot, want=None, fake4k=0, full=1):
        """want: MB for the picture; None: the game as it is"""
        self.eboot = eboot
        self.disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.mapped, self.pages, self.locked, self.failed = {}, {}, set(), None
        self.direct, self.next_place, self.next_heap = 0, 0x2000000000, STAND_INS + 0x100000
        self.vectors = [bytes(32)] * 16
        self.uc = Uc(UC_ARCH_X86, UC_MODE_64)
        self.uc.ctl_set_cpu_model(x86.UC_CPU_X86_HASWELL)
        self.uc.mem_map(IMAGE_BASE, 0x9800000)
        for start, end, offset, _ in eboot.segments:
            self.uc.mem_write(start, eboot.data[offset:offset + end - start])
        for table in (POOL_TABLE, MAIN_TABLE):  # the console's loader adds where the game is
            entries = struct.unpack("<24Q", eboot.read(table, 192))
            self.uc.mem_write(table, struct.pack("<24Q", *(v + IMAGE_BASE for v in entries)))
        for at, size in ((STACK & ~0x3FFFFF, 0x400000), (0x30000000, 0x100000), (STAND_INS, 0x1000000)):
            self.uc.mem_map(at, size)
        self.reg("fs_base", 0x30080000)
        self.put64(0x30080000, 0x30080000)
        self.reg("cr4", self.reg("cr4") | 1 << 18 | 3 << 9)
        self.put64(0x7CA3E10, STAND_INS + 0x1000)
        names = {nid(n): n for n in SYSTEM}
        slots, self.stubs = eboot.imports(), {}
        for at in range(*STUBS, 16):
            jump = eboot.read(at, 6)
            if jump[:2] == b"\xff\x25":
                name = slots.get(at + 6 + struct.unpack("<i", jump[2:])[0])
                self.stubs[at] = names.get(name, name)
        self.uc.hook_add(UC_HOOK_INSN_INVALID, self.vector)
        self.uc.hook_add(UC_HOOK_INTR, lambda uc, no, _: self.stop(f"int {no:#x} at {self.reg('rip'):#x}"))
        self.uc.hook_add(UC_HOOK_CODE, self.system, None, *STUBS)
        self.uc.hook_add(UC_HOOK_MEM_UNMAPPED, lambda uc, _, at, *__: self.map_in(at))
        self.run(*MAIN_START, rbp=STACK + 0x20000, r12=STAND_INS + 0x1000)
        self.put64(0x7F57EC8, STAND_INS + 0x100), self.put64(STAND_INS + 0x120, STAND_INS + 0x800)
        self.put64(0x95ACA40, 0x7F57EC8)  # a heap for the pool's lists
        self.uc.mem_write(STAND_INS + 0x800, b"\xc3")
        self.uc.hook_add(UC_HOOK_CODE, self.heap, None, STAND_INS + 0x800, STAND_INS + 0x800)
        self.run(*POOL_START, rbp=STACK + 0x20000)
        if want is not None:  # what src/room.h does
            assert self.get(STATE, NUM["STATE_LEN"]) == bytes(NUM["STATE_LEN"])
            self.uc.mem_write(NUM["CAVE"] + IMAGE_BASE, CODE)
            self.uc.mem_write(STATE, struct.pack("<QII", want * MB, fake4k, full))
            for what, at in ENTRIES.items():
                self.put64(POOL_TABLE + at, OURS[what] + IMAGE_BASE)

    # the game's functions
    def pool(self, what, *args):
        return self.call(self.get64(self.get64(POOL) + ENTRIES[what]), POOL, *args)

    def take(self, size, align=PAGE):
        return self.pool("take", size, align, 0)

    def main(self, entry, *args):
        return self.call(self.get64(self.get64(MAIN) + entry), MAIN, *args)

    def main_left(self):
        return self.main(0x78)

    def picture(self, width, height, checkerboard, msaa):
        node = bytearray(0x200)
        struct.pack_into("<I20xII", node, 0x1A4, msaa, width, height)
        node[0xE9] = checkerboard
        self.uc.mem_write(SETTINGS, bytes(node))
        self.call(NUM["PICTURE"] + IMAGE_BASE, SETTINGS)
        now = bytearray(self.get(SETTINGS, 0x200))
        msaa, width, height = struct.unpack_from("<I20xII", now, 0x1A4)
        answer = width, height, now[0xE9], msaa
        struct.pack_into("<I20xII", now, 0x1A4, *struct.unpack_from("<I20xII", node, 0x1A4))
        now[0xE9] = checkerboard
        assert now == node, "it changed another setting"
        return answer

    def used(self):
        """bytes in the game's own pool, and in ours"""
        return self.get64(POOL + 0x40), self.get64(STATE + 0x70)

    # running it
    def run(self, start, until, **registers):
        self.failed = None
        self.reg("rsp", STACK + 0x10000)
        for name, value in registers.items():
            self.reg(name, value)
        try:
            self.uc.emu_start(start, until)
        except UcError as error:
            raise Stopped(self.failed or f"{error} at {self.reg('rip'):#x}") from None
        if self.failed:
            raise Stopped(self.failed)

    def call(self, function, *args):
        sp = STACK - 8
        keep = {n: 0x1111 * i for i, n in enumerate(("rbx", "rbp", "r12", "r13", "r14", "r15"), 1)}
        self.put64(sp, RETURN)
        self.failed = None
        for name, value in [*zip(("rdi", "rsi", "rdx", "rcx"), args), *keep.items(), ("rsp", sp)]:
            self.reg(name, value)
        try:
            self.uc.emu_start(function, RETURN)
        except UcError as error:
            raise Stopped(self.failed or f"{error} at {self.reg('rip'):#x}") from None
        if self.failed:
            raise Stopped(self.failed)
        assert self.reg("rsp") == sp + 8 and all(self.reg(n) == v for n, v in keep.items()), "registers not kept"
        assert not self.locked, "a lock was kept"
        return self.reg("rax")

    def reg(self, name, value=None):
        number = getattr(x86, "UC_X86_REG_" + name.upper())
        return self.uc.reg_read(number) if value is None else self.uc.reg_write(number, value)

    def get(self, at, size):
        return bytes(self.uc.mem_read(at, size))

    def get64(self, at):
        return struct.unpack("<Q", self.get(at, 8))[0]

    def put64(self, at, value):
        self.uc.mem_write(at, struct.pack("<Q", value))

    def put(self, at, data):
        """a write by the console's side, to memory that may not have been touched yet"""
        for page in range(at & -PAGE, at + len(data), PAGE):
            try:
                self.uc.mem_read(max(at, page), 1)
            except UcError:
                assert self.map_in(page), self.failed
        self.uc.mem_write(at, data)

    # the console's side
    def stop(self, why):
        self.failed = why
        self.uc.emu_stop()

    def map_in(self, at):
        if any(start <= at < start + size for start, size in self.mapped.items()):
            self.uc.mem_map(at & -PAGE, PAGE)
            return True
        self.failed = f"no memory at {at:#x}, from {self.reg('rip'):#x}"
        return False

    def heap(self, *_):
        self.reg("rax", self.next_heap)
        self.next_heap = (self.next_heap + self.reg("rsi") + PAGE - 1) & -PAGE

    def system(self, _uc, at, _size, _):
        name = self.stubs.get(at, hex(at))
        a = [self.reg(r) for r in ("rdi", "rsi", "rdx", "rcx", "r8", "r9")]
        answer = 0
        if name == "scePthreadMutexLock":
            assert a[0] not in self.locked, "locked twice"
            self.locked.add(a[0])
        elif name == "scePthreadMutexUnlock":
            self.locked.remove(a[0])
        elif name in ("sceKernelIsNeoMode", "__cxa_guard_acquire"):
            answer = 1
        elif name == "sceKernelGetDirectMemorySize":
            answer = 5376 * MB
        elif name == "sceKernelAllocateDirectMemory":
            place = (self.direct + a[3] - 1) & -a[3]
            self.direct = place + a[2]
            self.put64(a[5], place)
        elif name in ("sceKernelMapDirectMemory", "sceKernelMapNamedDirectMemory"):
            self.next_place = (self.next_place + a[5] - 1) & -a[5]
            self.mapped[self.next_place] = a[1]
            self.put64(a[0], self.next_place)
            self.next_place += a[1]
        elif name in ("sceKernelMapFlexibleMemory", "sceKernelMapNamedFlexibleMemory"):
            self.mapped[self.next_place] = a[1]
            self.put64(a[0], self.next_place)
            self.next_place = (self.next_place + a[1] + PAGE - 1) & -PAGE
        elif name == "sceKernelBatchMap":
            for i in range(a[1]):
                self.batch(*struct.unpack("<QQQBBHi", self.get(a[0] + 32 * i, 32)))
            if a[2]:
                self.uc.mem_write(a[2], struct.pack("<i", a[1]))
        elif name == "sceKernelMtypeprotect":
            for page in range(a[0], a[0] + a[1], PAGE):
                self.pages[page] = self.pages[page][0], a[3], a[2]
        elif name == "memset":
            answer = a[0]
            self.put(a[0], bytes([a[1] & 255]) * a[2])
        elif name in ("memcpy", "memmove"):
            answer = a[0]
            self.put(a[0], self.get(a[1], a[2]))
        elif name not in SYSTEM:
            return self.stop(f"a call of {name}")
        sp = self.reg("rsp")
        self.reg("rax", answer), self.reg("rsp", sp + 8), self.reg("rip", self.get64(sp))

    def batch(self, start, offset, size, protection, kind, _, operation):
        """pages: address -> (place in the console's memory, protection, type)"""
        assert not (start | offset | size) % PAGE
        for i in range(0, size, PAGE):
            if operation == 0:
                self.pages[start + i] = offset + i, protection, kind
            elif operation == 1:
                self.pages.pop(start + i, None)
            else:
                assert operation in (2, 4), operation
                place, _, old = self.pages[start + i]
                self.pages[start + i] = place, protection, kind if operation == 4 else old
        if operation == 0:
            self.mapped[start] = size
        elif operation == 1:
            self.mapped.pop(start, None)

    def vector(self, _uc, _):
        """the few AVX instructions in there, which the emulator doesn't know"""
        at = self.reg("rip")
        ins = next(self.disassembler.disasm(self.get(at, 15), at), None)
        if not ins:
            return False
        args = re.split(r", (?![^\[]*\])", ins.op_str)
        width = {"vmovss": 4, "vmovd": 4, "vpextrd": 4, "vmovsd": 8}.get(ins.mnemonic, 32 if "ymm" in args[-1] + args[0][:3] else 16)
        number = [int(m[1]) if (m := re.fullmatch(r"[xy]mm(\d+)", a)) else None for a in args]

        def place(text):
            total = 0
            for sign, term in re.findall(r"([+-]?) ?([\w*]+)", text[text.index("[") + 1:-1]):
                name, _, times = term.partition("*")
                value = self.reg(name) if name in REG else at + ins.size if name == "rip" else int(name, 0)
                total += (-1 if sign == "-" else 1) * value * int(times or 1)
            return total

        def keep(register, data):
            self.vectors[register] = data.ljust(32, b"\0")

        name = ins.mnemonic
        if name in ("vmovups", "vmovaps", "vmovdqu", "vmovss", "vmovsd", "vmovd"):
            if number[0] is None:
                self.put(place(args[0]), self.vectors[number[1]][:width])
            elif number[1] is None:
                keep(number[0], self.get(place(args[1]), width))
            else:
                keep(number[0], self.vectors[number[1]][:width])
        elif name in ("vxorps", "vpxor"):
            keep(number[0], bytes(p ^ q for p, q in zip(self.vectors[number[1]][:width], self.vectors[number[2]][:width])))
        elif name == "vcmptrueps":
            keep(number[0], b"\xff" * width)
        elif name == "vpextrd":
            i = 4 * int(args[2])
            self.put(place(args[0]), self.vectors[number[1]][i:i + 4])
        elif name in ("vcvtsd2ss", "vcvtss2sd"):
            source, to = ("<d", "<f") if name == "vcvtsd2ss" else ("<f", "<d")
            value = struct.unpack_from(source, self.vectors[number[2]])[0]
            data = struct.pack(to, value)
            keep(number[0], data + self.vectors[number[1]][len(data):16])
        elif name == "vzeroupper":
            self.vectors = [v[:16].ljust(32, b"\0") for v in self.vectors]
        else:
            self.failed = f"{at:#x}: {name} {ins.op_str}"
            return False
        self.reg("rip", at + ins.size)
        return True


results = []


def check(name, ok, detail=""):
    results.append(bool(ok))
    print(f"  {'PASS' if ok else 'FAIL'}  {name}" + (f"  -- {detail}" if detail != "" and not ok else ""))


def sizes(text):
    return [int(size) * PAGE for size, _, many in (t.partition("*") for t in text.split()) for _ in range(int(many or 1))]


def frame(text, rnd):
    """the targets, and everything else there is for the chip: together the pool is nearly full with checkerboard"""
    rest, room = [], 1291 * MB - sum(sizes(CHECKERBOARD)) - 24 * MB
    fixed = random.Random(5)
    while sum(rest) < room:
        rest.append(fixed.choice((0x100, 0x1000, 0x4000, PAGE, 0x40000, MB, 3 * MB, 8 * MB)))
    out = sizes(text) + rest
    rnd.shuffle(out)
    return out


def fill(game, wanted):
    return [(game.take(size, PAGE if size >= PAGE else 0x100), size) for size in wanted]


def apart(blocks):
    ordered = sorted((at, at + size) for at, size in blocks)
    return all(a[1] <= b[0] for a, b in zip(ordered, ordered[1:]))


def full_picture(eboot):
    rnd = random.Random(1)
    game = Game(eboot)
    for at, size in fill(game, frame(CHECKERBOARD, rnd)):
        pass
    stock = game.used()[0]
    try:
        fill(Game(eboot), frame(FULL, rnd))
        check("as it is, the game has no memory for the full picture", False)
    except Stopped as why:
        check("as it is, the game has no memory for the full picture", "int 0x41" in str(why), why)

    game = Game(eboot, 512)
    early = game.take(5 * MB)
    check("before the settings are used, the pool gets every request", game.used() == (5 * MB, 0), game.used())
    before = game.main_left()
    check("the full picture on a 4K TV", game.picture(3840, 2160, 1, 0) == (3840, 2160, 0, 0))
    check("taken from the main memory: 514 MB and a page", before - game.main_left() == 514 * MB + PAGE)
    start = game.get64(STATE + 0x38)
    ours = range(start, start + 512 * MB, PAGE)
    check("memory for the graphics chip, all of it", start % (2 * MB) == 0 and
          {game.pages[p][1:] for p in ours} == {FOR_THE_CHIP})
    places = [game.pages[p][0] for p in ours]
    check("in one piece", all(b - a == PAGE for a, b in zip(places, places[1:])))
    others = [game.main(0x20, size, PAGE) for size in (0x4000, 3 * PAGE, 40 * MB)]
    check("what the main memory gives out after it is the usual kind",
          all(game.pages[at & -PAGE][1:] != FOR_THE_CHIP for at in others))
    check("settings used again: nothing is taken twice", game.picture(3840, 2160, 1, 0) == (3840, 2160, 0, 0) and
          game.get64(STATE + 0x38) == start)

    blocks = fill(game, frame(FULL, rnd))
    own, second = game.used()
    print(f"        the pool: {own / MB:.0f} MB with the full picture, {stock / MB:.0f} with checkerboard; {second / MB:.0f} in ours")
    check("the pool is no fuller than with checkerboard", own <= stock + 5 * MB)
    check("no block lies on another", apart(blocks))
    pool = game.get64(POOL + 8)
    check("each is in one of the two", all(pool <= a and a + n <= pool + 1291 * MB or start <= a and a + n <= start + 512 * MB
                                          for a, n in blocks))
    check("their sizes are known", all(n <= game.pool("size", a) < n + PAGE for a, n in blocks[::5]))
    large, small = [b for b in blocks if b[1] >= MB], [b for b in blocks if b[1] < MB]
    for _ in range(3):  # as after a change in the game's display settings
        rnd.shuffle(large)
        for at, _ in large:
            game.pool("give", at)
        large = [(game.take(size), size) for _, size in large]
    check("the large ones made again three times", apart(large + small))
    for at, _ in large + small + [(early, 0)]:
        game.pool("give", at)
    check("everything given back", game.used() == (0, 0), game.used())
    a, b = game.take(512 * MB), game.take(1291 * MB)
    check("and in one piece again", (a, b) == (start, pool))


def as_on_the_console(eboot):
    rnd = random.Random(3)
    lent = sum(sizes(ON_PS5)) + SHORT_LIVED * PAGE - 1291 * MB
    check("a PS5 needs more than the game's own pool", 300 * MB < lent < 512 * MB, lent / MB)
    for title, more, pieces in (("quality", 0, 0), ("ultra, 250 MB more", 250, 1)):
        for ways_out in (1, 0) if pieces else (1,):
            game = Game(eboot, 512)
            game.picture(3840, 2160, 1, 0)
            if not ways_out:  # every piece in use: as if there were none
                for i in range(8):
                    game.uc.mem_write(STATE + NUM["PIECES"] + 16 * i + 12, b"\1")
            wanted = sizes(ON_PS5) + [10 * MB] * (more // 10)
            large = [size for size in wanted if size >= 4 * MB]
            rnd.shuffle(large)
            blocks = fill(game, large + [size for size in wanted if size < 4 * MB])
            left = game.main_left()
            if not ways_out:
                try:
                    game.take(SHORT_LIVED * PAGE, 0x20000)
                    check(f"{title}: without its own piece the game stops, as it did", False)
                except Stopped as why:
                    check(f"{title}: without its own piece the game stops, as it did", "0x577b94" in str(why), why)
                continue
            at = game.take(SHORT_LIVED * PAGE, 0x20000)
            blocks.append((at, SHORT_LIVED * PAGE))
            taken = left - game.main_left()
            print(f"        {title}: {game.used()[0] / MB:.0f} and {game.used()[1] / MB:.0f} MB, {taken / MB:.0f} more from the main memory")
            check(f"{title}: everything has its place", apart(blocks) and at % 0x20000 == 0)
            check(f"{title}: {pieces} piece of its own", taken == pieces * (SHORT_LIVED * PAGE + PAGE), taken / MB)
            if pieces:
                check("it's memory for the graphics chip", {game.pages[p][1:] for p in range(at, at + SHORT_LIVED * PAGE, PAGE)}
                      == {FOR_THE_CHIP})
                check("its size is known", game.pool("size", at) == SHORT_LIVED * PAGE)
                used = game.used()
                game.pool("give", at)
                check("given back, it waits", game.main_left() == left - taken and game.used() == used)
                check("and is used again", game.take((SHORT_LIVED - 500) * PAGE, 0x20000) == at and
                      game.main_left() == left - taken)
            for at, _ in blocks:
                game.pool("give", at)
            check(f"{title}: everything given back", game.used() == (0, 0), game.used())


def the_rest(eboot):
    rnd = random.Random(2)
    game = Game(eboot, 512)
    game.picture(3840, 2160, 1, 0)
    live = []
    for _ in range(5000):
        if live and (rnd.random() < 0.45 or len(live) > 400):
            game.pool("give", live.pop(rnd.randrange(len(live)))[0])
            continue
        size, align = int(2 ** rnd.uniform(4, 25.2)), rnd.choice((0, 16, 256, 0x1000, PAGE, 0x40000))
        if sum(game.used()) + size < 0.8 * (512 + 1291) * MB:
            at = game.take(size, align)
            assert not align or at % align == 0, (hex(at), align)
            live.append((at, size))
    check("5000 times take or give back at random", apart(live))
    for at, _ in live:
        game.pool("give", at)
    check("everything given back", game.used() == (0, 0), game.used())
    count = 0
    try:
        while count < 100:
            game.take(32 * MB)
            count += 1
    except Stopped as why:
        check("both full: 8 more pieces, then the game stops where it always did", "0x577b94" in str(why) and count == 64, f"{why}, after {count}")

    for title, want, eaten in (("nothing asked for", 0, 0), ("the main memory is in use", 512, 2698)):
        game = Game(eboot, want)
        if eaten:
            game.main(0x20, eaten * MB, PAGE)
        left = game.main_left()
        check(f"{title}: checkerboard, nothing taken", game.picture(3840, 2160, 1, 0) == (3840, 2160, 1, 0) and
              game.main_left() == left)
        blocks = fill(game, frame(CHECKERBOARD, rnd))
        check(f"{title}: the pool as ever", apart(blocks) and game.used()[1] == 0)
        for at, _ in blocks:
            game.pool("give", at)
        check(f"{title}: and empty again", game.used() == (0, 0))
    game = Game(eboot, 576, fake4k=1)
    check("a 1080p TV", game.picture(1920, 1080, 0, 2) == (3840, 2160, 0, 0))
    game = Game(eboot, 64, fake4k=1, full=0)
    check("ultra with checkerboard", game.picture(1920, 1080, 0, 2) == (3840, 2160, 1, 0) and
          game.main_left() == 3210 * MB - 66 * MB - PAGE)


if __name__ == "__main__":
    file = Eboot(Path(sys.argv[1]))
    for part in ([full_picture, the_rest, as_on_the_console][int(k)] for k in (sys.argv[2:] or "012")):
        part(file)
    print(f"{sum(results)}/{len(results)} checks passed")
    sys.exit(not all(results))
