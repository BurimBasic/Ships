tests_cover:
    mov byte ptr [test_stage],19
    mov byte ptr [level],10
    call level_init
    mov si,[boss_ptr]
    call enemy_fire
    cmp word ptr [shots+8],18
    jne test_fail
    cmp word ptr [shots+4*SHOT_SIZE+10],128
    jb test_fail
    cmp word ptr [shots+4*SHOT_SIZE+10],224
    ja test_fail
    cmp word ptr [shots+4*SHOT_SIZE+8],20
    ja test_fail
    mov byte ptr [test_stage],20
    mov byte ptr [level],1
    call level_init
    mov word ptr [player_x],192
    mov word ptr [player_y],240
    mov ax,192
    mov bx,136
    mov dl,4
    mov byte ptr [shot_type],2
    mov byte ptr [shot_owner],1
    mov word ptr [shot_life],32
    mov word ptr [target_x],192
    mov word ptr [target_y],240
    call shot_create
    mov bp,12
test_mountain_impact:
    call shots_tick
    dec bp
    jnz test_mountain_impact
    cmp byte ptr [shots],0
    jne test_fail
    cmp byte ptr [lives],3
    jne test_fail
    mov byte ptr [test_stage],21
    call tests_clear_shots
    mov ax,144
    mov bx,136
    mov dl,4
    mov word ptr [target_x],144
    call shot_create
    mov bp,12
test_low_shore_flight:
    call shots_tick
    dec bp
    jnz test_low_shore_flight
    cmp byte ptr [shots],1
    jne test_fail
    mov byte ptr [test_stage],22
    mov byte ptr [level],5
    call level_init
    mov word ptr [air_wave],0
    call planes_tick
    cmp word ptr [planes+2],442
    jne test_fail
    cmp word ptr [planes+4],39
    jne test_fail
    cmp word ptr [planes+PLANE_SIZE+4],57
    jne test_fail
    mov si,[boss_ptr]
    mov byte ptr [si+7],9
    mov word ptr [si+2],624
    mov bp,6
test_carrier_launch_margin:
    call boss_move
    dec bp
    jnz test_carrier_launch_margin
    cmp word ptr [si+2],624
    jne test_fail
    mov byte ptr [level],1
    call level_init
    mov byte ptr [planes],1
    mov byte ptr [planes+1],4
    mov word ptr [planes+2],400
    mov word ptr [planes+4],200
    mov byte ptr [planes+6],30
    mov word ptr [planes+8],400
    mov word ptr [planes+10],224
    mov word ptr [player_x],400
    mov word ptr [player_y],224
    call planes_tick
    cmp byte ptr [shots+1],3
    jne test_fail
    cmp word ptr [shots+10],40
    jne test_fail
    cmp byte ptr [planes+7],1
    jne test_fail
    mov byte ptr [test_stage],23
    push ds
    pop es
    mov bx,offset delta_test_bits
    mov di,offset scratch
    mov dx,0x8080
    mov cx,2
    call decode_delta3
    cmp byte ptr [scratch],160
    jne test_fail
    cmp byte ptr [scratch+1],128
    jne test_fail
    mov byte ptr [test_stage],24
    call tests_clear_shots
    mov di,offset shots
    mov cx,SHOT_COUNT-1
test_reserved_slots:
    mov byte ptr [di],1
    add di,SHOT_SIZE
    loop test_reserved_slots
    mov byte ptr [shot_owner],1
    mov byte ptr [shot_type],0
    mov word ptr [shot_life],86
    mov ax,400
    mov bx,240
    mov dl,0
    call shot_create
    cmp byte ptr [shots+(SHOT_COUNT-1)*SHOT_SIZE],0
    jne test_fail
    mov byte ptr [shot_owner],0
    call shot_create
    cmp byte ptr [shots+(SHOT_COUNT-1)*SHOT_SIZE],1
    jne test_fail
    call tests_tactical
    call tests_rocket_cover
    ret

delta_test_bits: .byte 0xe0
cover_initial: .asciz "COVER0.BIN"
cover_impact: .asciz "COVERHIT.BIN"
cover_clean: .asciz "COVERC.BIN"
cover_full: .asciz "COVERF.BIN"
cover_scenes:
    mov byte ptr [level],1
    call level_init
    mov ax,192
    mov bx,240
    call scene_player
    mov word ptr [camera_x],80
    mov word ptr [camera_y],64
    mov si,offset enemies
    mov ax,192
    mov bx,96
    mov dl,4
    call scene_ship
    mov word ptr [target_x],192
    mov word ptr [target_y],240
    mov byte ptr [shot_owner],1
    mov byte ptr [shot_type],2
    mov word ptr [shot_life],32
    mov dl,4
    call shot_create
    call scene_draw
    mov dx,offset cover_initial
    call capture_screen
    mov bp,22
cover_visual_flight:
    push bp
    call effects_tick
    call shots_tick
    call scene_draw
    pop bp
    dec bp
    jnz cover_visual_flight
    mov dx,offset cover_impact
    call capture_screen
    mov bp,40
cover_visual_clear:
    push bp
    call effects_tick
    call scene_draw
    pop bp
    dec bp
    jnz cover_visual_clear
    mov dx,offset cover_clean
    call capture_screen
    mov byte ptr [scene_valid],0
    call scene_draw
    mov dx,offset cover_full
    call capture_screen
    call rocket_cover_scenes
    ret
