"""Tiny PIO emulator that runs the *assembled* machine code of gamepad.pio against a
simulated Gamepad Pmod waveform, to check the receiver logic without hardware.
Supports only the instructions the program uses (JMP, WAIT, IN, PUSH, SET)."""
import re, sys, random

# Machine code that pioasm produces from firmware/gamepad.pio (copied from the generated gamepad.pio.h)
EMBEDDED = [0xe05f, 0x20a1, 0x4001, 0x0084, 0x2021, 0xe03f, 0x00c2, 0x0046, 0x4045, 0x8000]

def load_program(header=None):
    """Returns the PIO program. If a build has produced gamepad.pio.h, it is read from there and
    must equal the embedded copy (so the test follows the real assembler output)."""
    import os, glob
    hdrs = [header] if header else glob.glob(os.path.join(os.path.dirname(__file__), '..', '..', 'firmware', 'build*', 'gamepad.pio.h'))
    for h in hdrs:
        if h and os.path.exists(h):
            txt = open(h).read()
            block = txt[txt.index('gamepad_rx_program_instructions'):]
            words = [int(m, 16) for m in re.findall(r'0x([0-9a-f]{4}),', block.split('};')[0])]
            assert words == EMBEDDED, "gamepad.pio changed: update EMBEDDED in pio_model.py"
            print("(checked against", os.path.basename(os.path.dirname(h)) + "/gamepad.pio.h)")
            break
    return list(EMBEDDED)

CYCLE_US = 100 / 252.0          # clkdiv 100 at 252 MHz  -> 0.397 us per PIO cycle

class SM:
    def __init__(self, prog):
        self.prog, self.pc, self.x, self.y = prog, 0, 0, 0
        self.isr, self.isr_cnt, self.fifo = 0, 0, []
        self.wrap_top, self.wrap_bottom = len(prog) - 1, 0
    def step(self, data, clk):                 # pins at this cycle: IN base = data (bit0), clock (bit1)
        op = self.prog[self.pc]; t = op >> 13
        nxt = self.pc + 1; stall = False
        if t == 0b000:                         # JMP
            cond = (op >> 5) & 7; addr = op & 31; take = False
            if cond == 0: take = True
            elif cond == 1: take = (self.x == 0)
            elif cond == 2: take = (self.x != 0); self.x = (self.x - 1) & 0xFFFFFFFF
            elif cond == 3: take = (self.y == 0)
            elif cond == 4: take = (self.y != 0); self.y = (self.y - 1) & 0xFFFFFFFF
            elif cond == 6: take = bool(clk)   # JMP pin = clock
            else: raise NotImplementedError(cond)
            if take: nxt = addr
        elif t == 0b001:                       # WAIT
            pol = (op >> 7) & 1; src = (op >> 5) & 3; idx = op & 31
            assert src == 1, "only WAIT pin used"
            pin = (data, clk)[idx]
            if pin != pol: stall = True
        elif t == 0b010:                       # IN
            src = (op >> 5) & 7; cnt = ((op & 31) or 32)
            val = {0: data, 1: self.x, 2: self.y, 3: 0}[src]          # PINS, X, Y, NULL
            mask = (1 << cnt) - 1
            self.isr = ((self.isr << cnt) | (val & mask)) & 0xFFFFFFFF      # shift left, no autopush
            self.isr_cnt += cnt
        elif t == 0b100:                       # PUSH noblock
            assert (op & 0x80) == 0 and (op & 0x20) == 0
            if len(self.fifo) < 8: self.fifo.append(self.isr)
            self.isr = 0; self.isr_cnt = 0
        elif t == 0b111:                       # SET
            dest = (op >> 5) & 7; val = op & 31
            if dest == 1: self.x = val                 # SET X
            elif dest == 2: self.y = val               # SET Y
            else: raise NotImplementedError(dest)
        else:
            raise NotImplementedError(bin(t))
        if not stall:
            self.pc = nxt if nxt <= self.wrap_top else 0
            if nxt > self.wrap_top: self.pc = self.wrap_bottom

def waveform(reports, period_us=8.0, duty=0.5, gap_us=1700.0, lead_us=500.0):
    """reports: list of bit-lists. Returns events as sorted (time, data, clk) steps."""
    t = lead_us; ev = [(0, 0, 0)]
    for bits in reports:
        for b in bits:
            ev.append((t - 2.0, b, 0))                 # data valid before the rising edge
            ev.append((t, b, 1))
            ev.append((t + period_us * duty, b, 0))    # clock falls; data stays valid
            t += period_us
        t += 10                                         # (latch pulse - not used by the receiver)
        t += gap_us
    ev.append((t, 0, 0))
    ev.sort(key=lambda e: e[0])
    return ev, t

def run(prog, reports, **kw):
    ev, end = waveform(reports, **kw)
    sm = SM(prog); i = 0; data = clk = 0
    tcyc = 0.0
    sync = [(0, 0)] * 2                                 # 2-cycle input synchroniser
    while tcyc < end:
        while i < len(ev) and ev[i][0] <= tcyc: _, data, clk = ev[i]; i += 1
        sync.append((data, clk)); d, c = sync.pop(0)
        sm.step(d, c); tcyc += CYCLE_US
    return sm.fifo
