# Short PIT2 envelopes on the existing 36.4Hz IRQ: no new high-rate timer.
sfx_ptr: .word 0
sfx_priority: .byte 0
sfx_steps: .word 0
sound_event:
    push ax
    push bx
    push dx
    push si
    pushf
    cli
    cmp byte ptr [sound_on],0
    je sfx_event_done
    cmp byte ptr [voice_active],0
    jne sfx_event_done
    cmp al,8
    ja sfx_event_done
    xor ah,ah
    mov bx,ax
    shl bx,1
    shl bx,1
    mov dl,[sfx_table+bx+3]
    cmp byte ptr [speaker_ticks],0
    je sfx_accept
    cmp dl,[sfx_priority]
    jbe sfx_event_done
sfx_accept:
    mov [sfx_priority],dl
    mov ax,[sfx_table+bx]
    mov [sfx_ptr],ax
    mov al,[sfx_table+bx+2]
    inc al
    mov [speaker_ticks],al
    mov byte ptr [morse_active],0
    mov word ptr [morse_cooldown],5400
    call sound_tick
sfx_event_done:
    popf
    pop si
    pop dx
    pop bx
    pop ax
    ret

# AX/BX source position, DL effect. Distant events stay silent.
sound_at:
    push ax
    push bx
    sub ax,[camera_x]
    cmp ax,-32
    jl sfx_at_done
    cmp ax,288
    jg sfx_at_done
    sub bx,[camera_y]
    cmp bx,-32
    jl sfx_at_done
    cmp bx,224
    jg sfx_at_done
    mov al,dl
    call sound_event
sfx_at_done:
    pop bx
    pop ax
    ret
sfx_table:
 .word sfx_gun
 .byte 4,1
 .word sfx_heavy
 .byte 5,1
 .word sfx_splash
 .byte 6,0
 .word sfx_hit
 .byte 5,2
 .word sfx_rock
 .byte 5,2
 .word sfx_blast
 .byte 8,3
 .word sfx_rocket
 .byte 5,2
 .word sfx_mine
 .byte 4,1
 .word sfx_pickup
 .byte 3,2
sfx_gun: .word 1326,3780,7457,0
sfx_heavy: .word 2652,5966,9943,14915,0
sfx_splash: .word 2100,3300,0,4800,7000,0
sfx_hit: .word 1100,2300,0,4300,0
sfx_rock: .word 1800,0,3500,6400,0
sfx_blast: .word 4200,2100,7300,5100,11000,0,14000,0
sfx_rocket: .word 8500,5600,3700,2400,0
sfx_mine: .word 3800,0,7600,0
sfx_pickup: .word 2280,1810,0
