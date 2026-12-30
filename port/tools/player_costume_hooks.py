"""Add native costume lifecycle/draw hooks to the supplied player sources."""
import sys
from pathlib import Path
from texture_consumer_hooks import transform as consumer_transform


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError('Unexpected Player source: ' + old)
    return text.replace(old, new, 1)


def transform(text, name):
    if name == '_ZN6Player8BehaviorEv.cpp':
        return replace_once(text, 'int Player::Behavior()\n{',
                            'int Player::Behavior()\n{\n    pc_luigi_costume_update(this);')
    if name == '_ZN6Player16CleanupResourcesEv.cpp':
        return replace_once(text, 'int Player::CleanupResources()\n{',
                            'int Player::CleanupResources()\n{\n    pc_luigi_costume_cleanup(this);')
    if name != '_ZN6Player6RenderEv.cpp':
        raise ValueError('Unexpected Player source: ' + name)
    text, _ = consumer_transform(text, name)
    text = replace_once(text, '        char* bodyMdl;',
                        '        char* bodyMdl;\n        Model *costume = nullptr;')
    text = replace_once(text, '            _ZN5Model6RenderEPK7Vector3(bodyMdl, ((char*)this) + 0x80);',
                        '            costume = pc_luigi_costume_model(this, reinterpret_cast<Model *>(bodyMdl));\n'
                        '            char *drawBody = costume ? reinterpret_cast<char *>(costume) : bodyMdl;\n'
                        '            _ZN5Model6RenderEPK7Vector3(drawBody, ((char*)this) + 0x80);')
    text = replace_once(text, '            func_ov002_020e3e00(bodyMdl, ((char*)this) + 0x80, mOpacity);',
                        '            func_ov002_020e3e00(drawBody, ((char*)this) + 0x80, mOpacity);')
    text = replace_once(text, '                    ((VObj*)(char*)unk_154[i])->m14((char*)&mScaleX);',
                        '                    if (!costume) ((VObj*)(char*)unk_154[i])->m14((char*)&mScaleX);')
    text = replace_once(text, '                func_ov002_020e3e00((char*)unk_154[i], ((char*)this) + 0x80, mOpacity);',
                        '                if (!costume) func_ov002_020e3e00((char*)unk_154[i], ((char*)this) + 0x80, mOpacity);')
    return text


if __name__ == '__main__':
    source, output = map(Path, sys.argv[1:])
    text = transform(source.read_text(), source.name)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text('#include "hal/luigi_costume.h"\n' + text)
