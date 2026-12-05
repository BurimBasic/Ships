# Real DOS checks of the public fire-order path, actual projectile travel,
# progression, hull clearance and interrupt-latched controls.
command_rules_tests:
    mov byte ptr [cmd_level],1
    call command_init
    mov byte ptr [cmd_stage],1
    mov bp,offset cmd_range_cases
command_rule_range:
    mov al,ds:[bp]
    cmp al,255
    je command_rule_terrain
    mov [cmd_weapon],al
    mov al,ds:[bp+1]
    mov [cmd_sel_y],al
    push bp
    call command_order
    pop bp
    mov al,ds:[bp+2]
    cmp [cmd_in_range],al
    jne command_test_fail
    add bp,3
    jmp command_rule_range
command_rule_terrain:
    mov byte ptr [cmd_stage],2
    mov word ptr [cmd_bb_x],192
    mov byte ptr [cmd_sel_x],2
    mov byte ptr [cmd_sel_y],5
    mov byte ptr [cmd_weapon],1
    call command_order
    cmp byte ptr [cmd_blocked],0
    jne command_test_fail
    mov byte ptr [cmd_weapon],2
    call command_order
    cmp byte ptr [cmd_blocked],2
    jne command_test_fail
    mov byte ptr [cmd_weapon],1
    mov byte ptr [cmd_enemies],1
    mov byte ptr [cmd_enemies+1],3
    mov word ptr [cmd_enemies+2],160
    mov word ptr [cmd_enemies+4],352
    call command_fire
    mov bp,200
command_rule_mortar_flight:
    push bp
    call command_shots_tick
    pop bp
    dec bp
    jnz command_rule_mortar_flight
    cmp byte ptr [cmd_sunk],1
    jne command_test_fail
    mov byte ptr [cmd_stage],3
    call command_init
    mov byte ptr [cmd_weapon],2
    mov byte ptr [cmd_sel_y],0
    call command_fire
    cmp byte ptr [cmd_message],3
    jne command_test_fail
    cmp word ptr [cmd_reload+4],0
    jne command_test_fail
    mov byte ptr [cmd_sel_y],1
    call command_fire
    cmp byte ptr [cmd_shots],1
    jne command_test_fail
    cmp byte ptr [cmd_shots+16],255
    jne command_test_fail
    mov bp,180
command_rule_coordinate_flight:
    push bp
    call command_shots_tick
    pop bp
    dec bp
    jnz command_rule_coordinate_flight
    cmp byte ptr [cmd_message],13
    jne command_test_fail
    mov byte ptr [cmd_stage],4
    mov byte ptr [cmd_level],1
command_rule_level:
    call command_init
    mov al,[cmd_goal]
    cmp al,4
    jb command_test_fail
    cmp al,16
    ja command_test_fail
    mov word ptr [cmd_spawn_wait],0
    call command_spawn
    cmp byte ptr [cmd_enemies+1],2
    jne command_test_fail
    cmp byte ptr [cmd_enemies+20],1
    jne command_test_fail
    mov byte ptr [cmd_enemies],0
    mov byte ptr [cmd_spawned],3
    mov word ptr [cmd_spawn_wait],0
    call command_spawn
    mov al,[cmd_enemies+21]
    cmp al,2
    jb command_test_fail
    cmp al,5
    ja command_test_fail
    inc byte ptr [cmd_level]
    cmp byte ptr [cmd_level],10
    jbe command_rule_level
    mov byte ptr [cmd_stage],5
    mov byte ptr [cmd_level],1
    call command_init
    mov byte ptr [cmd_state],1
    call command_fire
    cmp byte ptr [cmd_level],2
    jne command_test_fail
    cmp byte ptr [cmd_goal],5
    jne command_test_fail
    mov byte ptr [cmd_state],2
    mov byte ptr [key_pressed+0x1c],1
    call command_controls
    cmp byte ptr [cmd_state],0
    jne command_test_fail
    cmp word ptr [cmd_reload],36
    jne command_test_fail
    mov byte ptr [key_pressed+0x44],1
    call command_controls
    cmp byte ptr [cmd_level],10
    jne command_test_fail
    cmp byte ptr [cmd_goal],16
    jne command_test_fail
    mov byte ptr [cmd_stage],6
    mov si,offset cmd_enemies
    mov byte ptr [si],1
    mov byte ptr [si+21],2
    mov byte ptr [si+25],1
    mov word ptr [si+2],416
    mov word ptr [si+4],464
    call command_enemy_attack
    cmp word ptr [si+28],0
    jne command_test_fail
    mov word ptr [si+2],416
    mov word ptr [si+4],112
    call command_enemy_attack
    cmp word ptr [si+28],1
    jne command_test_fail
    cmp byte ptr [si+24],2
    jne command_test_fail
    mov byte ptr [cmd_level],1
    call command_init
    ret
cmd_range_cases:
    .byte 0,2,1, 0,3,0, 1,3,0, 1,4,1, 1,7,1
    .byte 2,0,0, 2,1,1, 2,4,1, 2,5,0, 255
