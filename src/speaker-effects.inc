sound_program:
    push ax
    push bx
    mov al,0xb6
    out 0x43,al
    mov bx,[sound_pitch]
    mov al,bl
    out 0x42,al
    mov al,bh
    out 0x42,al
    in al,0x61
    or al,3
    out 0x61,al
    pop bx
    pop ax
    ret
sound_off:
    mov byte ptr [speaker_ticks],0
    mov byte ptr [sfx_priority],0
speaker_gate_off:
    push ax
    in al,0x61
    and al,0xfc
    out 0x61,al
    pop ax
    ret
sound_tick:
    cmp byte ptr [speaker_ticks],0
    je sound_tick_done
    cmp byte ptr [sound_on],0
    je sound_off
    inc word ptr [sfx_steps]
    dec byte ptr [speaker_ticks]
    jz sound_off
    mov si,[sfx_ptr]
    lodsw
    mov [sfx_ptr],si
    test ax,ax
    jz speaker_gate_off
    mov [sound_pitch],ax
    call sound_program
sound_tick_done:
    ret

