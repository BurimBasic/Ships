turret_candidate: .word 0
turret_norm: .word 1
turret_ray_x: .word 0
turret_ray_y: .word 0
turret_ray_dx: .word 0
turret_ray_dy: .word 0
turret_mount:
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    mov ax,[step_x+bx]
    shl ax,1
    add ax,[player_x]
    mov [turret_mount_x],ax
    mov ax,[step_y+bx]
    shl ax,1
    add ax,[player_y]
    mov [turret_mount_y],ax
    ret

turret_tick:
    call turret_mount
    mov word ptr [turret_candidate],0
    mov word ptr [turret_range],248
    mov si,offset enemies
    mov cx,EN_COUNT
turret_scan:
    cmp byte ptr [si],0
    je turret_scan_next
    mov ax,[si+2]
    sub ax,[turret_mount_x]
    mov bx,[si+4]
    sub bx,[turret_mount_y]
    call pilot_distance
    cmp si,[turret_target]
    jne turret_distance_ready
    sub ax,16
    jnc turret_distance_ready
    xor ax,ax
turret_distance_ready:
    cmp ax,[turret_range]
    jae turret_scan_next
    push ax
    push cx
    call turret_line_clear
    pop cx
    pop ax
    jnc turret_scan_next
    mov [turret_range],ax
    mov [turret_candidate],si
turret_scan_next:
    add si,EN_SIZE
    loop turret_scan
    mov si,[turret_candidate]
    mov [turret_target],si
    test si,si
    jz turret_idle
    mov ax,[si+2]
    mov [turret_lead_x],ax
    mov ax,[si+4]
    mov [turret_lead_y],ax
    # Linear lead uses the observed class speed, and stops during blocked turns.
    cmp word ptr [si+20],0
    jne turret_aim_lead
    cmp byte ptr [si+12],0
    jne turret_aim_lead
    xor bx,bx
    mov bl,[si+1]
    cmp bl,5
    jne turret_lead_time
    mov al,[si+7]
    cmp al,[si+22]
    je turret_aim_lead
turret_lead_time:
    mov ax,[turret_range]
    shr ax,1
    shr ax,1
    div byte ptr [rank_period+bx]
    xor ah,ah
    mov bx,ax
    cmp byte ptr [si+6],0
    je turret_lead_n
    cmp byte ptr [si+6],1
    je turret_lead_e
    cmp byte ptr [si+6],2
    je turret_lead_s
    sub [turret_lead_x],bx
    jmp turret_aim_lead
turret_lead_n:
    sub [turret_lead_y],bx
    jmp turret_aim_lead
turret_lead_e:
    add [turret_lead_x],bx
    jmp turret_aim_lead
turret_lead_s:
    add [turret_lead_y],bx
turret_aim_lead:
    mov dx,[turret_lead_x]
    sub dx,[turret_mount_x]
    mov cx,[turret_lead_y]
    sub cx,[turret_mount_y]
    call angle64
    mov [turret_goal],al
    jmp turret_rotate
turret_idle:
    mov al,[player_dir]
    shl al,1
    shl al,1
    shl al,1
    mov [turret_goal],al
turret_rotate:
    mov al,[turret_goal]
    sub al,[turret_dir]
    and al,63
    jz turret_done
    cmp al,32
    ja turret_rotate_left
    inc byte ptr [turret_dir]
    jmp turret_wrap
turret_rotate_left:
    dec byte ptr [turret_dir]
turret_wrap:
    and byte ptr [turret_dir],63
turret_done:
    ret

# SI target, carry means the 16 sampled points cross clear water.
turret_line_clear:
    mov ax,[turret_mount_x]
    mov cl,3
    shl ax,cl
    mov [turret_ray_x],ax
    mov ax,[turret_mount_y]
    shl ax,cl
    mov [turret_ray_y],ax
    mov ax,[si+2]
    sub ax,[turret_mount_x]
    sar ax,1
    mov [turret_ray_dx],ax
    mov ax,[si+4]
    sub ax,[turret_mount_y]
    sar ax,1
    mov [turret_ray_dy],ax
    mov cx,15
turret_ray_step:
    mov ax,[turret_ray_dx]
    add [turret_ray_x],ax
    mov ax,[turret_ray_dy]
    add [turret_ray_y],ax
    mov ax,[turret_ray_x]
    mov bx,[turret_ray_y]
    push cx
    mov cl,3
    sar ax,cl
    sar bx,cl
    call tile_at
    pop cx
    cmp al,4
    jae turret_ray_blocked
    loop turret_ray_step
    stc
    ret
turret_ray_blocked:
    clc
    ret

# DX/CX direction vector -> AL 64-step bearing. Only integer division and LUT.
.include "src/angle64.inc"

player_gun_velocity:
    xor bx,bx
    mov bl,[turret_dir]
    shl bx,1
    mov ax,[gun_x+bx]
    mov [di+6],ax
    mov ax,[gun_y+bx]
    mov [di+8],ax
    cmp word ptr [turret_target],0
    je player_gun_velocity_done
    mov al,[turret_dir]
    cmp al,[turret_goal]
    jne player_gun_velocity_done
    # At lock use the sub-bearing solution; in flight the shell never homes.
    mov ax,[turret_lead_x]
    sub ax,[turret_mount_x]
    mov [delta_x],ax
    mov bx,[turret_lead_y]
    sub bx,[turret_mount_y]
    mov [delta_y],bx
    call pilot_distance
    test ax,ax
    jz player_gun_velocity_done
    mov [turret_norm],ax
    mov ax,[delta_x]
    mov cl,5
    shl ax,cl
    cwd
    idiv word ptr [turret_norm]
    mov [di+6],ax
    mov ax,[delta_y]
    shl ax,cl
    cwd
    idiv word ptr [turret_norm]
    mov [di+8],ax
player_gun_velocity_done:
    ret

draw_player_turret:
    call turret_mount
    mov ax,[turret_mount_x]
    add ax,[view_player_x]
    sub ax,[player_x]
    sub ax,[camera_x]
    mov bx,[turret_mount_y]
    add bx,[view_player_y]
    sub bx,[player_y]
    sub bx,[camera_y]
    mov [turret_ray_x],ax
    mov [turret_ray_y],bx
    sub ax,6
    sub bx,6
    mov cx,13
    mov dx,13
    call mark_rect
    mov word ptr [sprite_ptr],offset gun_base_gfx
    mov byte ptr [sprite_color],3
    mov ax,[turret_ray_x]
    mov [sprite_x],ax
    mov ax,[turret_ray_y]
    mov [sprite_y],ax
    call draw_sprite
    xor bx,bx
    mov bl,[turret_dir]
    mov ax,bx
    shl bx,1
    shl ax,1
    shl ax,1
    shl ax,1
    add bx,ax
    lea si,[gun_points+bx]
    mov bp,5
draw_barrel_point:
    lodsb
    cbw
    mov cx,ax
    add cx,[turret_ray_x]
    lodsb
    cbw
    mov dx,ax
    add dx,[turret_ray_y]
    mov ax,3
    call put_pixel
    dec bp
    jnz draw_barrel_point
    ret
gun_base_gfx: .byte 0,0,0x18,0x3c,0x3c,0x18,0,0
