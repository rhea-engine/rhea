[scene]
type="//meworla/shader"
name="pbr"
code_hlsl="//rhea/shaders/pbr.hlsl"
code_glsl_vs="//rhea/shaders/pbr_vs.glsl"
code_glsl_fs="//rhea/shaders/pbr_fs.glsl"
input="standard"
light_type="vertex"
material_slots_ps=("ROUGHNESS", "METALLIC", "ALPHA_CUTOFF")
texture_type="pbr"
