#!/usr/bin/env python3
"""Emit build-tree header overlays for host compiler ABI syntax differences."""

import pathlib
import re
import sys


PATTERN = re.compile(r"operator\s+new\s*\(\s*unsigned\s+long\b")
BASE_DTOR = re.compile(r"^[ \t]*extern\s+void\s+_ZN11dScMgBase_cD2Ev\(void\s*\*\);[ \t]*$", re.MULTILINE)


def main() -> int:
    if len(sys.argv) != 4:
        sys.exit("usage: host_headers.py DECOMP_ROOT OUTPUT_DIR STAMP")
    root, output, stamp = map(pathlib.Path, sys.argv[1:])
    include = root / "include"
    count = 0
    headers = {p: p.read_text(encoding="utf-8", errors="replace") for p in include.rglob("*.h")}
    # Quoted nested includes search beside their parent first. Mirror all
    # consumers of the adapted state header so none bypass the host overlay.
    native = {'daSanbo_c.h', 'daBgSnmHed_c.h', 'daBgSnmBdy_c.h', 'dMgState_c.h', 'dMgJump3DMario_c.h', 'daObj_Mip_Key_c.h', 'daObjCannonShutter_c.h',
              'daObjHatenaBlock_c.h', 'daPgBby_c.h', 'daPgRcer_c.h', 'daUdlift_c.h', 'PathLift.h', 'daObjKsWater_c.h', 'daWater_Ring_c.h'}
    while True:
        expanded = native | {p.name for p, text in headers.items() if any(
            '#include "' + name + '"' in text for name in native)}
        if expanded == native: break
        native = expanded
    for source, text in headers.items():
        if not PATTERN.search(text) and not BASE_DTOR.search(text) and source.name not in native:
            continue
        transformed, rewrites = PATTERN.subn("operator new(size_t", text)
        transformed, dtor_rewrites = BASE_DTOR.subn("", transformed)
        if source.name in ('daObjCannonShutter_c.h', 'daObjHatenaBlock_c.h', 'daUdlift_c.h', 'PathLift.h', 'daObjKsWater_c.h'):
            # MSVC does not reuse the two bytes of dBgActor tail padding.
            transformed, tail_rewrites = re.subn(r'(?m)^[ \t]*u8[ \t]+pad_31e\[0x2\];[ \t]*$', '', transformed)
            if tail_rewrites != 1: raise ValueError('Expected one native base-tail padding adjustment: '+source.name)
        if source.name == 'daObj_Mip_Key_c.h':
            transformed = transformed.replace('typedef int (daObj_Mip_Key_c::*MipKeyPMF)();',
                'typedef int (*MipKeyPMF)(daObj_Mip_Key_c *);')
        if source.name == 'decl_common.h':
            for name in ('data_ov072_02122bc4','data_ov072_02121ffc'):
                anchor='extern void*'+name+';'
                if transformed.count(anchor)!=1: raise ValueError('Snowman data declaration changed')
                transformed=transformed.replace(anchor,'extern int '+name+'[2];')
        if source.name == 'daPgRcer_c.h':
            anchor='typedef void (daPgRcer_c::*daPgRcerStateMethod)();'
            if transformed.count(anchor)!=1: raise ValueError('Racing penguin callback layout changed')
            transformed=transformed.replace(anchor,
                'struct daPgRcerStateMethod { int (*call)(daPgRcer_c *); int adjustment; };')
        if source.name in ('daBgSnmHed_c.h','daBgSnmBdy_c.h'):
            cls=source.stem
            anchor=f'typedef int ({cls}::*StateFunc)();'
            if transformed.count(anchor)!=1: raise ValueError('Snowman callback typedef changed')
            transformed=transformed.replace(anchor,f'struct StateFunc {{ int (*call)({cls} *); int adjustment; }};')
        if source.name == 'daSanbo_c.h':
            anchor='typedef void (daSanbo_c::*StateFunc)();'
            if transformed.count(anchor)!=1: raise ValueError('Pokey callback layout changed')
            transformed=transformed.replace(anchor,
                'struct StateFunc { void (*call)(daSanbo_c *); int adjustment; };')
        if source.name == 'daPgBby_c.h':
            anchor='typedef int (daPgBby_c::*StateFunc)();'
            if transformed.count(anchor)!=1: raise ValueError('Baby penguin callback layout changed')
            transformed=transformed.replace(anchor,
                'struct StateFunc { int (*call)(daPgBby_c *); int adjustment; };')
        if source.name == 'daWater_Ring_c.h':
            anchor='''        int (daWater_Ring_c::*init)();
        int (daWater_Ring_c::*execute)();'''
            if transformed.count(anchor)!=1: raise ValueError('Water ring callback layout changed')
            transformed=transformed.replace(anchor,'''        struct Callback { int (*call)(daWater_Ring_c *); int adjustment; };
        Callback init,execute;''')
        if source.name in ('dScMgJump_c.h', 'dScMgJump2_c.h'):
            anchor = 'extern "C" void __cxa_vec_cleanup(void *base, unsigned int count, unsigned int stride,\n                       void (*dtor)(void *));'
            if transformed.count(anchor) != 1: raise ValueError('Jump array cleanup declaration changed')
            transformed = transformed.replace(anchor, 'extern "C" void __cxa_vec_cleanup(void *base, int count, int stride, void *dtor);')
            transformed = transformed.replace('__cxa_vec_cleanup(mArray3, 0x10, 0x24, func_ov006_020eed64);',
                                              '__cxa_vec_cleanup(mArray3, 0x10, 0x24, (void *)func_ov006_020eed64);')
            transformed = transformed.replace('(void (*)(void *))func_ov006_020c6f3c);', '(void *)func_ov006_020c6f3c);')
        if source.name == 'dMgJump3DMario_c.h':
            anchor = 'typedef void (dMgJump3DMario_c::*Jump3DState)();'
            if transformed.count(anchor) != 1: raise ValueError('Jump 3D character state typedef changed')
            transformed = '#include "ntr/minigame_callback.h"\n' + transformed.replace(anchor, 'typedef PcMinigameCallback<> Jump3DState;')
        if source.name == 'dMgState_c.h':
            anchor = 'typedef void (dMgState_c::*Callback)();'
            if transformed.count(anchor) != 1: raise ValueError('Minigame callback typedef changed')
            transformed = '#include "ntr/minigame_callback.h"\n' + transformed.replace(anchor, 'typedef PcMinigameCallback<> Callback;')
        if rewrites or dtor_rewrites or source.name in native:
            transformed = "#include <stddef.h>\n" + transformed
            target = output / source.relative_to(include)
            target.parent.mkdir(parents=True, exist_ok=True)
            if not target.exists() or target.read_text(encoding="utf-8") != transformed:
                target.write_text(transformed, encoding="utf-8")
            count += 1
    stamp.parent.mkdir(parents=True, exist_ok=True)
    stamp.write_text(f"generated {count} host header overlays\n", encoding="ascii")
    print(f"host headers: {count} build-only ABI header overlays generated")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

