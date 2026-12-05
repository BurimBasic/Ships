# A linear 768x512 cached background is built once per sector in DOS memory.
cache_map:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov word ptr [map_screen_row],0
    mov bp,[cache_seg]
cache_row:
    mov es,bp
    xor di,di
    mov ax,[map_screen_row]
    mov dx,ax
    and dx,15
    shl dx,1
    shl dx,1
    mov [map_local_row],dx
    mov cl,4
    shr ax,cl
    mov bx,ax
    shl ax,1
    add bx,ax
    shl bx,cl
    mov [map_row],bx
    mov word ptr [map_col],0
cache_tile:
    mov bx,[map_row]
    add bx,[map_col]
    xor ax,ax
    mov al,[map_tiles+bx]
    shl ax,1
    mov bx,ax
    mov si,[terrain_ptrs+bx]
    add si,[map_local_row]
    movsw
    movsw
    inc word ptr [map_col]
    cmp word ptr [map_col],MAP_W
    jb cache_tile
    add bp,12
    inc word ptr [map_screen_row]
    cmp word ptr [map_screen_row],WORLD_H
    jb cache_row
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    call cache_half_phase
    ret

# One extra world cache supplies two-pixel horizontal phases without runtime shifts.
cache_half_phase:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    mov bx,[cache_seg]
    mov bp,512
cache_half_row:
    mov ds,bx
    mov ax,bx
    add ax,0x1800
    mov es,ax
    xor si,si
    xor di,di
    mov dx,192
    mov cl,4
cache_half_byte:
    lodsw
    dec si
    rol ax,cl
    stosb
    dec dx
    jnz cache_half_byte
    add bx,12
    dec bp
    jnz cache_half_row
    pop es
    pop ds
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

render_map:
    push ds
    push es
    mov ax,[frame_seg]
    mov es,ax
    mov ax,[camera_y]
    mov bx,ax
    shl ax,1
    add bx,ax
    shl bx,1
    shl bx,1
    add bx,[cache_seg]
    test word ptr [camera_x],2
    jz render_map_phase_ready
    add bx,0x1800
render_map_phase_ready:
    mov dx,[camera_x]
    shr dx,1
    shr dx,1
    xor bp,bp
render_map_row:
    mov ds,bx
    mov di,cs:[cga_rows+bp]
    mov si,dx
    mov cx,32
    rep movsw
    add bx,12
    add bp,2
    cmp bp,384
    jb render_map_row
    pop es
    pop ds
    ret

present_full_board:
    push ds
    push es
    mov ax,[frame_seg]
    mov ds,ax
    mov ax,0xb800
    mov es,ax
    xor bp,bp
present_row:
    mov si,cs:[cga_rows+bp]
    mov di,si
    mov cx,32
    rep movsw
    add bp,2
    cmp bp,384
    jb present_row
    pop es
    pop ds
    ret

render_frame:
    call cache_boss_update
    call begin_frame
    call draw_effects
    call draw_bonuses
    call draw_mine
    cmp byte ptr [lives],0
    je draw_enemy_fleet
    call player_view_position
    mov ax,[view_player_x]
    mov [sprite_x],ax
    mov ax,[view_player_y]
    mov [sprite_y],ax
    xor bx,bx
    mov bl,[player_dir]
    shl bx,1
    shl bx,1
    lea si,[player_art_table+bx]
    call load_sprite_desc
    call blit_sprite
    call draw_player_turret
draw_enemy_fleet:
    mov si,offset enemies
    mov cx,EN_COUNT
draw_enemy_loop:
    cmp byte ptr [si],0
    je draw_enemy_next
    push si
    push cx
    cmp si,[boss_ptr]
    jne draw_enemy_uncached
    cmp byte ptr [boss_world_active],0
    je draw_enemy_uncached
    mov ax,[si+2]
    sub ax,[boss_world_half]
    sub ax,[camera_x]
    mov bx,[si+4]
    mov dx,[boss_world_height]
    shr dx,1
    sub bx,dx
    sub bx,[camera_y]
    mov cx,[boss_world_width]
    mov dx,[boss_world_height]
    call mark_rect
    jmp draw_enemy_not_fire
draw_enemy_uncached:
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    mov [sprite_y],ax
    xor bx,bx
    mov bl,[si+1]
    mov cl,4
    shl bx,cl
    xor ax,ax
    mov al,[si+6]
    shl ax,1
    shl ax,1
    add bx,ax
    push si
    lea si,[enemy_art_table+bx]
    cmp bx,16
    jae draw_regular_desc
    call load_boss_desc
    jmp draw_enemy_desc_ready
draw_regular_desc:
    cmp bx,80
    jb draw_standard_desc
    call load_carrier_desc
    jmp draw_enemy_desc_ready
draw_standard_desc:
    call load_sprite_desc
draw_enemy_desc_ready:
    call blit_sprite
    pop si
    cmp byte ptr [si+23],0
    je draw_enemy_not_fire
    mov ax,[si+2]
    mov [sprite_x],ax
    mov ax,[si+4]
    sub ax,5
    mov [sprite_y],ax
    mov word ptr [sprite_ptr],offset gfx_fire0
    test byte ptr [tick_count],4
    jz draw_fire_phase
    mov word ptr [sprite_ptr],offset gfx_fire1
draw_fire_phase:
    mov byte ptr [sprite_color],2
    test byte ptr [tick_count],2
    jz draw_fire_color
    mov byte ptr [sprite_color],3
draw_fire_color:
    call draw_sprite_world
    sub word ptr [sprite_y],7
    mov word ptr [sprite_ptr],offset gfx_smoke
    mov byte ptr [sprite_color],1
    call draw_sprite_world
draw_enemy_not_fire:
    pop cx
    pop si
draw_enemy_next:
    add si,EN_SIZE
    dec cx
    jz draw_enemy_fleet_done
    jmp draw_enemy_loop
draw_enemy_fleet_done:
    call draw_shots
    call draw_planes
    call draw_rocket
    call draw_harbor
    call present_board
    call radio_draw
    call hud_minimap
    ret

# SI -> {pointer,width,height}; sprites are packed once, shifted while blitting.
load_sprite_desc:
    mov ax,[art_cache_seg]
    mov [sprite_data_seg],ax
    mov byte ptr [sprite_fade],0
    mov ax,[si]
    mov [sprite_ptr],ax
    xor ax,ax
    mov al,[si+2]
    mov [sprite_w],ax
    mov al,[si+3]
    mov [sprite_h],ax
    ret
blit_sprite:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    push ds
    mov ax,[sprite_w]
    shr ax,1
    mov bx,[sprite_x]
    sub bx,[camera_x]
    sub bx,ax
    mov [sprite_left],bx
    cmp bx,255
    jg blit_done
    add bx,[sprite_w]
    cmp bx,0
    jle blit_done
    mov ax,[sprite_h]
    shr ax,1
    mov bx,[sprite_y]
    sub bx,[camera_y]
    sub bx,ax
    mov [blit_row],bx
    cmp bx,191
    jg blit_done
    add bx,[sprite_h]
    cmp bx,0
    jle blit_done
    mov ax,[sprite_w]
    add ax,3
    shr ax,1
    shr ax,1
    mov [blit_bytes],ax
    mov ax,[sprite_left]
    and ax,3
    shl ax,1
    mov [blit_shift],al
    mov ax,[sprite_left]
    mov bx,[blit_row]
    mov cx,[sprite_w]
    mov dx,[sprite_h]
    call mark_rect
    mov si,[sprite_ptr]
    mov ax,[frame_seg]
    mov es,ax
    mov ax,[sprite_h]
    mov [blit_col],ax
    mov ax,[sprite_data_seg]
    mov ds,ax
blit_row_loop:
    mov bx,cs:[blit_row]
    cmp bx,191
    ja blit_skip_row
    mov byte ptr cs:[blit_fade_mask],255
    cmp byte ptr cs:[sprite_fade],0
    je blit_fade_ready
    cmp byte ptr cs:[sprite_fade],1
    jne blit_fade_heavy
    mov al,0xcc
    test bx,1
    jz blit_fade_store
    mov al,0x33
    jmp blit_fade_store
blit_fade_heavy:
    mov cl,bl
    and cl,3
    shl cl,1
    mov al,0xc0
    shr al,cl
blit_fade_store:
    mov cs:[blit_fade_mask],al
blit_fade_ready:
    shl bx,1
    mov di,cs:[cga_rows+bx]
    mov bx,cs:[sprite_left]
    sar bx,1
    sar bx,1
    add di,bx
    mov bp,cs:[blit_bytes]
    mov cl,cs:[blit_shift]
    cmp byte ptr cs:[sprite_fade],0
    jne blit_general_row
    cmp bx,0
    jl blit_general_row
    mov ax,bx
    add ax,bp
    cmp ax,64
    jae blit_general_row
    test cl,cl
    jnz blit_general_row
blit_inside_aligned:
    lodsw
    not al
    and es:[di],al
    or es:[di],ah
    inc di
    dec bp
    jnz blit_inside_aligned
    jmp blit_next_row
blit_general_row:
    test cl,cl
    jz blit_aligned_byte
    mov byte ptr cs:[blit_carry_mask],0
    mov byte ptr cs:[blit_carry_data],0
blit_byte:
    mov ah,[si]
    xor al,al
    mov dh,[si+1]
    xor dl,dl
    and ah,cs:[blit_fade_mask]
    and dh,cs:[blit_fade_mask]
    shr ax,cl
    shr dx,cl
    or ah,cs:[blit_carry_mask]
    or dh,cs:[blit_carry_data]
    mov cs:[blit_carry_mask],al
    mov cs:[blit_carry_data],dl
    cmp bx,64
    jae blit_first_skip
    mov ch,ah
    not ch
    and es:[di],ch
    or es:[di],dh
blit_first_skip:
    inc bx
    inc di
    add si,2
    dec bp
    jnz blit_byte
    cmp bx,64
    jae blit_next_row
    mov al,cs:[blit_carry_mask]
    not al
    and es:[di],al
    mov al,cs:[blit_carry_data]
    or es:[di],al
    jmp blit_next_row
blit_aligned_byte:
    mov al,[si]
    mov ah,[si+1]
    and al,cs:[blit_fade_mask]
    and ah,cs:[blit_fade_mask]
    cmp bx,64
    jae blit_aligned_skip
    not al
    and es:[di],al
    or es:[di],ah
blit_aligned_skip:
    add si,2
    inc di
    inc bx
    dec bp
    jnz blit_aligned_byte
    jmp blit_next_row
blit_skip_row:
    mov ax,cs:[blit_bytes]
    shl ax,1
    add si,ax
blit_next_row:
    inc word ptr cs:[blit_row]
    dec word ptr cs:[blit_col]
    jnz blit_row_loop
blit_done:
    pop ds
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

# Camera-relative eight-pixel effects; clipping includes objects crossing the edge.
draw_sprite_world:
    push ax
    push bx
    mov ax,[sprite_x]
    mov bx,[sprite_y]
    push ax
    push bx
    sub ax,[camera_x]
    sub bx,[camera_y]
    mov [sprite_x],ax
    mov [sprite_y],bx
    call draw_sprite
    pop bx
    pop ax
    mov [sprite_x],ax
    mov [sprite_y],bx
    pop bx
    pop ax
    ret

draw_mine:
    cmp byte ptr [mine_on],0
    je draw_mine_done
    mov ax,[mine_x]
    mov [sprite_x],ax
    mov ax,[mine_y]
    mov [sprite_y],ax
    mov word ptr [sprite_ptr],offset gfx_mine
    mov byte ptr [sprite_color],3
    cmp byte ptr [mine_arm],0
    je draw_mine_armed
    mov byte ptr [sprite_color],1
draw_mine_armed:
    call draw_sprite_world
draw_mine_done:
    ret

hud_static:
    mov byte ptr [hud_valid],0
    mov si,offset hud_title
    mov dx,0x0021
    call hud_string
    mov si,offset hud_boss
    mov dx,0x0121
    call hud_string
    mov si,offset hud_level
    mov dx,0x0421
    call hud_string
    mov si,offset hud_sunk
    mov dx,0x0621
    call hud_string
    mov si,offset hud_lives
    mov dx,0x0921
    call hud_string
    mov si,offset hud_rocket
    mov dx,0x0b21
    call hud_string
    mov si,offset hud_base
    mov dx,0x0d21
    call hud_string
    mov si,offset hud_help
    mov dx,0x1721
    call hud_string
    mov si,offset hud_tab
    mov dx,0x1621
    call hud_string
    mov si,offset hud_levels
    mov dx,0x1821
    call hud_string
    ret
hud_update:
    mov al,[level]
    mov [hud_current],al
    mov al,[score]
    mov [hud_current+1],al
    mov al,[lives]
    mov [hud_current+2],al
    mov al,[rocket_charge]
    mov [hud_current+3],al
    mov al,[harbor_hp]
    mov [hud_current+4],al
    mov al,[tactic]
    mov [hud_current+5],al
    mov al,[boss_hp]
    mov [hud_current+6],al
    mov al,[autopilot]
    mov [hud_current+7],al
    mov al,[auto_mode]
    mov [hud_current+8],al
    push ds
    pop es
    mov si,offset hud_current
    mov di,offset hud_previous
    mov cx,9
    cmp byte ptr [hud_valid],0
    je hud_changed
    repe cmpsb
    jne hud_changed
    ret
hud_changed:
    mov byte ptr [hud_valid],1
    mov si,offset hud_current
    mov di,offset hud_previous
    mov cx,9
    rep movsb
    mov si,offset hud_manual
    cmp byte ptr [autopilot],0
    je hud_pilot_mode
    mov si,offset hud_auto
hud_pilot_mode:
    mov dx,0x0f21
    call hud_string
    mov si,offset hud_empty
    mov dx,0x1421
    call hud_string
    cmp byte ptr [autopilot],0
    je hud_pilot_state_done
    xor bx,bx
    mov bl,[auto_mode]
    shl bx,1
    mov si,[auto_mode_names+bx]
    call hud_string
hud_pilot_state_done:
    xor ah,ah
    mov al,[level]
    mov dx,0x0521
    call hud_number
    mov al,[score]
    mov dx,0x0721
    call hud_number
    mov al,[wave_goal]
    mov dx,0x0821
    call hud_number
    mov al,[lives]
    mov dx,0x0a21
    call hud_number
    mov al,[rocket_charge]
    mov dx,0x0c21
    call hud_number
    mov al,[harbor_hp]
    mov dx,0x0e21
    call hud_number
    xor bx,bx
    mov bl,[tactic]
    shl bx,1
    mov si,offset hud_empty
    mov dx,0x1521
    call hud_string
    mov si,[hud_tactic_ptrs+bx]
    mov dx,0x1521
    call hud_string
    call hud_boss_bar
    call hud_minimap
    ret

hud_bar_fill: .word 0
hud_valid: .byte 0
hud_current: .space 9
hud_previous: .space 9
hud_bar_masks: .byte 85,213,245,253,255
hud_boss_bar:
    push ax
    push bx
    push cx
    push dx
    push di
    push bp
    push es
    mov ax,0xb800
    mov es,ax
    xor ax,ax
    mov al,[boss_hp]
    mov bl,48
    mul bl
    mov bl,[boss_max]
    test bl,bl
    jz hud_bar_zero
    div bl
    xor ah,ah
hud_bar_zero:
    mov [hud_bar_fill],ax
    mov dx,18
hud_bar_row:
    mov bx,dx
    shl bx,1
    mov di,[cga_rows+bx]
    add di,66
    xor bp,bp
hud_bar_column:
    mov ax,bp
    shl ax,1
    shl ax,1
    mov bx,[hud_bar_fill]
    sub bx,ax
    jns hud_bar_nonnegative
    xor bx,bx
hud_bar_nonnegative:
    cmp bx,4
    jbe hud_bar_clamped
    mov bx,4
hud_bar_clamped:
    mov al,[hud_bar_masks+bx]
    stosb
    inc bp
    cmp bp,12
    jb hud_bar_column
    inc dx
    cmp dx,24
    jb hud_bar_row
    pop es
    pop bp
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
    ret

# Small particles still use the original safe, clipped pixel renderer.
.include "src/campaign-dirty.inc"
.include "src/campaign-minimap.inc"
.include "src/particle-render.inc"
.include "src/cga-rows.inc"
