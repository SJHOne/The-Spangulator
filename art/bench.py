"""The bench: a unit from an equipment rack, with a dark screen, above aluminium panels. Our own model, with no maker's name.
blender -b --factory-startup -P art/bench.py -- output_folder [quick] [window|down]"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tools import *
import random
# The window's own measure: 1100 x 662, y downwards. A unit here is 100 of those. plugin/Editor.cpp uses the same places.
W, H = 1100, 662
X = lambda x: (x - W / 2) / 100
Y = lambda y: (H / 2 - y) / 100
at = lambda x, y, z=0: (X(x), Y(y), z)
def box(x, y, w, h, r=2): return rounded(X(x), Y(y + h), X(x + w), Y(y), r / 100)
PANELS = [(14, 406, 720, 118), (742, 406, 344, 118), (14, 532, 420, 118), (442, 532, 398, 118), (848, 532, 238, 118)]
TABLE = (44, 320)

def wood(name, dark, light, scale, coat=0, rough=.4):
    m = material(name, light, rough, coat=coat); t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord")
    q = t.nodes.new("ShaderNodeMapping"); q.inputs["Scale"].default_value = (*scale, 1); t.links.new(c.outputs["Object"], q.inputs["Vector"])
    v = t.nodes.new("ShaderNodeTexNoise"); v.inputs["Scale"].default_value = 2.2; v.inputs["Detail"].default_value = 8; v.inputs["Distortion"].default_value = .8; t.links.new(q.outputs[0], v.inputs["Vector"])
    r = t.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp.elements; e[0].position = .32; e[0].color = (*dark, 1); e[1].position = .7; e[1].color = (*light, 1); t.links.new(v.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Base Color"]); b.inputs["Specular IOR Level"].default_value = .25; return m

def wedge(size, where, mat, slope, bevel=.05):
    """A button: a block whose top falls towards the near edge, as they do."""
    o = block(size, where, mat, bevel)
    for v in o.data.vertices:
        if v.co.z > 0: v.co.z += slope * (v.co.y / size[1]); v.co.x *= .90; v.co.y *= .90
    return o

def hammered(m, scale=16, deep=.35):
    """Hammer-finish enamel: small dimples all over."""
    t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord"); v = t.nodes.new("ShaderNodeTexVoronoi"); v.feature = "SMOOTH_F1"; v.inputs["Scale"].default_value = scale; t.links.new(c.outputs["Object"], v.inputs["Vector"])
    u = t.nodes.new("ShaderNodeBump"); u.inputs["Strength"].default_value = deep; u.inputs["Distance"].default_value = .02; t.links.new(v.outputs["Distance"], u.inputs["Height"]); t.links.new(u.outputs[0], b.inputs["Normal"]); return m

SCREEN = (134, 70, 746, 226); STRIP = (72, 70, 46, 226); BUTTON = (968, 176); LAMP = (968, 95); PRESSED = (910, 118, 116, 116)
def machine(screw, pressed):
    """A unit from an equipment rack, laid on the bench: a screen, a strip, a lamp and a big red button. Our own, with no maker's name."""
    enamel = hammered(material("enamel", (.030, .062, .085), .30, coat=.35)); rubber = material("rubber", (.012, .012, .013), .55); glass = material("glass", (.004, .006, .009), .12, coat=.6); steel = material("steel", (.55, .56, .57), .22, 1); dark = material("dark", (.006, .006, .007), .9); red = material("red", (.42, .010, .008), .22, coat=.9); amber = material("amber", (.35, .11, .015), .15, coat=1); paint = material("paint", (.80, .76, .62), .4)
    F = .30; sx, sy, sw, sh = SCREEN; tx, ty, tw, th = STRIP; vents = [box(912, y, 112, 7, 3) for y in (254, 268, 282)]
    block((10.6, 2.62, .2), at(550, 182, F - .22), rubber, .03)
    flat("front", [box(20, 52, 1060, 260, 6), box(sx - 7, sy - 7, sw + 14, sh + 14, 18), box(tx - 5, ty - 5, tw + 10, th + 10, 10)] + vents, F, .14, .03, enamel); flat("under", [box(24, 56, 1052, 252, 4)], F - .10, .02, .004, dark)
    flat("bezel", [box(sx - 9, sy - 9, sw + 18, sh + 18, 20), box(sx, sy, sw, sh, 12)], F + .06, .12, .045, rubber); flat("bezel", [box(tx - 6, ty - 6, tw + 12, th + 12, 11), box(tx, ty, tw, th, 6)], F + .05, .10, .03, rubber)
    flat("glass", [box(sx - 2, sy - 2, sw + 4, sh + 4, 12)], F - .05, .02, .004, glass); flat("glass", [box(tx - 2, ty - 2, tw + 4, th + 4, 6)], F - .05, .02, .004, glass)
    for x in (44, 1056):                                     # the handles it is drawn out by
        block((.13, 1.72, .13), at(x, 182, F + .42), steel, .06)
        for y in (104, 260): lathe("foot", [(.115, 0, 0), (.11, .05, 0), (.07, .07, 0), (.065, .40, 0)], steel, at(x, y, F + .06), 48)
        for y in (66, 298): screw(x, y, F + .075, .06)
    x, y = BUTTON; lathe("ring", [(.56, 0, 0), (.55, .06, 0), (.50, .10, 0), (.455, .09, 0), (.44, -.05, 0)], steel, at(x, y, F + .07), lid=False); flat("well", [[(X(x) + a, Y(y) + b) for a, b in circle(.46, 96)]], F + .075, .01, .002, dark)
    z = F + (.02 if pressed else .20); lathe("cap", [(.405, 0, 0), (.405, .10, 0), (.385, .15, 0)] + [(.37 * math.cos(a), .15 + .11 * math.sin(a), 0) for a in np.linspace(.15, 1.5, 9)], red, at(x, y, z))
    x, y = LAMP; lathe("collar", [(.13, 0, 0), (.125, .05, 0), (.10, .07, 0), (.085, .05, 0)], steel, at(x, y, F + .07), 64, lid=False); lathe("jewel", [(.085, 0, 0), (.08, .07, 0), (.055, .11, 0), (.004, .125, 0)], amber, at(x, y, F + .07), 64)
    c = bpy.data.curves.new("name", "FONT"); c.body = "throw"; c.size = .17; c.extrude = .001; c.align_x = "CENTER"
    try: c.font = bpy.data.fonts.load("C:/Windows/Fonts/georgiai.ttf")
    except RuntimeError: pass
    o = bpy.data.objects.new("name", c); C.collection.objects.link(o); o.location = at(968, 246, F + .074); c.materials.append(paint)

def bench(pressed=False):
    rnd = random.Random(1959); case = wood("case", (.022, .0055, .002), (.095, .024, .008), (.3, 4.5), .12)
    alu = worn(material("alu", (.60, .61, .615), .36, 1, grain=(.35, 60)), .10, .8, .86); steel = material("steel", (.46, .47, .48), .28, 1); slot = material("slot", (.012, .011, .01), .9); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6)
    def screw(x, y, z, r=.062, mat=None):
        lathe("cup", [(r * 1.25, z - .002, 0), (r * 1.2, z + .012, 0), (r, z + .02, 0), (r * .8, z + .034, 0), (.004, z + .04, 0)], mat or steel, at(x, y), 48); o = block((r * 1.7, r * .24, .016), at(x, y, z + .036), slot, .002); o.rotation_euler.z = rnd.uniform(0, 3)
    a, b = TABLE; block((11.4, .44, .5), at(550, 22, .05), case, .04); block((11.4, (b - a) / 100 + .1, .2), at(550, (a + b) / 2, -.12), wood("table", (.10, .048, .018), (.21, .108, .042), (.22, 5), 0, .5), .01); block((11.4, (H - b) / 100 + .1, .5), at(550, (b + H) / 2 + 5, 0), case, .04)
    for y in (110, 182, 254): block((11.4, .012, .012), at(550, y + rnd.uniform(-2, 2), -.022), slot, .001)
    F = .25
    for x, y, w, h in PANELS:
        flat("panel", [box(x, y, w, h, 3)], F + .03, .06, .012, alu)
        for u in (x + 9, x + w - 9):
            for v in (y + 9, y + h - 9): screw(u, v, F + .06, .045)
    def frame(x, y, w, h, z, r=3, m=2): flat("frame", [box(x - m, y - m, w + 2 * m, h + 2 * m, r + m), box(x, y, w, h, r)], z + .012, .03, .008, brass); flat("dark", [box(x, y, w, h, r)], z + .002, .006, .001, slot)
    frame(212, 9, 250, 24, .30); frame(940, 17, 120, 9, .30)
    ivory = worn(material("ivory", (.72, .64, .47), .3, coat=.4), .1, 1.2, .88)
    for x, y, w in ((706, 330, 116), (706, 366, 116), (836, 366, 240)): flat("key", [box(x, y, w, 28, 3)], F + .045, .09, .018, ivory)
    for x, y in ((14, 21), (1086, 21)): screw(x, y, .30, .055, brass)
    machine(screw, pressed)

if __name__ == "__main__":
    q = "quick" in sys.argv; n = 24 if q else 160; some = [a for a in ("window", "down") if a in sys.argv] or ["window", "down"]
    if "window" in some: reset(W / 100, H / 100, W if q else W * 2, n); bench(); shoot("window", True)
    if "down" in some:                                       # the same light, with the button pressed: only the square round it
        reset(W / 100, H / 100, W * 2, n); bench(True); s = C.scene; x, y, w, h = PRESSED; s.camera.location.x = X(x + w / 2); s.camera.location.y = Y(y + h / 2); s.camera.data.ortho_scale = w / 100; s.render.resolution_x = w * 2; s.render.resolution_y = h * 2; shoot("down", True)
