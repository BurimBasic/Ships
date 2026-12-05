cmd_probe_x: .word 0
cmd_probe_y: .word 0
cmd_probe_col: .word 0
cmd_probe_end_col: .word 0
cmd_probe_row: .word 0
cmd_probe_end_row: .word 0
command_water_clear:
    push ax
    push bx
    push cx
    push dx
    mov [cmd_probe_x],ax
    mov [cmd_probe_y],bx
    sub ax,14
    cmp ax,16
    jb command_water_blocked
    mov cl,4
    shr ax,cl
    mov [cmd_probe_col],ax
    mov ax,[cmd_probe_x]
    add ax,14
    cmp ax,751
    ja command_water_blocked
    shr ax,cl
    mov [cmd_probe_end_col],ax
    mov ax,bx
    sub ax,14
    js command_water_blocked
    shr ax,cl
    mov [cmd_probe_row],ax
    add bx,14
    cmp bx,495
    ja command_water_blocked
    shr bx,cl
    mov [cmd_probe_end_row],bx
command_water_row:
    mov ax,[cmd_probe_row]
    mov bx,ax
    shl ax,1
    add bx,ax
    mov cl,4
    shl bx,cl
    add bx,[cmd_probe_col]
    mov dx,[cmd_probe_col]
command_water_col:
    cmp byte ptr [command_map+bx],4
    jae command_water_blocked
    inc bx
    inc dx
    cmp dx,[cmd_probe_end_col]
    jbe command_water_col
    inc word ptr [cmd_probe_row]
    mov ax,[cmd_probe_row]
    cmp ax,[cmd_probe_end_row]
    jbe command_water_row
    clc
    jmp command_water_return
command_water_blocked:
    stc
command_water_return:
    pop dx
    pop cx
    pop bx
    pop ax
    ret
command_separation:
    push ax
    push bx
    push cx
    push dx
    push di
    mov [cmd_probe_x],ax
    mov [cmd_probe_y],bx
    mov di,offset cmd_enemies
    mov cx,4
command_separation_loop:
    cmp di,si
    je command_separation_next
    cmp byte ptr [di],0
    je command_separation_next
    mov dx,[cmd_probe_x]
    sub dx,[di+2]
    jns command_sep_x
    neg dx
command_sep_x:
    cmp dx,28
    jae command_separation_next
    mov dx,[cmd_probe_y]
    sub dx,[di+4]
    jns command_sep_y
    neg dx
command_sep_y:
    cmp dx,28
    jb command_separation_blocked
command_separation_next:
    add di,CE_SIZE
    loop command_separation_loop
    clc
    jmp command_separation_return
command_separation_blocked:
    stc
command_separation_return:
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret
command_spawn:
    mov al,[cmd_goal]
    cmp [cmd_spawned],al
    jae command_spawn_done
    cmp word ptr [cmd_spawn_wait],0
    je command_spawn_slot
    dec word ptr [cmd_spawn_wait]
    ret
command_spawn_slot:
    mov si,offset cmd_enemies
    xor bp,bp
command_spawn_find:
    cmp byte ptr [si],0
    je command_spawn_create
    add si,CE_SIZE
    inc bp
    cmp bp,4
    jb command_spawn_find
    ret
command_spawn_create:
    mov bx,bp
    shl bx,1
    mov ax,[command_spawn_x+bx]
    mov bx,[command_spawn_y+bx]
    call command_water_clear
    jc command_spawn_retry
    call command_separation
    jc command_spawn_retry
    mov [si+2],ax
    mov [si+4],bx
    mov byte ptr [si],1
    xor ax,ax
    xor bx,bx
    mov bl,[cmd_level]
    dec bx
    mov bl,[cmd_level_maxhp+bx]
    dec bl
    mov al,[cmd_spawned]
    div bl
    mov al,ah
    add al,2
    mov [si+1],al
    mov [si+21],al
    dec al
    mov [si+20],al
    mov byte ptr [si+24],0
    mov al,[cmd_spawned]
    and al,1
    mov [si+25],al
    cmp byte ptr [si+21],4
    jb command_spawn_role_ready
    mov byte ptr [si+25],2
command_spawn_role_ready:
    mov word ptr [si+26],0
    mov word ptr [si+28],0
    mov word ptr [si+30],0
    mov ax,bp
    mov [si+10],al
    mov byte ptr [si+6],0
    mov byte ptr [si+7],0
    mov word ptr [si+8],90
    mov byte ptr [si+11],0
    mov word ptr [si+12],0
    mov byte ptr [si+18],0
    inc byte ptr [si+22]
    inc byte ptr [cmd_spawned]
    mov ax,96
    xor bx,bx
    mov bl,[cmd_level]
    shl bx,1
    shl bx,1
    sub ax,bx
    mov [cmd_spawn_wait],ax
    ret
command_spawn_retry:
    mov word ptr [cmd_spawn_wait],18
command_spawn_done:
    ret
command_enemies_tick:
    mov si,offset cmd_enemies
    mov cx,4
command_enemy_loop:
    cmp byte ptr [si],0
    je command_enemy_next
    push cx
    inc word ptr [si+26]
    inc byte ptr [si+7]
    mov al,[si+20]
    cmp [si+7],al
    jb command_enemy_reload
    mov byte ptr [si+7],0
    call command_enemy_move
command_enemy_reload:
    cmp word ptr [si+8],0
    je command_enemy_fire
    dec word ptr [si+8]
    jmp command_enemy_pop
command_enemy_fire:
    call command_enemy_attack
command_enemy_pop:
    pop cx
command_enemy_next:
    add si,CE_SIZE
    loop command_enemy_loop
    ret
command_enemy_move:
    mov ax,[si+2]
    mov bx,[si+4]
    cmp byte ptr [si+24],3
    je command_enemy_regroup
    cmp byte ptr [si+11],0
    jne command_enemy_patrol
    mov dx,ax
    and dx,31
    cmp dx,16
    jne command_enemy_step
    mov dx,bx
    and dx,31
    cmp dx,16
    jne command_enemy_step
    mov cl,5
    shr ax,cl
    shr bx,cl
    mov dx,bx
    shl bx,1
    add bx,dx
    shl bx,1
    shl bx,1
    shl bx,1
    add bx,ax
    xor ax,ax
    mov al,[si+10]
    cmp byte ptr [si+24],2
    jne command_enemy_flow_index
    add al,4
command_enemy_flow_index:
    shl ax,1
    mov di,ax
    mov di,[command_flow_ptrs+di]
    mov al,[di+bx]
    cmp al,5
    je command_enemy_arrived
    cmp al,4
    jae command_enemy_stuck
    mov [si+6],al
    jmp command_enemy_step
command_enemy_arrived:
    cmp byte ptr [si+24],2
    je command_enemy_rest
    mov byte ptr [si+24],1
    mov byte ptr [si+11],1
    mov byte ptr [si+6],1
    jmp command_enemy_step
command_enemy_rest:
    mov byte ptr [si+24],3
    mov word ptr [si+26],0
    ret
command_enemy_regroup:
    cmp word ptr [si+26],54
    jb command_enemy_wait
    mov byte ptr [si+24],0
    mov byte ptr [si+11],0
    mov word ptr [si+26],0
command_enemy_wait:
    ret
command_enemy_patrol:
    xor bx,bx
    mov bl,[si+10]
    shl bx,1
    mov ax,[command_goal_x+bx]
    cmp byte ptr [si+11],1
    jne command_patrol_west
    add ax,32
    cmp [si+2],ax
    jb command_enemy_step
    mov byte ptr [si+11],2
    mov byte ptr [si+6],3
    jmp command_enemy_step
command_patrol_west:
    cmp [si+2],ax
    ja command_enemy_step
    mov byte ptr [si+11],1
    mov byte ptr [si+6],1
command_enemy_step:
    mov ax,[si+2]
    mov bx,[si+4]
    xor dx,dx
    mov dl,[si+6]
    shl dx,1
    mov di,dx
    add ax,[cmd_dx+di]
    add bx,[cmd_dy+di]
    call command_water_clear
    jc command_enemy_stuck
    call command_separation
    jc command_enemy_stuck
    mov [si+2],ax
    mov [si+4],bx
    mov word ptr [si+12],0
    # Change flowfields only at a node center, never turn across a coastline.
    cmp byte ptr [si+24],2
    jne command_enemy_move_done
    and ax,31
    cmp ax,16
    jne command_enemy_move_done
    mov ax,bx
    and ax,31
    cmp ax,16
    jne command_enemy_move_done
    cmp bx,272
    jb command_enemy_move_done
    mov byte ptr [si+24],3
    mov word ptr [si+26],0
command_enemy_move_done:
    ret
command_enemy_stuck:
    inc word ptr [si+12]
    ret
command_enemy_attack:
    mov word ptr [si+8],18
    cmp byte ptr [si+24],2
    jae command_enemy_attack_done
    # The bait stays exposed while the second lane approaches. Raiders shoot
    # promptly; heavy hulls make two passes before withdrawing.
    cmp byte ptr [si+25],0
    jne command_enemy_range
    cmp word ptr [si+26],360
    jb command_enemy_attack_done
command_enemy_range:
    mov ax,[si+2]
    sub ax,[cmd_bb_x]
    mov bx,[si+4]
    sub bx,COMMAND_BB_Y
    call command_distance_sq
    xor bx,bx
    mov bl,[si+21]
    sub bl,2
    shl bx,1
    cmp ax,[cmd_enemy_ranges+bx]
    ja command_enemy_attack_done
    mov ax,[si+2]
    mov [cmd_trace_from_x],ax
    mov ax,[si+4]
    mov [cmd_trace_from_y],ax
    mov ax,[cmd_bb_x]
    mov [cmd_trace_to_x],ax
    mov word ptr [cmd_trace_to_y],COMMAND_BB_Y
    mov byte ptr [cmd_trace_kind],0
    mov byte ptr [cmd_trace_record],0
    push si
    call command_trace
    pop si
    cmp byte ptr [cmd_trace_hit],0
    jne command_enemy_attack_done
    xor bx,bx
    mov bl,[si+21]
    sub bl,2
    shl bx,1
    mov ax,[cmd_enemy_reload+bx]
    mov [si+8],ax
    mov byte ptr [cmd_shot_owner],1
    mov byte ptr [cmd_shot_kind],3
    mov byte ptr [cmd_shot_damage],1
    mov byte ptr [cmd_shot_target],255
    mov ax,[si+2]
    mov bx,[si+4]
    mov cx,[cmd_bb_x]
    mov dx,COMMAND_BB_Y
    call command_create_shot
    cmp word ptr [cmd_created],0
    je command_enemy_attack_done
    inc word ptr [si+28]
    # Save the actual firing range for the offline gameplay audit.
    mov ax,[si+2]
    sub ax,[cmd_bb_x]
    mov bx,[si+4]
    sub bx,COMMAND_BB_Y
    call command_distance_sq
    mov [si+30],ax
    cmp byte ptr [cmd_level],1
    je command_enemy_notice
    cmp byte ptr [si+25],2
    jne command_enemy_withdraw
    test byte ptr [si+28],1
    jnz command_enemy_notice
command_enemy_withdraw:
    mov byte ptr [si+24],2
    mov byte ptr [si+11],0
    mov word ptr [si+26],0
command_enemy_notice:
    mov al,9
    call command_set_message
command_enemy_attack_done:
    ret
