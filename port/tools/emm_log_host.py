"""Native resource bindings for the original EMM_LOG actor."""
import struct
from battlefield_platform_host import lazy_handles, observe

def transform(root,text):
    text=text.replace('s32 daObjEmmLog_c::','int daObjEmmLog_c::')
    image=(root/'extracted/overlays/overlay_0052.bin').read_bytes()
    base=0x021111a0
    if struct.unpack_from('<IHHIiiii',image,0x021124fc-base)!=(0x02111410,174,16,2,-0x500000,0x600000,0x4000000,0):
        raise ValueError('EMM_LOG original profile changed')
    if struct.unpack_from('<III',image,0x021124d4-base)!=(0x02112680,0x02112688,0x0211ba2c):
        raise ValueError('EMM_LOG original resource bundle changed')
    surface=(root/'extracted/overlays/overlay_0064.bin').read_bytes()
    off=0x0211ba2c-0x02115ee0
    magic,size,count=struct.unpack_from('<4sHH',surface,off)
    if magic!=b'CLPS' or size!=8 or count<1 or count>32:
        raise ValueError('EMM_LOG original collision surface changed')
    raw=surface[off:off+8+count*8]
    text=lazy_handles(text,('EmmLogModelFilePtr','EmmLogCollisionFilePtr'))
    anchor='extern daObjEmmLog_c_Resources data_ov052_021124d4;'
    assert text.count(anchor)==1
    binding='extern EmmLogModelFilePtr data_ov052_02112680;\nextern EmmLogCollisionFilePtr data_ov052_02112688;\nalignas(4) static unsigned char pc_emm_log_surface[] = {BYTES};\ndaObjEmmLog_c_Resources data_ov052_021124d4 = {\n    &data_ov052_02112680,&data_ov052_02112688,\n    reinterpret_cast<CLPS_Block *>(pc_emm_log_surface)\n};'
    text=text.replace(anchor,binding.replace('BYTES',','.join(map(str,raw))))
    anchor='int daObjEmmLog_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    static const bool ready=[] {\n        data_ov052_02112680.Construct(1507);\n        data_ov052_02112688.Construct(1508);\n        return true;\n    }();\n    (void)ready;\n')
    return observe(text,'daObjEmmLog_c','base_y,amplitude,phase',
                   ['mBasePosY','mBobAmplitude','mBobPhase'])
