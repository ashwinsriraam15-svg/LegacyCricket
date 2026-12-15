"""Unreal editor Python. Generate missing assets only."""
import unreal as u
from pathlib import Path
src=Path(__file__).resolve().parents[1]/'Saved/Human'
folder='/Game/Athletes'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
def prop(x,**kwargs):
    for k,v in kwargs.items():x.set_editor_property(k,v)
    return x
if not lib.does_asset_exist(folder+'/M_Kit'):
    mat=tools.create_asset('M_Kit',folder,u.Material,u.MaterialFactoryNew())
    prop(mat,used_with_skeletal_mesh=True)
    ed=u.MaterialEditingLibrary
    for name,cls,value,pin in [('Tint',u.MaterialExpressionVectorParameter,u.LinearColor(1,1,1,1),u.MaterialProperty.MP_BASE_COLOR),
            ('Rough',u.MaterialExpressionScalarParameter,.62,u.MaterialProperty.MP_ROUGHNESS),
            ('Metal',u.MaterialExpressionScalarParameter,0.,u.MaterialProperty.MP_METALLIC)]:
        x=prop(ed.create_material_expression(mat,cls,-400,0),parameter_name=name,default_value=value)
        assert ed.connect_material_property(x,'',pin)
    ed.recompile_material(mat)
    lib.save_loaded_asset(mat)
shared=folder+'/SK_Field_Skeleton'
skeleton=lib.load_asset(shared) if lib.does_asset_exist(shared) else None
for name in ['SK_Field','SK_Bat','SK_Keeper']:
    path=folder+'/'+name
    created=not lib.does_asset_exist(path)
    if created:
        opt=prop(u.FbxImportUI(),automated_import_should_detect_type=False,import_mesh=True,
            import_as_skeletal=True,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,
            create_physics_asset=False,import_animations=False,import_materials=False,import_textures=False)
        prop(opt.skeletal_mesh_import_data,convert_scene=False,import_uniform_scale=1.,
            normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        if skeleton: prop(opt,skeleton=skeleton)
        task=prop(u.AssetImportTask(),filename=str(src/(name+'.fbx')),destination_path=folder,
            destination_name=name,automated=True,replace_existing=False,save=True,options=opt,factory=u.FbxFactory())
        tools.import_asset_tasks([task])
        u.log('ASSET '+str(task.imported_object_paths))
    mesh=lib.load_asset(path)
    if not mesh: raise RuntimeError(path)
    skeleton=mesh.skeleton
    if not skeleton: raise RuntimeError('No skeleton')
    if created: lib.save_loaded_asset(skeleton,False)
    u.log('MESH '+str(mesh.get_bounds())+' '+str([str(m.material_slot_name) for m in mesh.materials]))
    sub=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    if created and sub.get_lod_count(mesh)<2:
        u.log('LOD '+str(sub.regenerate_lod(mesh,2)))
        lib.save_loaded_asset(mesh)
u.log('ATHLETE_READY')

