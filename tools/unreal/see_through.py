"""Let cloth and leaves give way where they hang between the camera and the figure it follows. Run
once inside the editor, by .ci/run_unreal_script.sh, over the content repository's materials.

A camera under an awning has nowhere to go: pulled in, it stands in the figure's neck; left alone,
it sees nothing but awning. So the awning opens, in a soft-edged round of one size on the screen.
Its shadow stays whole. The place of the figure is the game's to say (SvPawn.cpp).
"""
import unreal

HOME = "/Game/World/Mat"
CODE = """float3 way = F.xyz - C; float far = length(way); way /= max(far, 1.0);
float t = dot(X - C, way); float aside = length(X - C - way * t);
float open = smoothstep(150.0, 95.0, aside * far / max(t, 1.0)) * step(1.0, t) * smoothstep(far - 25.0, far - 60.0, t);
float grain = frac(52.9829189 * frac(dot(P.xy + 5.588238 * View.StateFrameIndexMod8, float2(0.06711056, 0.00583715))));
return open > grain ? 0.0 : 1.0;"""

lib, mel = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def collection():
    path = HOME + "/SeeThrough"
    if lib.does_asset_exist(path):
        return unreal.load_asset(path)
    made = tools.create_asset("SeeThrough", HOME, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    figure = unreal.CollectionVectorParameter()
    figure.set_editor_property("parameter_name", "Figure")
    # Until a figure is followed, somewhere nobody looks from.
    figure.set_editor_property("default_value", unreal.LinearColor(0, 0, -1000000, 0))
    made.set_editor_property("vector_parameters", [figure])
    lib.save_loaded_asset(made)
    return made


def open_up(name, figure):
    material = unreal.load_asset(HOME + "/" + name)
    if material.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_MASKED:
        return "already"
    node = lambda kind, y: mel.create_material_expression(material, kind, -1500, y)
    place = node(unreal.MaterialExpressionCollectionParameter, 2000)
    place.set_editor_property("collection", figure)
    place.set_editor_property("parameter_name", "Figure")
    pins = {"X": node(unreal.MaterialExpressionWorldPosition, 2150), "C": node(unreal.MaterialExpressionCameraPositionWS, 2300),
            "P": node(unreal.MaterialExpressionPixelPosition, 2450) if hasattr(unreal, "MaterialExpressionPixelPosition")
            else node(unreal.MaterialExpressionScreenPosition, 2450), "F": place}
    hole = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -1100, 2150)
    inputs = []
    for pin in pins:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", pin)
        inputs.append(entry)
    hole.set_editor_property("inputs", inputs)
    hole.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    hole.set_editor_property("code", CODE)
    for pin, source in pins.items():
        output = "PixelPosition" if isinstance(source, unreal.MaterialExpressionScreenPosition) else ""
        if not mel.connect_material_expressions(source, output, hole, pin):
            raise RuntimeError("%s: %s is not connected" % (name, pin))
    whole = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -1100, 2400)
    whole.set_editor_property("r", 1.0)
    shadow = mel.create_material_expression(material, unreal.MaterialExpressionShadowReplace, -800, 2200)
    wired = mel.connect_material_expressions(hole, "", shadow, "Default") and mel.connect_material_expressions(whole, "", shadow, "Shadow")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    if not wired or not mel.connect_material_property(shadow, "", unreal.MaterialProperty.MP_OPACITY_MASK):
        raise RuntimeError("%s: the opening is not connected" % name)
    mel.recompile_material(material)
    lib.save_loaded_asset(material)
    return "opened"


unreal.log("SVDONE " + ", ".join("%s %s" % (name, open_up(name, collection())) for name in ("M_Cloth", "M_Leaf")))
