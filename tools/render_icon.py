#!/usr/bin/env python3
"""Renders branding/icon.svg to branding/icon-<size>.png at the usual icon sizes.

    tools/render_icon.py

Calls librsvg and cairo (librsvg-2.so.2, libcairo.so.2: on every desktop Linux) through ctypes,
so it needs no Python packages.
"""
import ctypes
import ctypes.util
import os
import sys

SIZES = (16, 24, 32, 48, 64, 128, 256, 512, 1024)
CAIRO_FORMAT_ARGB32 = 0


class RsvgRectangle(ctypes.Structure):
    _fields_ = [("x", ctypes.c_double), ("y", ctypes.c_double),
                ("width", ctypes.c_double), ("height", ctypes.c_double)]


def load(name, soname):
    try:
        return ctypes.CDLL(ctypes.util.find_library(name) or soname)
    except OSError:
        sys.exit("render_icon: %s is missing (Ubuntu: librsvg2-2, libcairo2)" % soname)


def main():
    rsvg = load("rsvg-2", "librsvg-2.so.2")
    cairo = load("cairo", "libcairo.so.2")
    rsvg.rsvg_handle_new_from_file.restype = ctypes.c_void_p
    rsvg.rsvg_handle_new_from_file.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)]
    rsvg.rsvg_handle_render_document.restype = ctypes.c_int
    rsvg.rsvg_handle_render_document.argtypes = [ctypes.c_void_p, ctypes.c_void_p,
                                                 ctypes.POINTER(RsvgRectangle), ctypes.c_void_p]
    cairo.cairo_image_surface_create.restype = ctypes.c_void_p
    cairo.cairo_image_surface_create.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int]
    cairo.cairo_create.restype = ctypes.c_void_p
    cairo.cairo_create.argtypes = [ctypes.c_void_p]
    cairo.cairo_surface_write_to_png.restype = ctypes.c_int
    cairo.cairo_surface_write_to_png.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    cairo.cairo_destroy.argtypes = [ctypes.c_void_p]
    cairo.cairo_surface_destroy.argtypes = [ctypes.c_void_p]

    branding = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "branding"))
    error = ctypes.c_void_p()
    handle = rsvg.rsvg_handle_new_from_file(os.path.join(branding, "icon.svg").encode(), ctypes.byref(error))
    if not handle:
        sys.exit("render_icon: librsvg could not read branding/icon.svg")
    for size in SIZES:
        surface = cairo.cairo_image_surface_create(CAIRO_FORMAT_ARGB32, size, size)
        ctx = cairo.cairo_create(surface)
        viewport = RsvgRectangle(0, 0, size, size)
        if not rsvg.rsvg_handle_render_document(handle, ctx, ctypes.byref(viewport), None):
            sys.exit("render_icon: librsvg could not render the icon")
        path = os.path.join(branding, "icon-%d.png" % size)
        if cairo.cairo_surface_write_to_png(surface, path.encode()) != 0:
            sys.exit("render_icon: could not write " + path)
        cairo.cairo_destroy(ctx)
        cairo.cairo_surface_destroy(surface)
        print(path)


if __name__ == "__main__":
    main()
