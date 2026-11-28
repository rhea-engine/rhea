[scene]
type="//meworla/shader"
name="pbr_skeletal"
code_hlsl_vs="//rhea/shaders/skeletal.hlsl"
code_hlsl_fs="//rhea/shaders/pbr.hlsl"
code_glsl_vs="//rhea/shaders/skeletal_vs.glsl"
code_glsl_fs="//rhea/shaders/pbr_fs.glsl"
input="skeletal"
light_type="vertex"
material_slots_ps=("ROUGHNESS", "METALLIC", "ALPHA_CUTOFF")
texture_type="pbr"
