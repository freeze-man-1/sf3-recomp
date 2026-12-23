#!/usr/bin/env python3
"""Plays a battle by reading the game's command wheel, for testing (Linux, X11).

The game must run with SF3_STATE_DIR=<dir> (src/hooks/sf3_teststate.cpp), which lets this read
guest memory. The command wheel is at [[825E1FC4]+84]+1A74; its six button slots (A, B, Y, X, LB,
RB) start at +0x28, 0x1C bytes each: +0 type (0 = empty), +4 enabled, +8 the label (UTF-16 text).

Each loop it reads the wheel and:
  - move wheel (A = Confirm): walks the unit to the tile in reach that is nearest to an enemy (Mover,
    from the game's own move grid), then Confirm (a random step, while Confirm is greyed on an ally's
    tile);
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
import collections
import ctypes
import glob
import os
import random
import struct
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

    def press(self, name, settle=0.4, hold=0.15):
        x, d, w = self.x, self.d, self.w
        code = x.XKeysymToKeycode(d, ctypes.c_ulong(x.XStringToKeysym(name.encode())))
        focus = self.FocusEvent(type=9, display=d, window=w, mode=0, detail=3)  # FocusIn
        x.XSendEvent(d, ctypes.c_ulong(w), 1, ctypes.c_long(1 << 21), ctypes.byref(focus))
        x.XFlush(d)
        time.sleep(settle)
        for kind, mask in ((2, 1), (3, 2)):  # KeyPress, KeyRelease
            e = self.KeyEvent(type=kind, display=d, window=w, root=x.XDefaultRootWindow(d), keycode=code,
                              same_screen=1, time=0)
            x.XSendEvent(d, ctypes.c_ulong(w), 1, ctypes.c_long(mask), ctypes.byref(e))
            x.XFlush(d)
            time.sleep(hold)


class Game:
    def __init__(self, state_dir):
        self.dir = state_dir
        self.n = 0

    def peek(self, *pairs):
        """One line of hex per (expression, size), or None if the game did not answer.

        The game serves one request file at a time, so this waits for an earlier request (of
        another script on the same state folder) to be taken first, and asks twice."""
        req = os.path.join(self.dir, 'req')
        for _ in range(2):
            self.n += 1
            label = f'drv{os.getpid()}_{self.n}'
            out = os.path.join(self.dir, label + '.txt')
            tmp = os.path.join(self.dir, f'req{os.getpid()}.tmp')
            for _ in range(50):
                if not os.path.exists(req):
                    break
                time.sleep(0.02)
            with open(tmp, 'w') as f:
                f.write(' '.join(['peek', label] + [f'{e} {s:X}' for e, s in pairs]) + '\n')
            os.replace(tmp, req)
            for _ in range(100):
                if os.path.exists(out):
                    lines = open(out).read().split('\n')
                    os.remove(out)
                    if len(lines) > len(pairs) and not lines[0].startswith('error'):
                        return lines
                    break
                time.sleep(0.02)
        return None

    def words(self, expr, size):
        """The big-endian words at expr, or None."""
        out = self.peek((expr, size))
        if not out or out[0] in ('', 'unreadable'):
            return None
        raw = bytes.fromhex(out[0])
        return [int.from_bytes(raw[i:i + 4], 'big') for i in range(0, len(raw) - 3, 4)]

    def scene(self):
        """Where the game is, from memory (see Scene below); None if the game did not answer."""
        return Scene.read(self)

    def wait_for(self, want, timeout=60, poll=0.25):
        """Waits until scene() matches want and returns that scene; None on timeout.

        want: a scene name ('hq'), a set or tuple of names, or a function of a Scene. A name also
        matches the battle state ('move_wheel') and the popup ('popup')."""
        if isinstance(want, str):
            want = (want,)
        if not callable(want):
            names = set(want)
            want = lambda sc: bool(names & {sc.name, sc.battle, sc.stage})  # noqa: E731
        end = time.time() + timeout
        while True:
            sc = self.scene()
            if sc is not None and want(sc):
                return sc
            if time.time() >= end:
                return None
            time.sleep(poll)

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


# The game's scenes, from memory (retail build). The game is a tree of state nodes (821752D0
# StateNode_Update): a node's current child is at +0x10, its pending one at +0x14. Each node class
# has one instance, whose address is kept in a global (a "slot" below), so a slot names a class.
# The app's main flow [825E2340] holds the running stage at +4 and its number at +0x10.
APP = 0x825E2340
SLOTS_FROM, SLOTS_TO = 0x825E1FC0, 0x825E2350        # the globals that hold the node instances
INPUT = 0x825E16E0                                    # [INPUT]+0x120: what has the input focus
STAGES = {0x82005974: 'logo', 0x82005A58: 'title', 0x82004E78: 'world_map', 0x82005B60: 'marshaling',
          0x82002044: 'battle', 0x820065B8: 'game_clear'}
STAGE_IDS = {1: 'battle', 2: 'world_map', 3: 'logo', 4: 'title', 5: 'marshaling'}
VT_DIALOGUE, VT_MSGBOX = 0x82001844, 0x82001A08       # focus owners: the dialogue manager, a message box
ROOTS = {'title': 0x825E21A4, 'world_map': 0x825E2194, 'marshaling': 0x825E21B8, 'battle': 0x825E2074}
NODES = {
    # title
    0x825E21A4: 'title', 0x825E21A0: 'title_menu', 0x825E2210: 'load_device', 0x825E2200: 'load_menu',
    0x825E2208: 'option', 0x825E220C: 'save_menu',
    # world map (WSWorldMapFlow's children)
    0x825E2194: 'world_map', 0x825E2164: 'world_map', 0x825E2168: 'hq', 0x825E216C: 'mission_list',
    0x825E2204: 'mission_detail', 0x825E2174: 'event', 0x825E2178: 'event', 0x825E217C: 'event',
    0x825E2180: 'event', 0x825E2184: 'event', 0x825E2188: 'event', 0x825E218C: 'round_open',
    0x825E2130: 'map_2d', 0x825E2138: 'arrange', 0x825E2144: 'change_equip', 0x825E2148: 'char_list',
    0x825E214C: 'converse', 0x825E2150: 'country_status', 0x825E2158: 'equip_customize',
    0x825E215C: 'equip_list', 0x825E2160: 'smithy', 0x825E2214: 'char_detail',
    # party select before a battle (Marshaling)
    0x825E21B8: 'party_select', 0x825E21B0: 'party_list',
    # battle (BSBattleFlow [825E2074] and its children)
    0x825E2074: 'battle', 0x825E208C: 'pre_battle', 0x825E20BC: 'conditions', 0x825E20C4: 'overview',
    0x825E20C0: 'battle_start', 0x825E20B0: 'player_turn', 0x825E201C: 'move_wheel', 0x825E20C8: 'free_cursor',
    0x825E20B4: 'action_wheel', 0x825E20B8: 'target_picker', 0x825E1FD0: 'special',
    0x825E2020: 'move_grid', 0x825E2054: 'ai_turn', 0x825E2058: 'ai_act', 0x825E2060: 'ai_move',
    0x825E206C: 'ai_target', 0x825E2070: 'ai_wait', 0x825E2094: 'next_unit', 0x825E20A8: 'level_up', 0x825E20AC: 'pause',
    0x825E2090: 'victory', 0x825E1FD4: 'defeat',  # set by the battle's event script (8212B208)
}
# Nodes whose +0x10 keeps naming the child they last ran after they are back on their own screen:
# (phase offset, its value while the node's own screen is up).
OWN_SCREEN = {0x825E21A4: (0x48, 1), 0x825E21A0: (0x5C, 1), 0x825E2168: (0x3C, 1), 0x825E21B8: (0x3C, 1)}
# Menus with a list cursor: (cursor offset, count offset or None, item names or None)
MENUS = {
    0x825E21A0: (0x40, None, ('New Game', 'Continue', 'Option')),
    0x825E2168: (0x30, 0x34, ('Find Work', 'Mission', 'Eq. Room', 'Smithy', 'Converse', 'Data')),
    0x825E216C: (0x30, 0x34, None),
    0x825E21B8: (0x30, 0x34, ('Party Select', 'Mission Info', 'Equip', 'Data', 'Back Out', 'Sortie')),
}

class Scene:
    """name: logo, title, title_menu, load_device, load_menu, world_map, hq, mission_list,
    mission_detail, event, party_select, party_list, battle, dialogue, popup, ... ('unknown' if
    the node is not mapped; path then shows its slot).
    stage: the running stage (logo, title, world_map, marshaling, battle, game_clear).
    item / items: the highlighted item of a menu (index, and names where known; for a popup its
    choices).
    battle: in a battle, move_wheel, free_cursor, action_wheel, attack_wheel (the action wheel
    offers an attack), target_picker, special, ai_turn, pre_battle, conditions, overview,
    next_unit, level_up, victory or defeat (the result), or a node name or slot.
    path: the node names from the stage's root to the running one."""

    def __init__(self):
        self.name, self.stage, self.item, self.items, self.battle, self.path = 'unknown', None, None, None, None, []
        self.stage_id = None
        self.popup = None

    def __repr__(self):
        out = [self.name]
        if self.stage and self.stage != self.name:
            out.append(f'stage={self.stage}')
        if self.battle:
            out.append(f'battle={self.battle}')
        if self.item is not None:
            name = self.items[self.item] if self.items and 0 <= self.item < len(self.items) else ''
            out.append(f'item={self.item}' + (f' ({name})' if name else ''))
        return ' '.join(out)

    @staticmethod
    def read(game):
        n = (SLOTS_TO - SLOTS_FROM)
        first = game.peek((f'{SLOTS_FROM:X}', n), (f'[{APP:X}]', 0x14), (f'[{INPUT:X}]+120', 4))
        if not first or 'unreadable' in first[:3]:
            return None
        glob = bytes.fromhex(first[0])
        slot_of = {}
        for i in range(0, n, 4):
            p = int.from_bytes(glob[i:i + 4], 'big')
            if 0x40000000 <= p < 0x60000000:
                slot_of.setdefault(p, SLOTS_FROM + i)
        app = bytes.fromhex(first[1])
        stage_obj, stage_id = int.from_bytes(app[4:8], 'big'), int.from_bytes(app[16:20], 'big')
        focus = int.from_bytes(bytes.fromhex(first[2]), 'big')
        ptrs = list(slot_of)
        pairs = [(f'{p:X}', 0x80) for p in ptrs] + [(f'{stage_obj:X}', 4)]
        if focus:
            pairs += [(f'{focus:X}', 4), (f'{focus:X}+440', 0x30)]
        second = game.peek(*pairs)
        if not second:
            return None
        node = {}  # slot -> the instance's first 0x80 bytes as words
        for p, h in zip(ptrs, second):
            if h and h != 'unreadable':
                raw = bytes.fromhex(h)
                node[slot_of[p]] = [int.from_bytes(raw[i:i + 4], 'big') for i in range(0, len(raw), 4)]
        sc = Scene()
        sc.stage_id = stage_id
        h = second[len(ptrs)]
        vt = int(h, 16) if h and h != 'unreadable' else 0
        sc.stage = STAGES.get(vt) or STAGE_IDS.get(stage_id, f'stage{stage_id}')
        sc.name = sc.stage if vt in STAGES else 'loading'  # the stage's object is not made yet
        # the running path, from the stage's root through each node's current child (+0x10)
        slot = ROOTS.get(sc.stage) if vt in STAGES else None
        while slot in node and len(sc.path) < 8:
            sc.path.append(NODES.get(slot, f'{slot:X}'))
            own = OWN_SCREEN.get(slot)
            if own and node[slot][own[0] // 4] == own[1]:
                break  # its own screen is up; its +0x10 still names the child it last ran
            child = slot_of.get(node[slot][4])
            if child is None or child == slot or NODES.get(child) == 'battle':
                break
            slot = child
        if sc.path:
            sc.name = sc.path[-1] if not sc.path[-1][0].isdigit() else 'unknown'
            menu = MENUS.get(slot)
            if menu:
                sc.item = node[slot][menu[0] // 4]
                count = node[slot][menu[1] // 4] if menu[1] is not None else None
                sc.items = list(menu[2]) if menu[2] and count in (None, len(menu[2])) else (
                    [None] * count if count is not None and count < 64 else None)
        if sc.stage == 'battle':
            sc.name = 'battle'
            sc.battle = Scene._battle_state(game, sc.path)
            if sc.battle in ('action_wheel', 'attack_wheel') and node.get(0x825E20B4, [0] * 5)[4] == 0xA:
                sc.battle = 'level_up'  # the action wheel's phase while a unit's level-up screen is up
        if focus:
            fvt = int(second[len(ptrs) + 1] or '0', 16) if second[len(ptrs) + 1] != 'unreadable' else 0
            if fvt == VT_DIALOGUE:
                sc.name = 'dialogue'
                sc.item = sc.items = None
            elif fvt == VT_MSGBOX:
                raw = bytes.fromhex(second[len(ptrs) + 2])  # +440: choices of 0x10 bytes from +444
                count, sel = int.from_bytes(raw[0x24:0x28], 'big'), int.from_bytes(raw[0x28:0x2C], 'big')
                choices = []
                for k in range(min(count, 2)):
                    t = raw[4 + k * 0x10:4 + (k + 1) * 0x10]
                    choices.append(''.join(chr(int.from_bytes(t[j:j + 2], 'big'))
                                           for j in range(0, len(t), 2)).split('\0')[0])
                sc.popup = {'choices': choices, 'selected': sel}
                sc.name, sc.item, sc.items = 'popup', sel, choices
        return sc

    @staticmethod
    def _battle_state(game, path):
        names = [p for p in path if p != 'battle']
        if not names:
            return None
        if 'player_turn' in names and names[-1] == 'player_turn':
            return 'player_turn'
        last = names[1] if names[0] == 'player_turn' and len(names) > 1 else names[0]
        if names[0] == 'pre_battle' and len(names) > 1:
            last = names[1]
        if last == 'action_wheel':
            w = game.wheel()
            if w and any(t in ATTACKS for t, _ in w.values()):
                return 'attack_wheel'
        return last


def _float(word):
    return struct.unpack('>f', struct.pack('>I', word))[0]


class Mover:
    """Walks the acting unit, in its move, to the reachable tile nearest to an enemy.

    From the battle at [825E1FC4]: +10 the terrain (rows, columns, tile size x and z, corner at +14, two
    bytes a tile from +24, 40 to a row: 0x80 = walkable, then the height), +24 the move grid (+4 rows,
    +8 columns, +C cells of 8 bytes; +3: 0x80 in reach, 0x20 taken), +58 the units.
    Which key leads which way depends on the camera, so it is learned by pressing."""

    STRIKE = 1  # the height difference to an enemy beside the tile: no attack is offered across two levels

    def __init__(self, game, keys):
        self.game, self.keys = game, keys
        self.way = {}  # key -> (row step, column step)

    def where(self):
        """The acting unit's tile, from its position (+10): it walks as the keys are pressed. The
        cursor's own tile stays as it was until the move is confirmed."""
        t = self.game.words('[[825E1FC4]+10]', 0x24)
        w = self.game.words('[[[825E1FC4]+C]+8E4]+10', 12)
        if not t or not w:
            return None
        return (int((_float(w[0]) - _float(t[5])) // _float(t[2])), int((_float(w[2]) - _float(t[6])) // _float(t[3])))

    def ours(self):
        """Whether the acting unit (battle state +8E4) is the player's: the wheel stays up in memory
        while the enemies act."""
        w = self.game.words('[[[825E1FC4]+C]+8E4]+44', 4)
        return bool(w) and w[0] == 1

    def read(self):
        """(height by walkable tile, tiles in reach, enemy tiles, the levels the unit can climb), or None."""
        t = self.game.words('[[825E1FC4]+10]', 0x24)
        g = self.game.words('[[825E1FC4]+24]', 0x14)
        limit = self.game.words('[[825E1FC4]+24]+1BC', 4)  # a step must be below it
        u = self.game.words('[[825E1FC4]+58]', 0x1C)
        if not t or not g or not u or not limit:
            return None
        rows, cols = t[0], t[1]
        if not (0 < rows <= 40 and 0 < cols <= 40 and g[1] == rows and g[2] == cols):
            return None
        ground = self.game.peek(('[[825E1FC4]+10]+24', rows * 80))
        cells = self.game.peek((f'{g[3]:X}', rows * cols * 8))
        if not ground or not cells or 'unreadable' in (ground[0], cells[0]):
            return None
        ground, cells = bytes.fromhex(ground[0]), bytes.fromhex(cells[0])
        tiles, reach = {}, set()
        for r in range(rows):
            for c in range(cols):
                kind, height = ground[(r * 40 + c) * 2], ground[(r * 40 + c) * 2 + 1]
                if kind & 0x80:
                    tiles[r, c] = height - 256 if height > 127 else height
                if cells[(r * cols + c) * 8 + 3] & 0xA0 == 0x80:
                    reach.add((r, c))
        enemies = set()
        for i in range(min(u[2], 200)):
            w = self.game.words(f'{u[3] + i * 0x310:X}', 0x48)
            if w and w[0x44 // 4] == 2 and 0 < w[1] < 0x80000000 and not w[0x30 // 4] & 0x90000000:
                enemies.add((int((_float(w[4]) - _float(t[5])) // _float(t[2])),
                             int((_float(w[6]) - _float(t[6])) // _float(t[3]))))
        return tiles, reach, enemies, max(1, min(limit[0] - 1, 9))

    @staticmethod
    def spread(tiles, starts, climb, first=None):
        """The number of steps to each tile from the nearest start (first: the climb of the first step)."""
        steps, queue = {s: 0 for s in starts}, collections.deque(starts)
        while queue:
            r, c = at = queue.popleft()
            most = first if first is not None and steps[at] == 0 else climb
            for to in ((r + 1, c), (r - 1, c), (r, c + 1), (r, c - 1)):
                if to in tiles and to not in steps and abs(tiles[to] - tiles.get(at, tiles[to])) <= most:
                    steps[to] = steps[at] + 1
                    queue.append(to)
        return steps

    def approach(self, limit=30):
        """Walks there. Returns the steps left to the nearest enemy from there, or None."""
        field = self.read()
        at = self.where()
        if not field or not at:
            return None
        tiles, reach, enemies, climb = field
        away = self.spread(tiles, enemies, climb, self.STRIKE)
        goals = [t for t in reach if t in away and t not in enemies]
        if not goals:
            return None
        goal = min(goals, key=lambda t: (away[t], abs(t[0] - at[0]) + abs(t[1] - at[1])))
        back = self.spread(tiles, [goal], 99)
        refused = set()  # (tile, key) that did not move the unit
        for _ in range(limit):
            if at == goal:
                break
            near = back.get(at, 99)

            def score(key):
                if (at, key) in refused:
                    return 1000
                if key not in self.way:
                    return near  # not known yet: worth a try before a step that leads away
                step = self.way[key]
                return back.get((at[0] + step[0], at[1] + step[1]), 500)

            key = min('wasd', key=score)
            if score(key) >= 1000:
                break
            self.keys.press(key, settle=0.05, hold=0.08)
            now, end = at, time.time() + 0.6
            while now == at and time.time() < end:
                now = self.where() or at
            if now == at:
                refused.add((at, key))
            else:
                time.sleep(0.15)  # the rest of the step
                now = self.where() or now
                step = (now[0] - at[0], now[1] - at[1])
                if abs(step[0]) + abs(step[1]) == 1:
                    self.way = {k: v for k, v in self.way.items() if v != step}
                    self.way[key] = step
            at = now
        return away.get(at)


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
    mover = Mover(game, keys)

    def press(button, before):
        keys.press(KEYS[button])
        end = time.time() + 4
        while time.time() < end and game.wheel() == before:
            time.sleep(0.15)

    end = time.time() + a.seconds
    last, same_since, actions, attacks, printed = None, time.time(), 0, 0, 0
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
            if not mover.ours():
                time.sleep(0.3)
                continue
            mover.approach()
            w = game.wheel() or w
            if w['A'] != ('Confirm', True):
                continue
            press('A', w)
            actions += 1
        elif a_label == 'Confirm':  # greyed: standing on an ally's tile (walk through allies); step on
            keys.press(random.choice('wasd'))
            time.sleep(0.5)
        elif any(w[b][1] and w[b][0] in ATTACKS for b in ('A', 'X', 'Y')):
            press(random.choice([b for b in ('A', 'X', 'Y') if w[b][1] and w[b][0] in ATTACKS]), w)
            actions += 1
            attacks += 1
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
            print(f'{time.strftime("%H:%M:%S")} {actions} actions, {attacks} attacks, wheel {summary(w)}', flush=True)
    print('time up')
    return 2


if __name__ == '__main__':
    sys.exit(main())
