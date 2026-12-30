#!/usr/bin/env python3
"""Import the small FE8U map-effect banks from a user-supplied, verified ROM.

Offsets/symbols: fireemblem8j/data/data_9A31F8.s (FE8U build).
No downloads; no writes outside map_tile_library; no whole ROM retained.
Generated header holds palette indices, not resampled artwork.
"""
import argparse
import hashlib
from pathlib import Path
import struct


def lz77(rom, start):
    assert rom[start] == 0x10
    length = int.from_bytes(rom[start + 1:start + 4], 'little')
    out = bytearray()
    pos = start + 4
    while len(out) < length:
        flags = rom[pos]
        pos += 1
        for bit in range(7, -1, -1):
            if len(out) == length:
                break
            if flags & (1 << bit):
                a, b = rom[pos:pos + 2]
                pos += 2
                count, back = (a >> 4) + 3, ((a & 15) << 8 | b) + 1
                for _ in range(count):
                    out.append(out[-back])
            else:
                out.append(rom[pos])
                pos += 1
    assert len(out) == length
    return out


def pixels(tiles, width, height, tsa=None):
    out = []
    for y in range(height):
        for x in range(width):
            tile = (y // 8) * (width // 8) + x // 8
            ref = tile if tsa is None else tsa[tile]
            tx = 7 - x % 8 if ref & 0x400 else x % 8
            ty = 7 - y % 8 if ref & 0x800 else y % 8
            byte = tiles[(ref & 0x3ff) * 32 + ty * 4 + tx // 2]
            out.append((byte >> (4 * (tx % 2))) & 15)
    return out


def miss_frames(rom):
    """Rasterize literal Obj_MapAnimMISS OAM/affine entries at GBA resolution.

    Fixed 80x32 canvas has its AP anchor at (40,24). Affine OBJ coordinates
    are inverse-mapped around each object's centre, just as GBA OAM does.
    No font drawing, rescaling filter, or invented dissolve frames.
    """
    definition = rom[0x9ac194:0x9ac2fc]
    tiles = lz77(rom, 0x9ac0a4)
    word = lambda pos: struct.unpack_from('<H', definition, pos)[0]
    table, animation_table = word(0), word(2)
    sizes = (((8,8),(16,16),(32,32),(64,64)),
             ((16,8),(32,8),(32,16),(64,32)),
             ((8,16),(8,32),(16,32),(32,64)))
    frames = []
    for frame in range(13):
        p = table + word(table + 2*frame)
        count = word(p); p += 2
        transforms = []
        if count & 0x8000:
            for _ in range(count & 0x7fff):
                angle, sx, sy = struct.unpack_from('<HHH', definition, p); p += 6
                assert angle == 256  # this effect has scaling only
                transforms.append((65536 // sx, 65536 // sy))
            count = word(p); p += 2
        canvas = [0] * (80*32)
        # Earlier OAM entries have priority over later entries.
        for obj in reversed(range(count)):
            a0, a1, a2 = struct.unpack_from('<HHH', definition, p+obj*6)
            w, h = sizes[a0 >> 14][a1 >> 14]
            x, y = a1 & 511, a0 & 255
            x -= 512 if x >= 256 else 0
            y -= 256 if y >= 128 else 0
            art = pixels(tiles[(a2 & 1023)*32:], w, h)
            for v in range(h):
                for u in range(w):
                    if a0 & 0x100:
                        pa, pd = transforms[(a1 >> 9) & 31]
                        tx = ((u-w//2)*pa >> 8) + w//2
                        ty = ((v-h//2)*pd >> 8) + h//2
                    else:
                        tx = w-1-u if a1 & 0x1000 else u
                        ty = h-1-v if a1 & 0x2000 else v
                    if not (0 <= tx < w and 0 <= ty < h): continue
                    color = art[ty*w+tx]
                    if color:
                        assert 0 <= x+u+40 < 80 and 0 <= y+v+24 < 32
                        canvas[(y+v+24)*80+x+u+40] = color
        frames.append(canvas)
    timeline = []
    p = animation_table + word(animation_table)
    while word(p):
        duration, frame = word(p), word(p+2); p += 4
        timeline.extend([frame] * duration)
    assert len(timeline) == 28 and word(p+2) == 1
    return frames, timeline


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    if hashlib.sha1(rom).hexdigest() != 'c25b145e37456171ada4b0d440bf88a19f4d509f':
        parser.error('Expected clean FE8U ROM matching the canonical checksum.sha1')
    banks = {}
    for name, address in [('heal', 0x9af950), ('mend', 0x9afac4), ('recover', 0x9afcbc)]:
        banks[name] = pixels(lz77(rom, address), 48, 48)
    tiles = lz77(rom, 0x9ae224)
    tsa = struct.unpack('<384H', rom[0x9ae4a4:0x9ae7a4])
    for frame in range(10):
        refs = [tsa[(frame // 8 * 6 + y) * 32 + (frame % 8) * 4 + x]
                for y in range(6) for x in range(4)]
        banks[f'warp_{frame}'] = pixels(tiles, 32, 48, refs)
    banks['spark'] = pixels(lz77(rom, 0x9ae7a4), 8, 8)
    miss, miss_timeline = miss_frames(rom)
    banks.update((f'miss_{i}', art) for i, art in enumerate(miss))
    output = ['// Generated by tools/import_map_effects.py; source FE8U c25b145e.',
              '#pragma once', '#include <cstdint>', 'namespace fe_tiles::effect_art {']
    for name, values in banks.items():
        output.append(f'inline constexpr uint8_t {name}[] = {{')
        output.extend('    ' + ','.join(map(str, values[i:i+48])) + ',' for i in range(0, len(values), 48))
        output.append('};')
    for name, address in [('heal_palette', 0x9aff78), ('warp_palette', 0x9ae484), ('spark_palette', 0x9ae7c4), ('miss_palette', 0x59ed70)]:
        values = struct.unpack('<16H', rom[address:address+32])
        output.append(f'inline constexpr uint16_t {name}[] = {{' + ','.join(map(str, values)) + '};')
    output.append('inline constexpr const uint8_t* warp[] = {' + ','.join(f'warp_{i}' for i in range(10)) + '};')
    output.append('inline constexpr const uint8_t* miss[] = {' + ','.join(f'miss_{i}' for i in range(13)) + '};')
    output.append('inline constexpr uint8_t miss_timeline[] = {' + ','.join(map(str, miss_timeline)) + '};')
    sine = struct.unpack('<320h', rom[0xd751c:0xd751c + 640])
    output.append('inline constexpr int16_t sine[] = {' + ','.join(map(str, sine)) + '};')
    output.append('}')
    path = Path(__file__).resolve().parents[1] / 'src' / 'fe8_map_effect_art.h'
    path.write_text('\n'.join(output) + '\n')
    print(f'Imported verified heal/mend/recover, warp, spark and MISS art: {path}')


if __name__ == '__main__':
    main()
