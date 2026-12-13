import unreal as u
from pathlib import Path
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
folder = "/Game/Flight"
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
(root/"Saved").mkdir(exist_ok=True)
if not assets.does_directory_exist(folder):
    assets.make_directory(folder)
def assign(obj, **fields):
    for k, v in fields.items():
        obj.set_editor_property(k, v)
    return obj
def texture(filename, data=False):
    key = Path(filename).stem
    path = folder + "/" + key
    if not assets.does_asset_exist(path):
        task = assign(u.AssetImportTask(), filename=str(root / "Art" / filename), destination_path=folder, automated=True, save=True, replace_existing=True)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not tex:
        raise RuntimeError(filename)
    assign(tex, compression_settings=u.TextureCompressionSettings.TC_DEFAULT, srgb=not data, address_x=u.TextureAddress.TA_WRAP, address_y=u.TextureAddress.TA_CLAMP)
    if not assets.save_loaded_asset(tex, False):
        raise RuntimeError("Texture save failed: "+filename)
    return tex
def node(cls, **args):
    return assign(edit.create_material_expression(mat, cls, -500, 0), **args)
def wire(a, b, slot):
    if not edit.connect_material_expressions(a, "", b, slot):
        raise RuntimeError("Connection " + slot)
def output(a, prop):
    if not edit.connect_material_property(a, "", prop):
        raise RuntimeError(str(prop))
def scalar(name, value):
    return node(u.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)
def begin(name, unlit, double=False):
    global mat
    path = folder + "/" + name
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    edit.delete_all_material_expressions(mat)
    assign(mat, two_sided=double, shading_model=u.MaterialShadingModel.MSM_UNLIT if unlit else u.MaterialShadingModel.MSM_DEFAULT_LIT)
def finish():
    edit.layout_material_expressions(mat)
    edit.recompile_material(mat)
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError("Material save failed")
def celestial(name, maps):
    begin(name, True, True)
    names = {"uv":node(u.MaterialExpressionTextureCoordinate), "Eye":node(u.MaterialExpressionCameraVectorWS), "Sol":node(u.MaterialExpressionVectorParameter, parameter_name="Sol",default_value=u.LinearColor(-.48,.8,.36,1)), "Quality":scalar("Quality",2.)}
    if name == "Planet":
        names.update({"NormalW":node(u.MaterialExpressionPixelNormalWS), "Clock":scalar("Clock",0.), "Rays":scalar("Rays",1.)})
    for key, filename, data in maps:
        t = texture(filename,data)
        names[key]=node(u.MaterialExpressionTextureObject,texture=t,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if data else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    pins=[assign(u.CustomInput(), input_name=k) for k in names]
    expr=node(u.MaterialExpressionCustom, description=name, code=(root/"Tools"/(name+".hlsl")).read_text(encoding="utf-8"), inputs=pins, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    for k,v in names.items():
        wire(v,expr,k)
    output(expr,u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish()
celestial("Planet",[("Terrain","terrain.png",True),("Land","land.png",True),("Atlas","earth_nasa.jpg",False),("Dust","clouds.png",True)])
celestial("Sky",[("SkyMap","StarAtlas.png",False)])
for name,metal,rough,glow in [("Hull",.36,.34,.047),("Alloy",.81,.235,.055),("Silicon",.55,.24,.14),("Lamp",0.,.5,3.8)]:
    begin(name,False,True)
    color=node(u.MaterialExpressionVertexColor)
    output(color,u.MaterialProperty.MP_BASE_COLOR)
    output(scalar("Metal",metal),u.MaterialProperty.MP_METALLIC)
    output(scalar("Roughness",rough),u.MaterialProperty.MP_ROUGHNESS)
    emission=node(u.MaterialExpressionMultiply)
    wire(color,emission,"A")
    wire(scalar("Glow",glow),emission,"B")
    output(emission,u.MaterialProperty.MP_EMISSIVE_COLOR)
    finish()
for name in ["Hull","Alloy","Silicon","Lamp","Sky","Planet","terrain","land","clouds","earth_nasa","StarAtlas"]:
    if not (root/"Content"/"Flight"/(name+".uasset")).is_file():
        raise RuntimeError("Missing cooked input: "+name)
(root/"Saved"/"ArtReady.txt").write_text("Flight 0.0.1",encoding="utf-8")
