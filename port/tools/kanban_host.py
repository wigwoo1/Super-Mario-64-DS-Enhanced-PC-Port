"""Bind the recovered wall-sign actor to native resource and collision APIs."""
import re
import struct


def transform(root, text):
    config = (root/'config/arm9/overlays/ov085/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', config)[1], 16)
    image = (root/'extracted/overlays/overlay_0085.bin').read_bytes()
    def read(fmt, address):
        return struct.unpack_from(fmt, image, address-base)
    if read('<IHHIiiii', 0x021303dc) != (0x0212f244,183,166,2,0x60000,0x300000,0x1000000,0):
        raise ValueError('Wall-sign profile changed')
    offset = read('<iii', 0x0212f29c)
    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError('Wall-sign source anchor changed: '+old)
        text = text.replace(old,new,1)
    start = text.index('struct KanbanModelFilePtr : SharedFilePtr {')
    end = text.index('};',start)+2
    text = text[:start]+'struct KanbanModelFilePtr : SharedFilePtr { u32 words[2]; };'+text[end:]
    replace('KanbanModelFilePtr data_ov085_02130858(1140);',
            'KanbanModelFilePtr data_ov085_02130858{};')
    replace('extern struct Vector3 data_ov085_0212f29c;',
            'static Vector3 data_ov085_0212f29c = {'+','.join(map(str,offset))+'};')
    replace('  void* file = Model::LoadFile(data_ov085_02130858);',
            '''  static const bool ready=[] {
      data_ov085_02130858.Construct(1140); return true;
  }();
  (void)ready;
  void* file = Model::LoadFile(data_ov085_02130858);''')
    replace('int daObjKanban_c::Render()\n{',
            'int daObjKanban_c::Render()\n{\n    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);')
    replace('    Player *tgt = mTalkingPlayer;',
            '''    Player *tgt = mTalkingPlayer;
    if(tgt && std::getenv("SM64DS_PC_KANBAN_TRACE") && ntr::rt_frame()%60==0)
        std::fprintf(stderr,"[native wall sign] talk tick=%llu state=%u talk=%d angle=%d raw_angle=%d player=%d,%d,%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(mState),
            int(tgt->GetTalkState()),int(tgt->mAngleY),
            int(*(short *)((char *)tgt+0x8e)),tgt->mPosX,tgt->mPosY,tgt->mPosZ);''')
    replace('tgt->ShowMessage2(*this, (unsigned int)mMessageID, &mine, 0, 1);',
            '''if(std::getenv("SM64DS_PC_KANBAN_TRACE"))
                        std::fprintf(stderr,"[native wall sign] message tick=%llu uid=%u id=%d\\n",
                            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),int(mMessageID));
                    tgt->ShowMessage2(*this, (unsigned int)mMessageID, &mine, 0, 1);''')
    # The host C++ base layout differs from the cartridge layout. Use the
    # constructed member so collision processing sees its valid vtable.
    replace('(((char*)this) + 0x320, ((char*)this),',
            '((char *)&mdCcAcPos_c, (char *)this,')
    text='#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n'+text
    return text
