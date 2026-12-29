/* Stock's effect list on a send whose page shows its second effect (SendFx.cpp, as send_fx.diff extends it). */
.text
.align 2

/* Replaces R2 = 14; SP += -16; at 8d4e2092 in the call that loads an effect with its default settings,
   8d4e208c(track, effect), just after it saved its registers. A choice taken for the second slot returns 1 from it. */
.global fx_chain_choose_hook
.type fx_chain_choose_hook, STT_FUNC
fx_chain_choose_hook:
    R2 = [FP + 4];
    LINK 20;
    [FP - 4] = R0;
    [FP - 8] = R1;
    CALL fx_chain_choose;
    R2 = R0.B (Z);
    R0 = [FP - 4];
    R1 = [FP - 8];
    UNLINK;
    CC = R2 == 0;
    IF !CC JUMP 1f;
    R2 = 14;
    SP += -16;
    RTS;
1:
    (R7:4, P5:4) = [SP++];
    UNLINK;
    R0 = 1;
    RTS;
.size fx_chain_choose_hook, .-fx_chain_choose_hook

/* Replaces P1 = R0; R0 = [P1 + 24]; at 8d587824, where 8d58781c(track) reads a track's effect. The opening list
   (return address 8c08f664) starts at the second effect instead. */
.global fx_chain_listed_hook
.type fx_chain_listed_hook, STT_FUNC
fx_chain_listed_hook:
    P1 = R0;
    R0 = [P1 + 24];
    R1 = [FP + 4];
    R2.L = 0xf664;
    R2.H = 0x8c08;
    CC = R1 == R2;
    IF !CC JUMP 1f;
    LINK 12;
    CALL fx_chain_listed;
    UNLINK;
1:
    RTS;
.size fx_chain_listed_hook, .-fx_chain_listed_hook
