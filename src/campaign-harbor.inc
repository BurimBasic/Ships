harbor_cooldown: .word 54,108
harbor_bearing: .byte 0,0
harbor_guns: .word 368,432
harbor_index: .word 0
harbor_target: .word 0
harbor_tick:
    mov word ptr [harbor_index],0
harbor_gun_tick:
    mov bx,[harbor_index]
    cmp word ptr [harbor_cooldown+bx],0
    je harbor_acquire
    dec word ptr [harbor_cooldown+bx]
    jmp harbor_gun_next
harbor_acquire:
    mov word ptr [best_distance],216
    mov word ptr [harbor_target],0
    mov si,offset enemies
    mov cx,EN_COUNT
harbor_scan:
    cmp byte ptr [si],0
    je harbor_scan_next
    mov bx,[harbor_index]
    mov ax,[si+2]
    sub ax,[harbor_guns+bx]
    mov bx,[si+4]
    sub bx,456
    call pilot_distance
    cmp ax,[best_distance]
    jae harbor_scan_next
    mov [best_distance],ax
    mov [harbor_target],si
harbor_scan_next:
    add si,EN_SIZE
    loop harbor_scan
    mov bx,[harbor_index]
    mov word ptr [harbor_cooldown+bx],12
    mov si,[harbor_target]
    test si,si
    jz harbor_gun_next
    mov word ptr [harbor_cooldown+bx],126
    mov ax,[si+2]
    mov [target_x],ax
    mov ax,[si+4]
    mov [target_y],ax
    mov ax,[harbor_guns+bx]
    mov bx,456
    call aim_at
    mov dl,[aim_dir]
    mov bx,[harbor_index]
    shr bx,1
    mov [harbor_bearing+bx],dl
    mov bx,[harbor_index]
    mov ax,[harbor_guns+bx]
    mov bx,456
    mov byte ptr [shot_owner],2
    mov byte ptr [shot_type],7
    mov word ptr [shot_life],76
    call shot_create
    mov dl,SFX_GUN
    call sound_at
harbor_gun_next:
    add word ptr [harbor_index],2
    cmp word ptr [harbor_index],4
    jb harbor_gun_tick
    ret
draw_harbor:
    mov bp,0
draw_harbor_gun:
    mov bx,bp
    shl bx,1
    mov ax,[harbor_guns+bx]
    mov [sprite_x],ax
    mov word ptr [sprite_y],464
    mov word ptr [sprite_ptr],offset gfx_shore_gun
    mov byte ptr [sprite_color],3
    call draw_sprite_world
    xor bx,bx
    mov bl,[harbor_bearing+bp]
    shl bx,1
    mov ax,[step_x+bx]
    add [sprite_x],ax
    mov ax,[step_y+bx]
    add [sprite_y],ax
    mov word ptr [sprite_ptr],offset gun_base_gfx
    call draw_sprite_world
    inc bp
    cmp bp,2
    jb draw_harbor_gun
    ret
gfx_shore_gun: .byte 0x3c,0x7e,0xe7,0xc3,0xc3,0xe7,0x7e,0x3c
