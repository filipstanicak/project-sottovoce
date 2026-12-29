"""The smoke of Cinderfall: one ball the smoke is marched through, /Game/Fx/M_Smoke.

Run once inside the editor, by .ci/run_unreal_script.sh. Drawn on the inside of the ball, so that it
is there for a camera that stands in it too; it ends where the street or a figure is. Where, how
wide, how thick and how old is the game's to say (SvMatch.cpp).
"""
import unreal

HOME = "/Game/Fx"
CODE = """struct Grain {
	float hash(float3 p) { p = frac(p * 0.3183099 + 0.1); p *= 17.0; return frac(p.x * p.y * p.z * (p.x + p.y + p.z)); }
	float value(float3 x) {
		float3 i = floor(x), f = frac(x); f = f * f * (3.0 - 2.0 * f);
		return lerp(lerp(lerp(hash(i), hash(i + float3(1,0,0)), f.x), lerp(hash(i + float3(0,1,0)), hash(i + float3(1,1,0)), f.x), f.y),
			lerp(lerp(hash(i + float3(0,0,1)), hash(i + float3(1,0,1)), f.x), lerp(hash(i + float3(0,1,1)), hash(i + float3(1,1,1)), f.x), f.y), f.z);
	}
	float thick(float3 p, float age) {
		float3 q = p * 3.1 + float3(0.0, 0.0, -age * 0.35);
		float n = 0.55 * value(q) + 0.28 * value(q * 2.1 + age * 0.12) + 0.17 * value(q * 4.3 - age * 0.2);
		float edge = 1.0 - dot(p * float3(1.0, 1.0, 1.35), p * float3(1.0, 1.0, 1.35));
		return saturate(edge * 1.5 + n * 1.7 - 0.95);
	}
} grain;
if (S > 0.0) return float4(0, 0, 0, 0);
float3 eye = (C - B.xyz) / B.w;
float3 ray = X - C; float far = length(ray); ray /= far;
float b = dot(eye, ray), c = dot(eye, eye) - 1.0, h = b * b - c;
if (h <= 0.0) return float4(0, 0, 0, 0);
h = sqrt(h);
float near = max(-b - h, 0.0), last = min(-b + h, D * far / P / B.w);
if (last <= near) return float4(0, 0, 0, 0);
const int steps = 20;
float stride = (last - near) / steps;
float at = near + stride * frac(52.9829189 * frac(dot(V.xy + 5.588238 * View.StateFrameIndexMod8, float2(0.06711056, 0.00583715))));
float through = 1.0, lit = 0.0;
for (int i = 0; i < steps; ++i) {
	float3 p = eye + ray * at;
	// Whoever threw it may act in it, so it stands back from the camera and its figure.
	float d = grain.thick(p, T) * smoothstep(150.0, 480.0, at * B.w);
	if (d > 0.0) {
		float above = grain.thick(p + float3(0.10, -0.08, 0.20), T);
		float taken = 1.0 - exp(-d * K * stride);
		lit += through * taken * lerp(0.45, 1.0, exp(-above * 2.2));
		through *= 1.0 - taken;
	}
	at += stride;
}
float all = 1.0 - through;
return float4((lit / max(all, 0.001)).xxx, all);"""

lib, mel = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
if lib.does_asset_exist(HOME + "/M_Smoke"):
    lib.delete_asset(HOME + "/M_Smoke")
smoke = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Smoke", HOME, unreal.Material, unreal.MaterialFactoryNew())
smoke.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
smoke.set_editor_property("two_sided", True)
smoke.set_editor_property("disable_depth_test", True)
smoke.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)


def node(kind, y, **has):
    made = mel.create_material_expression(smoke, kind, -900, y)
    for name, value in has.items():
        made.set_editor_property(name, value)
    return made


pins = {
    "X": node(unreal.MaterialExpressionWorldPosition, 0),
    "C": node(unreal.MaterialExpressionCameraPositionWS, 120),
    "B": node(unreal.MaterialExpressionVectorParameter, 240, parameter_name="Ball", default_value=unreal.LinearColor(0, 0, 0, 500)),
    "D": node(unreal.MaterialExpressionSceneDepth, 400),
    "P": node(unreal.MaterialExpressionPixelDepth, 520),
    "S": node(unreal.MaterialExpressionTwoSidedSign, 640),
    "V": node(unreal.MaterialExpressionScreenPosition, 760),
    "K": node(unreal.MaterialExpressionScalarParameter, 880, parameter_name="Thick", default_value=6.0),
    "T": node(unreal.MaterialExpressionScalarParameter, 1000, parameter_name="Age", default_value=0.0),
}
march = mel.create_material_expression(smoke, unreal.MaterialExpressionCustom, -500, 300)
inputs = []
for pin in pins:
    entry = unreal.CustomInput()
    entry.set_editor_property("input_name", pin)
    inputs.append(entry)
march.set_editor_property("inputs", inputs)
march.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
march.set_editor_property("code", CODE)
for pin, source in pins.items():
    output = {"V": "PixelPosition", "B": "RGBA"}.get(pin, "")
    if not mel.connect_material_expressions(source, output, march, pin):
        raise RuntimeError("%s is not connected" % pin)


def masked(y, **channels):
    mask = mel.create_material_expression(smoke, unreal.MaterialExpressionComponentMask, -250, y)
    for channel in "rgba":
        mask.set_editor_property(channel, channel in channels)
    mel.connect_material_expressions(march, "", mask, "")
    return mask


tint = mel.create_material_expression(smoke, unreal.MaterialExpressionConstant3Vector, -250, 500)
tint.set_editor_property("constant", unreal.LinearColor(0.92, 0.86, 0.78, 1))
colour = mel.create_material_expression(smoke, unreal.MaterialExpressionMultiply, -80, 300)
mel.connect_material_expressions(masked(300, r=1, g=1, b=1), "", colour, "A")
mel.connect_material_expressions(tint, "", colour, "B")
dull = mel.create_material_expression(smoke, unreal.MaterialExpressionConstant, -250, 700)
dull.set_editor_property("r", 0.0)
wired = mel.connect_material_property(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)
wired &= mel.connect_material_property(masked(420, a=1), "", unreal.MaterialProperty.MP_OPACITY)
wired &= mel.connect_material_property(dull, "", unreal.MaterialProperty.MP_SPECULAR)
if not wired:
    raise RuntimeError("the smoke is not connected")
mel.recompile_material(smoke)
lib.save_loaded_asset(smoke)
unreal.log("SVDONE smoke")
