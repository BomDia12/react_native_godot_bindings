#!/usr/bin/env python3
"""Writes color.ttf, a font whose only glyph is a green 32-pixel square for U+1F4B0."""

import struct
import zlib
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.ttLib import newTable
from fontTools.ttLib.tables.BitmapGlyphMetrics import SmallGlyphMetrics
from fontTools.ttLib.tables.C_B_D_T_ import cbdt_bitmap_format_17
from fontTools.ttLib.tables._g_l_y_f import Glyph
from fontTools.ttLib.tables.E_B_L_C_ import BitmapSizeTable, SbitLineMetrics, Strike, eblc_index_sub_table_1

SIZE = 32


def png():
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    rows = (b"\0" + b"\x00\xff\x00\xff" * SIZE) * SIZE
    header = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


def fields(table, **values):
    for name, value in values.items():
        setattr(table, name, value)
    return table


builder = FontBuilder(1024, isTTF=True)
builder.setupGlyphOrder([".notdef", "square"])
builder.setupCharacterMap({0x1F4B0: "square"})
builder.setupGlyf({".notdef": Glyph(), "square": Glyph()})
builder.setupHorizontalMetrics({".notdef": (1024, 0), "square": (1024, 0)})
builder.setupHorizontalHeader(ascent=1024, descent=0)
builder.setupNameTable({"familyName": "Color Test", "styleName": "Regular"})
builder.setupOS2(sTypoAscender=1024, usWinAscent=1024, usWinDescent=0)
builder.setupPost()
font = builder.font

metrics = fields(SmallGlyphMetrics(), height=SIZE, width=SIZE, BearingX=0, BearingY=SIZE, Advance=SIZE)
glyph = fields(cbdt_bitmap_format_17(b"", font), metrics=metrics, imageData=png())
line = {name: 0 for name in ("widthMax", "caretSlopeNumerator", "caretSlopeDenominator", "caretOffset", "minOriginSB", "minAdvanceSB", "maxBeforeBL", "minAfterBL", "pad1", "pad2")}
strike = Strike()
strike.bitmapSizeTable = fields(
    BitmapSizeTable(),
    hori=fields(SbitLineMetrics(), **{**line, "ascender": SIZE, "descender": 0, "widthMax": SIZE}),
    vert=fields(SbitLineMetrics(), **{**line, "ascender": SIZE, "descender": 0, "widthMax": SIZE}),
    colorRef=0, startGlyphIndex=1, endGlyphIndex=1, ppemX=SIZE, ppemY=SIZE, bitDepth=32, flags=1,
)
index = fields(eblc_index_sub_table_1(b"", font), indexFormat=1, imageFormat=17, firstGlyphIndex=1, lastGlyphIndex=1, names=["square"])
strike.indexSubTables = [index]
font["CBLC"] = fields(newTable("CBLC"), version=3.0, strikes=[strike])
font["CBDT"] = fields(newTable("CBDT"), version=3.0, strikeData=[{"square": glyph}])
font.save(Path(__file__).with_name("color.ttf"))
