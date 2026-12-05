# Hull extents follow the visible bow/beam instead of a small center-point circle.
player_rx: .word 4,8,11,8,4,8,11,8
player_ry: .word 11,8,4,8,11,8,4,8
enemy_hit:
    push cx
    push dx
    mov cx,4
    mov dx,11
    test byte ptr [si+6],1
    jz enemy_extents
    xchg cx,dx
enemy_extents:
    jmp point_enemy
player_hit:
    push cx
    push dx
    push di
    xor di,di
    mov dl,[player_dir]
    xor dh,dh
    mov di,dx
    shl di,1
    mov cx,[player_rx+di]
    mov dx,[player_ry+di]
    pop di
    push ax
    push bx
    sub ax,[player_x]
    sub bx,[player_y]
    jmp point_hull_abs
point_enemy:
    push ax
    push bx
    sub ax,[si+2]
    sub bx,[si+4]
point_hull_abs:
    test ax,ax
    jns point_x_abs
    neg ax
point_x_abs:
    cmp ax,cx
    ja point_miss
    test bx,bx
    jns point_y_abs
    neg bx
point_y_abs:
    cmp bx,dx
    ja point_miss
    stc
    jmp point_done
point_miss:
    clc
point_done:
    pop bx
    pop ax
    pop dx
    pop cx
    ret

hulls_overlap:
    push ax
    push bx
    push cx
    push dx
    push di
    mov cx,4
    mov dx,11
    test byte ptr [si+6],1
    jz ram_extents
    xchg cx,dx
ram_extents:
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    add cx,[player_rx+bx]
    add dx,[player_ry+bx]
    mov ax,[player_x]
    sub ax,[si+2]
    jns ram_x_abs
    neg ax
ram_x_abs:
    cmp ax,cx
    jae ram_miss
    mov ax,[player_y]
    sub ax,[si+4]
    jns ram_y_abs
    neg ax
ram_y_abs:
    cmp ax,dx
    jae ram_miss
    stc
    jmp ram_done
ram_miss:
    clc
ram_done:
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret
