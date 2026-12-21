#!/usr/bin/env python3
"""Drives the game from boot to the first POW Rescue battle's move wheel, for testing (Linux, X11).

It reads where the game is from memory (battle_driver.Game.scene(), which needs SF3_STATE_DIR) and
presses keys only for the scene that is up; after each key it waits for the scene to change, so a
dropped key is pressed again rather than knocking the route off course. It needs a save that
offers Continue and has POW Rescue in the Captain's Room (the route: title, Continue, the save,
HQ, Mission, POW Rescue, accept, the dialogue, party select, Sortie, the battle's openers).

Shortcuts: Start (Return) skips a movie or a dialogue scene, and at party select Start goes
straight to Sortie.

With --exe it starts the game itself, muted, on $DISPLAY (never :0, the desktop's own devices),
with a state folder; otherwise it drives a game already running with SF3_STATE_DIR=--state-dir.

Usage: nav_to_battle.py --state-dir DIR [--exe PATH --iso PATH [--user-root DIR] [--log FILE]]
                        [--window HEXID] [--timeout SECONDS]
Exit status 0 at the move wheel, 1 if the time ran out or the game exited.
"""

import argparse
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from battle_driver import Game, Keyboard  # noqa: E402

START, A, B = 'Return', 'space', 'BackSpace'
UP, DOWN, LEFT, RIGHT = 'w', 's', 'a', 'd'
HQ_MISSION = 1           # HQ menu: Find Work, Mission, Eq. Room, Smithy, Converse, Data
TITLE_CONTINUE = 1       # title menu: New Game, Continue, Option
POPUP_YES = ('Yes', 'Confirm')


def find_window(timeout):
    end = time.time() + timeout
    while time.time() < end:
        tree = subprocess.run(['xwininfo', '-root', '-tree'], capture_output=True, text=True).stdout
        for line in tree.splitlines():
            if '"sf3_retail" "sf3_retail"' in line:
                return int(line.split()[0], 16)
        time.sleep(0.5)
    return None


def launch(a):
    if os.environ.get('DISPLAY', ':0').split('.')[0] in (':0', ''):
        sys.exit('refusing to start the game on display :0; set DISPLAY to a private X server')
    os.makedirs(a.state_dir, exist_ok=True)
    for f in os.listdir(a.state_dir):
        os.remove(os.path.join(a.state_dir, f))
    env = dict(os.environ, SDL_VIDEODRIVER='x11', SF3_AUTOPLAY='1', SF3_STATE_DIR=os.path.abspath(a.state_dir))
    env.pop('WAYLAND_DISPLAY', None)
    args = [os.path.abspath(a.exe), '--apu.mute=true', f'--title.game_root={a.iso}']
    if a.user_root:
        args.append(f'--app.user_root={os.path.abspath(a.user_root)}')
    log = open(a.log, 'w') if a.log else subprocess.DEVNULL
    return subprocess.Popen(args, cwd=os.path.dirname(os.path.abspath(a.exe)), env=env, stdout=log,
                            stderr=subprocess.STDOUT, start_new_session=True)


class Nav:
    def __init__(self, game, keys, verbose):
        self.game, self.keys, self.verbose = game, keys, verbose
        self.last, self.since = None, time.time()

    def say(self, *text):
        if self.verbose:
            print(time.strftime('%H:%M:%S'), *text, flush=True)

    def press(self, key, sc, wait=3.0):
        """Presses key and waits for the scene to change (any field), up to wait seconds."""
        self.say(f'{sc!r:50} -> {key}')
        before = (repr(sc), tuple(sc.path))
        self.keys.press(key)
        end = time.time() + wait
        while time.time() < end:
            now = self.game.scene()
            if now is not None and (repr(now), tuple(now.path)) != before:
                return now
            time.sleep(0.1)
        return None

    def step(self, sc):
        """One action for the scene that is up; True once at the move wheel."""
        name = sc.name
        if name == 'battle':
            state = sc.battle
            if state == 'move_wheel':
                return True
            if state in ('conditions', 'pre_battle'):
                self.press(A, sc)
            elif state == 'overview':
                self.press(B, sc)       # leaves the opening overview, and the battle starts
            elif state in ('free_cursor', 'action_wheel', 'attack_wheel'):
                self.press(B, sc)       # back to the move wheel
            else:
                time.sleep(0.2)         # the battle's openers, an AI turn: nothing to press
            return False
        if name == 'dialogue':
            self.press(START, sc)       # skips the scene
        elif name == 'popup':
            want = next((i for i, c in enumerate(sc.items or []) if c in POPUP_YES), None)
            if want is None or sc.item == want or len(sc.items) < 2:
                self.press(A, sc)
            else:
                # choices are stored right to left: index 1 (Yes, Confirm) is drawn on the left
                self.press(LEFT if want > sc.item else RIGHT, sc, wait=1.0)
        elif name in ('logo', 'title'):
            self.press(START, sc)
        elif name == 'title_menu':
            self.menu_to(sc, TITLE_CONTINUE)
        elif name in ('load_menu', 'mission_list', 'mission_detail'):
            self.press(A, sc)
        elif name == 'hq':
            self.menu_to(sc, HQ_MISSION)
        elif name == 'world_map':
            self.press(B, sc)           # from the map to the HQ menu
        elif name in ('party_select', 'party_list'):
            self.press(START, sc)       # straight to Sortie
        else:                           # loading, load_device, events: wait, then nudge
            if time.time() - self.since > 8:
                self.press(A, sc)
                self.since = time.time()
            else:
                time.sleep(0.2)
        return False

    def menu_to(self, sc, index):
        if sc.item is None or sc.item == index:
            self.press(A, sc)
        else:
            self.press(DOWN if sc.item < index else UP, sc, wait=1.0)

    def run(self, timeout, proc=None):
        end = time.time() + timeout
        while time.time() < end:
            if proc is not None and proc.poll() is not None:
                print('the game exited')
                return 1
            sc = self.game.scene()
            if sc is None:
                time.sleep(0.5)
                continue
            key = (repr(sc), tuple(sc.path))
            if key != self.last:
                self.last, self.since = key, time.time()
            if self.step(sc):
                print(f'move wheel after {time.time() - (end - timeout):.0f} s: {sc!r}', flush=True)
                return 0
        print(f'time up at {self.game.scene()!r}')
        return 1


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--state-dir', required=True)
    p.add_argument('--exe', help='start this sf3_retail first')
    p.add_argument('--iso', help='the disc image (with --exe)')
    p.add_argument('--user-root', help='the saves folder to use (with --exe); use a copy for tests')
    p.add_argument('--log', help="the game's output (with --exe)")
    p.add_argument('--window', help='X window id (hex); default: the sf3_retail window')
    p.add_argument('--timeout', type=float, default=300)
    p.add_argument('-q', '--quiet', action='store_true')
    a = p.parse_args()
    proc = None
    if a.exe:
        if not a.iso:
            sys.exit('--exe needs --iso')
        proc = launch(a)
    window = int(a.window, 16) if a.window else find_window(60)
    if window is None:
        sys.exit('no sf3_retail window')
    return Nav(Game(a.state_dir), Keyboard(window), not a.quiet).run(a.timeout, proc)


if __name__ == '__main__':
    sys.exit(main())
