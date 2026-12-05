# PC Speaker effects with changing envelopes; never blocks the simulation.
sound_tone:
    cmp byte ptr [sound_on],0
    je st_done
    mov byte ptr [sound_kind],0
    mov byte ptr [speaker_ticks],4
    call sound_program
st_done:
    ret
sound_program:
    push ax
    push bx
    push dx
    mov dx,0x43
    mov al,0xb6
    out dx,al
    mov bx,[sound_pitch]
    mov dx,0x42
    mov al,bl
    out dx,al
    mov al,bh
    out dx,al
    in al,0x61
    or al,3
    out 0x61,al
    pop dx
    pop bx
    pop ax
    ret
sound_off:
    push ax
    in al,0x61
    and al,0xfc
    out 0x61,al
    mov byte ptr [speaker_ticks],0
    pop ax
    ret
sound_tick:
    cmp byte ptr [sound_on],0
    je sound_off
    cmp byte ptr [speaker_ticks],0
    je sk_done
    dec byte ptr [speaker_ticks]
    jz sound_off
    cmp byte ptr [sound_kind],1
    je sk_splash
    cmp byte ptr [sound_kind],2
    je sk_blast
    add word ptr [sound_pitch],650
    jmp sound_program
sk_splash:
    xor word ptr [sound_pitch],0x0555
    add word ptr [sound_pitch],210
    jmp sound_program
sk_blast:
    add word ptr [sound_pitch],930
    xor word ptr [sound_pitch],0x0317
    jmp sound_program
sk_done:
    ret
