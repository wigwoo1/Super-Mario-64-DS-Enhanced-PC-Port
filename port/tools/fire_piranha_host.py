"""Connect the fire Piranha behavior to the shared native plant resources."""

def transform(root, text):
    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Fire Piranha source changed: " + old)
        text = text.replace(old, new)
    replace("int daFPkn_c::InitResources()\n{",
            'extern "C" void pc_piranha_resources_init();\nint daFPkn_c::InitResources()\n{\n    pc_piranha_resources_init();')
    replace("    mModelAnim.Render(&size);",
            "    { pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3); mModelAnim.Render(&size); }")
    return '#include "hal/actor_render_probe.h"\n' + text
