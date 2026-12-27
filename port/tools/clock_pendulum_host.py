"""Adapt the original clock pendulum's shared model handle for the PC host."""


def transform(text):
    def once(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError("Clock pendulum source anchor changed: " + old[:60])
        text = text.replace(old, new, 1)

    once("ClockHurikoModelFilePtr(unsigned int fileID) { pc_sharedfile_handle_construct(this, fileID); }",
         "ClockHurikoModelFilePtr(u32 fileID) { words[0] = fileID; words[1] = 0; }")
    once("~ClockHurikoModelFilePtr() { pc_sharedfile_handle_destroy(this); }", "~ClockHurikoModelFilePtr() {}")
    anchor = "s32 daObjClockHuriko_c::InitResources()\n{"
    once(anchor, anchor + """
    static const bool ready = [] {
        data_ov013_02112280.Construct(0x5b3);
        return true;
    }();
    (void)ready;""")
    once("ClockHurikoModelFilePtr data_ov013_02112280(0x5b3);",
         "ClockHurikoModelFilePtr data_ov013_02112280(0);")
    anchor = "s32 daObjClockHuriko_c::Behavior()\n{"
    once(anchor, anchor + """
    if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_CLOCK_PENDULUM_TRACE")) {
        static unsigned calls = 0;
        if ((calls++ % 30) == 0)
            std::fprintf(stderr, "[native clock painting pendulum] uid=%u angle=%d speed=%d mode=%d\\n",
                unsigned(uniqueID), int(mAngleZ), int(mAngSpeed), int(data_02092110[0]));
    }""")
    return '#include <cstdio>\n#include <cstdlib>\n' + text
