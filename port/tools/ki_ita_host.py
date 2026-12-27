"""Bind the original Jolly Roger Bay floating board's resources on PC."""


def transform(text):
    start = text.index("struct KiItaModelFilePtr :")
    end = text.index("struct KiItaSpawnInfo", start)
    text = text[:start] + """struct KiItaModelFilePtr : SharedFilePtr { u32 words[2]; };
struct KiItaCollisionFilePtr : SharedFilePtr { u32 words[2]; };
""" + text[end:]
    old = 'extern "C" {\nextern daObjFloatBoard_c_Resources data_ov016_02114b8c;\n}'
    assert text.count(old) == 1
    text = text.replace(old, """struct CLPS_Block;
extern "C" { extern CLPS_Block data_ov016_02113bec; }""")
    old = """int daObjKi_Ita_c::InitResources()
{
    return func_ov002_020b5e58(&data_ov016_02114b8c);
}"""
    assert text.count(old) == 1
    text = text.replace(old, """int daObjKi_Ita_c::InitResources()
{
    static KiItaModelFilePtr model={};
    static KiItaCollisionFilePtr collision={};
    static daObjFloatBoard_c_Resources resources={&model,&collision,&data_ov016_02113bec};
    static const bool ready=[] { model.Construct(1601); collision.Construct(1602); return true; }();
    (void)ready;
    return func_ov002_020b5e58(&resources);
}""")
    for old in ("KiItaModelFilePtr data_ov016_02114e44(1601);",
                "KiItaCollisionFilePtr data_ov016_02114e4c(1602);"):
        assert text.count(old) == 1
        text = text.replace(old, "")
    return text
