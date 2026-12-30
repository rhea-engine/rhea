[scene]
format_version=2
type="//rhea/shader"
name="pbr"
code_hlsl="//rhea/shaders/pbr.hlsl"
code_glsl_vs="//rhea/shaders/pbr_vs.glsl"
code_glsl_fs="//rhea/shaders/pbr_fs.glsl"
input="standard"
light_type="vertex"
texture_type="pbr"

material_slots_ps=("ROUGHNESS", "METALLIC", "ALPHA_CUTOFF")
type_roughness="float"
default_roughness=1.0
type_metallic="float"
default_metallic=0.0
type_alpha_cutoff="float"
default_alpha_cutoff=0.5