mark_dirty:
    push cx
    push dx
    push ax
    push bx
    sub ax,4
    sub bx,4
    mov cx,8
    mov dx,8
    call mark_rect
    pop bx
    pop ax
    pop dx
    pop cx
    ret

# Original clipped CGA particle renderer.
put_pixel:
    cmp cx,255
    ja pp_oob
    cmp dx,191
    ja pp_oob
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov si,ax
    mov ax,[frame_seg]
    mov es,ax
    mov bx,dx
    shl bx,1
    mov di,[cga_rows+bx]
    mov bx,cx
    shr bx,1
    shr bx,1
    add di,bx
    mov ax,cx
    and ax,3
    shl al,1
    mov cl,6
    sub cl,al
    mov al,3
    shl al,cl
    not al
    and es:[di],al
    mov ax,si
    and al,3
    shl al,cl
    or es:[di],al
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

pp_oob:
    ret

# sprite_x/y, ptr and color are globals. pixel coordinates x/y are centers.
draw_sprite:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es
    push word ptr [sprite_data_seg]
    push word ptr [sprite_ptr]
    push word ptr [sprite_w]
    push word ptr [sprite_h]
    push word ptr [sprite_x]
    push word ptr [sprite_y]
    push ds
    pop es
    mov si,[sprite_ptr]
    mov di,offset particle_buffer
    mov al,[sprite_color]
    mov ah,al
    shl al,1
    shl al,1
    or al,ah
    mov ah,al
    shl al,1
    shl al,1
    shl al,1
    shl al,1
    or al,ah
    mov ch,al
    mov cl,8
particle_unpack:
    lodsb
    mov ah,al
    and al,15
    xor bx,bx
    mov bl,al
    mov dl,[mono_expand+bx]
    mov al,ah
    shr al,1
    shr al,1
    shr al,1
    shr al,1
    mov bl,al
    mov al,[mono_expand+bx]
    stosb
    and al,ch
    stosb
    mov al,dl
    stosb
    and al,ch
    stosb
    dec cl
    jnz particle_unpack
    mov ax,cs
    mov [sprite_data_seg],ax
    mov word ptr [sprite_ptr],offset particle_buffer
    mov word ptr [sprite_w],8
    mov word ptr [sprite_h],8
    mov ax,[camera_x]
    add [sprite_x],ax
    mov ax,[camera_y]
    add [sprite_y],ax
    call blit_sprite
    pop word ptr [sprite_y]
    pop word ptr [sprite_x]
    pop word ptr [sprite_h]
    pop word ptr [sprite_w]
    pop word ptr [sprite_ptr]
    pop word ptr [sprite_data_seg]
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

.equ particle_buffer,0xed00
mono_expand: .byte 0,3,12,15,48,51,60,63,192,195,204,207,240,243,252,255

