# Transient effects share the offscreen compositor; old bounds are erased first.
effects_tick:
    push si
    push cx
    mov si,offset effects
    mov cx,FX_COUNT
fx_tick_loop:
    cmp byte ptr [si],0
    je fx_tick_next
    dec byte ptr [si]
fx_tick_next:
    add si,FX_SIZE
    loop fx_tick_loop
    cmp byte ptr [shell_reload],0
    je fx_tick_done
    dec byte ptr [shell_reload]
fx_tick_done:
    pop cx
    pop si
    ret

# AX/BX ground position, fx_kind: water=0, explosion=1, muzzle=2, wake=3.
effect_add:
    push ax
    push bx
    push cx
    push di
    cmp ax,4
    jb fx_add_done
    cmp ax,251
    ja fx_add_done
    cmp bx,4
    jb fx_add_done
    cmp bx,187
    ja fx_add_done
    mov di,offset effects
    mov cx,FX_COUNT
fx_find:
    cmp byte ptr [di],0
    je fx_place
    add di,FX_SIZE
    loop fx_find
    cmp byte ptr [fx_kind],3
    je fx_add_done
    mov di,[fx_cursor]
    add di,offset effects
    add word ptr [fx_cursor],FX_SIZE
    cmp word ptr [fx_cursor],FX_COUNT*FX_SIZE
    jb fx_place
    mov word ptr [fx_cursor],0
fx_place:
    mov [di+2],ax
    mov [di+4],bx
    mov byte ptr [di],14
    mov al,[fx_kind]
    mov [di+1],al
    cmp al,2
    jne fx_add_done
    mov byte ptr [di],3
fx_add_done:
    pop di
    pop cx
    pop bx
    pop ax
    ret

water_impact:
    mov ax,[impact_x]
    mov bx,[impact_y]
    mov byte ptr [fx_kind],0
    call effect_add
    # A small splash must not replace a large explosion already playing.
    cmp byte ptr [sound_kind],2
    jne water_audio
    cmp byte ptr [speaker_ticks],0
    jne water_done
water_audio:
    mov word ptr [sound_pitch],1800
    call sound_tone
    mov byte ptr [sound_kind],1
    mov byte ptr [speaker_ticks],6
water_done:
    ret

blast_impact:
    mov ax,[impact_x]
    mov bx,[impact_y]
    mov byte ptr [fx_kind],1
    call effect_add
    mov word ptr [sound_pitch],4800
    call sound_tone
    mov byte ptr [sound_kind],2
    mov byte ptr [speaker_ticks],9
    ret

effects_erase:
    push ax
    push bx
    push cx
    push si
    mov si,offset effects
    mov cx,FX_COUNT
fx_erase_loop:
    cmp byte ptr [si],0
    je fx_erase_next
    mov ax,[si+2]
    mov bx,[si+4]
    call restore_box
fx_erase_next:
    add si,FX_SIZE
    loop fx_erase_loop
    pop si
    pop cx
    pop bx
    pop ax
    ret

effects_draw:
    push ax
    push bx
    push cx
    push si
    mov si,offset effects
    mov cx,FX_COUNT
fx_draw_loop:
    cmp byte ptr [si],0
    je fx_draw_next
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    mov [sprite_y],ax
    mov byte ptr [sprite_color],3
    cmp byte ptr [si+1],2
    je fx_draw_flash
    cmp byte ptr [si+1],1
    je fx_draw_blast
    cmp byte ptr [si+1],3
    je fx_draw_wake
    cmp byte ptr [si],10
    ja fx_draw_plume
    cmp byte ptr [si],6
    ja fx_draw_spray
    mov word ptr [sprite_ptr],offset fx_ring
    mov byte ptr [sprite_color],1
    call draw_sprite
    sub word ptr [sprite_x],3
    call draw_sprite
    add word ptr [sprite_x],6
    call draw_sprite
    jmp fx_draw_next
fx_draw_plume:
    sub word ptr [sprite_y],4
    mov word ptr [sprite_ptr],offset fx_plume
    jmp fx_draw_one
fx_draw_spray:
    mov word ptr [sprite_ptr],offset fx_spray
    jmp fx_draw_one
fx_draw_blast:
    cmp byte ptr [si],8
    ja fx_draw_flash
    mov word ptr [sprite_ptr],offset fx_smoke
    mov byte ptr [sprite_color],1
    sub word ptr [sprite_y],5
    jmp fx_draw_one
fx_draw_flash:
    mov word ptr [sprite_ptr],offset fx_flash
    jmp fx_draw_one
fx_draw_wake:
    mov word ptr [sprite_ptr],offset fx_spray
    mov byte ptr [sprite_color],1
fx_draw_one:
    call draw_sprite
fx_draw_next:
    add si,FX_SIZE
    dec cx
    jz fx_draw_finished
    jmp fx_draw_loop
fx_draw_finished:
    pop si
    pop cx
    pop bx
    pop ax
    ret

# Eight heading shells, cardinal displacement 3px, diagonal displacement 2px.
step_shell8:
    push si
    push dx
    xor dh,dh
    mov si,dx
    shl si,1
    add ax,[shell_dx+si]
    add bx,[shell_dy+si]
    pop dx
    pop si
    ret
shell_dx: .word 0,2,3,2,0,-2,-3,-2
shell_dy: .word -3,-2,0,2,3,2,0,-2

# Persistent patches stay on the sea after a turn instead of rotating with the hull.
wake_emit:
    test byte ptr [tick_count],7
    jnz wake_emit_done
    mov ax,[player_vx]
    test ax,ax
    jns wake_emit_xabs
    neg ax
wake_emit_xabs:
    mov bx,[player_vy]
    test bx,bx
    jns wake_emit_yabs
    neg bx
wake_emit_yabs:
    add ax,bx
    cmp ax,8
    jb wake_emit_done
    xor si,si
    mov al,[player_dir]
    xor ah,ah
    mov si,ax
    shl si,1
    mov ax,[drive_x+si]
    sar ax,1
    mov bx,[player_x]
    sub bx,ax
    mov ax,[drive_y+si]
    sar ax,1
    neg ax
    add ax,[player_y]
    xchg ax,bx
    mov byte ptr [fx_kind],3
    call effect_add
wake_emit_done:
    ret

# Render above the ground-plane position: trajectory rises and then falls.
# AL=remaining distance, DL=cardinal direction, sprite_x/y are ground position.
draw_shell:
    push ax
    push bx
    push dx
    mov word ptr [sprite_ptr],offset shell_vertical
    test dl,1
    jz shell_gfx_ready
    mov word ptr [sprite_ptr],offset shell_horizontal
shell_gfx_ready:
    xor ah,ah
    cmp ax,48
    jbe shell_arc_height
    mov bx,96
    sub bx,ax
    mov ax,bx
shell_arc_height:
    shr ax,1
    shr ax,1
    shr ax,1
    mov bx,[sprite_y]
    sub [sprite_y],ax
    mov byte ptr [sprite_color],3
    call draw_sprite
    mov [sprite_y],bx
    pop dx
    pop bx
    pop ax
    ret
