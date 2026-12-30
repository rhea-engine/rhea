[scene]
format_version=2
type="//rhea/shader"
name="widget"
code_hlsl="//rhea/shaders/widget.hlsl"
code_glsl_vs="//rhea/shaders/widget_vs.glsl"
code_glsl_fs="//rhea/shaders/widget_fs.glsl"
stencil_test="disabled"
alpha_blending=true
depth_test=false
depth_write=false
cull_mode="none"

material_slots_ps=("BaseColor")
material_slots_vs=("tiling", "scaling")

type_basecolor="color"
default_basecolor=(1.0, 1.0, 1.0, 1.0)

type_tiling="vector2"
default_tiling=(1.0, 1.0)

type_scaling="vector2"
default_scaling=(1.0, 1.0)