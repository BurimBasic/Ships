tests_helm:
    mov byte ptr [test_stage],13
    mov byte ptr [level],1
    call level_init
    mov si,offset enemies
    mov ax,480
    mov bx,234
    mov dl,4
    call scene_ship
    mov ax,400
    mov bx,240
    call scene_player
    mov word ptr [si+20],1
    call turret_tick
    cmp word ptr [turret_target],offset enemies
    jne test_fail
    cmp byte ptr [turret_dir],1
    jne test_fail
    cmp byte ptr [turret_goal],16
    jne test_fail
    mov bp,15
test_gun_rotate:
    call turret_tick
    dec bp
    jnz test_gun_rotate
    cmp byte ptr [turret_dir],16
    jne test_fail
    mov byte ptr [key_state+0x2a],1
    call weapons_tick
    mov byte ptr [key_state+0x2a],0
    cmp byte ptr [shots+1],6
    jne test_fail
    cmp word ptr [shots+6],32
    jne test_fail
    cmp word ptr [shots+8],0
    jne test_fail
    mov byte ptr [test_stage],14
    mov bp,24
test_gun_hits:
    call shots_tick
    dec bp
    jnz test_gun_hits
    cmp byte ptr [enemies+7],1
    jne test_fail
    mov byte ptr [sound_on],1
    mov byte ptr [voice_queue],0xff
    mov word ptr [hit_cooldown],0
    mov word ptr [voice_requests],0
    mov al,6
    call voice_request
    call voice_request
    cmp word ptr [voice_requests],1
    jne test_fail
    mov byte ptr [sound_on],0
    mov byte ptr [test_stage],15
    mov byte ptr [key_state+0x0f],1
    call pilot_controls
    call pilot_controls
    cmp byte ptr [autopilot],1
    jne test_fail
    mov byte ptr [key_state+0x0f],0
    call pilot_controls
    mov byte ptr [key_state+0x3f],1
    call pilot_controls
    cmp byte ptr [level],5
    jne test_fail
    cmp byte ptr [boss_hp],10
    jne test_fail
    mov byte ptr [key_state+0x3f],0
    mov byte ptr [key_state+0x44],1
    call pilot_controls
    cmp byte ptr [level],10
    jne test_fail
    cmp byte ptr [boss_hp],36
    jne test_fail
    mov byte ptr [key_state+0x44],0
    call pilot_controls
    mov byte ptr [autopilot],0
    mov byte ptr [test_stage],16
    mov word ptr [player_x],500
    mov word ptr [player_y],300
    mov word ptr [camera_x],272
    mov word ptr [camera_y],200
    call camera_tick
    cmp word ptr [camera_x],274
    jne test_fail
    mov word ptr [player_x],400
    mov word ptr [player_y],300
    mov word ptr [camera_x],272
    mov word ptr [camera_y],200
    call camera_tick
    cmp word ptr [camera_x],272
    jne test_fail
    mov byte ptr [test_stage],17
    mov byte ptr [level],1
    call level_init
    mov ax,400
    mov bx,240
    call auto_path
    cmp word ptr [auto_way_y],440
    jae test_fail
    mov byte ptr [test_stage],18
    mov ax,400
    mov bx,9
    call scene_player
    mov byte ptr [player_dir],5
    mov byte ptr [autopilot],1
    mov word ptr [auto_input_x],0
    mov word ptr [auto_input_y],1
    mov bp,100
test_shore_escape:
    call player_physics
    inc word ptr [tick_count]
    dec bp
    jnz test_shore_escape
    cmp word ptr [player_y],20
    jbe test_fail
    cmp byte ptr [player_dir],4
    jne test_fail
    mov byte ptr [autopilot],0
    call tests_cover
    ret

pilot_result: .space 14
pilot_file: .asciz "PILOT.BIN"
pilot_screen: .asciz "PILOT.B8"
pilot_trace_name: .asciz "PILOT.TRK"
pilot_handle: .word 0
pilot_detail_handle: .word 0
pilot_detail_file: .asciz "PILOT.AI"
pilot_record: .space 16
pilot_capture_start:
    mov byte ptr [sound_on],0
    mov byte ptr [test_mode],1
    call frame_alloc
    call video_mode
    mov byte ptr [level],1
    cmp byte ptr [0x84],'5'
    jne pilot_check_ten
    mov byte ptr [level],5
pilot_check_ten:
    cmp byte ptr [0x84],'X'
    jne pilot_level_ready
    mov byte ptr [level],10
pilot_level_ready:
    call level_init
    mov byte ptr [autopilot],1
    call hud_static
    call hud_update
    mov dx,offset pilot_trace_name
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov [pilot_handle],ax
    mov dx,offset pilot_detail_file
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov [pilot_detail_handle],ax
    mov bp,6000
pilot_capture_loop:
    push bp
    call game_tick
    call camera_tick
    call render_frame
    inc word ptr [tick_count]
    mov ax,[player_x]
    mov [pilot_record],ax
    mov ax,[player_y]
    mov [pilot_record+2],ax
    mov ax,[auto_way_x]
    mov [pilot_record+4],ax
    mov ax,[auto_way_y]
    mov [pilot_record+6],ax
    mov al,[score]
    mov [pilot_record+8],al
    mov al,[lives]
    mov [pilot_record+9],al
    mov al,[harbor_hp]
    mov [pilot_record+10],al
    mov al,[player_dir]
    mov [pilot_record+11],al
    mov ax,[turret_target]
    mov [pilot_record+12],ax
    mov al,[turret_dir]
    mov [pilot_record+14],al
    mov al,[turret_goal]
    mov [pilot_record+15],al
    mov bx,[pilot_handle]
    mov dx,offset pilot_record
    mov cx,16
    mov ah,0x40
    int 0x21
    mov bx,[pilot_detail_handle]
    mov dx,offset auto_lock
    mov cx,16
    mov ah,0x40
    int 0x21
    mov dx,offset enemies
    mov cx,EN_COUNT*EN_SIZE+SHOT_COUNT*SHOT_SIZE
    mov ah,0x40
    int 0x21
    pop bp
    cmp byte ptr [screen_state],0
    jne pilot_capture_done
    dec bp
    jnz pilot_capture_loop
pilot_capture_done:
    mov bx,[pilot_detail_handle]
    mov ah,0x3e
    int 0x21
    mov ax,[tick_count]
    mov [pilot_result],ax
    mov al,[score]
    mov [pilot_result+2],al
    mov al,[lives]
    mov [pilot_result+3],al
    mov al,[harbor_hp]
    mov [pilot_result+4],al
    mov al,[screen_state]
    mov [pilot_result+5],al
    mov ax,[player_x]
    mov [pilot_result+6],ax
    mov ax,[player_y]
    mov [pilot_result+8],ax
    mov ax,[auto_target]
    mov [pilot_result+10],ax
    mov al,[level]
    mov [pilot_result+12],al
    mov al,[boss_hp]
    mov [pilot_result+13],al
    mov bx,[pilot_handle]
    mov ah,0x3e
    int 0x21
    call hud_update
    mov dx,offset pilot_screen
    call capture_screen
    mov dx,offset pilot_file
    mov si,offset pilot_result
    mov cx,14
    call write_blob
    jmp diagnostic_exit

scroll_file: .asciz "SCROLL.TRK"
scroll_screen: .asciz "SCROLL.B8"
scroll_record: .space 8
scroll_frame: .asciz "SC00.BIN"
scroll_frame_count: .byte 0
phase2_file: .asciz "PHASE2.BIN"
phase0_file: .asciz "PHASE0.BIN"
phasec_file: .asciz "PHASEC.BIN"
scroll_capture_start:
    mov byte ptr [sound_on],0
    call frame_alloc
    call video_mode
    call level_init
    mov byte ptr [frame_timer_ready],1
    mov byte ptr [key_state+0x20],1
    call hud_static
    call hud_update
    mov dx,offset scroll_file
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov [pilot_handle],ax
    mov bp,240
scroll_test_loop:
    push bp
    call radio_tick
    mov ax,[player_x]
    mov [prev_player_x],ax
    mov ax,[player_y]
    mov [prev_player_y],ax
    call player_physics
    mov byte ptr [render_half],0
    call camera_tick
    call render_frame
    call scroll_save_frame
    call scroll_log
    mov byte ptr [render_half],1
    call camera_tick
    call render_frame
    call scroll_save_frame
    call scroll_log
    inc word ptr [tick_count]
    pop bp
    dec bp
    jnz scroll_test_loop
    mov bx,[pilot_handle]
    mov ah,0x3e
    int 0x21
    mov dx,offset scroll_screen
    call capture_screen
    mov byte ptr [frame_timer_ready],0
    push ds
    pop es
    mov di,offset effects
    mov cx,FX_COUNT*FX_SIZE
    xor al,al
    rep stosb
    mov byte ptr [lives],0
    mov word ptr [camera_x],274
    mov word ptr [camera_y],200
    call render_frame
    mov dx,offset phase2_file
    call capture_screen
    mov ax,400
    mov bx,280
    call scene_player
    mov byte ptr [lives],3
    call render_frame
    mov byte ptr [lives],0
    call render_frame
    mov dx,offset phasec_file
    call capture_screen
    mov word ptr [camera_x],276
    call render_frame
    mov dx,offset phase0_file
    call capture_screen
    jmp diagnostic_exit
scroll_log:
    mov ax,[camera_x]
    mov [scroll_record],ax
    mov ax,[camera_y]
    mov [scroll_record+2],ax
    mov ax,[player_x]
    mov [scroll_record+4],ax
    mov ax,[player_y]
    mov [scroll_record+6],ax
    mov bx,[pilot_handle]
    mov dx,offset scroll_record
    mov cx,8
    mov ah,0x40
    int 0x21
    ret
scroll_save_frame:
    cmp word ptr [tick_count],60
    jb scroll_save_done
    cmp byte ptr [scroll_frame_count],12
    jae scroll_save_done
    mov dx,offset scroll_frame
    call capture_screen
    inc byte ptr [scroll_frame_count]
    inc byte ptr [scroll_frame+3]
    cmp byte ptr [scroll_frame+3],'9'
    jbe scroll_save_done
    mov byte ptr [scroll_frame+3],'0'
    inc byte ptr [scroll_frame+2]
scroll_save_done:
    ret

gun_scene0: .asciz "GUN0.BIN"
gun_scene8: .asciz "GUN8.BIN"
gun_scene16: .asciz "GUN16.BIN"
gun_scene_hit: .asciz "GUNHIT.BIN"
helm_visual_scenes:
    mov byte ptr [frame_timer_ready],0
    mov byte ptr [level],1
    call level_init
    mov ax,336
    mov bx,240
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],160
    mov si,offset enemies
    mov ax,496
    mov bx,234
    mov dl,4
    call scene_ship
    mov word ptr [si+20],1
    call scene_draw
    mov dx,offset gun_scene0
    call capture_screen
    mov bp,8
gun_scene_turn0:
    call turret_tick
    dec bp
    jnz gun_scene_turn0
    call scene_draw
    mov dx,offset gun_scene8
    call capture_screen
    mov bp,8
gun_scene_turn8:
    call turret_tick
    dec bp
    jnz gun_scene_turn8
    mov byte ptr [key_state+0x2a],1
    call weapons_tick
    mov byte ptr [key_state+0x2a],0
    call scene_draw
    mov dx,offset gun_scene16
    call capture_screen
    mov bp,45
gun_scene_flight:
    call effects_tick
    call shots_tick
    dec bp
    jnz gun_scene_flight
    call scene_draw
    mov dx,offset gun_scene_hit
    call capture_screen
    ret
