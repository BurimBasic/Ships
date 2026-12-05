# /VIS is an actual DOSBox CGA effects/heading contact sheet, not a mockup.
visual_start:
    mov ax,4
    int 0x10
    mov dx,0x3d9
    mov al,0x21
    out dx,al
    call frame_alloc
    call init_game
    call init_draw
    mov si,offset vis_initial
    call capture_screen
    mov dx,offset vis_bg0
    mov si,offset bg_buf
    mov cx,16384
    call capture_ds
    mov byte ptr [sound_on],0
    mov ax,64
    mov bx,136
    mov byte ptr [fx_kind],0
    call effect_add
    mov ax,104
    mov byte ptr [fx_kind],1
    call effect_add
    mov byte ptr [player_bullet],1
    mov word ptr [player_bx],184
    mov word ptr [player_by],136
    mov byte ptr [player_bdir],2
    mov byte ptr [player_brng],48
    mov byte ptr [ship_shots],1
    mov byte ptr [ship_shots+1],1
    mov word ptr [ship_shots+2],200
    mov word ptr [ship_shots+4],152
    mov byte ptr [ship_shots+6],1
    call visual_draw
    mov dx,offset vis_bg1
    mov si,offset bg_buf
    mov cx,16384
    call capture_ds
    mov si,offset cap_fx1
    call capture_screen
    mov bp,5
    call visual_age
    mov si,offset cap_fx2
    call capture_screen
    mov bp,5
    call visual_age
    mov si,offset cap_fx3
    call capture_screen
    mov bp,8
    call visual_age
    mov si,offset cap_fx4
    call capture_screen
    mov ax,3
    int 0x10
    mov ax,0x4c00
    int 0x21
visual_age:
    call dirty_reset
    call erase_objects
    call effects_tick
    call visual_draw
    dec bp
    jnz visual_age
    ret
visual_draw:
    call draw_objects
    mov di,0
visual_ship:
    mov ax,di
    mov [ship24_kind],al
    mov bx,28
    mul bx
    add ax,32
    mov [sprite_x],ax
    mov word ptr [sprite_y],104
    mov word ptr [sprite_ptr],offset ship24_own
    call ship24_select
    call draw_ship24
    inc di
    cmp di,8
    jb visual_ship
    call present_board
    ret
vis_initial: .asciz "FX0.BIN"
vis_bg0: .asciz "BG0.BIN"
vis_bg1: .asciz "BG1.BIN"
