command_start:
    push cs
    pop ds
    cld
    mov dx,offset cmd_banner
    mov ah,9
    int 0x21
    cmp byte ptr [0x82],'/'
    jne command_live
    mov al,[0x83]
    and al,0xdf
    cmp al,'T'
    je command_tests
    cmp al,'V'
    je command_visual
    cmp al,'A'
    je command_auto_capture
    cmp al,'P'
    je command_benchmark
command_live:
    call command_alloc
    mov ax,0x3509
    int 0x21
    mov [old09_off],bx
    mov [old09_seg],es
    mov dx,offset command_keyboard
    mov ax,0x2509
    int 0x21
    mov ax,4
    int 0x10
    mov dx,0x3d9
    mov al,0x21
    out dx,al
    call command_init
    call command_render
    call command_timer_init
    call command_read_tick
    mov [last_tick],ax
command_loop:
    cmp byte ptr [key_pressed+1],0
    jne command_exit
    cmp byte ptr [key_state+1],0
    jne command_exit
    call command_read_tick
    cmp ax,[last_tick]
    je command_loop
    mov [last_tick],ax
    call command_controls
    call command_tick
    call command_hud
    call command_render
    jmp command_loop
command_exit:
    call sound_off
    call command_timer_stop
    push ds
    mov dx,[old09_off]
    mov ax,[old09_seg]
    mov ds,ax
    mov ax,0x2509
    int 0x21
    pop ds
    mov ax,3
    int 0x10
    mov ax,0x4c00
    int 0x21
command_alloc:
    push es
    mov ax,cs
    mov es,ax
    mov bx,0x1000
    mov ah,0x4a
    int 0x21
    jc command_memory_fail
    mov bx,0x400
    mov ah,0x48
    int 0x21
    jc command_memory_fail
    mov [frame_seg],ax
    mov bx,0x400
    mov ah,0x48
    int 0x21
    jc command_memory_fail
    mov [backdrop_seg],ax
    pop es
    ret
command_memory_fail:
    mov ax,0x4c02
    int 0x21
command_init:
    call sound_off
    xor bx,bx
    mov bl,[cmd_level]
    dec bx
    mov al,[cmd_level_goals+bx]
    mov [cmd_goal],al
    mov byte ptr [cmd_morse_pos],0
    push ds
    pop es
    mov di,offset key_pressed
    mov cx,128
    xor al,al
    rep stosb
    mov di,offset cmd_enemies
    mov cx,4*CE_SIZE+12*CS_SIZE+8*8
    xor al,al
    rep stosb
    mov di,offset cmd_hud_cache
    mov cx,123
    mov al,255
    rep stosb
    mov byte ptr [cmd_hud_hp],255
    mov byte ptr [cmd_cinema_cached],255
    mov byte ptr [cmd_cinema_angle],4
    mov di,offset cmd_cinema_hits
    mov cx,32
    xor al,al
    rep stosb
    mov word ptr [cmd_scope_cell],0
    mov word ptr [cmd_scope_grid_cache],0x8000
    mov word ptr [cmd_reach_cache_x],0x8000
    mov byte ptr [cmd_reach_cache_weapon],255
    mov word ptr [tick_count],0
    mov word ptr [cmd_bb_x],416
    mov byte ptr [cmd_bb_dir],1
    mov byte ptr [cmd_move_clock],0
    mov word ptr [cmd_wave_phase],0
    mov byte ptr [cmd_hull],36
    mov byte ptr [cmd_sunk],0
    mov byte ptr [cmd_spawned],0
    mov word ptr [cmd_spawn_wait],18
    mov byte ptr [cmd_state],0
    mov byte ptr [cmd_radar_phase],0
    mov byte ptr [cmd_sel_x],6
    mov byte ptr [cmd_sel_y],1
    mov byte ptr [cmd_weapon],0
    mov word ptr [cmd_reload],0
    mov word ptr [cmd_reload+2],0
    mov word ptr [cmd_reload+4],0
    mov word ptr [cmd_fire_counts],0
    mov word ptr [cmd_fire_counts+2],0
    mov word ptr [cmd_fire_counts+4],0
    mov byte ptr [cmd_message],14
    mov word ptr [cmd_message_life],126
    mov al,[cmd_level]
    call command_two_digits
    mov word ptr [cmd_msg14+11],ax
    mov byte ptr [cmd_launch_age],0
    mov ax,[backdrop_seg]
    mov es,ax
    xor di,di
    mov si,offset command_background
    mov cx,16384
    call command_unpack
    mov ax,[backdrop_seg]
    mov [draw_seg],ax
    call command_labels
    mov byte ptr [cmd_full_frame],1
    call command_order
    call command_hud
    ret
command_controls:
    # F1..F10 select a sector for inspection; R retries the current sector.
    mov bx,0x3b
command_level_keys:
    cmp byte ptr [key_pressed+bx],0
    jne command_level_key
    inc bx
    cmp bx,0x45
    jb command_level_keys
    jmp command_control_reset
command_level_key:
    sub bl,0x3a
    mov [cmd_level],bl
    call command_init
command_control_reset:
    mov bx,0x13
    call command_key_read
    test al,al
    je command_r_up
    test ah,ah
    jnz command_r_pressed
    cmp byte ptr [cmd_r_latch],0
    jne command_control_tab
command_r_pressed:
    mov byte ptr [cmd_r_latch],1
    call command_init
    jmp command_control_tab
command_r_up:
    mov byte ptr [cmd_r_latch],0
command_control_tab:
    mov bx,0x0f
    call command_key_read
    test al,al
    je command_tab_up
    test ah,ah
    jnz command_tab_pressed
    cmp byte ptr [cmd_tab_latch],0
    jne command_control_m
command_tab_pressed:
    mov byte ptr [cmd_tab_latch],1
    inc byte ptr [cmd_weapon]
    cmp byte ptr [cmd_weapon],3
    jb command_tab_changed
    mov byte ptr [cmd_weapon],0
command_tab_changed:
    call command_order
    jmp command_control_m
command_tab_up:
    mov byte ptr [cmd_tab_latch],0
command_control_m:
    mov bx,0x32
    call command_key_read
    test al,al
    je command_m_up
    test ah,ah
    jnz command_m_pressed
    cmp byte ptr [cmd_m_latch],0
    jne command_control_arrows
command_m_pressed:
    mov byte ptr [cmd_m_latch],1
    xor byte ptr [sound_on],1
    call sound_off
    jmp command_control_arrows
command_m_up:
    mov byte ptr [cmd_m_latch],0
command_control_arrows:
    cmp byte ptr [cmd_arrow_repeat],0
    je command_arrow_ready
    dec byte ptr [cmd_arrow_repeat]
    jmp command_control_fire
command_arrow_ready:
    mov ax,word ptr [cmd_sel_x]
    cmp byte ptr [key_pressed+0x4b],0
    jne command_left_pressed
    cmp byte ptr [key_state+0x4b],0
    je command_no_left
command_left_pressed:
    mov byte ptr [key_pressed+0x4b],0
    cmp al,0
    je command_no_left
    dec al
command_no_left:
    cmp byte ptr [key_pressed+0x4d],0
    jne command_right_pressed
    cmp byte ptr [key_state+0x4d],0
    je command_no_right
command_right_pressed:
    mov byte ptr [key_pressed+0x4d],0
    cmp al,11
    jae command_no_right
    inc al
command_no_right:
    cmp byte ptr [key_pressed+0x48],0
    jne command_up_pressed
    cmp byte ptr [key_state+0x48],0
    je command_no_up
command_up_pressed:
    mov byte ptr [key_pressed+0x48],0
    cmp ah,0
    je command_no_up
    dec ah
command_no_up:
    cmp byte ptr [key_pressed+0x50],0
    jne command_down_pressed
    cmp byte ptr [key_state+0x50],0
    je command_arrows_done
command_down_pressed:
    mov byte ptr [key_pressed+0x50],0
    cmp ah,7
    jae command_arrows_done
    inc ah
command_arrows_done:
    cmp ax,word ptr [cmd_sel_x]
    je command_control_fire
    mov word ptr [cmd_sel_x],ax
    mov byte ptr [cmd_arrow_repeat],3
    call command_order
command_control_fire:
    mov bx,0x1c
    call command_key_read
    mov dx,ax
    mov bx,0x2a
    call command_key_read
    or dx,ax
    mov bx,0x36
    call command_key_read
    or ax,dx
    test al,al
    jz command_fire_up
    test ah,ah
    jnz command_fire_pressed
    cmp byte ptr [cmd_fire_latch],0
    jne command_controls_done
command_fire_pressed:
    mov byte ptr [cmd_fire_latch],1
    call command_fire
    ret
command_fire_up:
    mov byte ptr [cmd_fire_latch],0
command_controls_done:
    ret
# Return held-or-pressed in AL and a latched fresh press in AH. Interrupts
# cannot erase a short tap while the renderer is busy; consume it atomically.
command_key_read:
    xor ax,ax
    xchg al,[key_pressed+bx]
    mov ah,al
    or al,[key_state+bx]
    ret
command_read_tick:
    push es
    mov ax,0x40
    mov es,ax
    mov ax,es:[0x6c]
    pop es
    ret
command_keyboard:
    push ax
    push bx
    push ds
    push cs
    pop ds
    in al,0x60
    mov bl,al
    and bx,127
    mov ah,0
    test al,128
    jnz command_key_store
    inc ah
command_key_store:
    test ah,ah
    jz command_key_state_store
    cmp byte ptr [key_state+bx],0
    jne command_key_state_store
    mov byte ptr [key_pressed+bx],1
command_key_state_store:
    mov [key_state+bx],ah
    in al,0x61
    mov ah,al
    or al,0x80
    out 0x61,al
    mov al,ah
    out 0x61,al
    mov al,0x20
    out 0x20,al
    pop ds
    pop bx
    pop ax
    iret
command_timer_init:
    mov ax,0x3508
    int 0x21
    mov [old08_off],bx
    mov [old08_seg],es
    cli
    xor ax,ax
    mov es,ax
    mov word ptr es:[0x20],offset command_clock_irq
    mov ax,cs
    mov es:[0x22],ax
    mov al,0x36
    out 0x43,al
    xor al,al
    out 0x40,al
    mov al,0x80
    out 0x40,al
    sti
    ret
command_radio_tick:
    cmp byte ptr [cmd_morse_pos],0
    jne command_radio_done
    mov byte ptr [cmd_morse_pos],1
    cmp byte ptr [sound_on],0
    je command_radio_done
    cmp byte ptr [speaker_ticks],0
    jne command_radio_done
    # A finite 56-step PIT2 envelope on the existing IRQ. No per-frame
    # retrigger: the CQ duration stays the same even on the slow profile.
    pushf
    cli
    mov word ptr [sfx_ptr],offset cmd_morse_envelope
    mov byte ptr [speaker_ticks],57
    mov byte ptr [sfx_priority],0
    call sound_tick
    popf
command_radio_done:
    ret
command_clock_irq:
    inc word ptr cs:[frame_clock]
    cmp byte ptr cs:[speaker_ticks],0
    je command_clock_phase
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
command_clock_phase:
    xor byte ptr cs:[clock_phase],1
    jz command_clock_chain
    push ax
    mov al,0x20
    out 0x20,al
    pop ax
    iret
command_clock_chain:
    jmp far ptr cs:[old08_off]
command_timer_stop:
    cli
    push es
    xor ax,ax
    mov es,ax
    mov ax,[old08_off]
    mov es:[0x20],ax
    mov ax,[old08_seg]
    mov es:[0x22],ax
    mov al,0x36
    out 0x43,al
    xor al,al
    out 0x40,al
    out 0x40,al
    pop es
    sti
    ret
