"""What says where one can hide and whether one does: /Game/Fx/M_Net and /Game/Fx/M_Grey.

Run once inside the editor, by .ci/run_unreal_script.sh. The net is a decal, so it lies on steps and
paving alike: a faint honeycomb in the world's own places, so that a net under people who walk does
not drag its pattern along. The grey is laid over a figure and lit as the figure is.
"""
import unreal

HOME = "/Game/Fx"
# Cells and lines in centimetres, as BlendCues draws them in the Godot build.
NET = """float2 s = float2(1.0, 1.7320508);
float2 p = X.xy / 45.0;
float2 a = p - s * floor(p / s) - s * 0.5;
float2 q = p - s * 0.5;
float2 b = q - s * floor(q / s) - s * 0.5;
float2 g = abs(dot(a, a) < dot(b, b) ? a : b);
float edge = 0.5 - max(dot(g, float2(0.5, 0.8660254)), g.x);
float soft = max(fwidth(edge), 0.004);
float line_ = 1.0 - smoothstep(0.022, 0.022 + soft, edge);
float halo = 1.0 - smoothstep(0.0, 0.13, edge);
float rim = 1.0 - smoothstep(0.62, 1.0, length(U - 0.5) * 2.0);
float lit = 0.40 * line_, dark = 0.20 * (halo - line_ * halo);
float all = max(lit, dark);
return float4((lit / max(all, 0.0001)).xxx, all * rim * T);"""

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


def finish(material):
    mel.recompile_material(material)
    lib.save_loaded_asset(material)


net = fresh("M_Net")
net.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
net.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
pins = {"X": node(net, unreal.MaterialExpressionWorldPosition, -900, 0),
        "U": node(net, unreal.MaterialExpressionTextureCoordinate, -900, 150),
        "T": node(net, unreal.MaterialExpressionScalarParameter, -900, 300, parameter_name="There", default_value=1.0)}
comb = node(net, unreal.MaterialExpressionCustom, -550, 100)
inputs = []
for pin in pins:
    entry = unreal.CustomInput()
    entry.set_editor_property("input_name", pin)
    inputs.append(entry)
comb.set_editor_property("inputs", inputs)
comb.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
comb.set_editor_property("code", NET)
for pin, source in pins.items():
    if not mel.connect_material_expressions(source, "", comb, pin):
        raise RuntimeError("%s is not connected" % pin)
colour = node(net, unreal.MaterialExpressionComponentMask, -250, 0, r=True, g=True, b=True, a=False)
cover = node(net, unreal.MaterialExpressionComponentMask, -250, 200, r=False, g=False, b=False, a=True)
mel.connect_material_expressions(comb, "", colour, "")
mel.connect_material_expressions(comb, "", cover, "")
wire(colour, "", unreal.MaterialProperty.MP_BASE_COLOR)
wire(cover, "", unreal.MaterialProperty.MP_OPACITY)
wire(node(net, unreal.MaterialExpressionConstant, -250, 400, r=0.8), "", unreal.MaterialProperty.MP_ROUGHNESS)
finish(net)

grey = fresh("M_Grey")
grey.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
grey.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
mel.set_material_usage(grey, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
mel.set_material_usage(grey, unreal.MaterialUsage.MATUSAGE_MORPH_TARGETS)
wire(node(grey, unreal.MaterialExpressionConstant3Vector, -300, 0, constant=unreal.LinearColor(0.27, 0.28, 0.29, 1)), "", unreal.MaterialProperty.MP_BASE_COLOR)
wire(node(grey, unreal.MaterialExpressionConstant, -300, 200, r=0.26), "", unreal.MaterialProperty.MP_OPACITY)
wire(node(grey, unreal.MaterialExpressionConstant, -300, 300, r=1.0), "", unreal.MaterialProperty.MP_ROUGHNESS)
wire(node(grey, unreal.MaterialExpressionConstant, -300, 400, r=0.0), "", unreal.MaterialProperty.MP_SPECULAR)
finish(grey)
unreal.log("SVDONE hiding")
