tests_start:
    mov byte ptr [test_mode],1
    mov byte ptr [sound_on],0
    call tests_core
    mov dx,offset test_pass
    mov ah,9
    int 0x21
    mov ax,0x4c00
    int 0x21
test_fail:
    mov dx,offset test_debug_name
    mov si,offset player_fx
    mov cx,32
    call write_blob
    mov dx,offset test_stage_name
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov bx,ax
    mov dx,offset test_stage
    mov cx,1
    mov ah,0x40
    int 0x21
    mov ah,0x3e
    int 0x21
    mov dx,offset test_bad
    mov ah,9
    int 0x21
    mov ax,0x4c01
    int 0x21
tests_core:
    mov byte ptr [test_stage],1
    mov byte ptr [level],1
    call level_init
    cmp byte ptr [wave_goal],6
    jne test_fail
    mov word ptr [check_x],400
    mov word ptr [check_y],240
    mov word ptr [water_rx],20
    mov word ptr [water_ry],24
    call check_water
    cmp byte ptr [check_result],0
    jne test_fail
    mov word ptr [check_x],192
    mov word ptr [check_y],160
    call check_water
    cmp byte ptr [check_result],1
    jne test_fail
    mov byte ptr [test_stage],2
    call level_init
    mov byte ptr [key_state+0x11],1
    mov byte ptr [key_state+0x1f],1
    call player_physics
    cmp word ptr [player_vy],0
    jne test_fail
    mov byte ptr [key_state+0x11],0
    mov byte ptr [key_state+0x1f],0
    mov byte ptr [key_state+0x20],1
    mov bp,8
test_turn:
    call player_physics
    inc word ptr [tick_count]
    dec bp
    jnz test_turn
    cmp byte ptr [player_dir],2
    jne test_fail
    mov byte ptr [key_state+0x20],0
    mov byte ptr [test_stage],3
    call level_init
    mov si,offset enemies
    mov byte ptr [si],1
    mov byte ptr [si+1],2
    mov byte ptr [si+7],4
    mov byte ptr [si+22],4
    mov word ptr [si+2],400
    mov word ptr [si+4],240
    mov byte ptr [damage_amount],1
    call enemy_damage
    call enemy_damage
    call enemy_damage
    cmp byte ptr [enemies+7],1
    jne test_fail
    cmp byte ptr [enemies+23],1
    jne test_fail
    call enemy_damage
    cmp byte ptr [enemies],0
    jne test_fail
    cmp byte ptr [score],1
    jne test_fail
    cmp byte ptr [bonuses],1
    jne test_fail
    mov byte ptr [test_stage],4
    mov word ptr [player_x],400
    mov word ptr [player_y],240
    mov byte ptr [key_state+0x2a],1
    call bonuses_tick
    cmp byte ptr [rocket_charge],1
    jne test_fail
    call weapons_tick
    cmp byte ptr [rocket_charge],1
    jne test_fail
    cmp byte ptr [rocket_on],0
    jne test_fail
    mov byte ptr [key_state+0x2a],0
    call weapons_tick
    mov si,offset enemies
    mov byte ptr [si],1
    mov byte ptr [si+1],4
    mov byte ptr [si+7],2
    mov word ptr [si+2],464
    mov word ptr [si+4],240
    mov byte ptr [planes],1
    mov word ptr [planes+2],416
    mov word ptr [planes+4],240
    call rocket_acquire
    cmp word ptr [rocket_target],offset planes
    jne test_fail
    mov byte ptr [planes],0
    mov byte ptr [key_state+0x2a],1
    call weapons_tick
    cmp byte ptr [rocket_charge],0
    jne test_fail
    cmp byte ptr [rocket_on],1
    jne test_fail
    mov bp,250
test_rocket_flight:
    call effects_tick
    call rocket_tick
    inc word ptr [tick_count]
    cmp byte ptr [rocket_on],0
    je test_rocket_arrived
    dec bp
    jnz test_rocket_flight
    jmp test_fail
test_rocket_arrived:
    cmp byte ptr [enemies],0
    jne test_fail
    mov byte ptr [key_state+0x2a],0
    mov byte ptr [test_stage],5
    mov byte ptr [bonuses],1
    mov byte ptr [bonuses+1],1
    mov word ptr [bonuses+2],400
    mov word ptr [bonuses+4],240
    mov word ptr [bonuses+6],900
    mov byte ptr [lives],3
    call bonuses_tick
    cmp byte ptr [lives],4
    jne test_fail
    mov byte ptr [test_stage],6
    mov byte ptr [level],5
    call level_init
    mov si,[boss_ptr]
    cmp byte ptr [si+1],5
    jne test_fail
    cmp byte ptr [si+7],10
    jne test_fail
    mov bp,30
test_carrier_stationary:
    call boss_move
    dec bp
    jnz test_carrier_stationary
    cmp word ptr [enemies+2],400
    jne test_fail
    mov byte ptr [damage_amount],1
    call enemy_damage
    mov bp,6
test_carrier_drift:
    call boss_move
    dec bp
    jnz test_carrier_drift
    cmp word ptr [enemies+2],401
    jne test_fail
    mov word ptr [air_wave],0
    call planes_tick
    cmp byte ptr [planes],1
    jne test_fail
    cmp byte ptr [planes+PLANE_SIZE],1
    jne test_fail
    mov word ptr [spawn_wait],0
    call enemy_spawn_tick
    cmp byte ptr [enemies+EN_SIZE],1
    jne test_fail
    mov byte ptr [test_stage],7
    mov byte ptr [level],10
    call level_init
    mov si,[boss_ptr]
    cmp byte ptr [si+1],0
    jne test_fail
    cmp byte ptr [si+7],36
    jne test_fail
    call enemy_fire
    cmp byte ptr [shots],1
    jne test_fail
    cmp byte ptr [shots+3*SHOT_SIZE+1],5
    jne test_fail
    cmp byte ptr [shots+4*SHOT_SIZE+1],2
    jne test_fail
    cmp byte ptr [shots+6*SHOT_SIZE+1],4
    jne test_fail
    mov byte ptr [test_stage],8
    mov byte ptr [sound_on],1
    mov byte ptr [voice_queue],0xff
    mov word ptr [voice_requests],0
    mov word ptr [base_cooldown],0
    mov byte ptr [boss_said],0
    mov al,1
    call voice_request
    call voice_request
    cmp word ptr [voice_requests],1
    jne test_fail
    mov al,0
    call voice_request
    call voice_request
    cmp word ptr [voice_requests],2
    jne test_fail
    mov byte ptr [sound_on],0
    mov byte ptr [test_stage],9
    mov byte ptr [level],1
test_campaign_level:
    call level_init
    mov si,[boss_ptr]
    cmp si,0
    je test_campaign_spawn
    mov byte ptr [damage_amount],255
    call enemy_damage
test_campaign_spawn:
    mov al,[score]
    cmp al,[wave_goal]
    jae test_campaign_won
    mov word ptr [spawn_wait],0
    call enemy_spawn_tick
    mov si,offset enemies
    cmp byte ptr [si],1
    jne test_fail
    mov byte ptr [damage_amount],255
    call enemy_damage
    jmp test_campaign_spawn
test_campaign_won:
    call game_tick
    cmp byte ptr [screen_state],2
    jne test_fail
    cmp byte ptr [level],10
    jae test_campaign_complete
    inc byte ptr [level]
    jmp test_campaign_level
test_campaign_complete:
    mov byte ptr [key_state+0x39],1
    mov byte ptr [space_latch],0
    call controls_tick
    cmp byte ptr [level],10
    jne test_fail
    cmp byte ptr [screen_state],3
    jne test_fail
    mov byte ptr [key_state+0x39],0
    mov byte ptr [test_stage],10
    mov byte ptr [level],1
    call level_init
    mov si,offset enemies
    mov byte ptr [si],1
    mov byte ptr [si+1],3
    mov byte ptr [si+7],3
    mov word ptr [si+2],400
    mov word ptr [si+4],240
    mov byte ptr [damage_amount],1
    call enemy_damage
    call enemy_damage
    cmp byte ptr [enemies+7],1
    jne test_fail
    cmp byte ptr [enemies+23],0
    jne test_fail
    mov byte ptr [si+1],1
    mov byte ptr [si+7],5
    mov byte ptr [si+22],5
    call enemy_damage
    call enemy_damage
    call enemy_damage
    call enemy_damage
    cmp byte ptr [enemies+7],1
    jne test_fail
    cmp byte ptr [enemies+23],1
    jne test_fail
    mov byte ptr [test_stage],11
    mov word ptr [player_x],400
    mov word ptr [player_y],300
    call scout_report
    cmp word ptr [contact_timer],220
    jne test_fail
    cmp word ptr [contact_y],300
    jne test_fail
    mov byte ptr [level],7
    mov byte ptr [tactic],0
    mov word ptr [tactic_timer],1
    call tactics_tick
    cmp byte ptr [tactic],3
    jne test_fail
    mov byte ptr [enemies],0
    mov word ptr [tactic_timer],1
    call tactics_tick
    cmp byte ptr [tactic],2
    jne test_fail
    mov word ptr [contact_timer],0
    mov word ptr [tactic_timer],1
    call tactics_tick
    cmp byte ptr [tactic],1
    jne test_fail
    mov byte ptr [test_stage],12
    mov byte ptr [level],1
    call level_init
    mov si,offset enemies
    mov dl,3
    mov ax,400
    mov bx,240
    call scene_ship
    mov word ptr [player_x],400
    mov word ptr [player_y],320
    call enemy_fire
    cmp byte ptr [shots+SHOT_SIZE],1
    jne test_fail
    cmp byte ptr [shots+2*SHOT_SIZE],0
    jne test_fail
    call tests_clear_shots
    mov byte ptr [si+1],2
    call enemy_fire
    cmp byte ptr [shots+1],5
    jne test_fail
    cmp byte ptr [shots+2*SHOT_SIZE+1],1
    jne test_fail
    call tests_clear_shots
    mov byte ptr [si+1],1
    mov word ptr [player_x],480
    mov word ptr [player_y],240
    call enemy_fire
    cmp byte ptr [shots+2*SHOT_SIZE],1
    jne test_fail
    cmp byte ptr [shots+2*SHOT_SIZE+1],5
    jne test_fail
    call tests_helm
    ret
tests_clear_shots:
    push ax
    push cx
    push di
    push es
    push ds
    pop es
    mov di,offset shots
    mov cx,SHOT_COUNT*SHOT_SIZE
    xor al,al
    rep stosb
    pop es
    pop di
    pop cx
    pop ax
    ret
test_stage: .byte 0
test_stage_name: .asciz "STAGE.BIN"
test_debug_name: .asciz "TESTDBG.BIN"

cap_start_name: .asciz "FR00.BIN"
cap_mid_name: .asciz "FR40.BIN"
cap_end_name: .asciz "FR99.BIN"
cap_trace_name: .asciz "TRACE.BIN"
cap_trace_handle: .word 0
capture_start:
    mov byte ptr [test_mode],1
    mov byte ptr [sound_on],0
    call frame_alloc
    call video_mode
    mov byte ptr [level],7
    mov al,[0x84]
    cmp al,'1'
    jb capture_level_ready
    cmp al,'9'
    ja capture_check_ten
    sub al,'0'
    mov [level],al
    jmp capture_level_ready
capture_check_ten:
    cmp al,'X'
    jne capture_level_ready
    mov byte ptr [level],10
capture_level_ready:
    call level_init
    call hud_static
    call hud_update
    call render_frame
    mov dx,offset cap_start_name
    call capture_screen
    mov dx,offset cap_trace_name
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov [cap_trace_handle],ax
    mov bp,1800
    cmp byte ptr [level],10
    jne capture_step
    mov bp,3600
capture_step:
    push bp
    mov byte ptr [player_invul],255
    call game_tick
    call camera_tick
    call render_frame
    inc word ptr [tick_count]
    mov bx,[cap_trace_handle]
    mov dx,offset enemies
    mov cx,EN_COUNT*EN_SIZE
    mov ah,0x40
    int 0x21
    pop bp
    cmp bp,900
    jne cap_not_mid
    mov dx,offset cap_mid_name
    call capture_screen
cap_not_mid:
    dec bp
    jnz capture_step
    mov dx,offset cap_end_name
    call capture_screen
    mov bx,[cap_trace_handle]
    mov ah,0x3e
    int 0x21
    jmp diagnostic_exit
visual_start:
    mov byte ptr [test_mode],1
    mov byte ptr [sound_on],0
    call frame_alloc
    call video_mode
    call visual_scenes
diagnostic_exit:
    mov ax,3
    int 0x10
    mov ax,0x4c00
    int 0x21
audio_capture_start:
    cmp byte ptr [0x84],'E'
    je sfx_capture_start
    call frame_alloc
    cmp byte ptr [0x84],'R'
    je audio_realtime_requested
    cmp byte ptr [0x84],'F'
    jne audio_not_realtime
audio_realtime_requested:
    mov byte ptr [audio_test_realtime],1
audio_not_realtime:
    cmp byte ptr [0x84],'M'
    jne audio_not_morse
    mov byte ptr [audio_force_pc],1
    mov byte ptr [audio_test_morse],1
audio_not_morse:
    cmp byte ptr [0x84],'P'
    jne audio_capture_init
    mov byte ptr [audio_force_pc],1
audio_capture_init:
    call audio_init
    call video_mode
    mov byte ptr [level],10
    cmp byte ptr [0x84],'F'
    jne audio_level_ready
    mov byte ptr [level],5
audio_level_ready:
    call level_init
    mov ax,400
    mov bx,120
    call scene_player
    mov word ptr [camera_x],272
    mov word ptr [camera_y],0
    mov si,offset enemies+EN_SIZE
    mov ax,304
    mov bx,112
    mov dl,4
    call scene_ship
    add si,EN_SIZE
    mov ax,352
    mov bx,128
    mov dl,3
    call scene_ship
    add si,EN_SIZE
    mov ax,448
    mov bx,112
    mov dl,2
    call scene_ship
    add si,EN_SIZE
    mov ax,496
    mov bx,96
    mov dl,1
    call scene_ship
    add si,EN_SIZE
    mov ax,400
    mov bx,224
    mov dl,4
    call scene_ship
    mov si,offset planes
    mov cx,PLANE_COUNT
    mov ax,336
audio_fill_planes:
    mov byte ptr [si],1
    mov byte ptr [si+1],4
    mov [si+2],ax
    mov word ptr [si+4],80
    mov byte ptr [si+6],16
    mov word ptr [si+8],400
    mov word ptr [si+10],120
    add ax,40
    add si,PLANE_SIZE
    loop audio_fill_planes
    mov byte ptr [key_state+0x20],1
    call hud_static
    call hud_update
    cmp byte ptr [audio_test_realtime],0
    je audio_clock_ready
    call render_frame
    call frame_clock_init
audio_clock_ready:
    call read_bios_tick
    mov [audio_start_tick],ax
    mov [last_tick],ax
    cmp byte ptr [audio_test_morse],0
    je audio_test_voice
    mov byte ptr [level],1
    call level_init
    mov word ptr [spawn_wait],600
    mov ax,400
    mov bx,120
    call scene_player
    call read_bios_tick
    mov [audio_start_tick],ax
    mov [last_tick],ax
    mov byte ptr [voice_queue],0xff
    mov byte ptr [boss_said],1
    mov word ptr [morse_cooldown],0
    call morse_tick
    jmp audio_capture_wait
audio_test_voice:
    mov byte ptr [voice_queue],0xff
    mov al,0
    cmp byte ptr [0x84],'H'
    jne audio_voice_selected
    mov al,6
audio_voice_selected:
    call voice_play
audio_capture_wait:
    cmp byte ptr [audio_test_morse],0
    je audio_wait_voice
    cmp byte ptr [morse_active],0
    je audio_capture_finish
    jmp audio_wait_tick
audio_wait_voice:
    cmp byte ptr [voice_active],0
    je audio_capture_finish
audio_wait_tick:
    cmp byte ptr [audio_test_realtime],0
    je audio_game_clock
    mov ax,[frame_clock]
    cmp ax,[last_frame]
    je audio_capture_wait
    mov [last_frame],ax
audio_game_clock:
    call read_bios_tick
    cmp ax,[last_tick]
    jne audio_game_step
    cmp byte ptr [audio_test_realtime],0
    je audio_capture_wait
    mov byte ptr [render_half],1
    jmp audio_render_step
audio_game_step:
    mov [last_tick],ax
    sub ax,[audio_start_tick]
    cmp ax,150
    ja audio_capture_finish
    mov byte ptr [player_invul],255
    mov ax,[player_x]
    mov [prev_player_x],ax
    mov ax,[player_y]
    mov [prev_player_y],ax
    call game_tick
    call audio_tick
    mov byte ptr [render_half],0
    inc word ptr [tick_count]
audio_render_step:
    call camera_tick
    call render_frame
    inc word ptr [audio_rendered]
    jmp audio_capture_wait
audio_capture_finish:
    mov ax,[sb_base]
    mov [audio_result],ax
    mov ax,[voice_samples]
    mov [audio_result+2],ax
    mov ax,[tick_count]
    mov [audio_result+4],ax
    mov ax,[player_x]
    mov [audio_result+6],ax
    xor ax,ax
    mov al,[voice_active]
    mov [audio_result+8],ax
    call read_bios_tick
    sub ax,[audio_start_tick]
    mov [audio_result+10],ax
    mov ax,[frame_clock]
    mov [audio_result+12],ax
    mov ax,[audio_rendered]
    mov [audio_result+14],ax
    call audio_shutdown
    cmp byte ptr [frame_timer_ready],0
    je audio_clock_stopped
    call frame_clock_shutdown
audio_clock_stopped:
    mov dx,offset audio_result_name
    mov si,offset audio_result
    mov cx,16
    call write_blob
    jmp diagnostic_exit
audio_start_tick: .word 0
audio_test_morse: .byte 0
audio_test_realtime: .byte 0
audio_rendered: .word 0
audio_result: .space 16
audio_result_name: .asciz "AUDIO.BIN"
write_blob:
    push ax
    push bx
    push cx
    push dx
    push si
    push cx
    xor cx,cx
    mov ah,0x3c
    int 0x21
    pop cx
    jc write_blob_done
    mov bx,ax
    mov dx,si
    mov ah,0x40
    int 0x21
    mov ah,0x3e
    int 0x21
write_blob_done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
capture_screen:
    push ax
    push bx
    push cx
    push dx
    push ds
    xor cx,cx
    mov ah,0x3c
    int 0x21
    jc capture_error
    mov bx,ax
    mov ax,0xb800
    mov ds,ax
    xor dx,dx
    mov cx,16384
    mov ah,0x40
    int 0x21
    push cs
    pop ds
    mov ah,0x3e
    int 0x21
capture_error:
    pop ds
    pop dx
    pop cx
    pop bx
    pop ax
    ret
.include "src/campaign-scenes.inc"
.include "src/helm-test.inc"
