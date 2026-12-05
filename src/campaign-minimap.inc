# Relative surface-search scope. A contact appears only when the beam crosses it.
radar_phase: .byte 0
radar_dirty: .byte 1
radar_contacts: .space 60
.equ radar_buffer,0xeb80
radar_init:
    mov byte ptr [radar_phase],0
    mov byte ptr [radar_dirty],1
    push ds
    pop es
    mov di,offset radar_contacts
    mov cx,30
    xor ax,ax
    rep stosw
    ret
radar_tick:
    inc byte ptr [radar_phase]
    and byte ptr [radar_phase],63
    mov byte ptr [radar_dirty],1
    mov si,offset enemies
    mov di,offset radar_contacts
    mov bp,EN_COUNT
radar_ship:
    call radar_contact
    add si,EN_SIZE
    add di,6
    dec bp
    jnz radar_ship
    mov si,offset planes
    mov bp,PLANE_COUNT
radar_air:
    call radar_contact
    add si,PLANE_SIZE
    add di,6
    dec bp
    jnz radar_air
    ret
radar_contact:
    cmp byte ptr [di+4],0
    je radar_contact_age
    dec byte ptr [di+4]
radar_contact_age:
    cmp byte ptr [si],0
    je radar_contact_done
    mov dx,[si+2]
    sub dx,[player_x]
    mov cx,[si+4]
    sub cx,[player_y]
    mov ax,dx
    mov bx,cx
    call pilot_distance
    cmp ax,224
    ja radar_contact_done
    call angle64
    sub al,[radar_phase]
    inc al
    and al,63
    cmp al,2
    ja radar_contact_done
    mov ax,[si+2]
    mov [di],ax
    mov ax,[si+4]
    mov [di+2],ax
    mov byte ptr [di+4],76
radar_contact_done:
    ret
hud_minimap:
    cmp byte ptr [radar_dirty],0
    je radar_draw_done
    mov byte ptr [radar_dirty],0
    push ds
    pop es
    mov di,offset radar_buffer
    mov si,offset radar_background
    mov cx,192
    rep movsw
    xor bx,bx
    mov bl,[radar_phase]
    shl bx,1
    xor si,si
    xor di,di
    mov bp,14
radar_beam:
    add si,[gun_x+bx]
    add di,[gun_y+bx]
    mov ax,di
    mov cl,5
    sar ax,cl
    mov dx,ax
    mov ax,si
    sar ax,cl
    mov cx,ax
    add cx,24
    add dx,16
    mov al,1
    call radar_pixel
    dec bp
    jnz radar_beam
    mov si,offset radar_contacts
    mov bp,10
radar_draw_contact:
    cmp byte ptr [si+4],0
    je radar_draw_next
    mov ax,[si]
    sub ax,[player_x]
    mov bx,[si+2]
    sub bx,[player_y]
    push ax
    push bx
    call pilot_distance
    cmp ax,224
    pop dx
    pop cx
    ja radar_draw_next
    sar cx,1
    sar cx,1
    sar cx,1
    sar cx,1
    sar dx,1
    sar dx,1
    sar dx,1
    sar dx,1
    add cx,24
    add dx,16
    mov al,1
    cmp byte ptr [si+4],24
    jbe radar_contact_plot
    mov al,2
    cmp byte ptr [si+4],52
    jbe radar_contact_plot
    mov al,3
radar_contact_plot:
    call radar_pixel
radar_draw_next:
    add si,6
    dec bp
    jnz radar_draw_contact
    mov cx,24
    mov dx,16
    mov al,3
    call radar_pixel
    mov ax,0xb800
    mov es,ax
    mov si,offset radar_buffer
    mov bp,128
radar_copy_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    add di,66
    mov cx,6
    rep movsw
    inc bp
    cmp bp,160
    jb radar_copy_row
radar_draw_done:
    ret
radar_pixel:
    push ax
    push bx
    push cx
    push dx
    mov ah,al
    mov bx,dx
    shl bx,1
    add bx,dx
    shl bx,1
    shl bx,1
    mov dx,cx
    shr dx,1
    shr dx,1
    add bx,dx
    and cl,3
    shl cl,1
    mov dl,6
    sub dl,cl
    mov cl,dl
    mov al,3
    shl al,cl
    not al
    and [radar_buffer+bx],al
    mov al,ah
    shl al,cl
    or [radar_buffer+bx],al
    pop dx
    pop cx
    pop bx
    pop ax
    ret
