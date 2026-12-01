from pathlib import Path
from PIL import Image
import html

# Stripe colors for 30 pride flags, including the flags listed on the reference page.
PALETTES = [
["e40303","ff8c00","ffed00","008026","004dff","750787","613915","000000"],
["e40303","ff8c00","ffed00","008026","004dff","750787"],
["ff0018","ff9a00","ffff00","008026","0000f5","750787","000000","613915"],
["ff7518","ff7518","ffffff","ffffff","d60270","d60270"],
["d60270","d60270","9b4f96","0038a8","0038a8"],
["ff1b8d","ff1b8d","ffffff","1bb3ff","1bb3ff"],
["d062a4","d062a4","ffffff","078d70","078d70"],
["000000","a3a3a3","ffffff","800080"],
["000000","a3a3a3","ffffff","ffffff","800080"],
["7a00ac","7a00ac","ffffff","ffffff","7a00ac"],
["d60270","ff9a56","ffffff","d362a4","a30262"],
["f47f9a","f47f9a","ffffff","c4c4c4","6e1b47"],
["b57edc","b57edc","ffffff","4a9b8e","4a9b8e"],
["fff430","fff430","ffffff","9c59d1","9c59d1"],
["ffffff","ffffff","fcf434","fcf434","2c2c2c","2c2c2c"],
["e50000","e50000","ff8d00","ff8d00","ffffff","d60270"],
["000000","000000","a3a3a3","a3a3a3","ffffff","ffffff"],
["5bcefa","5bcefa","f5a9b8","ffffff","5bcefa"],
["000000","000000","b9b9b9","b9b9b9","ffffff","ffffff","b8f483"],
["3caa3c","3caa3c","ffffff","ffffff","169b62","169b62"],
["000000","000000","613915","613915","d5c6a1","d5c6a1","ffffff","ffffff"],
["000000","000000","ffffff","ffffff","e40303","ff8c00","004dff","750787"],
["000000","000000","000000","000000","000000","000000","000000","000000"],
["000000","000000","ffffff","ffffff","0038a8","0038a8","d60270","d60270"],
["00843d","00843d","ffffff","ffffff","e31b23","e31b23"],
["d5007f","d5007f","f77fbe","f77fbe","7b3f98","24408e","24408e"],
["7b3f98","7b3f98","ffffff","5bcffb","5bcffb"],
["ffcd00","ffcd00","ffffff","ffffff","fc8e00","fc8e00"],
["00a550","00a550","ffffff","ffffff","000000","000000"],
["000000","000000","7f7f7f","f5a9b8","ffffff","800080"],
]
assert len(PALETTES) == 30
root = Path(__file__).resolve().parent
ui = root / "plasma/contents/ui"
flags = ui / "pride-flags"
flags.mkdir(exist_ok=True)
# This is the canonical palette table consumed by the standalone SDL app.
rows=[]
for palette in PALETTES:
    colors=[tuple(bytes.fromhex(c)) for c in palette]
    colors += [(0,0,0)] * (8-len(colors))
    rows.append("    {"+", ".join("{%d,%d,%d}"%c for c in colors)+"}")
(root/"pride-flags.h").write_text(
    "#ifndef PRIDE_FLAGS_H\n#define PRIDE_FLAGS_H\n"
    "#define PRIDE_FLAG_COUNT 30\n"
    "static const unsigned char flag_rgb[PRIDE_FLAG_COUNT][8][3] = {\n"+",\n".join(rows)+"\n};\n"
    "static const unsigned char flag_bands[PRIDE_FLAG_COUNT] = {"+", ".join(str(len(p)) for p in PALETTES)+"};\n"
    "#endif\n")
# Use these simple SVG designs for the new face styles.
def face_svg(palette, pirate):
    stops=[]
    for i,color in enumerate(palette):
        stops.append(f'<stop offset="{i/len(palette):.6f}" stop-color="#{color}"/>')
        stops.append(f'<stop offset="{(i+1)/len(palette):.6f}" stop-color="#{color}"/>')
    face="<circle cx='50' cy='50' r='46' fill='none' stroke='url(#flag)' stroke-width='6'/>"
    if pirate:
        eyes="<path d='M22 14L95 39' stroke='url(#flag)' stroke-width='3' stroke-linecap='round'/>"
        eyes+="<ellipse cx='68' cy='35' rx='17' ry='12' transform='rotate(17 68 35)' fill='url(#flag)'/>"
        eyes+="<ellipse cx='35' cy='37' rx='8' ry='11' fill='url(#flag)'/>"
    else:
        eyes="<ellipse cx='35' cy='37' rx='8' ry='11' fill='url(#flag)'/><ellipse cx='67' cy='37' rx='8' ry='11' fill='url(#flag)'/>"
    smile="<path d='M19 54Q25 80 52 82Q78 80 83 54' fill='none' stroke='url(#flag)' stroke-width='3' stroke-linecap='round'/>"
    return "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100' width='200' height='200'><defs><linearGradient id='flag' x1='0' y1='0' x2='0' y2='100' gradientUnits='userSpaceOnUse'>"+"".join(stops)+"</linearGradient></defs>"+face+eyes+smile+"</svg>\n"

rainbow=PALETTES[1]
(ui/"smiley.svg").write_text(face_svg(["ffffff"], False).replace("url(#flag)", "#ffffff"))
(ui/"pride-smiley.svg").write_text(face_svg(rainbow, False))
(ui/"pride-pirate-smiley.svg").write_text(face_svg(rainbow, True))
(ui/"pirate-smiley.svg").write_text(face_svg(["ffffff"], True).replace("url(#flag)", "#ffffff"))
# Build per-flag sprite atlases from the alpha masks. Keep each icon's stripes
# contained in its own 200px tile so the Plasma lockscreen can clip the sprite.
source=Image.open(ui/"pride-glyphs.png").convert("RGBA")
for flag,palette in enumerate(PALETTES):
    out=Image.new("RGBA",source.size,(0,0,0,0))
    for y0 in range(0,source.height,200):
        for x0 in range(0,source.width,200):
            cell=source.crop((x0,y0,x0+200,y0+200))
            alpha=cell.getchannel("A")
            bbox=alpha.getbbox()
            if not bbox: continue
            top,bottom=bbox[1],bbox[3]
            pix=out.load()
            mask=alpha.load()
            for y in range(bbox[1],bbox[3]):
                band=min(len(palette)-1,(y-top)*len(palette)//max(1,bottom-top))
                color=tuple(bytes.fromhex(palette[band]))
                for x in range(bbox[0],bbox[2]):
                    a=mask[x,y]
                    if a: pix[x0+x,y0+y]=color+(a,)
    out.save(flags/f"glyphs-{flag:02d}.png",optimize=True)
    stops=[]
    for i,color in enumerate(palette):
        pos=i/len(palette)
        stops.append(f'<stop offset="{pos:.6f}" stop-color="#{color}"/><stop offset="{(i+1)/len(palette):.6f}" stop-color="#{color}"/>')
    svg='<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 200 200" width="200" height="200"><defs><linearGradient id="flag" x1="0" y1="35" x2="0" y2="155" gradientUnits="userSpaceOnUse">'+''.join(stops)+'</linearGradient></defs><text x="100" y="155" text-anchor="middle" font-family="DejaVu Sans" font-size="164" fill="url(#flag)">☠</text></svg>\n'
    (flags/f"skull-{flag:02d}.svg").write_text(svg)
    (flags/f"smiley-{flag:02d}.svg").write_text(face_svg(palette, False))
    (flags/f"pirate-smiley-{flag:02d}.svg").write_text(face_svg(palette, True))

