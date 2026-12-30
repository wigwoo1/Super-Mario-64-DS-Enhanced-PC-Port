struct E17 { char _f0[4]; int f4; char _rest[0x24 - 8]; };
extern struct E17 data_020a1154[];
#if defined(SM64DS_PLATFORM_PC)
#ifdef __cplusplus
extern "C" {
#endif
int *pc_local_touch_sample(void);
#ifdef __cplusplus
}
#endif
#endif
int *func_0203dabc(int idx) {
#if defined(SM64DS_PLATFORM_PC)
    // Player zero is the local host. Other slots retain their wireless records.
    if (idx == 0) return pc_local_touch_sample();
#endif
    return &data_020a1154[idx].f4;
}
