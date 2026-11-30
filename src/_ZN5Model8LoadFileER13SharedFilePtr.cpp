//cpp
// @symbol _ZN5Model8LoadFileER13SharedFilePtr
#include "Model.h"
#if defined(SM64DS_PLATFORM_PC)
#include <stdio.h>
#endif

struct SharedFilePtr {
    u16 fileID;      /* 0x00 */
    u8 numRefs;      /* 0x02 */
    char pad;        /* 0x03 */
    void *filePtr;   /* 0x04 */

    void LoadFile();                 /* 0x0201285c */
    void ReallocateModelFile();      /* 0x020129cc */
};

void *Model::LoadFile(SharedFilePtr &ptr)
{
    void *filePtr;
    const u8 oldRefs = ptr.numRefs;
    void *oldFilePtr = ptr.filePtr;
    ptr.LoadFile();
    filePtr = ptr.filePtr;
#if defined(SM64DS_PLATFORM_PC)
    if (ptr.fileID == 0x044d && filePtr != 0) {
        BMD_File *bmd = (BMD_File *)filePtr;
        fprintf(stderr, "[key model load] handle=%04x refs=%u->%u ptr=%p old=%p header=%08x/%08x/%08x/%08x/%08x/%08x/%08x/%08x\n",
                ptr.fileID, oldRefs, ptr.numRefs, filePtr, oldFilePtr,
                bmd->scaleShift, bmd->numBones, (unsigned int)bmd->bones,
                bmd->numDisplayListGroups, (unsigned int)bmd->displayListGroups,
                bmd->numTextures, (unsigned int)bmd->textures,
                bmd->numPalettes);
    }
#endif
    if (ptr.numRefs == 1 && filePtr != 0) {
        UpdateFileOffsets(*(BMD_File *)filePtr);
        AddToCommonModelDataArr(*(BMD_File *)filePtr);
        ptr.ReallocateModelFile();
    }
    return filePtr;
}
