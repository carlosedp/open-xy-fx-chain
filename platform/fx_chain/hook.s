/* Replaces CALL (P1); P2 = [FP - 0x24]; at 8d50f6c8 in the send call 8d50f594. R0-R2 hold the effect object,
   left and right; the fourth argument, the parameters, is at the caller's [SP + 0xc]. */
.text
.align 2
.global fx_chain_hook
.type fx_chain_hook, STT_FUNC
fx_chain_hook:
    LINK 16;
    R3 = [FP + 0x14];
    [SP + 0xc] = R3;
    CALL fx_chain_process;
    UNLINK;
    P2 = [FP - 0x24];
    RTS;
.size fx_chain_hook, .-fx_chain_hook

/* Replaces P5 += 5; R2 = [P5]; at 8d5b144e, where the audio processor unpacks a global parameter message: the ID is
   at P5 - 1, the value at P5. A message of the control link returns to 8d5b1462, past stock's setter. Any other
   returns to 8d5b1452 with P5 and R2 as stock left them; stock sets R0 and R1 next. */
.global fx_chain_receive_hook
.type fx_chain_receive_hook, STT_FUNC
fx_chain_receive_hook:
    P5 += 5;
    LINK 12;
    R0 = B[P5 + -1] (Z);
    R1 = [P5];
    CALL fx_chain_take;
    UNLINK;
    R0 = R0.B (Z);
    CC = R0 == 0;
    R2 = [P5];
    IF CC JUMP 1f;
    R0 = RETS;
    R0 += 16;
    RETS = R0;
1:
    RTS;
.size fx_chain_receive_hook, .-fx_chain_receive_hook
