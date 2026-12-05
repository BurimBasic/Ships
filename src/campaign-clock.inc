# 36.4Hz presentation clock, 18.2Hz game and BIOS timing. No DOS in IRQs.
frame_clock_init:
    pushf
    cli
    mov byte ptr [frame_timer_ready],1
    mov byte ptr [clock_bios_phase],0
    call install_frame_clock
    popf
    ret
install_frame_clock:
    push ax
    push es
    xor ax,ax
    mov es,ax
    mov word ptr es:[0x20],offset frame_clock_irq
    mov ax,cs
    mov es:[0x22],ax
    mov al,0x36
    out 0x43,al
    xor al,al
    out 0x40,al
    mov al,0x80
    out 0x40,al
    pop es
    pop ax
    ret
frame_clock_irq:
    inc word ptr cs:[frame_clock]
    cmp byte ptr cs:[speaker_ticks],0
    je frame_sound_done
    push ax
    push bx
    push si
    push ds
    push cs
    pop ds
    cld
    call sound_tick
    pop ds
    pop si
    pop bx
    pop ax
frame_sound_done:
    xor byte ptr cs:[clock_bios_phase],1
    jz frame_clock_chain
    push ax
    mov al,0x20
    out 0x20,al
    pop ax
    iret
frame_clock_chain:
    jmp far ptr cs:[old08_off]
frame_clock_shutdown:
    pushf
    cli
    mov byte ptr [frame_timer_ready],0
    call pwm_restore
    popf
    ret
player_view_position:
    mov ax,[player_x]
    mov bx,[player_y]
    cmp byte ptr [frame_timer_ready],0
    je player_view_store
    cmp byte ptr [render_half],0
    jne player_view_store
    add ax,[prev_player_x]
    shr ax,1
    add bx,[prev_player_y]
    shr bx,1
player_view_store:
    mov [view_player_x],ax
    mov [view_player_y],bx
    ret
