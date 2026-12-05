# Absolute WASD helm retained; opposing keys cancel on each axis.
player_physics:
    cmp byte ptr [autopilot],0
    je player_manual_input
    mov bx,[auto_input_x]
    mov dx,[auto_input_y]
    jmp input_axes
player_manual_input:
    xor bx,bx
    xor dx,dx
    cmp byte ptr [key_state+0x20],0
    je input_no_d
    inc bx
input_no_d:
    cmp byte ptr [key_state+0x1e],0
    je input_no_a
    dec bx
input_no_a:
    cmp byte ptr [key_state+0x1f],0
    je input_no_s
    inc dx
input_no_s:
    cmp byte ptr [key_state+0x11],0
    je input_axes
    dec dx
input_axes:
    mov [input_x],bx
    mov [input_y],dx
    mov ax,bx
    or ax,dx
    jz pf_coast
    mov byte ptr [pilot_input],1
    mov al,0
    test bx,bx
    jz input_vertical
    js input_left
    mov al,2
    test dx,dx
    jz input_direction
    mov al,1
    js input_direction
    mov al,3
    jmp input_direction
input_left:
    mov al,6
    test dx,dx
    jz input_direction
    mov al,7
    js input_direction
    mov al,5
    jmp input_direction
input_vertical:
    test dx,dx
    js input_direction
    mov al,4
input_direction:
    cmp al,[player_goal]
    je input_goal_same
    mov [player_goal],al
    mov byte ptr [player_turn],0
    mov byte ptr [player_turn_blocked],0
input_goal_same:
    cmp al,[player_dir]
    je pf_settled
    cmp byte ptr [player_turn],0
    jne pf_turn_wait
    mov byte ptr [player_turn],4
    mov bx,[player_vx]
    test bx,bx
    jns pf_speed_xabs
    neg bx
pf_speed_xabs:
    mov dx,[player_vy]
    test dx,dx
    jns pf_speed_yabs
    neg dx
pf_speed_yabs:
    add bx,dx
    cmp bx,18
    jb pf_turn_wait
    mov byte ptr [player_turn],7
pf_turn_wait:
    dec byte ptr [player_turn]
    jz pf_try_turn
    cmp byte ptr [player_turn_blocked],0
    jne pf_turn_clearance
    jmp pf_turn_brake
pf_try_turn:
    sub al,[player_dir]
    and al,7
    cmp al,4
    je pf_turn_sign_ready
    mov byte ptr [helm_sign],1
    jb pf_turn_sign_ready
    mov byte ptr [helm_sign],0xff
pf_turn_sign_ready:
    mov al,[player_dir]
    add al,[helm_sign]
    and al,7
    mov [scratch],al
    xor bx,bx
    mov bl,al
    shl bx,1
    mov ax,[player_rx+bx]
    mov [water_rx],ax
    mov ax,[player_ry+bx]
    mov [water_ry],ax
    mov ax,[player_x]
    mov [check_x],ax
    mov ax,[player_y]
    mov [check_y],ax
    call check_water
    cmp byte ptr [check_result],0
    jne pf_turn_clearance
    mov al,[scratch]
    mov [player_dir],al
    mov byte ptr [player_turn_blocked],0
    jmp pf_turn_brake
pf_turn_clearance:
    mov byte ptr [player_turn_blocked],1
    # A grounded turn can back or creep along the existing hull to gain room.
    # Collision still tests that unchanged full hull on both movement axes.
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    mov cx,[drive_y+bx]
    mov bx,[drive_x+bx]
    sar bx,1
    sar bx,1
    sar cx,1
    sar cx,1
    mov al,[player_goal]
    sub al,[player_dir]
    and al,7
    cmp al,2
    jbe pf_thrust_update
    cmp al,6
    jae pf_thrust_update
    neg bx
    neg cx
    jmp pf_thrust_update
pf_turn_brake:
    # A new helm request does not accelerate the ship in the old direction.
    xor bx,bx
    xor cx,cx
    jmp pf_thrust_update
pf_settled:
    mov byte ptr [player_turn_blocked],0
    mov byte ptr [player_turn],0
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    mov cx,[drive_y+bx]
    mov bx,[drive_x+bx]
    jmp pf_thrust_update
pf_coast:
    mov byte ptr [player_turn_blocked],0
    mov byte ptr [pilot_input],0
    mov byte ptr [player_turn],0
    mov al,[player_dir]
    mov [player_goal],al
    xor bx,bx
    xor cx,cx
pf_thrust_update:
    cmp byte ptr [autopilot],0
    je pf_engine_ready
    cmp byte ptr [auto_coast],0
    je pf_engine_ready
    xor bx,bx
    xor cx,cx
pf_engine_ready:
    test byte ptr [tick_count],1
    jnz pf_integrate
    mov ax,[player_vx]
    call approach_vx
    mov bx,cx
    mov ax,[player_vy]
    call approach_vy
pf_integrate:
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    mov ax,[player_rx+bx]
    mov [water_rx],ax
    mov ax,[player_ry+bx]
    mov [water_ry],ax
    mov ax,[player_fx]
    add ax,[player_vx]
    mov [tmpx],ax
    mov cl,3
    shr ax,cl
    mov [check_x],ax
    mov ax,[player_y]
    mov [check_y],ax
    call check_water
    cmp byte ptr [check_result],0
    jne pf_blockx
    mov ax,[tmpx]
    mov [player_fx],ax
    mov cl,3
    shr ax,cl
    mov [player_x],ax
    jmp pf_y
pf_blockx:
    mov word ptr [player_vx],0
pf_y:
    mov ax,[player_fy]
    add ax,[player_vy]
    mov [tmpy],ax
    mov cl,3
    shr ax,cl
    mov [check_y],ax
    mov ax,[player_x]
    mov [check_x],ax
    call check_water
    cmp byte ptr [check_result],0
    jne pf_blocky
    mov ax,[tmpy]
    mov [player_fy],ax
    mov cl,3
    shr ax,cl
    mov [player_y],ax
    jmp pf_wake
pf_blocky:
    mov word ptr [player_vy],0
pf_wake:
    test byte ptr [tick_count],7
    jnz pf_done
    mov ax,[player_vx]
    or ax,[player_vy]
    jz pf_done
    mov ax,[player_x]
    mov bx,[player_y]
    xor si,si
    mov dl,[player_dir]
    xor dh,dh
    mov si,dx
    shl si,1
    mov dx,[drive_x+si]
    sar dx,1
    sub ax,dx
    mov dx,[drive_y+si]
    sar dx,1
    sub bx,dx
    mov byte ptr [fx_kind],3
    mov byte ptr [fx_life],18
    call effect_add
pf_done:
    ret

approach_vx:
    cmp ax,bx
    je pf_storex
    jl pf_accelx
    dec ax
    jmp pf_storex
pf_accelx:
    inc ax
pf_storex:
    mov [player_vx],ax
    ret
approach_vy:
    cmp ax,bx
    je pf_storey
    jl pf_accely
    dec ax
    jmp pf_storey
pf_accely:
    inc ax
pf_storey:
    mov [player_vy],ax
    ret

# AX/BX = point, target_x/y = target. Aim dir is clockwise N..NW.
aim_at:
    push ax
    push bx
    push cx
    push dx
    mov cx,[target_x]
    sub cx,ax
    mov dx,[target_y]
    sub dx,bx
    mov [delta_x],cx
    mov [delta_y],dx
    mov ax,cx
    test ax,ax
    jns aim_abs_x
    neg ax
aim_abs_x:
    mov bx,dx
    test bx,bx
    jns aim_abs_y
    neg bx
aim_abs_y:
    push ax
    shl ax,1
    cmp bx,ax
    pop ax
    ja aim_vertical
    shl bx,1
    cmp ax,bx
    ja aim_horizontal
    mov al,0
    test cx,cx
    jz aim_vertical
    js aim_left
    mov al,2
    cmp dx,-6
    jl aim_ne
    cmp dx,6
    jle aim_store
    mov al,3
    jmp aim_store
aim_ne:
    mov al,1
    jmp aim_store
aim_left:
    mov al,6
    cmp dx,-6
    jl aim_nw
    cmp dx,6
    jle aim_store
    mov al,5
    jmp aim_store
aim_nw:
    mov al,7
    jmp aim_store
aim_vertical:
    mov al,0
    test dx,dx
    js aim_store
    mov al,4
    jmp aim_store
aim_horizontal:
    mov al,2
    test cx,cx
    jns aim_store
    mov al,6
aim_store:
    mov [aim_dir],al
    pop dx
    pop cx
    pop bx
    pop ax
    ret
