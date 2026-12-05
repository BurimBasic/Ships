sfx_demo_start: .word 0
sfx_demo_last: .word 0
sfx_demo_next: .word 0
sfx_demo_index: .byte 0
sfx_demo_frames: .word 0
sfx_demo_result: .space 14
sfx_demo_file: .asciz "SFX.BIN"
sfx_capture_start:
    call frame_alloc
    mov byte ptr [audio_force_pc],1
    call audio_init
    call video_mode
    mov byte ptr [level],1
    call level_init
    mov byte ptr [voice_queue],0xff
    mov word ptr [morse_cooldown],0xffff
    mov byte ptr [key_state+0x20],1
    call render_frame
    call hud_static
    call hud_update
    call frame_clock_init
    call read_bios_tick
    mov [sfx_demo_start],ax
    mov [sfx_demo_last],ax
sfx_demo_loop:
    call read_bios_tick
    sub ax,[sfx_demo_start]
    cmp ax,54
    jae sfx_demo_done
    cmp ax,[sfx_demo_next]
    jb sfx_demo_game
    cmp byte ptr [sfx_demo_index],9
    jae sfx_demo_game
    mov al,[sfx_demo_index]
    call sound_event
    inc byte ptr [sfx_demo_index]
    add word ptr [sfx_demo_next],6
sfx_demo_game:
    call read_bios_tick
    cmp ax,[sfx_demo_last]
    je sfx_demo_loop
    mov [sfx_demo_last],ax
    call player_physics
    call camera_tick
    call render_frame
    inc word ptr [tick_count]
    inc word ptr [sfx_demo_frames]
    jmp sfx_demo_loop
sfx_demo_done:
    mov [sfx_demo_result+8],ax
    mov ax,[frame_clock]
    mov [sfx_demo_result],ax
    mov ax,[tick_count]
    mov [sfx_demo_result+2],ax
    mov al,[sfx_demo_index]
    mov [sfx_demo_result+4],al
    mov al,[speaker_ticks]
    mov [sfx_demo_result+5],al
    mov ax,[sfx_steps]
    mov [sfx_demo_result+6],ax
    mov ax,[player_x]
    mov [sfx_demo_result+10],ax
    mov ax,[sfx_demo_frames]
    mov [sfx_demo_result+12],ax
    call audio_shutdown
    call frame_clock_shutdown
    mov dx,offset sfx_demo_file
    mov si,offset sfx_demo_result
    mov cx,14
    call write_blob
    jmp diagnostic_exit
