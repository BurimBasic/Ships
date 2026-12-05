cmd_create_x: .word 0
cmd_create_y: .word 0
cmd_create_to_x: .word 0
cmd_create_to_y: .word 0
cmd_shot_x: .word 0
cmd_shot_y: .word 0
cmd_area_radius: .word 32
cmd_area_hit: .byte 0
command_create_shot:
    mov [cmd_create_x],ax
    mov [cmd_create_y],bx
    mov [cmd_create_to_x],cx
    mov [cmd_create_to_y],dx
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    mov word ptr [cmd_created],0
    mov di,offset cmd_shots
    cmp byte ptr [cmd_shot_owner],0
    je command_shot_find_start
    add di,6*CS_SIZE
command_shot_find_start:
    mov cx,6
command_shot_find:
    cmp byte ptr [di],0
    je command_shot_place
    add di,CS_SIZE
    loop command_shot_find
    jmp command_create_done
command_shot_place:
    mov [cmd_created],di
    mov byte ptr [di],1
    mov al,[cmd_shot_kind]
    mov [di+1],al
    mov ax,[cmd_create_x]
    mov cl,3
    shl ax,cl
    mov [di+2],ax
    mov ax,[cmd_create_y]
    shl ax,cl
    mov [di+4],ax
    mov ax,[cmd_create_to_x]
    mov [di+12],ax
    sub ax,[cmd_create_x]
    jns command_life_absx
    neg ax
command_life_absx:
    mov bx,ax
    mov ax,[cmd_create_to_y]
    mov [di+14],ax
    sub ax,[cmd_create_y]
    jns command_life_absy
    neg ax
command_life_absy:
    cmp ax,bx
    jae command_life_max
    mov ax,bx
command_life_max:
    mov bx,4
    cmp byte ptr [di+1],3
    jne command_life_speed
    mov bx,3
command_life_speed:
    add ax,bx
    dec ax
    xor dx,dx
    div bx
    cmp ax,8
    jae command_life_ready
    mov ax,8
command_life_ready:
    cmp byte ptr [di+1],1
    jne command_life_store
    cmp ax,24
    jae command_life_store
    mov ax,24
command_life_store:
    mov [di+10],ax
    mov byte ptr [di+17],0
    mov al,[cmd_shot_target]
    mov [di+16],al
    mov al,[cmd_shot_damage]
    mov [di+18],al
    cmp byte ptr [di+1],2
    je command_missile_create
    mov ax,[cmd_create_to_x]
    mov cl,3
    shl ax,cl
    sub ax,[di+2]
    cwd
    idiv word ptr [di+10]
    mov [di+6],ax
    mov ax,[cmd_create_to_y]
    shl ax,cl
    sub ax,[di+4]
    cwd
    idiv word ptr [di+10]
    mov [di+8],ax
    jmp command_create_done
command_missile_create:
    mov word ptr [di+10],180
    xor ax,ax
    mov al,[di+16]
    cmp al,4
    jae command_missile_heading
    mov bx,CE_SIZE
    mul bx
    mov si,ax
    mov al,[cmd_enemies+si+22]
    mov [di+20],al
command_missile_heading:
    mov dx,[cmd_create_to_x]
    sub dx,[cmd_create_x]
    mov cx,[cmd_create_to_y]
    sub cx,[cmd_create_y]
    call angle64
    add al,4
    shr al,1
    shr al,1
    shr al,1
    and al,7
    mov [di+19],al
    call command_missile_velocity
command_create_done:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
command_missile_velocity:
    xor bx,bx
    mov bl,[di+19]
    shl bx,1
    mov ax,[cmd_missile_dx+bx]
    mov dx,[cmd_missile_dy+bx]
    mov cl,3
    shl ax,cl
    shl dx,cl
    mov [di+6],ax
    mov [di+8],dx
    ret
command_shots_tick:
    mov di,offset cmd_shots
    mov cx,12
command_shot_tick:
    cmp byte ptr [di],0
    je command_shot_next
    push cx
    cmp byte ptr [di+1],2
    jne command_shot_move
    xor ax,ax
    mov al,[di+16]
    cmp ax,4
    jae command_missile_cell
    mov bx,CE_SIZE
    mul bx
    lea si,[cmd_enemies]
    add si,ax
    cmp byte ptr [si],0
    je command_missile_lost
    mov al,[si+22]
    cmp al,[di+20]
    jne command_missile_lost
    mov dx,[si+2]
    mov cx,[si+4]
    jmp command_missile_delta
command_missile_lost:
    mov byte ptr [di+16],255
command_missile_cell:
    mov dx,[di+12]
    mov cx,[di+14]
command_missile_delta:
    push dx
    push cx
    mov ax,[di+2]
    mov bx,[di+4]
    mov cl,3
    sar ax,cl
    sar bx,cl
    pop cx
    pop dx
    sub dx,ax
    sub cx,bx
    cmp byte ptr [di+16],255
    jne command_missile_steer
    mov ax,dx
    or ax,ax
    jns command_missile_near_x
    neg ax
command_missile_near_x:
    cmp ax,8
    ja command_missile_steer
    mov ax,cx
    or ax,ax
    jns command_missile_near_y
    neg ax
command_missile_near_y:
    cmp ax,8
    ja command_missile_steer
    mov ax,[di+12]
    mov bx,[di+14]
    push ax
    call command_tile
    mov dl,al
    pop ax
    cmp dl,25
    jae command_shot_terrain
    jmp command_shot_area_position
command_missile_steer:
    test byte ptr [tick_count],3
    jnz command_shot_move
    call angle64
    add al,4
    shr al,1
    shr al,1
    shr al,1
    and al,7
    sub al,[di+19]
    and al,7
    jz command_shot_move
    cmp al,4
    ja command_missile_left
    inc byte ptr [di+19]
    jmp command_missile_wrap
command_missile_left:
    dec byte ptr [di+19]
command_missile_wrap:
    and byte ptr [di+19],7
    call command_missile_velocity
command_shot_move:
    mov ax,[di+6]
    add [di+2],ax
    mov ax,[di+8]
    add [di+4],ax
    inc byte ptr [di+17]
    mov ax,[di+2]
    mov bx,[di+4]
    mov cl,3
    sar ax,cl
    sar bx,cl
    cmp ax,16
    jb command_shot_expire
    cmp ax,751
    ja command_shot_expire
    cmp bx,-128
    jl command_shot_expire
    cmp bx,495
    jg command_shot_expire
    mov [cmd_shot_x],ax
    mov [cmd_shot_y],bx
    push ax
    call command_tile
    mov dl,al
    pop ax
    cmp byte ptr [di+1],1
    je command_shot_collision
    cmp dl,4
    jb command_shot_collision
    cmp byte ptr [di+1],0
    je command_shot_terrain
    cmp byte ptr [di+1],3
    je command_shot_terrain
    cmp dl,25
    jb command_shot_collision
command_shot_terrain:
    mov dl,2
    call command_add_fx
    mov al,SFX_ROCK
    call sound_event
    cmp byte ptr [di+1],3
    je command_shot_expire
    mov al,12
    call command_set_message
    jmp command_shot_expire
command_shot_collision:
    cmp byte ptr [di+1],3
    je command_shot_bismarck
    cmp byte ptr [di+1],1
    je command_shot_clock
    mov si,offset cmd_enemies
    mov cx,4
command_shot_enemy:
    cmp byte ptr [si],0
    je command_shot_enemy_next
    cmp byte ptr [di+1],2
    jne command_shot_near
    mov ax,si
    sub ax,offset cmd_enemies
    xor dx,dx
    mov bx,CE_SIZE
    div bx
    cmp al,[di+16]
    jne command_shot_enemy_next
command_shot_near:
    mov ax,[cmd_shot_x]
    sub ax,[si+2]
    jns command_shot_near_x
    neg ax
command_shot_near_x:
    cmp ax,14
    ja command_shot_enemy_next
    mov ax,[cmd_shot_y]
    sub ax,[si+4]
    jns command_shot_near_y
    neg ax
command_shot_near_y:
    cmp ax,14
    ja command_shot_enemy_next
    mov al,[di+18]
    call command_damage_enemy
    jmp command_shot_expire
command_shot_enemy_next:
    add si,CE_SIZE
    loop command_shot_enemy
    jmp command_shot_clock
command_shot_bismarck:
    mov ax,[cmd_shot_x]
    sub ax,[cmd_bb_x]
    jns command_shot_bb_x
    neg ax
command_shot_bb_x:
    cmp ax,128
    ja command_shot_clock
    mov ax,[cmd_shot_y]
    sub ax,COMMAND_BB_Y
    jns command_shot_bb_y
    neg ax
command_shot_bb_y:
    cmp ax,28
    ja command_shot_clock
    cmp byte ptr [cmd_hull],0
    je command_shot_expire
    call command_cinema_hit
    dec byte ptr [cmd_hull]
    mov al,9
    call command_set_message
    mov al,SFX_HIT
    call sound_event
    cmp byte ptr [cmd_hull],0
    jne command_shot_expire
    mov byte ptr [cmd_state],2
    mov al,11
    call command_set_message
    call command_clear_shots
    jmp command_shot_expire
command_shot_clock:
    dec word ptr [di+10]
    jnz command_shot_pop
    cmp byte ptr [di+1],2
    je command_shot_splash
    cmp byte ptr [di+1],3
    je command_shot_splash
command_shot_area_position:
    mov ax,[di+12]
    mov bx,[di+14]
    mov [cmd_shot_x],ax
    mov [cmd_shot_y],bx
    mov word ptr [cmd_area_radius],32
    cmp byte ptr [di+1],1
    jne command_shot_area_ready
    mov word ptr [cmd_area_radius],48
command_shot_area_ready:
    mov byte ptr [cmd_area_hit],0
    mov si,offset cmd_enemies
    mov cx,4
command_area_loop:
    cmp byte ptr [si],0
    je command_area_next
    mov ax,[cmd_shot_x]
    sub ax,[si+2]
    jns command_area_x
    neg ax
command_area_x:
    cmp ax,[cmd_area_radius]
    ja command_area_next
    mov ax,[cmd_shot_y]
    sub ax,[si+4]
    jns command_area_y
    neg ax
command_area_y:
    cmp ax,[cmd_area_radius]
    ja command_area_next
    mov byte ptr [cmd_area_hit],1
    mov al,[di+18]
    call command_damage_enemy
command_area_next:
    add si,CE_SIZE
    loop command_area_loop
    cmp byte ptr [cmd_area_hit],0
    jne command_shot_expire
    cmp byte ptr [di+1],2
    jne command_shot_splash
    mov ax,[cmd_shot_x]
    mov bx,[cmd_shot_y]
    mov dl,1
    call command_add_fx
    mov al,SFX_BLAST
    call sound_event
    mov al,13
    call command_set_message
    jmp command_shot_expire
command_shot_splash:
    mov ax,[cmd_shot_x]
    mov bx,[cmd_shot_y]
    xor dl,dl
    call command_add_fx
    mov al,SFX_SPLASH
    call sound_event
command_shot_expire:
    mov byte ptr [di],0
command_shot_pop:
    pop cx
command_shot_next:
    add di,CS_SIZE
    dec cx
    jz command_shots_done
    jmp command_shot_tick
command_shots_done:
    ret
command_damage_enemy:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    cmp [si+1],al
    jbe command_enemy_sunk
    sub [si+1],al
    mov al,7
    call command_set_message
    mov al,SFX_HIT
    call sound_event
    jmp command_damage_fx
command_enemy_sunk:
    mov byte ptr [si],0
    mov byte ptr [si+1],0
    mov byte ptr [si+18],0
    inc byte ptr [cmd_sunk]
    mov al,8
    call command_set_message
    mov al,SFX_BLAST
    call sound_event
    mov al,[cmd_goal]
    cmp [cmd_sunk],al
    jb command_damage_fx
    mov byte ptr [cmd_state],1
    mov al,10
    call command_set_message
    call command_clear_shots
command_damage_fx:
    mov ax,[si+2]
    mov bx,[si+4]
    mov dl,1
    call command_add_fx
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
command_clear_shots:
    push di
    push cx
    mov di,offset cmd_shots
    mov cx,12
command_clear_shot:
    mov byte ptr [di],0
    add di,CS_SIZE
    loop command_clear_shot
    pop cx
    pop di
    ret
command_add_fx:
    push ax
    push bx
    push cx
    push di
    mov di,offset cmd_effects
    mov cx,8
command_fx_find:
    cmp byte ptr [di],0
    je command_fx_place
    add di,8
    loop command_fx_find
    mov di,offset cmd_effects
command_fx_place:
    mov byte ptr [di],12
    mov [di+1],dl
    mov [di+2],ax
    mov [di+4],bx
    pop di
    pop cx
    pop bx
    pop ax
    ret
command_draw_shots:
    mov si,offset cmd_shots
    mov bp,12
command_draw_shot:
    cmp byte ptr [si],0
    je command_draw_shot_next
    mov ax,[si+2]
    mov bx,[si+4]
    mov cl,3
    sar ax,cl
    sar bx,cl
    call command_project
    mov ax,cx
    mov bx,dx
    push cx
    push dx
    mov cx,4
    mov dx,4
    call command_mark
    pop dx
    pop cx
    mov al,3
    cmp byte ptr [si+1],3
    jne command_draw_shot_point
    mov al,2
command_draw_shot_point:
    call command_pixel
    inc cx
    call command_pixel
    cmp byte ptr [si+1],2
    jne command_draw_shot_next
    inc dx
    call command_pixel
command_draw_shot_next:
    add si,CS_SIZE
    dec bp
    jnz command_draw_shot
    ret
command_draw_fx:
    mov si,offset cmd_effects
    mov bp,8
command_draw_effect:
    cmp byte ptr [si],0
    je command_draw_fx_next
    mov ax,[si+2]
    mov bx,[si+4]
    call command_project
    mov ax,cx
    mov bx,dx
    sub ax,3
    sub bx,3
    push cx
    push dx
    mov cx,7
    mov dx,7
    call command_mark
    pop dx
    pop cx
    mov al,3
    cmp byte ptr [si+1],2
    jne command_fx_color
    mov al,2
command_fx_color:
    sub cx,2
    call command_pixel
    add cx,4
    call command_pixel
    sub cx,2
    sub dx,2
    call command_pixel
    add dx,4
    call command_pixel
command_draw_fx_next:
    add si,8
    dec bp
    jnz command_draw_effect
    ret
