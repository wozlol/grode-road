# Builds src/gr_photos.h, the billboard photo atlas: 64 hand picked CC0 cat and dog photos from iNaturalist,
# cropped to 4:3 and shrunk to 64x48, packed 8 across and 8 down, as RGB565. Also writes PHOTO_CREDITS.md.
# Usage: python3 tools/make_photos.py <folder with raw/ and index.json>
import sys, json, subprocess, os
src = sys.argv[1]
CATS = [0,3,10,11,19,20,26,44,45,46,48,49,53,54,56,59,61,66,67,73,74,78,85,87,97,98,101,104,109,110,111,113]
DOGS = [2,4,5,8,9,11,17,18,26,27,29,30,32,37,38,40,43,47,48,49,51,55,57,63,75,77,84,92,93,95,113,119]
idx = {e['file']: e for e in json.load(open(os.path.join(src, 'index.json')))}
files = [f"raw/cat{i:03d}.jpg" for i in CATS] + [f"raw/dog{i:03d}.jpg" for i in DOGS]
W, H, C = 64, 48, 8
atlas = [0] * (W * C * H * C)
avg = []
for n, f in enumerate(files):
    raw = subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', os.path.join(src, f), '-vf', f'scale={W}:{H}:force_original_aspect_ratio=increase:flags=lanczos,crop={W}:{H}', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], capture_output=True, check=True).stdout
    ox, oy = (n % C) * W, (n // C) * H
    sr = sg = sb = 0
    for y in range(H):
        for x in range(W):
            r, g, b = raw[(y * W + x) * 3:(y * W + x) * 3 + 3]
            sr += r; sg += g; sb += b
            atlas[(oy + y) * W * C + ox + x] = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
    avg.append((sr // (W * H), sg // (W * H), sb // (W * H)))
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
with open(os.path.join(root, 'src', 'gr_photos.h'), 'w') as o:
    o.write('// Billboard photos: 64 CC0 cat and dog photos from iNaturalist, see PHOTO_CREDITS.md. Made by tools/make_photos.py.\n')
    o.write(f'#define PH_W {W}\n#define PH_H {H}\n#define PH_COLS {C}\n#define PH_N {len(files)}\n')
    o.write('static const uint8_t PHOTO_AVG[PH_N][3] = {' + ', '.join('{%d, %d, %d}' % a for a in avg) + '};\n')
    o.write('static const uint16_t PHOTO_ATLAS[%d] = {\n' % len(atlas))
    for i in range(0, len(atlas), 32): o.write(','.join(str(v) for v in atlas[i:i + 32]) + ',\n')
    o.write('};\n')
with open(os.path.join(root, 'PHOTO_CREDITS.md'), 'w') as o:
    o.write('# Photo Credits\n\nThe cat and dog photos on the billboards come from iNaturalist observers who released them under CC0 (public domain). No attribution is required. They are listed here with thanks.\n\n')
    for n, f in enumerate(files): o.write(f"- Photo {n + 1}: {idx[f]['obs']} (photo {idx[f]['photo']}, CC0)\n")
print(len(files), 'photos')
