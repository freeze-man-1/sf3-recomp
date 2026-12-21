#!/usr/bin/env python3
"""Plays a battle by reading the game's command wheel, for testing (Linux, X11).

The game must run with SF3_STATE_DIR=<dir> (src/hooks/sf3_teststate.cpp), which lets this read
guest memory. The command wheel is at [[825E1FC4]+84]+1A74; its six button slots (A, B, Y, X, LB,
RB) start at +0x28, 0x1C bytes each: +0 type (0 = empty), +4 enabled, +8 the label (UTF-16 text).

Each loop it reads the wheel and:
  - move wheel (A = Confirm): moves the cursor a step or two at random, then Confirm (a step only,
    while Confirm is greyed on an ally's tile);
  - action wheel: one of the attacks offered at random (A = Light, X = Med, Y = Hard), else End (A);
  - a menu with nothing to do (only Back enabled): Back;
  - anything unchanged for 6 seconds (messages, other screens): A, then B.
It never presses Start: in a battle Start opens the pause menu, and A there can quit to the title. The
level-up points screen at the end of a battle closes only with Start: press it by hand.
After each key it waits for the wheel to change, up to 4 seconds. It stops at the victory music
(4001600 in the game's log), a crash report, the game's exit, or the time limit.

Usage: battle_driver.py --state-dir DIR [--seconds N] [--window HEXID] [--log FILE] [--pid PID]
                        [--stop-at-attack]
"""

import argparse
import ctypes
import glob
import os
import random
import subprocess
import sys
import time

WHEEL = '[[825E1FC4]+84]+1A74'
BUTTONS = ['A', 'B', 'Y', 'X', 'LB', 'RB']
KEYS = {'A': 'space', 'B': 'BackSpace', 'X': 'l', 'Y': 'p', 'LB': '1', 'RB': '3'}
ATTACKS = ('Light', 'Med', 'Hard')


class Keyboard:
    """Sends key presses to one X window only (the game reads them as pad buttons)."""

    class KeyEvent(ctypes.Structure):
        _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                    ('display', ctypes.c_void_p), ('window', ctypes.c_ulong), ('root', ctypes.c_ulong),
                    ('subwindow', ctypes.c_ulong), ('time', ctypes.c_ulong), ('x', ctypes.c_int),
                    ('y', ctypes.c_int), ('x_root', ctypes.c_int), ('y_root', ctypes.c_int),
                    ('state', ctypes.c_uint), ('keycode', ctypes.c_uint), ('same_screen', ctypes.c_int),
                    ('pad', ctypes.c_char * 96)]

    class FocusEvent(ctypes.Structure):
        _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                    ('display', ctypes.c_void_p), ('window', ctypes.c_ulong), ('mode', ctypes.c_int),
                    ('detail', ctypes.c_int), ('pad', ctypes.c_char * 160)]

    def __init__(self, window):
        self.x = ctypes.cdll.LoadLibrary('libX11.so.6')
        self.x.XOpenDisplay.restype = ctypes.c_void_p
        self.x.XStringToKeysym.restype = ctypes.c_ulong
        self.x.XDefaultRootWindow.restype = ctypes.c_ulong
        self.d = ctypes.c_void_p(self.x.XOpenDisplay(None))
        self.w = window

    def press(self, name):
        x, d, w = self.x, self.d, self.w
        code = x.XKeysymToKeycode(d, ctypes.c_ulong(x.XStringToKeysym(name.encode())))
        focus = self.FocusEvent(type=9, display=d, window=w, mode=0, detail=3)  # FocusIn
        x.XSendEvent(d, ctypes.c_ulong(w), 1, ctypes.c_long(1 << 21), ctypes.byref(focus))
        x.XFlush(d)
        time.sleep(0.4)
        for kind, mask in ((2, 1), (3, 2)):  # KeyPress, KeyRelease
            e = self.KeyEvent(type=kind, display=d, window=w, root=x.XDefaultRootWindow(d), keycode=code,
                              same_screen=1, time=0)
            x.XSendEvent(d, ctypes.c_ulong(w), 1, ctypes.c_long(mask), ctypes.byref(e))
            x.XFlush(d)
            time.sleep(0.15)


class Game:
    def __init__(self, state_dir):
        self.dir = state_dir
        self.n = 0

    def peek(self, *pairs):
        """One line of hex per (expression, size), or None if the game did not answer."""
        self.n += 1
        label = f'drv{os.getpid()}_{self.n}'
        out = os.path.join(self.dir, label + '.txt')
        tmp = os.path.join(self.dir, 'req.tmp')
        with open(tmp, 'w') as f:
            f.write(' '.join(['peek', label] + [f'{e} {s:X}' for e, s in pairs]) + '\n')
        os.replace(tmp, os.path.join(self.dir, 'req'))
        for _ in range(100):
            if os.path.exists(out):
                lines = open(out).read().split('\n')
                os.remove(out)
                return lines
            time.sleep(0.02)
        return None

    def wheel(self):
        pairs = [(f'{WHEEL}+28', 0xA8)] + [(f'[{WHEEL}+{0x30 + i * 0x1C:X}]', 0x20) for i in range(6)]
        out = self.peek(*pairs)
        if not out or len(out) < 7 or len(out[0]) < 0x150:
            return None
        wheel = {}
        for i, button in enumerate(BUTTONS):
            slot = out[0][i * 56:(i + 1) * 56]
            kind, enabled = int(slot[0:8], 16), int(slot[8:16], 16)
            raw = bytes.fromhex(out[1 + i]) if out[1 + i] not in ('', 'unreadable') else b''
            text = ''.join(chr(int.from_bytes(raw[k:k + 2], 'big')) for k in range(0, len(raw), 2)).split('\0')[0]
            wheel[button] = (text if kind else '', bool(enabled and kind))
        return wheel


def summary(wheel):
    return ' '.join(f"{b}={t}{'*' if e else ''}" for b, (t, e) in wheel.items() if t)


def find_window():
    tree = subprocess.run(['xwininfo', '-root', '-tree'], capture_output=True, text=True).stdout
    for line in tree.splitlines():
        if '"sf3_retail" "sf3_retail"' in line:
            return int(line.split()[0], 16)
    sys.exit('no sf3_retail window')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--state-dir', required=True)
    p.add_argument('--seconds', type=float, default=600)
    p.add_argument('--window', help='X window id (hex); default: the sf3_retail window')
    p.add_argument('--log', help="the game's log; default: the newest in out/build/linux-amd64/Debug/logs")
    p.add_argument('--pid', type=int, help='stop when this process exits')
    p.add_argument('--stop-at-attack', action='store_true', help='stop when the attack wheel (Light, Med, Hard) is up')
    a = p.parse_args()
    window = int(a.window, 16) if a.window else find_window()
    log = a.log or max(glob.glob(os.path.join(os.path.dirname(__file__), '..', 'out', 'build', 'linux-amd64',
                                              'Debug', 'logs', '*.log')), key=os.path.getmtime)
    game, keys = Game(a.state_dir), Keyboard(window)

    def press(button, before):
        keys.press(KEYS[button])
        end = time.time() + 4
        while time.time() < end and game.wheel() == before:
            time.sleep(0.15)

    end = time.time() + a.seconds
    last, same_since, actions, printed = None, time.time(), 0, 0
    start = len(open(log, errors='ignore').read())  # only what this battle logs
    while time.time() < end:
        if a.pid and not os.path.exists(f'/proc/{a.pid}'):
            print('game exited')
            return 1
        text = open(log, errors='ignore').read()[start:]
        if 'crash report' in text:
            print('crash')
            return 1
        if '4001600' in text:
            print(f'victory after {actions} actions')
            return 0
        w = game.wheel()
        if w is None:
            time.sleep(0.3)
            continue
        if w != last:
            last, same_since = w, time.time()
        a_label, a_on = w['A']
        if a.stop_at_attack and any(w[b][0] in ATTACKS for b in ('A', 'X', 'Y')):
            print(f'attack wheel: {summary(w)}')
            return 0
        if a_label == 'Confirm' and a_on:
            for _ in range(random.randint(0, 2)):
                keys.press(random.choice('wasd'))
            press('A', w)
            actions += 1
        elif a_label == 'Confirm':  # greyed: standing on an ally's tile (walk through allies); step on
            keys.press(random.choice('wasd'))
            time.sleep(0.5)
        elif any(w[b][1] and w[b][0] in ATTACKS for b in ('A', 'X', 'Y')):
            press(random.choice([b for b in ('A', 'X', 'Y') if w[b][1] and w[b][0] in ATTACKS]), w)
            actions += 1
        elif a_label == 'End' and a_on:
            press('A', w)
            actions += 1
        elif w['B'] == ('Back', True) and time.time() - same_since > 0.8:
            press('B', w)
        else:
            time.sleep(0.3)
        if time.time() - same_since > 6:
            keys.press('space')
            time.sleep(1.5)
            if game.wheel() == last:
                keys.press('BackSpace')
                time.sleep(1.5)
            same_since = time.time()
        if actions and actions % 10 == 0 and actions != printed:
            printed = actions
            print(f'{time.strftime("%H:%M:%S")} {actions} actions, wheel {summary(w)}', flush=True)
    print('time up')
    return 2


if __name__ == '__main__':
    sys.exit(main())
