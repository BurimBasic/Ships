planes_tick:
    mov si,[boss_ptr]
    cmp si,0
    je planes_update
    cmp byte ptr [si+1],5
    jne planes_update
    cmp word ptr [air_wave],0
    je plane_launch_wave
    dec word ptr [air_wave]
    jmp planes_update
plane_launch_wave:
    mov word ptr [air_wave],108
    cmp byte ptr [boss_phase],0
    je plane_wave_interval
    mov word ptr [air_wave],72
plane_wave_interval:
    mov di,offset planes
    mov cx,PLANE_COUNT
    mov bp,2
plane_launch_find:
    cmp byte ptr [di],0
    jne plane_launch_next
    mov byte ptr [di],1
    mov byte ptr [di+1],2
    mov ax,[si+2]
    add ax,40
plane_launch_position:
    mov [di+2],ax
    mov ax,[si+4]
    sub ax,9
    cmp bp,2
    je plane_deck_lane
    add ax,18
plane_deck_lane:
    mov [di+4],ax
    mov byte ptr [di+6],0
    mov byte ptr [di+7],0
    mov ax,[player_x]
    cmp bp,2
    jne plane_target_right
    sub ax,24
    jmp plane_target_position
plane_target_right:
    add ax,24
plane_target_position:
    mov [di+8],ax
    mov ax,[player_y]
    mov [di+10],ax
    dec bp
    jz planes_update
plane_launch_next:
    add di,PLANE_SIZE
    loop plane_launch_find
planes_update:
    mov si,offset planes
    mov cx,PLANE_COUNT
plane_loop:
    cmp byte ptr [si],0
    je plane_next
    push cx
    inc byte ptr [si+6]
    cmp byte ptr [si+6],16
    jbe plane_takeoff
    cmp byte ptr [si+6],110
    jne plane_rearm_done
    cmp byte ptr [si+7],1
    jne plane_rearm_done
    mov byte ptr [si+7],2
plane_rearm_done:
    cmp byte ptr [si+6],192
    ja plane_course_ready
    test byte ptr [si+6],7
    jnz plane_target_kept
    call plane_attack_target
    mov ax,[target_x]
    mov [si+8],ax
    mov ax,[target_y]
    mov [si+10],ax
plane_target_kept:
    mov ax,[si+8]
    mov [target_x],ax
    mov ax,[si+10]
    mov [target_y],ax
    mov ax,[si+2]
    mov bx,[si+4]
    call aim_at
    test byte ptr [si+6],1
    jnz plane_course_ready
    mov al,[aim_dir]
    sub al,[si+1]
    and al,7
    jz plane_course_ready
    cmp al,4
    ja plane_bank_left
    inc byte ptr [si+1]
    jmp plane_bank_wrap
plane_bank_left:
    dec byte ptr [si+1]
plane_bank_wrap:
    and byte ptr [si+1],7
plane_course_ready:
    xor bx,bx
    mov bl,[si+1]
    shl bx,1
    mov ax,[plane_step_x+bx]
    add [si+2],ax
    mov ax,[plane_step_y+bx]
    add [si+4],ax
    jmp plane_bounds
plane_takeoff:
    add word ptr [si+2],2
plane_bounds:
    cmp word ptr [si+2],8
    jb plane_remove
    cmp word ptr [si+2],759
    ja plane_remove
    cmp word ptr [si+4],8
    jb plane_remove
    cmp word ptr [si+4],503
    ja plane_remove
    cmp byte ptr [si+6],220
    jae plane_remove
    test byte ptr [si+7],1
    jnz plane_pop
    cmp byte ptr [si+6],24
    jb plane_pop
    call plane_attack_target
    mov ax,[si+2]
    sub ax,[target_x]
    jns plane_attack_xabs
    neg ax
plane_attack_xabs:
    cmp ax,64
    ja plane_pop
    mov ax,[si+4]
    sub ax,[target_y]
    jns plane_attack_yabs
    neg ax
plane_attack_yabs:
    cmp ax,64
    ja plane_pop
    inc byte ptr [si+7]
    mov ax,[si+2]
    mov bx,[si+4]
    mov dl,[si+1]
    mov byte ptr [shot_type],3
    mov byte ptr [shot_owner],1
    mov word ptr [shot_life],40
    call shot_create
    jmp plane_pop
plane_remove:
    mov byte ptr [si],0
plane_pop:
    pop cx
plane_next:
    add si,PLANE_SIZE
    dec cx
    jz plane_tick_done
    jmp plane_loop
plane_tick_done:
    ret

# First pass attacks the player; alternate aircraft attack the harbor on return.
plane_attack_target:
    cmp byte ptr [si+7],2
    jb plane_target_ship
    cmp si,offset planes+PLANE_SIZE
    je plane_target_base
    cmp si,offset planes+3*PLANE_SIZE
    je plane_target_base
plane_target_ship:
    mov ax,[player_vx]
    shl ax,1
    add ax,[player_x]
    cmp ax,32
    jge plane_target_x_min
    mov ax,32
plane_target_x_min:
    cmp ax,736
    jle plane_target_x_ready
    mov ax,736
plane_target_x_ready:
    mov [target_x],ax
    mov ax,[player_vy]
    shl ax,1
    add ax,[player_y]
    cmp ax,24
    jge plane_target_y_min
    mov ax,24
plane_target_y_min:
    cmp ax,472
    jle plane_target_y_ready
    mov ax,472
plane_target_y_ready:
    mov [target_y],ax
    ret
plane_target_base:
    mov word ptr [target_x],400
    mov word ptr [target_y],488
    ret

draw_planes:
    mov si,offset planes
    mov cx,PLANE_COUNT
draw_plane_loop:
    cmp byte ptr [si],0
    je draw_plane_next
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    mov bx,16
    cmp byte ptr [si+6],16
    ja draw_plane_height
    mov bl,[si+6]
    xor bh,bh
draw_plane_height:
    sub ax,bx
    mov [sprite_y],ax
    xor bx,bx
    mov bl,[si+1]
    shl bx,1
    shl bx,1
    push si
    push cx
    lea si,[plane_art_table+bx]
    call load_sprite_desc
    call blit_sprite
    pop cx
    pop si
draw_plane_next:
    add si,PLANE_SIZE
    loop draw_plane_loop
    ret

# Player shells can shoot down aircraft; aircraft do not consume ship kill quotas.
shot_hit_plane:
    push ax
    push bx
    push cx
    push dx
    push si
    mov si,offset planes
    mov cx,PLANE_COUNT
shot_plane_loop:
    cmp byte ptr [si],0
    je shot_plane_next
    mov dx,[impact_x]
    sub dx,[si+2]
    jns shot_plane_xabs
    neg dx
shot_plane_xabs:
    cmp dx,9
    ja shot_plane_next
    mov dx,[impact_y]
    sub dx,[si+4]
    xor ax,ax
    mov al,[si+6]
    cmp ax,16
    jbe shot_plane_height
    mov ax,16
shot_plane_height:
    add dx,ax
    jns shot_plane_yabs
    neg dx
shot_plane_yabs:
    cmp dx,9
    ja shot_plane_next
    mov byte ptr [si],0
    call blast_impact
    stc
    jmp shot_plane_done
shot_plane_next:
    add si,PLANE_SIZE
    loop shot_plane_loop
    clc
shot_plane_done:
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
