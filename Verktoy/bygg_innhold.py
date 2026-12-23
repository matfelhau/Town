"""Lager materialene og det tomme kartet. Trygt å kjøre flere ganger.

UnrealEditor-Cmd.exe Gardsspill.uproject -run=pythonscript -script="<full sti>/Verktoy/bygg_innhold.py" -AllowCommandletRendering -unattended
"""
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
KART = "/Game/Kart/Dal"


def material(navn, blanding=None, modell=None, tosidig=False, glod=0.0, ru=0.9, lys_gjennom=0.0, spekulaer=0.15):
    sti = "/Game/Materialer/" + navn
    if eal.does_asset_exist(sti):
        eal.delete_asset(sti)
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(navn, "/Game/Materialer", unreal.Material, unreal.MaterialFactoryNew())
    if blanding:
        m.set_editor_property("blend_mode", blanding)
    if modell:
        m.set_editor_property("shading_model", modell)
    m.set_editor_property("two_sided", tosidig)
    t = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
    t.set_editor_property("parameter_name", "Bilde")
    t.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
    mel.connect_material_property(t, "RGB", MP.MP_BASE_COLOR)

    def tall(v, y):
        k = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -400, y)
        k.set_editor_property("r", v)
        return k

    def gange(v, y):
        g = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, y)
        mel.connect_material_expressions(t, "RGB", g, "A")
        mel.connect_material_expressions(tall(v, y + 60), "", g, "B")
        return g

    mel.connect_material_property(tall(ru, 200), "", MP.MP_ROUGHNESS)
    mel.connect_material_property(tall(spekulaer, 260), "", MP.MP_SPECULAR)
    if blanding:
        mel.connect_material_property(t, "A", MP.MP_OPACITY_MASK)
    if glod:
        mel.connect_material_property(gange(glod, 400), "", MP.MP_EMISSIVE_COLOR)
    if lys_gjennom:
        mel.connect_material_property(gange(lys_gjennom, 550), "", MP.MP_SUBSURFACE_COLOR)
    if tosidig:  # normalene er satt med vilje og skal ikke snus på baksiden
        s = mel.create_material_expression(m, unreal.MaterialExpressionTwoSidedSign, -700, 700)
        a = mel.create_material_expression(m, unreal.MaterialExpressionAppendVector, -400, 700)
        n = mel.create_material_expression(m, unreal.MaterialExpressionConstant2Vector, -700, 800)
        mel.connect_material_expressions(n, "", a, "A")
        mel.connect_material_expressions(s, "", a, "B")
        mel.connect_material_property(a, "", MP.MP_NORMAL)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)


MASKE = unreal.BlendMode.BLEND_MASKED
material("M_Fast")
material("M_Figur", MASKE, tosidig=True, glod=0.12)
material("M_Blad", MASKE, unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, True, lys_gjennom=0.5)
material("M_Glod", glod=6.0)
material("M_Vann", ru=0.12, spekulaer=0.6)

nivaa = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not eal.does_asset_exist(KART):
    nivaa.new_level(KART)
    nivaa.save_current_level()
unreal.log("INNHOLD FERDIG")
