# The enormous, slow boss is composed into the world cache only when it moves.
# Subsequent scrolling copies its finished pixels rather than shifting it again.
boss_world_active: .byte 0
boss_world_x: .word 0
boss_world_dir: .byte 0
boss_cache_left: .word 0
boss_cache_row: .word 0
boss_cache_offset: .word 0
boss_cache_map: .word 0
boss_cache_yoff: .word 0
boss_cache_segment: .word 0
boss_cache_shift: .byte 0
boss_cache_rows: .word 0
boss_world_width: .word 256
boss_world_height: .word 56
boss_world_half: .word 128
boss_world_tiles: .word 17
cache_boss_update:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov si,[boss_ptr]
    test si,si
    jz boss_cache_remove
    cmp byte ptr [si+1],0
    je boss_cache_kind_ready
    cmp byte ptr [si+1],5
    jne boss_cache_remove
boss_cache_kind_ready:
    # Both bosses stay above row 80. Delay invisible cache painting until needed.
    cmp word ptr [camera_y],80
    jae boss_cache_done
    test byte ptr [si+6],1
    jz boss_cache_remove
    cmp byte ptr [boss_world_active],0
    je boss_cache_new
    mov ax,[si+2]
    cmp ax,[boss_world_x]
    jne boss_cache_changed
    mov al,[si+6]
    cmp al,[boss_world_dir]
    je boss_cache_done
boss_cache_changed:
    call boss_cache_restore
boss_cache_new:
    mov word ptr [boss_world_width],256
    mov word ptr [boss_world_height],56
    mov word ptr [boss_world_half],128
    mov word ptr [boss_world_tiles],17
    cmp byte ptr [si+1],0
    je boss_cache_dimensions_ready
    mov word ptr [boss_world_width],128
    mov word ptr [boss_world_height],40
    mov word ptr [boss_world_half],64
    mov word ptr [boss_world_tiles],9
boss_cache_dimensions_ready:
    mov ax,[si+2]
    mov [boss_world_x],ax
    mov al,[si+6]
    mov [boss_world_dir],al
    mov byte ptr [boss_world_active],1
    call boss_cache_paint
    call boss_cache_half
    mov byte ptr [scene_valid],0
    jmp boss_cache_done
boss_cache_remove:
    cmp byte ptr [boss_world_active],0
    je boss_cache_done
    call boss_cache_restore
    mov byte ptr [boss_world_active],0
    mov byte ptr [scene_valid],0
boss_cache_done:
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

boss_cache_bounds:
    mov ax,[boss_world_x]
    sub ax,[boss_world_half]
    and ax,0xfff0
    mov [boss_cache_left],ax
    shr ax,1
    shr ax,1
    mov [boss_cache_offset],ax
    ret
boss_cache_restore:
    call boss_cache_bounds
    mov word ptr [boss_cache_row],16
boss_static_row:
    mov ax,[boss_cache_row]
    mov bx,ax
    shl bx,1
    add bx,ax
    shl bx,1
    shl bx,1
    add bx,[cache_seg]
    mov es,bx
    mov di,[boss_cache_offset]
    mov bx,ax
    and ax,15
    shl ax,1
    shl ax,1
    mov [boss_cache_yoff],ax
    mov cl,4
    shr bx,cl
    mov ax,bx
    shl bx,1
    add bx,ax
    shl bx,cl
    mov ax,[boss_cache_left]
    shr ax,cl
    add bx,ax
    mov bp,[boss_world_tiles]
    push si
boss_static_tile:
    xor ax,ax
    mov al,[map_tiles+bx]
    push bx
    shl ax,1
    mov bx,ax
    mov si,[terrain_ptrs+bx]
    add si,[boss_cache_yoff]
    movsw
    movsw
    pop bx
    inc bx
    dec bp
    jnz boss_static_tile
    pop si
    inc word ptr [boss_cache_row]
    cmp word ptr [boss_cache_row],80
    jb boss_static_row
    call boss_cache_half
    ret

boss_cache_half:
    push si
    call boss_cache_bounds
    push ds
    mov bx,[cache_seg]
    add bx,192
    mov bp,64
boss_half_row:
    mov ds,bx
    mov ax,bx
    add ax,0x1800
    mov es,ax
    mov si,cs:[boss_cache_offset]
    mov di,si
    mov dx,cs:[boss_world_tiles]
    shl dx,1
    shl dx,1
    mov cl,4
boss_half_byte:
    lodsw
    dec si
    rol ax,cl
    stosb
    dec dx
    jnz boss_half_byte
    add bx,12
    dec bp
    jnz boss_half_row
    pop ds
    pop si
    ret

boss_cache_paint:
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    mov [sprite_y],ax
    xor bx,bx
    mov bl,[si+6]
    shl bx,1
    shl bx,1
    cmp byte ptr [si+1],0
    je boss_cache_art_ready
    add bx,80
boss_cache_art_ready:
    push si
    lea si,[enemy_art_table+bx]
    cmp bx,80
    jb boss_cache_bismarck_desc
    call load_carrier_desc
    jmp boss_cache_desc_done
boss_cache_bismarck_desc:
    call load_boss_desc
boss_cache_desc_done:
    pop si
    mov ax,[boss_world_height]
    shr ax,1
    mov bx,48
    sub bx,ax
    mov ax,bx
    shl bx,1
    add ax,bx
    shl ax,1
    shl ax,1
    add ax,[cache_seg]
    mov [boss_cache_segment],ax
    mov ax,[boss_world_x]
    sub ax,[boss_world_half]
    mov bx,ax
    and ax,3
    shl ax,1
    mov [boss_cache_shift],al
    shr bx,1
    shr bx,1
    mov [boss_cache_offset],bx
    mov ax,[boss_world_height]
    mov [boss_cache_rows],ax
    push ds
    mov ax,[boss_buffer_seg]
    mov ds,ax
    xor si,si
boss_paint_row:
    mov ax,cs:[boss_cache_segment]
    mov es,ax
    mov di,cs:[boss_cache_offset]
    mov bp,cs:[boss_world_width]
    shr bp,1
    shr bp,1
    mov cl,cs:[boss_cache_shift]
boss_paint_pair:
    mov ah,[si]
    xor al,al
    mov dh,[si+1]
    xor dl,dl
    shr ax,cl
    shr dx,cl
    not ah
    and es:[di],ah
    or es:[di],dh
    inc di
    not al
    and es:[di],al
    or es:[di],dl
    add si,2
    dec bp
    jnz boss_paint_pair
    add word ptr cs:[boss_cache_segment],12
    dec word ptr cs:[boss_cache_rows]
    jnz boss_paint_row
    pop ds
    ret
