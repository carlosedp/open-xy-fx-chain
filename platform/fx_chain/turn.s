/* Replaces R0 = 0; P1 = 4; at 8d51f204, in the note stock takes of a moved encoder (8d51f1fc). Its two callers are the
   SDK's click hook and the encoder dispatcher 8c0b5c0c, which keeps the event in R6 and is about to offer the turn to
   the page on top. P5 holds the encoder; the caller's return address is in this function's frame, above [FP]. */
.text
.align 2
.global fx_chain_turn_hook
.type fx_chain_turn_hook, STT_FUNC
fx_chain_turn_hook:
    LINK 12;
    R0 = P5;
    R1 = R6;
    R2 = [FP];
    R2 += 4;
    CALL fx_chain_moved;
    UNLINK;
    R0 = 0;
    P1 = 4;
    RTS;
.size fx_chain_turn_hook, .-fx_chain_turn_hook
