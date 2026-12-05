# Native CGA gun sprites, cached at rest. Only firing/impact spans are animated.
cmd_cinema_angle: .byte 4
cmd_cinema_cached: .byte 255
cmd_launch_angle: .byte 4
cmd_mount_x: .word 76,112,204,244
cmd_patch_x: .word 0
cmd_sprite_scratch: .space 3584
cmd_cinema_hits: .space 32
cmd_cinema_index: .word 0
cmd_cinema_t: .word 0
cmd_cinema_x: .word 0
cmd_cinema_y: .word 0
cmd_cloud_x: .word 0
cmd_cloud_y: .word 0
cmd_cloud_color: .byte 1
cmd_cloud_radius: .word 3
cmd_cloud_offsets: .byte -3,-1,-2,-3,0,-4,2,-3,3,-1,3,1,1,3,-1,3,-3,1,0,0

command_cinema_bearing:
    mov dx,[cmd_order_x]
    sub dx,[cmd_bb_x]
    mov cx,[cmd_order_y]
    sub cx,COMMAND_BB_Y
    call angle64
    add al,4
    shr al,1
    shr al,1
    shr al,1
    and al,7
    ret
command_cinema_update:
    call command_cinema_bearing
    cmp byte ptr [cmd_launch_age],0
    je command_cinema_current_angle
    mov al,[cmd_launch_angle]
command_cinema_current_angle:
    mov [cmd_cinema_angle],al
    cmp al,[cmd_cinema_cached]
    je command_cinema_update_done
    mov [cmd_cinema_cached],al
    call command_paint_boss
command_cinema_update_done:
    ret

command_paint_turrets:
    mov ax,[backdrop_seg]
    mov [draw_seg],ax
    mov byte ptr [cmd_mark_old],1
    xor bp,bp
command_paint_turret_next:
    mov bx,bp
    shl bx,1
    mov ax,[cmd_mount_x+bx]
    sub ax,16
    xor bx,bx
    mov bl,[cmd_cinema_angle]
    call command_blit_turret
    inc bp
    cmp bp,4
    jb command_paint_turret_next
    mov byte ptr [cmd_mark_old],0
    ret

# AX left (4-pixel aligned), BL normal/recoil sprite number. Restore its
# clean hull patch before applying an opaque/transparent packed CGA mask.
command_blit_turret:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov [cmd_patch_x],ax
    xor bh,bh
    shl bx,1
    mov si,[command_turret_ptrs+bx]
    push ds
    pop es
    mov di,offset cmd_sprite_scratch
    mov cx,864
    call command_unpack
    mov ax,[cmd_patch_x]
    sub ax,32
    shr ax,1
    shr ax,1
    mov si,offset cmd_raw_boss+256
    add si,ax
    mov es,[draw_seg]
    mov bp,12
command_turret_restore_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    mov ax,[cmd_patch_x]
    shr ax,1
    shr ax,1
    add di,ax
    mov cx,9
    rep movsb
    add si,55
    inc bp
    cmp bp,60
    jb command_turret_restore_row
    mov si,offset cmd_sprite_scratch
    mov bp,12
command_turret_mask_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    mov ax,[cmd_patch_x]
    shr ax,1
    shr ax,1
    add di,ax
    mov cx,9
command_turret_mask_byte:
    mov al,es:[di]
    and al,[si+9]
    or al,[si]
    stosb
    inc si
    loop command_turret_mask_byte
    add si,9
    inc bp
    cmp bp,60
    jb command_turret_mask_row
    mov ax,[cmd_patch_x]
    mov bx,12
    mov cx,36
    mov dx,48
    call command_mark
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

# All cinematic pixels remain above the instrument panel and below the title.
command_sea_pixel:
    cmp dx,8
    jb command_sea_pixel_end
    cmp dx,72
    jae command_sea_pixel_end
    call command_pixel
command_sea_pixel_end:
    ret

# CX/DX centre, AL colour, BL size (3..8). A dithered cluster of puffs.
command_cinema_cloud:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    mov [cmd_cloud_x],cx
    mov [cmd_cloud_y],dx
    mov [cmd_cloud_color],al
    xor bh,bh
    mov [cmd_cloud_radius],bx
    mov ax,cx
    sub ax,10
    mov bx,dx
    sub bx,10
    mov cx,22
    mov dx,22
    # The dirty rectangle is clipped to the sea too.
    cmp bx,8
    jge command_cloud_mark_top
    sub dx,8
    add dx,bx
    mov bx,8
command_cloud_mark_top:
    mov si,bx
    add si,dx
    cmp si,72
    jle command_cloud_mark
    mov dx,72
    sub dx,bx
command_cloud_mark:
    call command_mark
    mov si,offset cmd_cloud_offsets
    mov bp,10
command_cloud_point:
    test byte ptr [cmd_cloud_color],128
    jz command_cloud_dense_point
    test bp,1
    jz command_cloud_dense_point
    add si,2
    jmp command_cloud_point_next
command_cloud_dense_point:
    lodsb
    cbw
    imul word ptr [cmd_cloud_radius]
    sar ax,1
    sar ax,1
    add ax,[cmd_cloud_x]
    mov cx,ax
    lodsb
    cbw
    imul word ptr [cmd_cloud_radius]
    sar ax,1
    sar ax,1
    add ax,[cmd_cloud_y]
    mov dx,ax
    mov al,[cmd_cloud_color]
    and al,3
    call command_sea_pixel
    inc cx
    call command_sea_pixel
    inc dx
    call command_sea_pixel
    dec cx
    call command_sea_pixel
command_cloud_point_next:
    dec bp
    jnz command_cloud_point
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

command_draw_sea:
    mov ax,0
    mov bx,64
    mov cx,320
    mov dx,8
    call command_mark
    mov bp,0
    mov bx,[cmd_wave_phase]
command_cinema_wave:
    mov cx,bp
    add cx,bx
    cmp cx,320
    jb command_cinema_wave_bounds
    sub cx,320
command_cinema_wave_bounds:
    mov dx,68
    mov al,1
    call command_sea_pixel
    inc cx
    call command_sea_pixel
    add cx,3
    call command_sea_pixel
    add bp,32
    cmp bp,320
    jb command_cinema_wave
    # A small, slow funnel plume and bow/stern foam remain in idle scenes.
    mov ax,[tick_count]
    and ax,15
    mov cx,155
    mov dx,28
    sub dx,ax
    shr ax,1
    sub cx,ax
    mov bl,3
    mov al,0x83
    call command_cinema_cloud
    cmp byte ptr [cmd_launch_age],0
    je command_cinema_sea_done
    cmp byte ptr [cmd_launch_kind],2
    je command_cinema_rocket
    mov word ptr [cmd_cinema_index],0
command_cinema_salvo:
    mov ax,32
    xor bx,bx
    mov bl,[cmd_launch_age]
    sub ax,bx
    mov bx,[cmd_cinema_index]
    cmp byte ptr [cmd_launch_kind],1
    je command_cinema_mortar_delay
    mov dx,bx
    shl bx,1
    add bx,dx
    jmp command_cinema_delay_ready
command_cinema_mortar_delay:
    shl bx,1
    shl bx,1
command_cinema_delay_ready:
    sub ax,bx
    js command_cinema_salvo_next
    cmp ax,22
    ja command_cinema_salvo_next
    mov [cmd_cinema_t],ax
    mov bx,[cmd_cinema_index]
    shl bx,1
    mov ax,[cmd_mount_x+bx]
    mov [cmd_cinema_x],ax
    cmp word ptr [cmd_cinema_t],2
    ja command_cinema_muzzle
    sub ax,16
    xor bx,bx
    mov bl,[cmd_launch_angle]
    add bl,8
    call command_blit_turret
command_cinema_muzzle:
    xor bx,bx
    mov bl,[cmd_launch_angle]
    shl bx,1
    mov cx,[cmd_cinema_x]
    add cx,[command_muzzle_dx+bx]
    mov dx,36
    add dx,[command_muzzle_dy+bx]
    mov [cmd_cinema_x],cx
    mov [cmd_cinema_y],dx
    cmp word ptr [cmd_cinema_t],3
    jae command_cinema_gun_smoke
    mov al,3
    mov bl,5
    call command_cinema_cloud
    jmp command_cinema_shell
command_cinema_gun_smoke:
    mov ax,[cmd_cinema_t]
    shr ax,1
    sub cx,ax
    sub dx,ax
    mov al,0x83
    mov bl,6
    cmp word ptr [cmd_cinema_t],12
    ja command_cinema_smoke_color
    mov al,3
command_cinema_smoke_color:
    call command_cinema_cloud
command_cinema_shell:
    cmp word ptr [cmd_cinema_t],9
    ja command_cinema_salvo_next
    xor bx,bx
    mov bl,[cmd_launch_angle]
    shl bx,1
    mov ax,[cmd_cinema_t]
    shl ax,1
    shl ax,1
    imul word ptr [command_cinema_dx+bx]
    mov cx,[cmd_cinema_x]
    add cx,ax
    mov ax,[cmd_cinema_t]
    shl ax,1
    shl ax,1
    imul word ptr [command_cinema_dy+bx]
    mov dx,[cmd_cinema_y]
    add dx,ax
    cmp byte ptr [cmd_launch_kind],1
    jne command_cinema_shell_draw
    mov ax,[cmd_cinema_t]
    shl ax,1
    sub dx,ax
command_cinema_shell_draw:
    mov ax,cx
    mov bx,dx
    mov cx,4
    mov dx,3
    cmp bx,8
    jl command_cinema_salvo_next
    cmp bx,68
    jg command_cinema_salvo_next
    call command_mark
    mov cx,ax
    mov dx,bx
    mov al,3
    call command_sea_pixel
    inc cx
    call command_sea_pixel
    add cx,2
    call command_sea_pixel
command_cinema_salvo_next:
    inc word ptr [cmd_cinema_index]
    cmp word ptr [cmd_cinema_index],4
    jb command_cinema_salvo
command_cinema_sea_done:
    ret
command_cinema_rocket:
    mov ax,32
    xor bx,bx
    mov bl,[cmd_launch_age]
    sub ax,bx
    cmp ax,14
    ja command_cinema_sea_done
    mov cx,184
    mov dx,42
    cmp ax,6
    ja command_cinema_rocket_turn
    shl ax,1
    shl ax,1
    sub dx,ax
    jmp command_cinema_rocket_plot
command_cinema_rocket_turn:
    sub ax,6
    mov bx,ax
    shl ax,1
    shl ax,1
    add ax,bx
    push ax
    xor bx,bx
    mov bl,[cmd_launch_angle]
    shl bx,1
    imul word ptr [command_cinema_dx+bx]
    add cx,ax
    pop ax
    imul word ptr [command_cinema_dy+bx]
    mov dx,18
    add dx,ax
command_cinema_rocket_plot:
    cmp dx,12
    jl command_cinema_sea_done
    cmp dx,62
    jg command_cinema_sea_done
    mov al,3
    mov bl,3
    call command_cinema_cloud
    mov ax,cx
    mov bx,dx
    sub ax,2
    sub bx,5
    push cx
    push dx
    mov cx,5
    mov dx,12
    call command_mark
    pop dx
    pop cx
    mov al,3
    sub dx,4
    call command_sea_pixel
    inc dx
    call command_sea_pixel
    inc dx
    call command_sea_pixel
    inc dx
    call command_sea_pixel
    add dx,3
    mov al,2
    call command_sea_pixel
    inc dx
    mov al,3
    call command_sea_pixel
    ret

command_cinema_tick:
    mov si,offset cmd_cinema_hits
    mov cx,4
command_cinema_hit_age:
    cmp byte ptr [si],0
    je command_cinema_hit_age_next
    dec byte ptr [si]
command_cinema_hit_age_next:
    add si,8
    loop command_cinema_hit_age
    ret
command_cinema_hit:
    push ax
    push bx
    push cx
    push dx
    push si
    mov si,offset cmd_cinema_hits
    mov cx,4
command_cinema_hit_slot:
    cmp byte ptr [si],0
    je command_cinema_hit_place
    add si,8
    loop command_cinema_hit_slot
    mov si,offset cmd_cinema_hits
command_cinema_hit_place:
    mov byte ptr [si],36
    mov byte ptr [si+1],1
    mov ax,[cmd_shot_x]
    sub ax,[cmd_bb_x]
    add ax,160
    cmp ax,48
    jge command_cinema_hit_x_low
    mov ax,48
command_cinema_hit_x_low:
    cmp ax,272
    jle command_cinema_hit_x_ready
    mov ax,272
command_cinema_hit_x_ready:
    mov [si+2],ax
    mov bx,[cmd_shot_y]
    sub bx,COMMAND_BB_Y-36
    mov dx,18
    cmp ax,240
    jb command_cinema_hit_half
    mov dx,288
    sub dx,ax
    shr dx,1
command_cinema_hit_half:
    mov ax,36
    sub ax,dx
    cmp bx,ax
    jge command_cinema_hit_y_low
    mov bx,ax
command_cinema_hit_y_low:
    add dx,36
    cmp bx,dx
    jle command_cinema_hit_y_ready
    mov bx,dx
command_cinema_hit_y_ready:
    mov [si+4],bx
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
command_draw_damage:
    mov si,offset cmd_cinema_hits
    mov bp,4
command_draw_hit:
    cmp byte ptr [si+1],0
    je command_draw_hit_next
    mov ax,[si+2]
    mov bx,[si+4]
    push cx
    push dx
    mov cx,4
    mov dx,3
    call command_mark
    pop dx
    pop cx
    mov cx,ax
    mov dx,bx
    xor al,al
    call command_sea_pixel
    inc cx
    call command_sea_pixel
    cmp byte ptr [si],0
    je command_draw_hit_next
    cmp byte ptr [si],33
    jb command_draw_hit_smoke
    mov al,3
    mov bl,7
    call command_cinema_cloud
    jmp command_draw_hit_next
command_draw_hit_smoke:
    mov ax,36
    xor bx,bx
    mov bl,[si]
    sub ax,bx
    shr ax,1
    add cx,ax
    sub dx,ax
    mov bl,7
    mov al,3
    cmp byte ptr [si],20
    ja command_draw_hit_cloud
    mov al,0x83
command_draw_hit_cloud:
    call command_cinema_cloud
command_draw_hit_next:
    add si,8
    dec bp
    jnz command_draw_hit
    ret
