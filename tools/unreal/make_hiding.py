"""What says where one can hide and whether one does, in /Game/Fx.

M_Net     a faint honeycomb on the ground under everybody one can hide among, for everyone alike.
M_Woven   what is laid over it under one's own company: threads of light, warm, drawn from its middle out.
M_Threads the same light running up over somebody's clothes while the colour leaves them, and comes back.
M_Hidden  takes the colour out of whoever the figures' stencil names, by as much as it says (SvVeil.h).

Run once inside the editor, by .ci/run_unreal_script.sh. Net and threads are decals, so they lie on
steps and paving alike, and in the world's own places: people who walk do not drag the pattern along.
"""
import unreal

HOME = "/Game/Fx"
# Cells and lines in centimetres, as BlendCues draws them in the Godot build.
NET = """// Not down the side of a wall or a baluster, where it would be drawn out into stripes.
float up = smoothstep(0.55, 0.85, abs(normalize(cross(ddx(X), ddy(X))).z));
float2 s = float2(1.0, 1.7320508);
float2 p = X.xy / 45.0;
float2 a = p - s * floor(p / s) - s * 0.5;
float2 q = p - s * 0.5;
float2 b = q - s * floor(q / s) - s * 0.5;
float2 g = abs(dot(a, a) < dot(b, b) ? a : b);
float edge = 0.5 - max(dot(g, float2(0.5, 0.8660254)), g.x);
float soft = clamp(fwidth(edge), 0.004, 0.05);
float line_ = 1.0 - smoothstep(0.022, 0.022 + soft, edge);
float halo = 1.0 - smoothstep(0.0, 0.13, edge);
float rim = 1.0 - smoothstep(0.62, 1.0, length(U - 0.5) * 2.0);
float lit = 0.40 * line_, dark = 0.20 * (halo - line_ * halo);
float all = max(lit, dark);
return float4((lit / max(all, 0.0001)).xxx, all * rim * T * up);"""

# Threads: lines in five directions, none quite straight on its neighbour, each broken where its own
# number says. Where two cross it glints. The width a pixel has on the ground is held within bounds:
# where somebody stands before it, it has none. L is how far out they have been drawn, T how bright all is.
WOVEN = """// Not down the side of a wall or a baluster, where it would be drawn out into stripes.
float up = smoothstep(0.55, 0.85, abs(normalize(cross(ddx(X), ddy(X))).z));
float2 p = X.xy;
float lines = 0, glints = 0, before = 0;
for (int k = 0; k < 5; ++k)
{
	float turn = 0.37 + k * 0.6283;
	float2 along = float2(cos(turn), sin(turn));
	float2 q = float2(dot(p, along), dot(p, float2(-along.y, along.x)));
	float row = floor(q.y / 46.0);
	float one = 0;
	for (int j = -1; j <= 1; ++j)
	{
		float r = row + j;
		float h = frac(sin(r * 127.1 + k * 311.7) * 43758.547);
		float g = frac(sin(r * 269.5 + k * 183.3) * 24634.633);
		float piece = (q.x + h * 400.0) / (190.0 + 160.0 * g);
		float there = frac(sin(floor(piece) * 419.2 + r * 71.9 + k * 13.7) * 35758.547);
		float off = q.y - (r + 0.15 + 0.7 * h) * 46.0 - (frac(piece) - 0.5) * (there - 0.5) * 60.0;
		float wide = clamp(fwidth(q.y), 0.35, 2.0);
		float ends = smoothstep(0.0, 0.12, frac(piece)) * smoothstep(1.0, 0.88, frac(piece));
		float breathes = 0.72 + 0.28 * sin(C * (0.8 + g) + h * 40.0);
		one = max(one, step(0.32, there) * ends * breathes * (saturate(1.0 - abs(off) / (wide * 1.3)) + 0.24 * exp(-abs(off) / 4.0)));
	}
	glints += before * one;
	before = max(before, one);
	lines += one;
}
float out_ = length(U - 0.5) * 2.0;
float drawn = smoothstep(L * 1.25, L * 1.25 - 0.25, out_);
float rim = 1.0 - smoothstep(0.45, 1.0, out_);
float on = rim * drawn * T * up;
float3 light = float3(1.0, 0.62, 0.27) * (lines * 2.1 + 0.16 * rim) + float3(1.0, 0.86, 0.62) * min(glints, 2.0) * 2.6;
// The ground between them is a little darker, or in the sun none of it shows.
return float4(light * on, saturate(0.34 + lines * 0.5) * on);"""

# The same threads where they cut through a body: planes in five directions, broken like those on the
# ground. R runs from 0 at the shoes to 1 over the head.
THREADS = """float3 to[5] = {float3(0.55, 0.30, 0.78), float3(-0.62, 0.44, 0.65), float3(0.20, -0.71, 0.67), float3(0.86, -0.25, -0.44), float3(-0.30, -0.80, -0.52)};
float lines = 0, glints = 0, before = 0;
for (int k = 0; k < 5; ++k)
{
	float q = dot(X, to[k]) / 17.0;
	float r = floor(q);
	float h = frac(sin(r * 127.1 + k * 311.7) * 43758.547);
	float across = dot(X, to[(k + 2) % 5]);
	float there = frac(sin(floor(across / 34.0 + h * 9.0) * 419.2 + r * 71.9 + k * 13.7) * 35758.547);
	float off = abs(frac(q) - 0.25 - 0.5 * h) * 17.0;
	float wide = clamp(fwidth(q) * 17.0, 0.16, 1.2);
	float one = step(0.45, there) * (saturate(1.0 - off / (wide * 1.4)) + 0.20 * exp(-off / 1.3));
	glints += before * one;
	before = max(before, one);
	lines += one;
}
float far = (X.z - lerp(-45.0, 235.0, R)) / 46.0;
return (float3(1.0, 0.66, 0.32) * lines * 1.5 + float3(1.0, 0.88, 0.66) * min(glints, 2.0) * 2.0) * exp(-far * far);"""

HIDDEN = """float3 c = Scene.rgb;
float part = saturate(Stencil.r / 200.0) * (Own.r <= All.r + 3.0 ? 1.0 : 0.0);
float light = dot(c, float3(0.30, 0.59, 0.11));
float3 ink = 0.155 * pow(max(light, 0.00001) / 0.18, 1.28) * float3(1.03, 1.0, 0.95);
return lerp(c, ink, 0.93 * part);"""

lib, mel = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary


def fresh(name):
    if lib.does_asset_exist("%s/%s" % (HOME, name)):
        lib.delete_asset("%s/%s" % (HOME, name))
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, HOME, unreal.Material, unreal.MaterialFactoryNew())


def node(of, kind, x, y, **has):
    made = mel.create_material_expression(of, kind, x, y)
    for name, value in has.items():
        made.set_editor_property(name, value)
    return made


def wire(source, output, into):
    if not mel.connect_material_property(source, output, into):
        raise RuntimeError("%s is not connected" % into)


def link(source, output, into, pin):
    """The engine says no by an answer nobody reads, and the pin then has its default."""
    if not mel.connect_material_expressions(source, output, into, pin):
        raise RuntimeError("%s is not connected" % (pin or into.get_name()))


def finish(material):
    mel.recompile_material(material)
    lib.save_loaded_asset(material)


def custom(of, code, pins, gives):
    """A node of our own shader code, its inputs by name."""
    made = node(of, unreal.MaterialExpressionCustom, -550, 100)
    inputs = []
    for pin in pins:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", pin)
        inputs.append(entry)
    made.set_editor_property("inputs", inputs)
    made.set_editor_property("output_type", gives)
    made.set_editor_property("code", code)
    for pin, source in pins.items():
        source, output = source if isinstance(source, tuple) else (source, "")
        link(source, output, made, pin)
    return made


def shown(of, light):
    """As bright on the screen by day as in the shade: the eye's own setting taken out again."""
    eye = node(of, unreal.MaterialExpressionEyeAdaptationInverse, -250, 500)
    link(light, "", eye, "LightValueInput")
    link(node(of, unreal.MaterialExpressionConstant, -450, 600, r=1.0), "", eye, "AlphaInput")
    return eye


net = fresh("M_Net")
net.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
net.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
pins = {"X": node(net, unreal.MaterialExpressionWorldPosition, -900, 0),
        "U": node(net, unreal.MaterialExpressionTextureCoordinate, -900, 150),
        "T": node(net, unreal.MaterialExpressionScalarParameter, -900, 300, parameter_name="There", default_value=1.0)}
comb = custom(net, NET, pins, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
colour = node(net, unreal.MaterialExpressionComponentMask, -250, 0, r=True, g=True, b=True, a=False)
cover = node(net, unreal.MaterialExpressionComponentMask, -250, 200, r=False, g=False, b=False, a=True)
link(comb, "", colour, "")
link(comb, "", cover, "")
wire(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)
wire(cover, "", unreal.MaterialProperty.MP_OPACITY)
wire(node(net, unreal.MaterialExpressionConstant, -250, 400, r=0.8), "", unreal.MaterialProperty.MP_ROUGHNESS)
finish(net)

woven = fresh("M_Woven")
woven.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
woven.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
pins = {"X": node(woven, unreal.MaterialExpressionWorldPosition, -900, 0),
        "U": node(woven, unreal.MaterialExpressionTextureCoordinate, -900, 150),
        "C": node(woven, unreal.MaterialExpressionTime, -900, 250),
        "L": node(woven, unreal.MaterialExpressionScalarParameter, -900, 350, parameter_name="Drawn", default_value=1.0),
        "T": node(woven, unreal.MaterialExpressionScalarParameter, -900, 450, parameter_name="There", default_value=1.0)}
threads = custom(woven, WOVEN, pins, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
light = node(woven, unreal.MaterialExpressionComponentMask, -350, 0, r=True, g=True, b=True, a=False)
cover = node(woven, unreal.MaterialExpressionComponentMask, -350, 200, r=False, g=False, b=False, a=True)
link(threads, "", light, "")
link(threads, "", cover, "")
wire(shown(woven, light), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
wire(cover, "", unreal.MaterialProperty.MP_OPACITY)
finish(woven)

cloth = fresh("M_Threads")
cloth.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
cloth.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mel.set_material_usage(cloth, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
mel.set_material_usage(cloth, unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS)
# On the cloth as it was sewn, not on the air it walks through.
sewn = node(cloth, unreal.MaterialExpressionVertexInterpolator, -800, 0)
link(node(cloth, unreal.MaterialExpressionPreSkinnedPosition, -1000, 0), "", sewn, "")
veins = custom(cloth, THREADS, {"X": sewn, "R": node(cloth, unreal.MaterialExpressionScalarParameter, -900, 200, parameter_name="Runs", default_value=0.5)},
               unreal.CustomMaterialOutputType.CMOT_FLOAT3)
wire(shown(cloth, veins), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
finish(cloth)

hidden = fresh("M_Hidden")
hidden.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
hidden.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
reads = {"Scene": "PPI_POST_PROCESS_INPUT0", "Stencil": "PPI_CUSTOM_STENCIL", "Own": "PPI_CUSTOM_DEPTH", "All": "PPI_SCENE_DEPTH"}
pins = {name: (node(hidden, unreal.MaterialExpressionSceneTexture, -900, 150 * at, scene_texture_id=getattr(unreal.SceneTextureId, which)), "Color")
        for at, (name, which) in enumerate(reads.items())}
wire(custom(hidden, HIDDEN, pins, unreal.CustomMaterialOutputType.CMOT_FLOAT3), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
finish(hidden)
if lib.does_asset_exist("%s/M_Grey" % HOME):
    lib.delete_asset("%s/M_Grey" % HOME)
unreal.log("SVDONE hiding")
