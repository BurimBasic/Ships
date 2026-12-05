command_incoming_fixture:
    add ax,[cmd_bb_x]
    mov cx,ax
    mov bx,COMMAND_BB_Y+42
    mov dx,COMMAND_BB_Y
    mov byte ptr [cmd_shot_owner],1
    mov byte ptr [cmd_shot_kind],3
    mov byte ptr [cmd_shot_damage],1
    mov byte ptr [cmd_shot_target],255
    call command_create_shot
    ret
command_test_target:
    call command_init
    mov byte ptr [cmd_enemies],1
    mov byte ptr [cmd_enemies+1],3
    mov word ptr [cmd_enemies+2],416
    mov word ptr [cmd_enemies+4],96
    mov word ptr [cmd_enemies+14],416
    mov word ptr [cmd_enemies+16],96
    mov byte ptr [cmd_enemies+18],90
    mov byte ptr [cmd_enemies+19],0x33
    mov byte ptr [cmd_enemies+20],3
    mov byte ptr [cmd_enemies+21],3
    mov byte ptr [cmd_enemies+22],1
    mov word ptr [cmd_enemies+8],1000
    mov byte ptr [cmd_sel_x],6
    mov byte ptr [cmd_sel_y],1
    ret

cmd_auto_slot: .word 0
cmd_auto_weapon: .word 2
cmd_auto_x: .word 0
cmd_auto_y: .word 0
cmd_auto_period: .word 1
cmd_auto_lead: .word 0
command_auto_order:
    test byte ptr [tick_count],7
    jnz command_auto_done
    mov word ptr [cmd_auto_slot],0
command_auto_contact:
    mov ax,[cmd_auto_slot]
    mov bx,CE_SIZE
    mul bx
    lea si,[cmd_enemies]
    add si,ax
    cmp byte ptr [si+18],0
    je command_auto_next_contact
    cmp byte ptr [si],0
    je command_auto_next_contact
    mov word ptr [cmd_auto_weapon],2
command_auto_try:
    mov bx,[cmd_auto_weapon]
    shl bx,1
    cmp word ptr [cmd_reload+bx],0
    jne command_auto_next_weapon
    mov ax,[cmd_auto_slot]
    mov bx,CE_SIZE
    mul bx
    lea si,[cmd_enemies]
    add si,ax
    mov ax,[si+14]
    mov [cmd_auto_x],ax
    mov ax,[si+16]
    mov [cmd_auto_y],ax
    cmp word ptr [cmd_auto_weapon],2
    je command_auto_select
    mov ax,[si+14]
    sub ax,[cmd_bb_x]
    jns command_auto_absx
    neg ax
command_auto_absx:
    mov bx,[si+16]
    sub bx,COMMAND_BB_Y+28
    jns command_auto_absy
    neg bx
command_auto_absy:
    cmp ax,bx
    jae command_auto_max
    mov ax,bx
command_auto_max:
    shr ax,1
    shr ax,1
    xor bx,bx
    mov bl,[si+18]
    neg bx
    add bx,90
    add ax,bx
    xor bx,bx
    mov bl,[si+19]
    shr bl,1
    shr bl,1
    shr bl,1
    shr bl,1
    or bx,bx
    jnz command_auto_divide
    inc bx
command_auto_divide:
    xor dx,dx
    div bx
    mov [cmd_auto_lead],ax
    xor bx,bx
    mov bl,[si+23]
    shl bx,1
    imul word ptr [cmd_dx+bx]
    add [cmd_auto_x],ax
    mov ax,[cmd_auto_lead]
    imul word ptr [cmd_dy+bx]
    add [cmd_auto_y],ax
command_auto_select:
    mov ax,[cmd_auto_x]
    cmp ax,32
    jge command_auto_x_low
    mov ax,32
command_auto_x_low:
    cmp ax,736
    jle command_auto_x_ready
    mov ax,736
command_auto_x_ready:
    mov cl,6
    shr ax,cl
    mov [cmd_sel_x],al
    mov ax,[cmd_auto_y]
    cmp ax,112
    jge command_auto_y_low
    mov ax,112
command_auto_y_low:
    cmp ax,480
    jle command_auto_y_ready
    mov ax,480
command_auto_y_ready:
    shr ax,cl
    mov [cmd_sel_y],al
    mov ax,[cmd_auto_weapon]
    mov [cmd_weapon],al
    call command_order
    cmp byte ptr [cmd_in_range],0
    je command_auto_next_weapon
    cmp byte ptr [cmd_blocked],0
    jne command_auto_next_weapon
    cmp byte ptr [cmd_weapon],2
    jne command_auto_send
    cmp byte ptr [cmd_lock],255
    je command_auto_next_weapon
command_auto_send:
    call command_fire
    ret
command_auto_next_weapon:
    dec word ptr [cmd_auto_weapon]
    jns command_auto_try
command_auto_next_contact:
    inc word ptr [cmd_auto_slot]
    cmp word ptr [cmd_auto_slot],4
    jb command_auto_contact
command_auto_done:
    ret
cmd_wave_file: .asciz "WAVE.BIN"
cmd_wave_trace_file: .asciz "WAVE.TRK"
cmd_wave_screen: .asciz "WAVE.B8"
cmd_wave_handle: .word 0
cmd_wave_header: .space 12
cmd_wave_result: .space 14
command_wave_capture:
    mov byte ptr [sound_on],0
    call command_alloc
    call command_video
    mov byte ptr [cmd_level],1
    cmp byte ptr [0x88],'T'
    jne command_wave_level_arg
    mov byte ptr [cmd_wave_tactics],1
    mov byte ptr [cmd_level],10
    jmp command_wave_level_ready
command_wave_level_arg:
    mov al,[0x88]
    sub al,'0'
    cmp al,1
    jb command_wave_level_ready
    cmp al,9
    ja command_wave_level_ready
    cmp byte ptr [0x89],'0'
    jne command_wave_store_level
    mov al,10
command_wave_store_level:
    mov [cmd_level],al
command_wave_level_ready:
    call command_init
    mov dx,offset cmd_wave_trace_file
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov [cmd_wave_handle],ax
    mov bp,12000
command_wave_step:
    push bp
    cmp byte ptr [cmd_wave_tactics],0
    jne command_wave_no_order
    call command_auto_order
command_wave_no_order:
    call command_tick
    test byte ptr [tick_count],7
    jnz command_wave_log
    call command_hud
    call command_render
command_wave_log:
    mov ax,[cmd_bb_x]
    mov [cmd_wave_header],ax
    mov ax,[tick_count]
    mov [cmd_wave_header+2],ax
    mov al,[cmd_hull]
    mov [cmd_wave_header+4],al
    mov al,[cmd_sunk]
    mov [cmd_wave_header+5],al
    mov al,[cmd_state]
    mov [cmd_wave_header+6],al
    mov al,[cmd_spawned]
    mov [cmd_wave_header+7],al
    mov ax,word ptr [cmd_sel_x]
    mov [cmd_wave_header+8],ax
    mov al,[cmd_weapon]
    mov [cmd_wave_header+10],al
    mov al,[cmd_lock]
    mov [cmd_wave_header+11],al
    mov bx,[cmd_wave_handle]
    mov dx,offset cmd_wave_header
    mov cx,12
    mov ah,0x40
    int 0x21
    mov dx,offset cmd_enemies
    mov cx,4*CE_SIZE
    mov ah,0x40
    int 0x21
    pop bp
    cmp byte ptr [cmd_wave_tactics],0
    je command_wave_no_capture
    test word ptr [tick_count],511
    jnz command_wave_no_capture
    push bp
    mov ax,[tick_count]
    mov cl,9
    shr ax,cl
    add al,'0'
    mov [cmd_tactic_frame+4],al
    mov dx,offset cmd_tactic_frame
    call command_capture
    pop bp
command_wave_no_capture:
    cmp byte ptr [cmd_wave_tactics],0
    je command_wave_state_test
    cmp word ptr [tick_count],3600
    jae command_wave_end
command_wave_state_test:
    cmp byte ptr [cmd_state],0
    jne command_wave_end
    dec bp
    jnz command_wave_step
command_wave_end:
    mov bx,[cmd_wave_handle]
    mov ah,0x3e
    int 0x21
    call command_hud
    call command_render
    mov dx,offset cmd_wave_screen
    call command_capture
    mov ax,[tick_count]
    mov [cmd_wave_result],ax
    mov al,[cmd_sunk]
    mov [cmd_wave_result+2],al
    mov al,[cmd_hull]
    mov [cmd_wave_result+3],al
    mov al,[cmd_state]
    mov [cmd_wave_result+4],al
    mov al,[cmd_spawned]
    mov [cmd_wave_result+5],al
    mov al,[cmd_level]
    mov [cmd_wave_result+6],al
    mov al,[cmd_goal]
    mov [cmd_wave_result+7],al
    mov ax,[cmd_fire_counts]
    mov [cmd_wave_result+8],ax
    mov ax,[cmd_fire_counts+2]
    mov [cmd_wave_result+10],ax
    mov ax,[cmd_fire_counts+4]
    mov [cmd_wave_result+12],ax
    mov dx,offset cmd_wave_file
    mov si,offset cmd_wave_result
    mov cx,14
    call command_write_blob
    jmp command_diagnostic_exit
cmd_wave_tactics: .byte 0
cmd_tactic_frame: .asciz "TACT0.B8"
cmd_bench_start: .word 0
cmd_bench_result: .word 0
cmd_bench_file: .asciz "BENCH.BIN"
cmd_bench_screen: .asciz "BENCH.B8"
command_bench_capture:
    mov byte ptr [sound_on],0
    call command_alloc
    call command_video
    call command_init
    call command_render
    call command_read_tick
    mov [cmd_bench_start],ax
    mov bp,200
command_bench_step:
    push bp
    call command_tick
    call command_hud
    cmp byte ptr [0x84],'F'
    jne command_bench_dirty
    mov byte ptr [cmd_full_frame],1
command_bench_dirty:
    call command_render
    pop bp
    dec bp
    jnz command_bench_step
    call command_read_tick
    sub ax,[cmd_bench_start]
    mov [cmd_bench_result],ax
    mov dx,offset cmd_bench_file
    mov si,offset cmd_bench_result
    mov cx,2
    call command_write_blob
    mov dx,offset cmd_bench_screen
    call command_capture
    jmp command_diagnostic_exit

command_cursor_file: .asciz "CURSOR.BIN"
command_gun_range_file: .asciz "RANGEG.BIN"
command_mortar_range_file: .asciz "RANGEM.BIN"
command_missile_range_file: .asciz "RANGEX.BIN"
command_rock_pre_file: .asciz "ROCKPRE.BIN"
command_rock_hit_file: .asciz "ROCKHIT.BIN"
command_rock_clear_file: .asciz "ROCKC.BIN"
command_rock_full_file: .asciz "ROCKF.BIN"
command_west_file: .asciz "WEST.BIN"
command_scene_log_file: .asciz "SCENE.BIN"
command_scene_log: .space 16
command_extra_scenes:
    call command_init
    mov byte ptr [key_state+0x4d],1
    call command_controls
    mov byte ptr [key_state+0x4d],0
    call command_hud
    call command_render
    mov dx,offset command_cursor_file
    call command_capture
    mov byte ptr [cmd_sel_x],6
    mov byte ptr [cmd_sel_y],3
    mov byte ptr [cmd_weapon],0
    call command_order
    call command_hud
    call command_render
    mov dx,offset command_gun_range_file
    call command_capture
    mov al,[cmd_in_range]
    mov [command_scene_log],al
    mov byte ptr [cmd_weapon],1
    call command_order
    call command_hud
    call command_render
    mov dx,offset command_mortar_range_file
    call command_capture
    mov al,[cmd_in_range]
    mov [command_scene_log+1],al
    mov byte ptr [cmd_weapon],2
    call command_order
    call command_hud
    call command_render
    mov dx,offset command_missile_range_file
    call command_capture
    mov al,[cmd_in_range]
    mov [command_scene_log+2],al
    call command_test_target
    mov word ptr [cmd_bb_x],192
    mov word ptr [cmd_enemies+2],160
    mov word ptr [cmd_enemies+4],240
    mov byte ptr [cmd_enemies+20],255
    mov byte ptr [cmd_sel_x],2
    mov byte ptr [cmd_sel_y],2
    mov byte ptr [cmd_weapon],2
    mov word ptr [cmd_spawn_wait],1000

    call command_order
    call command_hud
    call command_render
    mov dx,offset command_rock_pre_file
    call command_capture
    mov al,[cmd_blocked]
    mov [command_scene_log+3],al
    call command_fire
    mov bp,60
command_rock_scene_step:
    push bp
    call command_tick
    pop bp
    dec bp
    jnz command_rock_scene_step
    call command_hud
    call command_render
    mov dx,offset command_rock_hit_file
    call command_capture
    mov al,[cmd_message]
    mov [command_scene_log+4],al
    mov al,[cmd_enemies+1]
    mov [command_scene_log+5],al
    mov al,[cmd_hull]
    mov [command_scene_log+6],al
    mov bp,30
command_rock_scene_clear:
    push bp
    call command_tick
    pop bp
    dec bp
    jnz command_rock_scene_clear
    call command_hud
    call command_render
    mov dx,offset command_rock_clear_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset command_rock_full_file
    call command_capture
    mov byte ptr [cmd_bb_dir],3
    call command_paint_boss

    call command_render
    mov dx,offset command_west_file
    call command_capture
    mov dx,offset command_scene_log_file
    mov si,offset command_scene_log
    mov cx,16
    call command_write_blob
    call command_radar_scenes
    call command_cinema_scenes
    ret

cmd_radcold_file: .asciz "RADCOLD.BIN"
cmd_radnew_file: .asciz "RADNEW.BIN"
cmd_radold_file: .asciz "RADOLD.BIN"
cmd_raddim_file: .asciz "RADDIM.BIN"
cmd_radgone_file: .asciz "RADGONE.BIN"
cmd_radeast_file: .asciz "RADEAST.BIN"
cmd_radsouth_file: .asciz "RADSOUTH.BIN"
cmd_radwest_file: .asciz "RADWEST.BIN"
cmd_radfull_file: .asciz "RADFULL.BIN"
command_radar_scenes:
    call command_init
    mov word ptr [cmd_bb_x],384

    mov byte ptr [cmd_enemies],1
    mov byte ptr [cmd_enemies+1],3
    mov word ptr [cmd_enemies+2],640
    mov byte ptr [cmd_enemies+21],3
    mov word ptr [cmd_enemies+4],COMMAND_BB_Y+256
    mov byte ptr [cmd_enemies+20],3
    mov byte ptr [cmd_sel_x],10
    mov byte ptr [cmd_sel_y],3
    mov byte ptr [cmd_weapon],2
    call command_radar_tick
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_radcold_file
    call command_capture
    mov dx,256
    mov cx,256
    call angle64
    mov [cmd_radar_phase],al
    call command_radar_tick
    call command_hud
    call command_render
    mov dx,offset cmd_radnew_file
    call command_capture
    mov dx,offset cmd_coord_file
    mov si,offset cmd_enemies+14
    mov cx,4
    call command_write_blob
    mov byte ptr [cmd_enemies],0
    mov bp,45
    call command_radar_age_scene
    mov dx,offset cmd_radold_file
    call command_capture
    mov bp,30
    call command_radar_age_scene
    mov dx,offset cmd_raddim_file
    call command_capture
    mov bp,15
    call command_radar_age_scene
    mov dx,offset cmd_radgone_file
    call command_capture
    mov byte ptr [cmd_radar_phase],16
    call command_render
    mov dx,offset cmd_radeast_file
    call command_capture
    mov byte ptr [cmd_radar_phase],32
    call command_render
    mov dx,offset cmd_radsouth_file
    call command_capture
    mov byte ptr [cmd_radar_phase],48
    call command_render
    mov dx,offset cmd_radwest_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_radfull_file
    call command_capture
    ret
command_radar_age_scene:
    push bp
    call command_radar_tick
    pop bp
    dec bp
    jnz command_radar_age_scene
    call command_hud
    call command_render
    ret
cmd_coord_file: .asciz "COORD.BIN"
cmd_gun0_file: .asciz "GUN0.BIN"
cmd_gun3_file: .asciz "GUN3.BIN"
cmd_gun6_file: .asciz "GUN6.BIN"
cmd_gun12_file: .asciz "GUN12.BIN"
cmd_gun26_file: .asciz "GUN26.BIN"
cmd_gun36_file: .asciz "GUN36.BIN"
cmd_gunfull_file: .asciz "GUNFULL.BIN"
cmd_mortar_file: .asciz "MORTAR.BIN"
cmd_rocket_file: .asciz "ROCKET.BIN"
cmd_nearmiss_file: .asciz "NEARMISS.BIN"
cmd_hitflash_file: .asciz "HITFLASH.BIN"
cmd_hitsmoke_file: .asciz "HITSMOKE.BIN"
cmd_hitclean_file: .asciz "HITCLEAN.BIN"
cmd_hitfull_file: .asciz "HITFULL.BIN"
cmd_cinema_file: .asciz "CINEMA.BIN"
cmd_cinema_log: .space 8
command_cinema_scenes:
    call command_test_target
    mov word ptr [cmd_spawn_wait],1000
    mov byte ptr [cmd_weapon],0
    call command_fire
    call command_hud
    call command_render
    mov dx,offset cmd_gun0_file
    call command_capture
    mov bp,3
    call command_cinema_advance
    mov dx,offset cmd_gun3_file
    call command_capture
    mov bp,3
    call command_cinema_advance
    mov dx,offset cmd_gun6_file
    call command_capture
    mov bp,6
    call command_cinema_advance
    mov dx,offset cmd_gun12_file
    call command_capture
    mov bp,14
    call command_cinema_advance
    mov dx,offset cmd_gun26_file
    call command_capture
    mov bp,10
    call command_cinema_advance
    mov dx,offset cmd_gun36_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_gunfull_file
    call command_capture
    mov al,[cmd_launch_age]
    mov [cmd_cinema_log+3],al
    call command_test_target
    mov word ptr [cmd_spawn_wait],1000
    mov byte ptr [cmd_weapon],1
    mov byte ptr [cmd_sel_y],4
    call command_fire
    mov bp,5
    call command_cinema_advance
    mov dx,offset cmd_mortar_file
    call command_capture
    call command_test_target
    mov word ptr [cmd_spawn_wait],1000
    mov byte ptr [cmd_weapon],2
    call command_fire
    mov bp,4
    call command_cinema_advance
    mov dx,offset cmd_rocket_file
    call command_capture
    call command_init
    mov word ptr [cmd_spawn_wait],1000
    mov ax,132
    call command_incoming_fixture
    mov bp,16
    call command_cinema_advance
    mov dx,offset cmd_nearmiss_file
    call command_capture
    mov al,[cmd_hull]
    mov [cmd_cinema_log],al
    mov ax,40
    call command_incoming_fixture
    mov bp,5
    call command_cinema_advance
    mov dx,offset cmd_hitflash_file
    call command_capture
    mov al,[cmd_hull]
    mov [cmd_cinema_log+1],al
    mov bp,6
    call command_cinema_advance
    mov dx,offset cmd_hitsmoke_file
    call command_capture
    mov bp,35
    call command_cinema_advance
    mov dx,offset cmd_hitclean_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_hitfull_file
    call command_capture
    mov al,[cmd_cinema_hits]
    mov [cmd_cinema_log+2],al
    mov word ptr [cmd_cinema_log+4],COMMAND_BB_Y
    mov dx,offset cmd_cinema_file
    mov si,offset cmd_cinema_log
    mov cx,8
    call command_write_blob
    call command_end_scenes
    call command_blind_scenes
    call command_distance_scenes
    call command_new_scenes
    ret
command_cinema_advance:
    push bp
    call command_tick
    pop bp
    dec bp
    jnz command_cinema_advance
    call command_hud
    call command_render
    ret
cmd_lost_file: .asciz "LOST.BIN"
cmd_lostfull_file: .asciz "LOSTFULL.BIN"
cmd_retry_file: .asciz "RETRY.BIN"
cmd_retryfull_file: .asciz "RETRYFUL.BIN"
cmd_won_file: .asciz "WON.BIN"
cmd_end_file: .asciz "END.BIN"
cmd_end_log: .space 4
command_end_scenes:
    call command_init
    mov byte ptr [cmd_state],2
    mov byte ptr [cmd_hull],0
    mov al,11
    call command_set_message
    call command_hud
    call command_render
    mov dx,offset cmd_lost_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_lostfull_file
    call command_capture
    mov byte ptr [key_pressed+0x1c],1
    call command_controls
    call command_hud
    call command_render
    mov dx,offset cmd_retry_file
    call command_capture
    mov al,[cmd_state]
    mov [cmd_end_log],al
    mov al,[cmd_hull]
    mov [cmd_end_log+1],al
    mov al,[cmd_launch_age]
    mov [cmd_end_log+2],al
    mov al,byte ptr [cmd_reload]
    mov [cmd_end_log+3],al
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_retryfull_file
    call command_capture
    mov byte ptr [cmd_state],1
    mov byte ptr [cmd_sunk],8
    mov al,10
    call command_set_message
    call command_hud
    call command_render
    mov dx,offset cmd_won_file
    call command_capture
    mov dx,offset cmd_end_file
    mov si,offset cmd_end_log
    mov cx,4
    call command_write_blob
    ret
cmd_blind0_file: .asciz "BLIND0.BIN"
cmd_blind1_file: .asciz "BLIND1.BIN"
cmd_blindend_file: .asciz "BLINDEND.BIN"
cmd_blind_file: .asciz "BLIND.BIN"
cmd_blind_log: .space 16
command_blind_scenes:
    call command_init
    mov word ptr [cmd_spawn_wait],1000
    mov byte ptr [cmd_weapon],2
    mov byte ptr [cmd_sel_x],6
    mov byte ptr [cmd_sel_y],1
    call command_fire
    mov al,[cmd_shots]
    mov [cmd_blind_log],al
    mov al,[cmd_shots+16]
    mov [cmd_blind_log+1],al
    mov al,[cmd_message]
    mov [cmd_blind_log+2],al
    call command_hud
    call command_render
    mov dx,offset cmd_blind0_file
    call command_capture
    mov bp,8
    call command_cinema_advance
    mov dx,offset cmd_blind1_file
    call command_capture
    mov bp,160
command_blind_scene_advance:
    push bp
    call command_tick
    pop bp
    cmp byte ptr [cmd_shots],0
    je command_blind_scene_impact
    dec bp
    jnz command_blind_scene_advance
command_blind_scene_impact:
    call command_hud
    call command_render
    mov dx,offset cmd_blindend_file
    call command_capture
    mov al,[cmd_shots]
    mov [cmd_blind_log+3],al
    mov al,[cmd_message]
    mov [cmd_blind_log+4],al
    mov al,[cmd_effects+1]
    mov [cmd_blind_log+5],al
    mov ax,[cmd_effects+2]
    mov [cmd_blind_log+6],ax
    mov ax,[cmd_effects+4]
    mov [cmd_blind_log+8],ax
    mov al,[cmd_hull]
    mov [cmd_blind_log+10],al
    mov dx,offset cmd_blind_file
    mov si,offset cmd_blind_log
    mov cx,16
    call command_write_blob
    ret
cmd_distin_file: .asciz "DISTIN.BIN"
cmd_distout_file: .asciz "DISTOUT.BIN"
cmd_distgun_file: .asciz "DISTGUN.BIN"
cmd_distback_file: .asciz "DISTBACK.BIN"
cmd_distfull_file: .asciz "DISTFULL.BIN"
cmd_edgein_file: .asciz "EDGEIN.BIN"
cmd_edgeout_file: .asciz "EDGEOUT.BIN"
cmd_distlog_file: .asciz "DIST.BIN"
cmd_distlog: .space 12
command_distance_scenes:
    call command_init
    mov byte ptr [cmd_weapon],0
    mov byte ptr [cmd_sel_x],6
    mov byte ptr [cmd_sel_y],2
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_distin_file
    call command_capture
    mov ax,[cmd_distance10]
    mov [cmd_distlog],ax
    mov byte ptr [cmd_sel_y],3
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_distout_file
    call command_capture
    mov ax,[cmd_distance10]
    mov [cmd_distlog+2],ax
    mov byte ptr [cmd_weapon],1
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_distgun_file
    call command_capture
    mov byte ptr [cmd_weapon],0
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_distback_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_distfull_file
    call command_capture
    mov word ptr [cmd_bb_x],272
    mov byte ptr [cmd_sel_y],2
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_edgein_file
    call command_capture
    mov ax,[cmd_distance10]
    mov [cmd_distlog+4],ax
    mov al,[cmd_in_range]
    mov [cmd_distlog+8],al
    mov word ptr [cmd_bb_x],264
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_edgeout_file
    call command_capture
    mov ax,[cmd_distance10]
    mov [cmd_distlog+6],ax
    mov al,[cmd_in_range]
    mov [cmd_distlog+9],al
    mov dx,offset cmd_distlog_file
    mov si,offset cmd_distlog
    mov cx,12
    call command_write_blob
    ret
