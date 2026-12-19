import sys, subprocess, random
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pio_model import load_program, run
prog = load_program()
print("program words:", [hex(w) for w in prog])

# decode like gamepad_decode.c
def decode(w):
    n = 31 - (w & 31); bits = w >> 5
    if n == 12: g = [bits & 0xFFF]
    elif n == 24: g = [(bits >> 12) & 0xFFF, bits & 0xFFF]
    else: return None
    b = 0; p = False
    for x in g:
        if x != 0xFFF: b |= x; p = True
    return b, p

NAMES = ['B','Y','SELECT','START','UP','DOWN','LEFT','RIGHT','A','X','L','R']
def ctrl(*pressed):                      # 12 bits in sending order, 1 = pressed
    return [1 if n in pressed else 0 for n in NAMES]
def mask(*pressed):
    m = 0
    for n in pressed: m |= 1 << (11 - NAMES.index(n))
    return m
OFF = [1]*12                             # disconnected controller reports all ones

fails = 0
def check(name, reports, expect, **kw):
    global fails
    out = run(prog, reports, **kw)
    got = [decode(w) for w in out]
    ok = got == expect
    fails += (not ok)
    print(("PASS " if ok else "FAIL ") + name, "" if ok else f"\n   got {got}\n   exp {expect}")

check("2 controllers, Start+A on #1, #2 unplugged", [ctrl('START','A') + OFF], [(mask('START','A'), True)])
check("2 controllers, nothing plugged in",           [OFF + OFF],               [(0, False)])
check("2 controllers, Up+L on port 2",               [OFF + ctrl('UP','L')],    [(mask('UP','L'), True)])
check("1 controller (12 bits), B+R",                  [ctrl('B','R')],           [(mask('B','R'), True)])
check("1 controller, no buttons pressed",             [ctrl()],                  [(0, True)])
check("three reports in a row",
      [ctrl('A') + OFF, ctrl('A','START') + OFF, ctrl() + OFF],
      [(mask('A'),True),(mask('A','START'),True),(0,True)])
check("partial burst (9 clocks) is rejected",         [ctrl('A')[:9]],           [None])
check("partial burst then good report",               [ctrl('A')[:9], ctrl('X')+OFF], [None, (mask('X'),True)])
check("minimum report spacing (1.7 ms) back-to-back", [ctrl('L')+OFF]*5,         [(mask('L'),True)]*5, gap_us=1650)
for period in (6.0, 8.0, 10.0, 12.0):
    for duty in (0.4, 0.5, 0.6):
        check(f"clock period {period} us duty {duty}", [ctrl('SELECT','DOWN') + OFF], [(mask('SELECT','DOWN'), True)], period_us=period, duty=duty)
random.seed(7)
for k in range(20):
    rep = [[random.randint(0,1) for _ in range(24)] for _ in range(3)]
    exp = [decode(((int(''.join(map(str,r)),2)) << 5) | (31-24)) for r in rep]
    check(f"random 24-bit reports #{k}", rep, exp)
print("\nFAILED:", fails)
sys.exit(1 if fails else 0)
