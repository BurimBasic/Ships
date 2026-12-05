# Recorded English phrases, 4500 Hz. Idle timer remains the BIOS 18.2 Hz clock.
# SB uses DMA; machines without SB use PIT2 one-shot PWM under a bounded IRQ0.
voice_active: .byte 0
voice_queue: .byte 0xff
voice_id: .byte 0
voice_cooldown: .word 0
base_cooldown: .word 0
tactic_cooldown: .word 0
hit_cooldown: .word 0
boss_said: .byte 0
voice_ptr: .word 0
voice_left: .word 0
voice_amp: .byte 128
delta3_steps: .byte -32,-12,-4,-1,1,4,12,32
voice_bios_acc: .word 0
old08_off: .word 0
old08_seg: .word 0
oldsb_off: .word 0
oldsb_seg: .word 0
sb_base: .word 0
sb_irq: .byte 7
sb_dma: .byte 1
pcm_seg: .word 0
old_pic: .byte 0
audio_force_pc: .byte 0
audio_ready: .byte 0
voice_samples: .word 0
voice_requests: .word 0
morse_cooldown: .word 2700
morse_active: .byte 0
morse_index: .byte 0
morse_delay: .byte 0
morse_phase: .byte 0
morse_code: .byte 3,1,3,1,3,3,1,3,0

audio_init:
    mov ax,0x3508
    int 0x21
    mov [old08_off],bx
    mov [old08_seg],es
    mov byte ptr [audio_ready],1
    cmp byte ptr [audio_force_pc],0
    jne audio_init_pc
    call read_blaster_env
    mov bx,0x220
    call detect_sb
    jc sb_detected
    mov bx,0x240
    call detect_sb
    jnc audio_init_pc
sb_detected:
    mov [sb_base],bx
    mov bx,0x2000
    mov ah,0x48
    int 0x21
    jc sb_no_memory
    add ax,0x0fff
    and ax,0xf000
    mov [pcm_seg],ax
    call decode_voice_pack
    xor ax,ax
    mov al,[sb_irq]
    add al,8
    mov ah,0x35
    int 0x21
    mov [oldsb_off],bx
    mov [oldsb_seg],es
    mov al,[sb_irq]
    add al,8
    mov ah,0x25
    mov dx,offset sb_interrupt
    int 0x21
    in al,0x21
    mov [old_pic],al
    ret
sb_no_memory:
    mov word ptr [sb_base],0
audio_init_pc:
    mov bx,0x800
    mov ah,0x48
    int 0x21
    jc audio_pcm_failed
    mov [pcm_seg],ax
    call decode_voice_pack
    ret
audio_pcm_failed:
    mov byte ptr [audio_ready],0
audio_init_done:
    ret

# BLASTER I and D are read from the DOS environment; no IRQ/DMA guessing on a configured card.
read_blaster_env:
    push es
    push si
    push di
    mov ax,[0x2c]
    mov es,ax
    xor di,di
env_next:
    cmp byte ptr es:[di],0
    je env_done
    cmp word ptr es:[di],0x4c42
    jne env_skip
    cmp word ptr es:[di+2],0x5341
    jne env_skip
    cmp word ptr es:[di+4],0x4554
    jne env_skip
    cmp word ptr es:[di+6],0x3d52
    jne env_skip
    add di,8
env_parse:
    mov al,es:[di]
    test al,al
    jz env_done
    and al,0xdf
    cmp al,'I'
    jne env_dma
    mov al,es:[di+1]
    sub al,'0'
    cmp al,2
    jb env_parse_next
    cmp al,7
    ja env_parse_next
    mov [sb_irq],al
env_dma:
    cmp al,'D'
    jne env_parse_next
    mov al,es:[di+1]
    sub al,'0'
    cmp al,1
    je env_store_dma
    cmp al,3
    jne env_parse_next
env_store_dma:
    mov [sb_dma],al
env_parse_next:
    inc di
    jmp env_parse
env_skip:
    cmp byte ptr es:[di],0
    je env_string_end
    inc di
    jmp env_skip
env_string_end:
    inc di
    jmp env_next
env_done:
    pop di
    pop si
    pop es
    ret

detect_sb:
    push ax
    push cx
    push dx
    mov dx,bx
    add dx,6
    mov al,1
    out dx,al
    mov cx,64
sb_reset_delay:
    in al,0x61
    loop sb_reset_delay
    xor al,al
    out dx,al
    mov cx,4096
sb_reset_poll:
    mov dx,bx
    add dx,0x0e
    in al,dx
    test al,0x80
    jnz sb_reset_reply
    loop sb_reset_poll
    clc
    jmp sb_reset_done
sb_reset_reply:
    sub dx,4
    in al,dx
    cmp al,0xaa
    je sb_reset_ok
    loop sb_reset_poll
    clc
    jmp sb_reset_done
sb_reset_ok:
    stc
sb_reset_done:
    pop dx
    pop cx
    pop ax
    ret

decode_voice_pack:
    push es
    mov ax,[pcm_seg]
    mov es,ax
    mov bp,offset voice_table
    mov si,7
decode_phrase:
    mov bx,[bp]
    mov cx,[bp+2]
    mov di,[bp+4]
    mov dh,128
    mov dl,0x80
    call decode_delta3
    add bp,6
    dec si
    jnz decode_phrase
    pop es
    ret
decode_delta3:
decode_sample:
    push cx
    mov cx,3
    xor ah,ah
decode_bit:
    shl ah,1
    mov al,[bx]
    test al,dl
    jz decode_bit_zero
    or ah,1
decode_bit_zero:
    shr dl,1
    jnz decode_bit_next
    mov dl,0x80
    inc bx
decode_bit_next:
    loop decode_bit
    push bx
    mov bl,ah
    xor bh,bh
    mov al,[delta3_steps+bx]
    pop bx
    add dh,al
    mov al,dh
    stosb
    pop cx
    loop decode_sample
    ret

# Request IDs: laugh, base, screen, scout, flank, assault. No constant chatter.
voice_request:
    push ax
    push bx
    cmp byte ptr [sound_on],0
    je voice_request_done
    cmp al,6
    je voice_hit_request
    cmp al,0
    jne voice_not_boss
    cmp byte ptr [boss_said],0
    jne voice_request_done
    mov byte ptr [boss_said],1
    jmp voice_enqueue
voice_not_boss:
    cmp al,1
    jne voice_tactic
    cmp word ptr [base_cooldown],0
    jne voice_request_done
    mov word ptr [base_cooldown],540
    jmp voice_priority
voice_tactic:
    cmp word ptr [tactic_cooldown],0
    jne voice_request_done
    mov word ptr [tactic_cooldown],900
voice_priority:
    cmp byte ptr [voice_queue],0xff
    je voice_enqueue
    cmp al,[voice_queue]
    jae voice_request_done
voice_enqueue:
    cmp al,1
    ja voice_keep_global_cooldown
    mov word ptr [voice_cooldown],0
voice_keep_global_cooldown:
    mov [voice_queue],al
    inc word ptr [voice_requests]
voice_request_done:
    pop bx
    pop ax
    ret
voice_hit_request:
    cmp word ptr [hit_cooldown],0
    jne voice_request_done
    cmp byte ptr [voice_active],0
    jne voice_request_done
    cmp byte ptr [voice_queue],0xff
    jne voice_request_done
    mov word ptr [hit_cooldown],36
    mov byte ptr [voice_queue],6
    inc word ptr [voice_requests]
    jmp voice_request_done

audio_tick:
    cmp word ptr [hit_cooldown],0
    je audio_hit_cd_done
    dec word ptr [hit_cooldown]
audio_hit_cd_done:
    cmp word ptr [voice_cooldown],0
    je audio_base_cd
    dec word ptr [voice_cooldown]
audio_base_cd:
    cmp word ptr [base_cooldown],0
    je audio_tactic_cd
    dec word ptr [base_cooldown]
audio_tactic_cd:
    cmp word ptr [tactic_cooldown],0
    je audio_voice_queue
    dec word ptr [tactic_cooldown]
audio_voice_queue:
    cmp byte ptr [voice_active],0
    jne audio_tick_done
    cmp byte ptr [voice_queue],0xff
    je audio_no_voice
    cmp byte ptr [voice_queue],6
    je audio_play_queued
    cmp word ptr [voice_cooldown],0
    jne audio_no_voice
audio_play_queued:
    cmp byte ptr [audio_ready],0
    je audio_no_voice
    mov al,[voice_queue]
    mov byte ptr [voice_queue],0xff
    call voice_play
    cmp byte ptr [voice_id],6
    je audio_tick_done
    mov word ptr [voice_cooldown],360
    ret
audio_no_voice:
    call morse_tick
audio_tick_done:
    ret

voice_play:
    cmp byte ptr [sound_on],0
    je voice_play_done
    push ax
    push bx
    push cx
    push dx
    push di
    push es
    mov byte ptr [morse_active],0
    call sound_off
    xor ah,ah
    mov [voice_id],al
    mov bx,ax
    shl ax,1
    add bx,ax
    shl bx,1
    add bx,offset voice_table
    mov ax,[bx+4]
    mov [voice_ptr],ax
    mov [pwm_fetch+1],ax
    mov ax,[bx+2]
    mov [voice_left],ax
    mov byte ptr [voice_amp],128
    mov byte ptr [voice_active],1
    cmp word ptr [sb_base],0
    jne voice_dma
    cli
    xor ax,ax
    mov es,ax
    mov word ptr es:[0x20],offset pwm_interrupt
    mov ax,cs
    mov es:[0x22],ax
    mov al,0x90
    out 0x43,al
    in al,0x61
    or al,3
    out 0x61,al
    mov word ptr [voice_bios_acc],0
    mov al,0x36
    out 0x43,al
    mov ax,265
    out 0x40,al
    mov al,ah
    out 0x40,al
    sti
    jmp voice_play_pop
voice_dma:
    mov di,bx
    mov al,[sb_dma]
    or al,4
    out 0x0a,al
    xor al,al
    out 0x0c,al
    mov al,[sb_dma]
    or al,0x48
    out 0x0b,al
    xor dx,dx
    mov dl,[sb_dma]
    shl dx,1
    mov ax,[di+4]
    out dx,al
    mov al,ah
    out dx,al
    mov dx,0x83
    cmp byte ptr [sb_dma],1
    je voice_dma_page
    dec dx
voice_dma_page:
    mov ax,[pcm_seg]
    mov cl,12
    shr ax,cl
    out dx,al
    xor dx,dx
    mov dl,[sb_dma]
    shl dx,1
    inc dx
    mov ax,[voice_left]
    dec ax
    out dx,al
    mov al,ah
    out dx,al
    mov al,[sb_dma]
    out 0x0a,al
    mov al,1
    mov cl,[sb_irq]
    shl al,cl
    not al
    mov ah,al
    in al,0x21
    and al,ah
    out 0x21,al
    mov al,0xd1
    call dsp_write
    mov al,0x40
    call dsp_write
    mov al,34
    call dsp_write
    mov al,0x14
    call dsp_write
    mov ax,[voice_left]
    dec ax
    push ax
    call dsp_write
    pop ax
    mov al,ah
    call dsp_write
voice_play_pop:
    pop es
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
voice_play_done:
    ret

dsp_write:
    push ax
    push cx
    push dx
    mov ah,al
    mov dx,[sb_base]
    add dx,0x0c
    mov cx,128
dsp_write_wait:
    in al,dx
    test al,0x80
    jz dsp_write_ready
    loop dsp_write_wait
dsp_write_ready:
    mov al,ah
    out dx,al
    pop dx
    pop cx
    pop ax
    ret

pwm_interrupt:
    push ax
    push ds
    mov ds,cs:[pcm_seg]
# IRQ entry flushes the 8088 prefetch queue. The absolute operand is advanced
# after each sample, avoiding a saved index register and two segment switches.
pwm_fetch:
    mov al,byte ptr [0]
    mov ah,al
pwm_output:
    in al,0x61
    and al,0xfe
    out 0x61,al
    mov al,ah
    out 0x42,al
    in al,0x61
    or al,1
    out 0x61,al
    inc word ptr cs:[pwm_fetch+1]
pwm_pointer_ready:
    inc word ptr cs:[voice_samples]
    dec word ptr cs:[voice_left]
    jnz pwm_clock
    push cs
    pop ds
    call pwm_restore
pwm_clock:
    add word ptr cs:[frame_phase],530
    jnc pwm_frame_ready
    inc word ptr cs:[frame_clock]
pwm_frame_ready:
    add word ptr cs:[voice_bios_acc],265
    jc pwm_chain
    mov al,0x20
    out 0x20,al
    pop ds
    pop ax
    iret
pwm_chain:
    pop ds
    pop ax
    jmp far ptr cs:[old08_off]

pwm_restore:
    mov byte ptr [voice_active],0
    cmp byte ptr [frame_timer_ready],0
    je pwm_restore_bios
    call install_frame_clock
    jmp pwm_silence
pwm_restore_bios:
    mov al,0x36
    out 0x43,al
    xor al,al
    out 0x40,al
    out 0x40,al
    in al,0x61
    and al,0xfc
    out 0x61,al
    push ds
    xor ax,ax
    mov ds,ax
    mov ax,cs:[old08_off]
    mov [0x20],ax
    mov ax,cs:[old08_seg]
    mov [0x22],ax
    pop ds
    ret
pwm_silence:
    in al,0x61
    and al,0xfc
    out 0x61,al
    ret

sb_interrupt:
    push ax
    push dx
    mov dx,cs:[sb_base]
    add dx,0x0e
    in al,dx
    mov byte ptr cs:[voice_active],0
    mov al,0x20
    out 0x20,al
    pop dx
    pop ax
    iret

voice_stop:
    cmp byte ptr [voice_active],0
    je voice_stop_done
    push ax
    cmp word ptr [sb_base],0
    jne voice_stop_sb
    pushf
    cli
    call pwm_restore
    popf
    jmp voice_stop_pop
voice_stop_sb:
    mov al,0xd0
    call dsp_write
    mov byte ptr [voice_active],0
voice_stop_pop:
    pop ax
voice_stop_done:
    mov byte ptr [voice_queue],0xff
    ret
audio_shutdown:
    call voice_stop
    call sound_off
    cmp word ptr [sb_base],0
    je audio_shutdown_done
    mov al,[old_pic]
    out 0x21,al
    mov al,[sb_irq]
    add al,8
    mov ah,0x25
    push ds
    mov dx,[oldsb_off]
    mov bx,[oldsb_seg]
    mov ds,bx
    int 0x21
    pop ds
audio_shutdown_done:
    ret

.include "src/speaker-effects.inc"

morse_tick:
    cmp byte ptr [sound_on],0
    je morse_done
    cmp byte ptr [morse_active],0
    jne morse_advance
    cmp word ptr [morse_cooldown],0
    je morse_begin
    dec word ptr [morse_cooldown]
    ret
morse_begin:
    cmp word ptr [turret_target],0
    jne morse_done
    cmp byte ptr [speaker_ticks],0
    jne morse_done
    mov word ptr [morse_cooldown],5400
    mov byte ptr [morse_active],1
    mov byte ptr [morse_index],0
    mov byte ptr [morse_delay],0
    mov byte ptr [morse_phase],0
morse_advance:
    cmp byte ptr [morse_delay],0
    je morse_next
    dec byte ptr [morse_delay]
    ret
morse_next:
    cmp byte ptr [morse_phase],0
    je morse_mark
    call sound_off
    mov byte ptr [morse_delay],0
    cmp byte ptr [morse_index],4
    jne morse_gap_ready
    mov byte ptr [morse_delay],2
morse_gap_ready:
    mov byte ptr [morse_phase],0
    ret
morse_mark:
    push bx
    xor bx,bx
    mov bl,[morse_index]
    mov al,[morse_code+bx]
    test al,al
    jz morse_end
    dec al
    mov [morse_delay],al
    mov byte ptr [morse_phase],1
    inc byte ptr [morse_index]
    mov word ptr [sound_pitch],3977
    call sound_program
    pop bx
    ret
morse_end:
    mov byte ptr [morse_active],0
    pop bx
morse_done:
    ret
