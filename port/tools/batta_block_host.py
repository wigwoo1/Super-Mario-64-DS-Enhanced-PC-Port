"""Adapt the recovered BATTA_BLOCK state table to the host calling convention."""

STATES = (
    ("func_ov080_0212509c", "func_ov080_0212500c"),
    ("func_ov080_02124fec", "func_ov080_02124edc"),
    ("func_ov080_02124eb0", "func_ov080_02124e60"),
)


def transform(text):
    anchor = "void daBttBk_c::OnTurnIntoEgg(Player &player)\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    if (std::getenv("SM64DS_PC_TEST_BATTA_TRACE"))
        std::fprintf(stderr, "[batta egg] uid=%u\\n", unsigned(uniqueID));
''', 1)
    anchor = "    if (mWithMeshClsn.JustHitGround()) {"
    assert text.count(anchor) == 1
    text = text.replace(anchor, '''
    if (std::getenv("SM64DS_PC_TEST_BATTA_TRACE")) {
        static unsigned samples = 0;
        if (samples < 12 || mWithMeshClsn.JustHitGround()) {
            if (samples++ < 100)
                std::fprintf(stderr, "[batta motion] uid=%u y=%d speed=%d hit=%d\\n",
                    unsigned(uniqueID), int(mPosY), int(mVertSpeed), int(mWithMeshClsn.JustHitGround()));
        }
    }
''' + anchor, 1)
    anchor = "int daBttBk_c::InitResources()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    if (std::getenv("SM64DS_PC_TEST_BATTA_TRACE"))
        std::fprintf(stderr, "[batta init] uid=%u\\n", unsigned(uniqueID));
''', 1)
    anchor = "mStateRow = (char *)data_ov080_0212847c + (i << 4);"
    assert text.count(anchor) == 1
    text = text.replace(anchor, '''
    if (std::getenv("SM64DS_PC_TEST_BATTA_TRACE"))
        std::fprintf(stderr, "[batta state] uid=%u state=%d\\n", unsigned(uniqueID), i);
    ''' + anchor, 1)
    old = "typedef int (daBttBk_c::*daBttBk_StateFn)();"
    assert text.count(old) == 1
    text = text.replace(old, "typedef int (*daBttBk_StateFn)(daBttBk_c *);", 1)
    for method, column in (("func_ov080_021250c8", 1), ("func_ov080_02125104", 0)):
        start = text.index(f"void daBttBk_c::{method}()\n{{")
        end = text.index("\n}", start) + 2
        text = text[:start] + (
            f"void daBttBk_c::{method}()\n{{\n"
            f"    ((daBttBk_StateRow *)mStateRow)->" + ("update" if column else "enter") +
            "(this);\n}"
        ) + text[end:]
    old = "mStateRow = (char *)data_ov080_0212847c + (i << 4);"
    assert text.count(old) == 1
    text = text.replace(old, "mStateRow = (char *)&data_ov080_0212847c[i];", 1)
    start = text.index("daBttBk_StateRow data_ov080_0212847c[3] = {")
    wrappers = "".join(
        f"static int pc_batta_state_{i}(daBttBk_c *self) {{ return self->{method}(); }}\n"
        for i, method in enumerate(method for pair in STATES for method in pair)
    )
    table = "daBttBk_StateRow data_ov080_0212847c[3] = {\n" + "".join(
        f"    {{ &pc_batta_state_{i*2}, &pc_batta_state_{i*2+1} }},\n"
        for i in range(3)
    ) + "};"
    end = text.index("};", start) + 2
    text = text[:start] + wrappers + table + text[end:]
    return '#include <cstdio>\n#include <cstdlib>\n' + text
