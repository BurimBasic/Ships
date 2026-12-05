angle64:
    push bx
    push cx
    push dx
    push si
    xor si,si
    mov ax,dx
    test ax,ax
    jns angle_x_abs
    neg ax
    or si,1
angle_x_abs:
    mov bx,cx
    test bx,bx
    jns angle_y_abs
    neg bx
    or si,2
angle_y_abs:
    cmp ax,bx
    jbe angle_ratio
    xchg ax,bx
    or si,4
angle_ratio:
    test bx,bx
    jz angle_zero
    mov cl,6
    shl ax,cl
    xor dx,dx
    div bx
    mov bx,ax
    mov dl,[angle_octant+bx]
    test si,4
    jnz angle_horizontal
    test si,2
    jz angle_south
    mov al,dl
    test si,1
    jz angle_finish
    neg al
    jmp angle_finish
angle_south:
    mov al,32
    test si,1
    jnz angle_add
    sub al,dl
    jmp angle_finish
angle_horizontal:
    test si,1
    jnz angle_west
    mov al,16
    test si,2
    jz angle_add
    sub al,dl
    jmp angle_finish
angle_west:
    mov al,48
    test si,2
    jnz angle_add
    sub al,dl
    jmp angle_finish
angle_add:
    add al,dl
    jmp angle_finish
angle_zero:
    xor al,al
angle_finish:
    and al,63
    pop si
    pop dx
    pop cx
    pop bx
    ret

