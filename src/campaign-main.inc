start:
    push cs
    pop ds
    cld
    mov dx,offset banner
    mov ah,9
    int 0x21
    cmp byte ptr [0x82],'/'
    jne live_start
    mov al,[0x83]
    and al,0xdf
    cmp al,'T'
    je tests_start
    cmp al,'C'
    je capture_start
    cmp al,'V'
    je visual_start
    cmp al,'A'
    je audio_capture_start
    cmp al,'B'
    je pilot_capture_start
    cmp al,'S'
    je scroll_capture_start
live_start:
    call frame_alloc
    call audio_init
    mov ax,0x3509
    int 0x21
    mov [old_int09_off],bx
    mov [old_int09_seg],es
    mov dx,offset keyboard_irq
    mov ax,0x2509
    int 0x21
    call video_mode
    mov byte ptr [level],1
    mov byte ptr [lives],3
    call level_init
    call render_frame
    call hud_static
    call hud_update
    call frame_clock_init
    call read_bios_tick
    mov [last_tick],ax
main_loop:
    cmp byte ptr [key_state+1],0
    jne game_exit
    mov ax,[frame_clock]
    cmp ax,[last_frame]
    je main_loop
    mov [last_frame],ax
    call read_bios_tick
    cmp ax,[last_tick]
    je main_between_ticks
    mov [last_tick],ax
    call controls_tick
    call audio_tick
    cmp byte ptr [paused],0
    jne main_pause
    cmp byte ptr [screen_state],0
    jne main_end
    mov ax,[player_x]
    mov [prev_player_x],ax
    mov ax,[player_y]
    mov [prev_player_y],ax
    call game_tick
    mov byte ptr [render_half],0
    inc word ptr [tick_count]
    jmp main_draw
main_end:
    call autopilot_end_tick
    call effects_tick
    inc word ptr [tick_count]
    jmp main_draw
main_between_ticks:
    cmp byte ptr [paused],0
    jne main_loop
    mov byte ptr [render_half],1
main_draw:
    call camera_tick
    call render_frame
    call status_overlay
    test byte ptr [tick_count],7
    jnz main_loop
    call hud_update
    jmp main_loop
main_pause:
    cmp byte ptr [pause_drawn],0
    jne main_loop
    mov byte ptr [pause_drawn],1
    mov si,offset msg_pause
    call status_message
    jmp main_loop
game_exit:
    call audio_shutdown
    call frame_clock_shutdown
    push ds
    mov dx,[old_int09_off]
    mov ax,[old_int09_seg]
    mov ds,ax
    mov ax,0x2509
    int 0x21
    pop ds
    mov ax,3
    int 0x10
    mov ax,0x4c00
    int 0x21

video_mode:
    mov ax,4
    int 0x10
    mov dx,0x3d9
    mov al,0x21
    out dx,al
    ret
frame_alloc:
    push es
    mov ax,cs
    mov es,ax
    mov bx,0x1000
    mov ah,0x4a
    int 0x21
    jc frame_alloc_fail
    mov bx,0x400
    mov ah,0x48
    int 0x21
    jc frame_alloc_fail
    mov [frame_seg],ax
    mov bx,0x3000
    mov ah,0x48
    int 0x21
    jc frame_alloc_fail
    mov [cache_seg],ax
    mov bx,0x300
    mov ah,0x48
    int 0x21
    jc frame_alloc_fail
    mov [boss_buffer_seg],ax
    mov bx,0x200
    mov ah,0x48
    int 0x21
    jc frame_alloc_fail
    mov [art_cache_seg],ax
    call prepare_sprite_cache
    mov bx,0x100
    mov ah,0x48
    int 0x21
    jc frame_alloc_fail
    mov [radio_seg],ax
    pop es
    ret
frame_alloc_fail:
    mov ax,0x4c02
    int 0x21

level_init:
    mov byte ptr [boss_world_active],0
    mov word ptr [harbor_cooldown],54
    mov word ptr [harbor_cooldown+2],108
    mov byte ptr [auto_replan],0
    mov byte ptr [auto_lock],0
    mov byte ptr [auto_coast],0
    mov byte ptr [auto_mode],0
    mov byte ptr [auto_side],0
    mov byte ptr [auto_side_ticks],120
    mov word ptr [auto_evades],0
    mov word ptr [auto_end_wait],0
    mov word ptr [turret_target],0
    mov byte ptr [turret_dir],0
    mov byte ptr [turret_goal],0
    mov byte ptr [scene_valid],0
    push ds
    pop es
    mov di,offset enemies
    mov cx,EN_COUNT*EN_SIZE+SHOT_COUNT*SHOT_SIZE+BONUS_COUNT*BONUS_SIZE+PLANE_COUNT*PLANE_SIZE+FX_COUNT*FX_SIZE
    xor al,al
    rep stosb
    mov byte ptr [screen_state],0
    mov byte ptr [paused],0
    mov byte ptr [score],0
    mov byte ptr [wave_total],0
    mov byte ptr [harbor_hp],8
    mov byte ptr [mine_on],0
    mov byte ptr [rocket_on],0
    mov byte ptr [shell_reload],0
    mov byte ptr [drop_counter],0
    mov word ptr [boss_ptr],0
    mov byte ptr [boss_hp],0
    mov byte ptr [boss_max],0
    mov byte ptr [boss_phase],0
    mov word ptr [fx_cursor],0
    mov word ptr [tick_count],0
    mov word ptr [spawn_wait],90
    mov word ptr [tactic_timer],600
    mov word ptr [contact_timer],0
    mov byte ptr [tactic],0
    mov byte ptr [boss_said],0
    xor bx,bx
    mov bl,[level]
    dec bx
    mov al,[level_goals+bx]
    mov [wave_goal],al
    mov al,[level_limits+bx]
    mov [active_limit],al
    mov ax,bx
    mov bl,3
    div bl
    mov [map_variant],ah
    mov bl,ah
    xor bh,bh
    shl bx,1
    mov si,[world_map_ptrs+bx]
    mov di,offset map_tiles
    mov cx,MAP_W*MAP_H
    rep movsb
    cmp word ptr [cache_seg],0
    je init_no_cache
    call cache_map
init_no_cache:
    call player_respawn
    mov byte ptr [player_invul],0
    cmp byte ptr [level],5
    je init_carrier
    cmp byte ptr [level],10
    jne level_init_done
    mov al,0
    jmp init_boss
init_carrier:
    mov al,5
init_boss:
    mov si,offset enemies
    mov byte ptr [si],1
    mov [si+1],al
    mov word ptr [si+2],400
    mov word ptr [si+4],48
    mov byte ptr [si+6],1
    xor bx,bx
    mov bl,al
    mov al,[rank_hp+bx]
    mov [si+7],al
    mov [si+22],al
    mov [boss_max],al
    mov [boss_hp],al
    mov [boss_ptr],si
    mov byte ptr [wave_total],1
    mov word ptr [si+8],100
    mov word ptr [air_wave],100
    mov al,0
    call voice_request
level_init_done:
    call radar_init
    call radio_init
    ret

player_respawn:
    mov word ptr [player_x],400
    mov word ptr [player_y],440
    mov word ptr [player_fx],3200
    mov word ptr [player_fy],3520
    mov word ptr [player_vx],0
    mov word ptr [player_vy],0
    mov byte ptr [player_dir],0
    mov byte ptr [player_goal],0
    mov byte ptr [player_turn],0
    mov byte ptr [player_turn_blocked],0
    mov byte ptr [player_invul],72
    mov word ptr [camera_x],272
    mov word ptr [camera_y],320
    mov word ptr [prev_player_x],400
    mov word ptr [prev_player_y],440
    mov word ptr [view_player_x],400
    mov word ptr [view_player_y],440
    mov byte ptr [render_half],1
    ret

controls_tick:
    call pilot_controls
    cmp byte ptr [key_state+0x32],0
    je ctl_mclear
    cmp byte ptr [sound_latch],0
    jne ctl_pause
    mov byte ptr [sound_latch],1
    xor byte ptr [sound_on],1
    call voice_stop
    call sound_off
    jmp ctl_pause
ctl_mclear:
    mov byte ptr [sound_latch],0
ctl_pause:
    cmp byte ptr [key_state+0x19],0
    je ctl_pclear
    cmp byte ptr [pause_latch],0
    jne ctl_restart
    mov byte ptr [pause_latch],1
    xor byte ptr [paused],1
    mov byte ptr [pause_drawn],0
    mov byte ptr [scene_valid],0
    jmp ctl_restart
ctl_pclear:
    mov byte ptr [pause_latch],0
ctl_restart:
    cmp byte ptr [key_state+0x13],0
    je ctl_rclear
    cmp byte ptr [restart_latch],0
    jne ctl_space
    mov byte ptr [restart_latch],1
    mov byte ptr [level],1
    mov byte ptr [lives],3
    mov byte ptr [rocket_charge],0
    call voice_stop
    call level_init
    call hud_static
    call hud_update
    jmp ctl_space
ctl_rclear:
    mov byte ptr [restart_latch],0
ctl_space:
    cmp byte ptr [key_state+0x39],0
    je ctl_sclear
    cmp byte ptr [space_latch],0
    jne ctl_done
    mov byte ptr [space_latch],1
    cmp byte ptr [screen_state],2
    jne ctl_done
    cmp byte ptr [level],10
    jae ctl_complete
    inc byte ptr [level]
    call level_init
    call hud_static
    call hud_update
    jmp ctl_done
ctl_complete:
    mov byte ptr [screen_state],3
    jmp ctl_done
ctl_sclear:
    mov byte ptr [space_latch],0
ctl_done:
    ret

game_tick:
    call radio_tick
    call radar_tick
    call effects_tick
    call autopilot_tick
    call auto_brake_tick
    call player_physics
    call enemy_spawn_tick
    call enemies_tick
    call harbor_tick
    call turret_tick
    call weapons_tick
    call shots_tick
    call rocket_tick
    call planes_tick
    call bonuses_tick
    call mine_tick
    call player_collision_tick
    call tactics_tick
    cmp byte ptr [player_invul],0
    je game_check_win
    dec byte ptr [player_invul]
game_check_win:
    mov al,[score]
    cmp al,[wave_goal]
    jb game_tick_done
    mov byte ptr [screen_state],2
game_tick_done:
    ret

camera_tick:
    call player_view_position
    mov ax,[view_player_x]
    sub ax,[camera_x]
    cmp ax,112
    jb cam_x_follow_low
    cmp ax,144
    jbe cam_x_keep
    mov ax,[view_player_x]
    sub ax,144
    jmp cam_x_clamp
cam_x_follow_low:
    mov ax,[view_player_x]
    sub ax,112
    jmp cam_x_clamp
cam_x_keep:
    mov ax,[camera_x]
cam_x_clamp:
    test ax,ax
    jns cam_x_nonneg
    xor ax,ax
cam_x_nonneg:
    cmp ax,512
    jbe cam_x_bound
    mov ax,512
cam_x_bound:
    and ax,0xfffe
    mov [camera_goal_x],ax
    mov bx,[camera_x]
    call camera_approach
    mov [camera_x],bx
    mov ax,[view_player_y]
    sub ax,[camera_y]
    cmp ax,80
    jb cam_y_follow_low
    cmp ax,112
    jbe cam_y_keep
    mov ax,[view_player_y]
    sub ax,112
    jmp cam_y_clamp
cam_y_follow_low:
    mov ax,[view_player_y]
    sub ax,80
    jmp cam_y_clamp
cam_y_keep:
    mov ax,[camera_y]
cam_y_clamp:
    test ax,ax
    jns cam_y_nonneg
    xor ax,ax
cam_y_nonneg:
    cmp ax,320
    jbe cam_y_bound
    mov ax,320
cam_y_bound:
    mov [camera_goal_y],ax
    mov bx,[camera_y]
    call camera_approach
    mov [camera_y],bx
    ret
camera_approach:
    cmp bx,ax
    je camera_approach_done
    ja camera_decrease
    add bx,2
    cmp bx,ax
    jbe camera_approach_done
    mov bx,ax
    ret
camera_decrease:
    cmp bx,2
    jb camera_snap
    sub bx,2
    cmp bx,ax
    jae camera_approach_done
    mov bx,ax
camera_approach_done:
    ret
camera_snap:
    mov bx,ax
    ret

random_word:
    mov ax,[rng]
    shl ax,1
    jnc random_no_xor
    xor ax,0xb400
random_no_xor:
    mov [rng],ax
    ret

# AX/BX world position -> AL tile ID; outside map is land.
tile_at:
    push bx
    push cx
    cmp ax,768
    jae tile_out
    cmp bx,512
    jae tile_out
    mov cl,4
    shr ax,cl
    shr bx,cl
    mov cx,bx
    shl bx,1
    add bx,cx
    mov cl,4
    shl bx,cl
    add bx,ax
    mov al,[map_tiles+bx]
    jmp tile_done
tile_out:
    mov al,4
tile_done:
    pop cx
    pop bx
    ret

# Entire collision rectangle is scanned, including tiles between its corners.
check_water:
    push ax
    push bx
    push cx
    push dx
    mov byte ptr [check_result],1
    mov ax,[check_x]
    sub ax,[water_rx]
    cmp ax,16
    jb water_done
    mov cl,4
    shr ax,cl
    mov [check_col],ax
    mov ax,[check_x]
    add ax,[water_rx]
    cmp ax,751
    ja water_done
    shr ax,cl
    mov [check_last_col],ax
    mov ax,[check_y]
    sub ax,[water_ry]
    js water_done
    shr ax,cl
    mov [check_row],ax
    mov ax,[check_y]
    add ax,[water_ry]
    cmp ax,495
    ja water_done
    shr ax,cl
    mov [check_last_row],ax
    mov dx,[check_row]
water_row:
    mov bx,dx
    shl bx,1
    add bx,dx
    mov cl,4
    shl bx,cl
    mov ax,[check_col]
    add bx,ax
water_col:
    cmp byte ptr [map_tiles+bx],4
    jae water_done
    inc bx
    inc ax
    cmp ax,[check_last_col]
    jbe water_col
    inc dx
    cmp dx,[check_last_row]
    jbe water_row
    mov byte ptr [check_result],0
water_done:
    pop dx
    pop cx
    pop bx
    pop ax
    ret

status_message:
    mov dx,0x0b06
    call hud_string
    ret
status_overlay:
    cmp byte ptr [screen_state],0
    je status_done
    mov si,offset msg_win
    cmp byte ptr [screen_state],2
    je status_show
    mov si,offset msg_complete
    cmp byte ptr [screen_state],3
    je status_show
    mov si,offset msg_harbor
    cmp byte ptr [lives],0
    jne status_show
    mov si,offset msg_loss
status_show:
    call status_message
status_done:
    ret
