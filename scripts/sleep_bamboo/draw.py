#!/usr/bin/env python3
"""Draws "Truc duoi trang", the picture of the Quick Resume sleep screen, and
writes src/images/SleepBamboo*.h. An original drawing; the character in the moon
is Noto Sans CJK Black (OFL).

Needs cairocffi, numpy, scipy, Pillow and the Noto Sans CJK Black font.
Run: python3 scripts/sleep_bamboo/draw.py [--preview DIR]

Coordinates are pixels of a 480x800 portrait screen. The picture is drawn at the
size of the panel, never scaled: 480x800 in 4 levels, 684x1216 in 15.
"""
import math
import pathlib
import random
import sys
import zlib

import cairocffi as C
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

INK, MID, PALE = 0.0, 1 / 3, 2 / 3
PX = 1.2  # thinnest line, in units
FONT = "/usr/share/fonts/opentype/noto/NotoSansCJK-Black.ttc"
MOON, MOON_TOP, MOON_RIGHT = 156, 64, 18
SS = 6


def bez(p,u):
    a,b,d,e=p;v=1-u
    return tuple(v**3*a[i]+3*v*v*u*b[i]+3*v*u*u*d[i]+u**3*e[i] for i in(0,1))
def stalk(c,p,n,w0,w1,t):
    nodes=[bez(p,(i/n)**.93) for i in range(n+1)]
    for i in range(n):
        (x0,y0),(x1,y1)=nodes[i],nodes[i+1]; l=math.hypot(x1-x0,y1-y0);dx,dy=(x1-x0)/l,(y1-y0)/l;nx,ny=-dy,dx
        w=w0+(w1-w0)*i/n; g=max(1.8,w*.16,.75*PX)
        q=lambda u,v:(x0+dx*u+nx*v,y0+dy*u+ny*v)
        c.move_to(*q(g,-w*.60)); c.curve_to(*q(l*.12,-w*.40),*q(l*.85,-w*.40),*q(l-g,-w*.58))
        c.curve_to(*q(l-g*.2,-w*.2),*q(l-g*.2,w*.2),*q(l-g,w*.58)); c.curve_to(*q(l*.85,w*.40),*q(l*.12,w*.40),*q(g,w*.60))
        c.curve_to(*q(g*.4,w*.2),*q(g*.4,-w*.2),*q(g,-w*.60)); c.close_path(); c.set_source_rgb(t,t,t); c.fill()
    return nodes
def twig(c,pts,w0,w1,t):
    c.set_source_rgb(t,t,t); c.set_line_cap(C.LINE_CAP_ROUND); n=24
    for i in range(n):
        a,b=bez(pts,i/n),bez(pts,(i+1)/n); c.set_line_width(max(w0+(w1-w0)*i/n,1.25*PX)); c.move_to(*a);c.line_to(*b);c.stroke()
def leaf(c,x,y,a,l,w,t,b,halo): 
    a=math.radians(a);dx,dy=math.cos(a),math.sin(a);nx,ny=-dy,dx; ox,oy=x+dx*3,y+dy*3
    def P(u,v):
        m=b*l*(2*u*(1-u)-.19*math.sin(2*math.pi*u)); return ox+dx*l*u+nx*(v+m),oy+dy*l*u+ny*(v+m)
    n=36; pts=[P(i/n,w*.46*math.sin(math.pi*(i/n)**.7)**1.15 if 0<i<n else 0) for i in range(n+1)]
    pts+=[P(i/n,-w*.54*math.sin(math.pi*(i/n)**.7)**1.15 if 0<i<n else 0) for i in range(n,-1,-1)]
    def path():
        c.move_to(*pts[0]); [c.line_to(*p) for p in pts[1:]]; c.close_path()
    c.set_line_join(C.LINE_JOIN_MITER);c.set_miter_limit(6); path(); c.set_source_rgb(1,1,1); c.set_line_width(halo); c.stroke()
    c.set_source_rgb(t,t,t); c.set_line_width(1.2); c.move_to(x,y); c.line_to(*P(.06,0)); c.stroke(); path(); c.fill()
def cluster(c,r,x,y,a,k,t,wind,n=None):
    n=n or r.choice((2,3,3,4,4,5)); spread=r.uniform(26,34)
    ls=[]
    for i in range(n):
        d=(i-(n-1)/2)*spread+r.uniform(-9,9); big=1-abs(i-(n-1)/2)/n
        L=k*r.uniform(46,74)*(.55+.75*big)*r.choice((.72,1,1,1.22)); an=a+d
        if wind: an=an*(1-wind)+18*wind
        ls.append((L,an))
    for L,an in sorted(ls):
        tt=t if L>44*k or t==PALE else min(PALE,t+1/3)
        leaf(c,x,y,an,L,max(4.2,L*r.uniform(.135,.175)),tt,r.uniform(.05,.13)*(1 if math.cos(math.radians(an))>0 else -1),2.8)
def branch(c,p,w0,w1,t,halo=True):
    pts=[bez(p,i/24) for i in range(25)]
    if halo:
        c.set_source_rgb(1,1,1); c.set_line_width(w0+1.6); c.move_to(*pts[3]); [c.line_to(*q) for q in pts[4:]]; c.stroke()
    twig(c,p,w0,w1,t)
def cay(c,seed,x0,xt,yt,bow,w,t,n,br,wind=0,k=1,base=812,top=True):
    """Một cây: chân x0, ngọn (xt,yt), độ cong bow; br = [(đốt, hướng ±1, dài, cỡ lá)]"""
    r=random.Random(seed); h=base-yt
    p=((x0,base),(x0+(xt-x0)*.12+bow*.4,base-h*.35),(x0+(xt-x0)*.45+bow,base-h*.68),(xt,yt))
    c.save(); pass
    # khe trắng hai bên thân, tách cây trước khỏi cây sau
    c.set_source_rgb(1,1,1); c.set_line_width(w*1.0+3.4); c.move_to(*p[0]); c.curve_to(*p[1],*p[2],*p[3]); c.stroke()
    N=stalk(c,p,n,w,max(2.4,w*.28),t); c.restore()
    for j,s,l,kk in br:
        x,y=N[j]; up=r.uniform(.26,.42)*l; ey=y-up*r.uniform(.35,.85)+(l*.12 if l>120 else 0)
        q=((x,y),(x+s*l*.28,y-up),(x+s*l*.62,y-up*1.12),(x+s*l,ey))
        branch(c,q,max(1.5,w*.17),1.2,t)
        base_a=38 if s>0 else 142
        us=[.5,.78] if l>110 else ([.6] if l>62 else [])
        for u in us:
            if r.random()<.92: cluster(c,r,*bez(q,u),(66 if s>0 else 114)+r.uniform(-14,14),kk*r.uniform(.62,.95),t,wind,r.choice((2,3,3)))
        if l>90: a=r.uniform(-34,-16); leaf(c,*bez(q,.7),a if s>0 else 180-a,kk*r.uniform(28,42),4.6,min(PALE,t+1/3),-.08*s,2.6)
        cluster(c,r,*q[3],base_a+r.uniform(-8,8),kk*r.uniform(.95,1.15),t,wind)
    if top:
        x,y=N[-1]; q=((x,y),(x+4,y-14),(x+10,y-24),(x+20,y-31)); branch(c,q,2,1.1,t,False)
        cluster(c,r,*q[3],42,k*.8,t,wind,4); cluster(c,r,x,y+2,138,k*.62,t,wind,3); leaf(c,*q[3],-54,k*32,4.6,min(PALE,t+1/3),-.08,2.6)
def clump(c):   # một khóm: gốc chụm sát nhau, càng lên cao càng xòe ra; trăng thấp, cành che một góc
    cay(c,3,92,268,352,-26,6,PALE,6,[(3,1,92,.8),(4,1,66,.72)],k=.75)
    cay(c,11,27,10,276,4,8,PALE,7,[(4,1,60,.7),(5,1,54,.62)],k=.75)
    cay(c,5,73,208,246,-34,10,MID,7,[(2,1,100,.85),(4,1,116,.95),(5,1,70,.75)],k=.85)
    cay(c,29,109,196,588,-14,6,MID,4,[(1,1,80,.72),(2,1,92,.8)],k=.72)
    cay(c,17,57,92,436,-4,9,INK,5,[(2,1,88,.9),(3,-1,52,.68)],k=.78)
    cay(c,8,40,128,150,-22,16,INK,7,[(1,1,62,.72),(3,1,172,1.25),(4,-1,40,.6)],k=1.0)
    # cành vươn ngang, lá phủ góc dưới trái của trăng
    r=random.Random(21); q=((99,264),(152,204),(250,177),(380,208)); branch(c,q,3,1.3,INK)
    cluster(c,r,*q[3],66,1.08,INK,0,4); cluster(c,r,*bez(q,.76),82,1.0,INK,0,4); cluster(c,r,*bez(q,.45),76,.85,INK,0,3)
    leaf(c,*bez(q,.6),-36,36,5,MID,-.08,2.6)


def moon(d):
    n = d * SS
    im = Image.new("L", (n, n), 255)
    ImageDraw.Draw(im).ellipse((0, 0, n - 1, n - 1), fill=0)
    font = ImageFont.truetype(FONT, 1600, index=3)
    box = font.getbbox("\u6a02")
    glyph = Image.new("L", (box[2] - box[0], box[3] - box[1]), 0)
    ImageDraw.Draw(glyph).text((-box[0], -box[1]), "\u6a02", font=font, fill=255)
    f = n * 0.56 / max(glyph.size)
    glyph = glyph.resize((round(glyph.width * f), round(glyph.height * f)), Image.LANCZOS)
    im.paste(255, ((n - glyph.width) // 2, (n - glyph.height) // 2), glyph)
    return np.array(im.resize((d, d), Image.BOX)).astype(float)


def draw(w, h, top, halo, moon_halo):
    """Levels 0 (black)..top (white), and the mask of the pixels that cover the page."""
    s = h / 800
    f = C.ImageSurface(C.FORMAT_RGB24, w * SS, h * SS)
    c = C.Context(f)
    c.set_source_rgb(1, 1, 1)
    c.paint()
    c.scale(s * SS, s * SS)
    clump(c)
    f.flush()
    im = Image.frombuffer("RGBX", (w * SS, h * SS), bytes(f.get_data()), "raw", "BGRX", f.get_stride(), 1)
    ink = np.round(np.array(im.convert("L").resize((w, h), Image.BOX)).astype(float) / 255 * top)
    d = round(MOON * s)
    x, y = w - round(MOON_RIGHT * s) - d, round(MOON_TOP * s)
    level = np.full((h, w), float(top))
    level[y : y + d, x : x + d] = np.round(moon(d) / 255 * top)
    yy, xx = np.mgrid[:h, :w]
    mask = (xx - x - d / 2 + 0.5) ** 2 + (yy - y - d / 2 + 0.5) ** 2 <= (d / 2 + moon_halo) ** 2
    yy, xx = np.mgrid[-halo : halo + 1, -halo : halo + 1]
    cover = ndimage.binary_dilation(ink < top, xx**2 + yy**2 <= halo * halo + 1)
    level[cover] = ink[cover]
    return level.astype("uint8"), mask | cover


def header(path, name, level, mask, top):
    h, w = level.shape
    clear = top + 1
    v = np.where(mask, level, clear).astype("uint8")
    packed = ((v[:, ::2] << 4) | v[:, 1::2]).tobytes()
    z = zlib.compressobj(9, zlib.DEFLATED, -10, 9)
    data = z.compress(packed) + z.flush()
    gray = int(((v > 0) & (v < top)).sum())
    rows = "\n".join("    " + " ".join(f"0x{b:02x}," for b in data[i : i + 20]) for i in range(0, len(data), 20))
    path.write_text(
        "#pragma once\n// Generated by scripts/sleep_bamboo/draw.py. Do not edit.\n"
        "// Two pixels a byte, raw deflate with a 1 KB window.\n#include <cstdint>\n\n"
        f"namespace {name} {{\nconstexpr int kWidth = {w};\nconstexpr int kHeight = {h};\n"
        f"constexpr uint8_t kWhite = {top};\nconstexpr uint8_t kClear = {clear};\n"
        f"constexpr int kGrayPixels = {gray};\n// clang-format off\nalignas(4) constexpr uint8_t kData[] = {{\n{rows}\n}};\n// clang-format on\n"
        f"}}  // namespace {name}\n"
    )
    print(path.name, len(data), "bytes,", gray, "gray pixels")


if __name__ == "__main__":
    images = pathlib.Path(__file__).resolve().parents[2] / "src/images"
    for file, w, h, top, halo, moon_halo in (("SleepBamboo.h", 480, 800, 3, 3, 4), ("SleepBambooGray16.h", 684, 1216, 14, 6, 6)):
        level, mask = draw(w, h, top, halo, moon_halo)
        header(images / file, "sleepbamboo", level, mask, top)
        if "--preview" in sys.argv:
            out = np.where(mask, level.astype(float) * 255 / top, 200).astype("uint8")
            Image.fromarray(out).save(pathlib.Path(sys.argv[-1]) / (file[:-2] + ".png"))
