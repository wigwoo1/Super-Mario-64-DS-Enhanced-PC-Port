"""Host resource lifetime adapters for Tiny-Huge Island's lids and water."""
import re

CONFIG = {
 'daObjTdFuta_c': (('TdFutaModelFilePtr','data_ov032_02113ad4',0x6b5),
                     ('TdFutaClsnFileHandle','data_ov032_02113acc',0x6b6)),
 'daObjTtFuta_c': (('TtFutaModelFilePtr','data_ov033_021124c8',1733),
                     ('TtFutaCollisionFilePtr','data_ov033_021124c0',1734)),
 'daObjTdWater_c': (('TdWaterModelFilePtr','data_ov032_02113afc',0x6b7),
                      ('TdWaterClsnFileHandle','data_ov032_02113af4',0x6b8)),
 'daObjTtWater_c': (('TtWaterModelFilePtr','data_ov033_021124f0',1735),
                      ('TtWaterCollisionFilePtr','data_ov033_021124e8',1736)),
}

def transform(text, cls):
    for kind, symbol, file_id in CONFIG[cls]:
        pattern=rf'{kind}\(unsigned int (\w+)\) \{{ pc_sharedfile_handle_construct\(this, \1\); \}}'
        text,n=re.subn(pattern,lambda m:f'{kind}(unsigned int {m[1]}) {{ words[0]={m[1]}; words[1]=0; }}',text)
        assert n==1,kind
        old=f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old)==1,kind
        text=text.replace(old,f'~{kind}() {{}}',1)
    anchor=re.search(r'(?:s32|int) '+cls+r'::InitResources\(\)\s*\{',text)
    assert anchor,cls
    fn='pc_resources_'+cls
    text=text[:anchor.end()]+'\n    '+fn+'();'+text[anchor.end():]
    text='extern "C" void '+fn+'();\n'+text
    text+='\nextern "C" void '+fn+'() {\n    static bool ready=false;\n    if(ready)return;\n'
    for kind,symbol,file_id in CONFIG[cls]:
        text+=f'    {symbol}.Construct({file_id});\n'
    text+='    ready=true;\n}\n'
    if cls=='daObjTtFuta_c':
        old='int *v = (int *)(((char *)&other) + 0x5c);'
        assert text.count(old)==1
        text=text.replace(old,'int *v = (int *)&other.mPosX;',1)
    return text
