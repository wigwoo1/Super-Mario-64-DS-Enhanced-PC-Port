"""Bind the original fortress billboard's model handle on the PC host."""


def transform(text):
    def once(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Billboard source anchor changed: " + old[:70])
        text = text.replace(old, new, 1)

    start = text.index("struct BkBillboardModelFilePtr :")
    end = text.index('extern "C" {', start)
    text = text[:start] + "struct BkBillboardModelFilePtr : SharedFilePtr { u32 words[2]; };\n" + text[end:]
    once("BkBillboardModelFilePtr data_ov015_02114960(1416);",
         'extern "C" { BkBillboardModelFilePtr data_ov015_02114960={}; }')
    once("s32 daObjBkBillboard_c::InitResources()\n{",
         """s32 daObjBkBillboard_c::InitResources()
{
    static const bool ready=[] {
        data_ov015_02114960.Construct(1416);
        return true;
    }();
    (void)ready;""")
    once("s32 daObjBkBillboard_c::Render()\n{",
         """s32 daObjBkBillboard_c::Render()
{
    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);""")
    return '#include "hal/actor_render_probe.h"\n' + text
