"""Unlit inverted hull, attached to animated keeper pieces by the LAN renderer."""
import unreal as u
folder='/Game/Art/Gameplay/Garden'
name='M_KeeperEdge'
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
mat=lib.load_asset(folder+'/'+name) if lib.does_asset_exist(folder+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
ed.delete_all_material_expressions(mat)
def node(kind,x,y,**props):
    n=ed.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in props.items(): n.set_editor_property(k,v)
    return n
color=node('VectorParameter',-400,-300,parameter_name='SeatTint',default_value=u.LinearColor(8000.,3800.,500.,1.))
normal=node('VertexNormalWS',-600,100)
amount=node('ScalarParameter',-600,260,parameter_name='EdgeWidth',default_value=7.)
mul=node('Multiply',-290,100)
assert ed.connect_material_expressions(normal,'',mul,'A')
assert ed.connect_material_expressions(amount,'',mul,'B')
assert ed.connect_material_property(mul,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
assert ed.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
ed.recompile_material(mat)
assert lib.save_loaded_asset(mat,False)
