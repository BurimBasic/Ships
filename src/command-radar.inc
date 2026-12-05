.include "src/angle64.inc"
cmd_radar_changed: .byte 0
command_radar_tick:
    mov byte ptr [cmd_radar_changed],0
    mov si,offset cmd_enemies
    mov bp,4
command_radar_contact:
    cmp byte ptr [si+18],0
    je command_radar_alive
    dec byte ptr [si+18]
    jnz command_radar_alive
    mov byte ptr [cmd_radar_changed],1
command_radar_alive:
    cmp byte ptr [si],0
    je command_radar_next
    mov ax,[si+2]
    sub ax,[cmd_bb_x]
    mov bx,[si+4]
    sub bx,COMMAND_BB_Y
    call command_distance_sq
    cmp ax,4096
    ja command_radar_next
    mov dx,[si+2]
    sub dx,[cmd_bb_x]
    mov cx,[si+4]
    sub cx,COMMAND_BB_Y
    call angle64
    sub al,[cmd_radar_phase]
    inc al
    and al,63
    cmp al,2
    ja command_radar_next
    mov ax,[si+2]
    mov [si+14],ax
    mov ax,[si+4]
    mov [si+16],ax
    mov al,[si+20]
    shl al,1
    shl al,1
    shl al,1
    shl al,1
    or al,[si+1]
    mov [si+19],al
    mov al,[si+6]
    mov [si+23],al
    mov byte ptr [si+18],90
    mov byte ptr [cmd_radar_changed],1
command_radar_next:
    add si,CE_SIZE
    dec bp
    jnz command_radar_contact
    cmp byte ptr [cmd_radar_changed],0
    je command_radar_done
    call command_order
command_radar_done:
    ret

# Same world cells and screen scale as the printed chart. Radar is offset160px.
command_scope_project:
    cmp ax,768
    jae command_scope_outside
    cmp bx,0
    jl command_scope_outside
    cmp bx,512
    jae command_scope_outside
    push ax
    push bx
    sub ax,[cmd_bb_x]
    sub bx,COMMAND_BB_Y
    call command_distance_sq
    cmp ax,4096
    pop bx
    pop ax
    ja command_scope_outside
    call command_project
    add cx,160
    clc
    ret
command_scope_outside:
    stc
    ret
command_scope_pixel:
    cmp cx,168
    jb command_scope_pixel_end
    cmp cx,312
    jae command_scope_pixel_end
    cmp dx,88
    jb command_scope_pixel_end
    cmp dx,168
    jae command_scope_pixel_end
    call command_pixel
command_scope_pixel_end:
    ret
cmd_scope_grid_x: .word 0
cmd_scope_grid_row: .word 0
cmd_scope_grid_cache: .word 0x8000
# Static rings and chart-coordinate grid are cached in system RAM. Repaint
# only when slow ship motion actually shifts the projected grid by a pixel.
command_paint_scope_grid:
    mov ax,[cmd_bb_x]
    mov bx,ax
    shl ax,1
    add ax,bx
    nop
    mov cl,4
    shr ax,cl
    add ax,168
    cmp ax,[cmd_scope_grid_cache]
    je command_scope_grid_done
    mov [cmd_scope_grid_cache],ax
    mov [cmd_scope_grid_x],ax
    push ds
    pop es
    mov di,offset cmd_sprite_scratch
    mov cx,2880
    mov si,offset command_scope_rows
    call command_unpack
    mov ax,[backdrop_seg]
    mov [draw_seg],ax
    mov es,ax
    mov si,offset cmd_sprite_scratch
    mov bp,88
command_scope_restore_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    add di,42
    mov cx,18
    rep movsw
    inc bp
    cmp bp,168
    jb command_scope_restore_row
    mov byte ptr [cmd_mark_old],1
    mov ax,168
    mov bx,88
    mov cx,144
    mov dx,80
    call command_mark
    mov byte ptr [cmd_mark_old],0
    # Range arcs are centred on the ship north of the plotted sector.
    mov si,offset command_sector_arcs
    mov bp,256
command_scope_arc:
    lodsb
    cbw
    mov cx,[cmd_scope_grid_x]
    add cx,ax
    lodsb
    cbw
    mov dx,80
    add dx,ax
    mov al,2
    call command_scope_pixel
    dec bp
    jnz command_scope_arc
command_scope_grid_done:
    ret
command_draw_scope:
    mov ax,168
    mov bx,88
    mov cx,144
    mov dx,80
    call command_mark
    # Two dimmer preceding rays give a short phosphor afterglow.
    xor bx,bx
    mov bl,[cmd_radar_phase]
    sub bl,2
    and bl,63
    mov byte ptr [cmd_scope_ray_count],3
command_scope_ray_start:
    push bx
    shl bx,1
    mov si,[cmd_scope_grid_x]
    shl si,1
    shl si,1
    shl si,1
    mov di,640
    mov bp,96
command_scope_ray:
    add si,[command_radar_dx+bx]
    add di,[command_radar_dy+bx]
    mov ax,si
    mov dx,di
    mov cl,3
    shr ax,cl
    sar dx,cl
    mov cx,ax
    mov al,1
    cmp byte ptr [cmd_scope_ray_count],1
    jne command_scope_ray_color
    mov al,3
command_scope_ray_color:
    call command_scope_pixel
    dec bp
    jnz command_scope_ray
    pop bx
    inc bl
    and bl,63
    dec byte ptr [cmd_scope_ray_count]
    jnz command_scope_ray_start
    mov si,offset cmd_enemies
    mov bp,4
command_scope_blip:
    cmp byte ptr [si+18],0
    je command_scope_next
    mov ax,[si+14]
    mov bx,[si+16]
    call command_scope_project
    jc command_scope_next
    mov al,1
    cmp byte ptr [si+18],30
    jbe command_scope_stale_color
    mov al,2
    cmp byte ptr [si+18],60
    jbe command_scope_color
    mov al,3
    jmp command_scope_color
command_scope_stale_color:
    mov al,2
command_scope_color:
    call command_scope_ship_echo
    jmp command_scope_next
command_scope_ship_echo:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    cmp cx,170
    jb command_echo_done
    cmp cx,309
    ja command_echo_done
    cmp dx,90
    jb command_echo_done
    cmp dx,165
    ja command_echo_done
    xor bp,bp
    cmp byte ptr [si+18],60
    ja command_echo_style
    mov bp,16
    cmp byte ptr [si+18],30
    ja command_echo_style
    mov bp,32
command_echo_style:
    mov [cmd_echo_style],bp
    # A generation's immutable class survives damage and contact fading.
    xor ax,ax
    mov al,[si+21]
    sub al,2
    cmp al,3
    jbe command_echo_rank_ok
    xor al,al
command_echo_rank_ok:
    shl ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    mov bp,ax
    xor ax,ax
    mov al,[si+23]
    shl ax,1
    shl ax,1
    add ax,bp
    sub cx,2
    mov bx,cx
    and bx,3
    add ax,bx
    shr cx,1
    shr cx,1
    mov [cmd_echo_byte_x],cx
    sub dx,2
    mov bp,dx
    add dx,5
    mov [cmd_echo_bottom],dx
    mov bx,20
    mul bx
    mov si,offset command_echo_sprites
    add si,ax
    mov es,[draw_seg]
command_echo_packed_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    add di,[cmd_echo_byte_x]
    mov ax,[si]
    mov bx,[si+2]
    cmp word ptr [cmd_echo_style],0
    je command_echo_blend
    and ax,0xaaaa
    cmp word ptr [cmd_echo_style],32
    jne command_echo_blend
    test bp,1
    jnz command_echo_stipple_even
    and ax,0xcccc
    or bx,0x3333
    jmp command_echo_blend
command_echo_stipple_even:
    and ax,0x3333
    or bx,0xcccc
command_echo_blend:
    and bx,es:[di]
    or ax,bx
    mov es:[di],ax
    add si,4
    inc bp
    cmp bp,[cmd_echo_bottom]
    jb command_echo_packed_row
command_echo_done:
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
cmd_echo_byte_x: .word 0
cmd_echo_bottom: .word 0
cmd_echo_style: .word 0
command_scope_next:
    add si,CE_SIZE
    dec bp
    jnz command_scope_blip
    ret
cmd_echo_color: .byte 3
cmd_echo_age: .byte 90
cmd_echo_shapes: .byte 4,14,14,14,10,0,30,31,30,0,10,14,14,14,4,0,15,31,15,0
cmd_scope_ray_count: .byte 0

