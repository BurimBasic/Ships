tests_tactical:
    mov byte ptr [test_stage],25
    mov byte ptr [level],1
    call level_init
    mov ax,400
    mov bx,240
    call scene_player
    mov byte ptr [player_dir],1
    mov ax,408
    mov bx,248
    call player_hit
    jc test_fail
    mov ax,400
    mov bx,240
    call player_hit
    jnc test_fail
    mov ax,406
    mov bx,234
    call player_hit
    jnc test_fail
    mov byte ptr [test_stage],26
    mov si,offset enemies
    mov ax,400
    mov bx,160
    mov dl,4
    call scene_ship
    mov byte ptr [radar_phase],16
    call radar_tick
    cmp byte ptr [radar_contacts+4],0
    jne test_fail
    mov byte ptr [radar_phase],63
    call radar_tick
    cmp byte ptr [radar_contacts+4],76
    jne test_fail
    mov word ptr [enemies+2],432
    call radar_tick
    cmp word ptr [radar_contacts],400
    jne test_fail
    mov byte ptr [enemies],0
    mov bp,76
test_radar_fade:
    push bp
    call radar_tick
    pop bp
    dec bp
    jnz test_radar_fade
    cmp byte ptr [radar_contacts+4],0
    jne test_fail
    mov byte ptr [test_stage],27
    call level_init
    mov ax,112
    mov bx,48
    call scene_player
    mov word ptr [camera_x],0
    mov word ptr [camera_y],0
    mov word ptr [spawn_wait],0
    call enemy_spawn_tick
    cmp byte ptr [enemies],1
    jne test_fail
    mov ax,[enemies+2]
    sub ax,112
    mov bx,[enemies+4]
    sub bx,48
    call pilot_distance
    cmp ax,96
    jb test_fail
    cmp word ptr [enemies+2],304
    jbe test_fail
    mov byte ptr [test_stage],28
    call level_init
    mov si,offset enemies
    mov ax,400
    mov bx,400
    mov dl,4
    call scene_ship
    mov word ptr [harbor_cooldown],0
    mov word ptr [harbor_cooldown+2],108
    call harbor_tick
    cmp byte ptr [shots+13],2
    jne test_fail
    cmp word ptr [harbor_cooldown],126
    jne test_fail
    mov bp,32
test_harbor_hits:
    push bp
    call shots_tick
    pop bp
    dec bp
    jnz test_harbor_hits
    cmp byte ptr [enemies+7],1
    jne test_fail
    mov byte ptr [test_stage],29
    call tests_clear_shots
    mov byte ptr [level],7
    mov word ptr [player_x],700
    mov word ptr [player_y],440
    mov word ptr [player_vx],28
    mov si,offset enemies
    call enemy_fire
    cmp word ptr [target_x],400
    jne test_fail
    cmp word ptr [target_y],488
    jne test_fail
    mov word ptr [si+2],112
    mov byte ptr [si+18],1
    mov byte ptr [si+19],0
    call enemy_move
    cmp byte ptr [si+18],0
    jne test_fail
    mov byte ptr [test_stage],30
    mov byte ptr [level],1
    call level_init
    mov byte ptr [autopilot],1
    mov word ptr [player_vx],0
    mov word ptr [player_vy],0
    mov byte ptr [shots],1
    mov byte ptr [shots+13],1
    mov word ptr [shots+2],3200
    mov word ptr [shots+4],3000
    mov word ptr [shots+6],0
    mov word ptr [shots+8],24
    mov byte ptr [shots+12],4
    call auto_threat_scan
    jnc test_fail
    call auto_sidestep
    jnc test_fail
    mov byte ptr [autopilot],0
    mov byte ptr [test_stage],31
    call level_init
    mov si,offset planes+PLANE_SIZE
    mov byte ptr [si],1
    mov byte ptr [si+1],4
    mov word ptr [si+2],400
    mov word ptr [si+4],440
    mov byte ptr [si+6],120
    mov byte ptr [si+7],2
    call planes_tick
    cmp byte ptr [shots+1],3
    jne test_fail
    cmp word ptr [shots+14],400
    jne test_fail
    cmp word ptr [shots+16],488
    jne test_fail
    mov bp,40
test_air_base:
    push bp
    call shots_tick
    pop bp
    dec bp
    jnz test_air_base
    cmp byte ptr [harbor_hp],7
    jne test_fail
    ret
