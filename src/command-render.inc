command_unpack:
    mov bp,cx
command_unpack_block:
    lodsb
    xor ch,ch
    test al,128
    jnz command_unpack_run
    mov cl,al
    sub bp,cx
    rep movsb
    jmp command_unpack_next
command_unpack_run:
    and al,127
    mov cl,al
    sub bp,cx
    lodsb
    rep stosb
command_unpack_next:
    test bp,bp
    jnz command_unpack_block
    ret

# Text is opaque, assembled a glyph row at a time into the RAM backdrop.
# CX/DX are pixel coordinates (X divisible by four), SI is a zero-ended string.
command_text:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    mov ax,cx
    mov bx,dx
    mov cx,320
    sub cx,ax
    mov dx,8
    call command_mark
    pop es
    push es
    mov bx,bx
    shl bx,1
    mov di,[cga_rows+bx]
    mov bx,ax
    shr bx,1
    shr bx,1
    add di,bx
    mov ax,[draw_seg]
    mov es,ax
    mov ax,0xf000
    mov ds,ax
command_text_next:
    mov al,cs:[si]
    inc si
    test al,al
    jz command_text_done
    xor ah,ah
    mov cl,3
    shl ax,cl
    add ax,0xfa6e
    mov bp,ax
    push di
    mov cx,8
command_text_row:
    mov al,ds:[bp]
    inc bp
    mov ah,al
    and al,15
    xor bx,bx
    mov bl,al
    mov dl,cs:[mono_expand+bx]
    mov al,ah
    shr al,1
    shr al,1
    shr al,1
    shr al,1
    mov bl,al
    mov al,cs:[mono_expand+bx]
    mov ah,dl
    stosw
    sub di,2
    xor di,8192
    test di,8192
    jnz command_text_row_next
    add di,80
command_text_row_next:
    loop command_text_row
    pop di
    add di,2
    jmp command_text_next
command_text_done:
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
command_labels:
    mov byte ptr [cmd_mark_old],1
    mov cx,8
    xor dx,dx
    mov si,offset cmd_title
    call command_text
    mov cx,248
    mov si,offset cmd_hp_title
    call command_text
    mov cx,8
    mov dx,72
    mov si,offset cmd_chart_title
    call command_text
    mov cx,168
    mov si,offset cmd_radar_title
    call command_text
    mov cx,64
    mov si,offset cmd_reset_help
    call command_text
    mov cx,224
    mov si,offset cmd_sound_help
    call command_text
    mov cx,288
    mov si,offset cmd_exit_help
    call command_text
    xor cx,cx
    mov dx,192
    mov si,offset cmd_help
    call command_text
    mov bp,0
command_column_labels:
    mov ax,bp
    add al,'A'
    mov [cmd_digit],al
    mov ax,bp
    mov bx,12
    mul bx
    mov cx,ax
    add cx,8
    mov dx,80
    mov si,offset cmd_digit
    call command_text
    add cx,160
    call command_text
    inc bp
    cmp bp,12
    jb command_column_labels
    xor bp,bp
command_row_labels:
    mov ax,bp
    add al,'1'
    mov [cmd_digit],al
    mov ax,bp
    mov bx,10
    mul bx
    add ax,89
    mov dx,ax
    xor cx,cx
    call command_text
    mov cx,160
    call command_text
    inc bp
    cmp bp,8
    jb command_row_labels
    mov byte ptr [cmd_mark_old],0
    ret
# AX/BX top-left, CX/DX dimensions. Both old invalidations and new drawings
# share the same clipping, while old spans restore persistent backdrop changes.
command_mark:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    add cx,ax
    add dx,bx
    cmp ax,320
    jge command_mark_done
    cmp bx,200
    jge command_mark_done
    cmp cx,0
    jle command_mark_done
    cmp dx,0
    jle command_mark_done
    test ax,ax
    jns command_mark_x
    xor ax,ax
command_mark_x:
    test bx,bx
    jns command_mark_y
    xor bx,bx
command_mark_y:
    cmp cx,320
    jle command_mark_right
    mov cx,320
command_mark_right:
    cmp dx,200
    jle command_mark_bottom
    mov dx,200
command_mark_bottom:
    shr ax,1
    shr ax,1
    add cx,3
    shr cx,1
    shr cx,1
    mov si,offset cmd_new_left
    mov di,offset cmd_new_right
    cmp byte ptr [cmd_mark_old],0
    je command_mark_base
    mov si,offset cmd_old_left
    mov di,offset cmd_old_right
command_mark_base:
    add si,bx
    add di,bx
command_mark_row:
    cmp [si],al
    jbe command_mark_left
    mov [si],al
command_mark_left:
    cmp [di],cl
    jae command_mark_last
    mov [di],cl
command_mark_last:
    inc si
    inc di
    inc bx
    cmp bx,dx
    jb command_mark_row
command_mark_done:
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

command_begin:
    push ds
    pop es
    cmp byte ptr [cmd_full_frame],0
    je command_restore
    mov byte ptr [cmd_full_frame],0
    mov di,offset cmd_old_left
    mov cx,100
    xor ax,ax
    rep stosw
    mov di,offset cmd_old_right
    mov ax,0x5050
    mov cx,100
    rep stosw
command_restore:
    push ds
    mov es,[frame_seg]
    mov ds,[backdrop_seg]
    xor bp,bp
command_restore_row:
    mov al,cs:[cmd_old_left+bp]
    mov ah,cs:[cmd_old_right+bp]
    cmp al,ah
    jae command_restore_next
    xor bx,bx
    mov bl,al
    mov di,bp
    shl di,1
    mov di,cs:[cga_rows+di]
    add di,bx
    mov si,di
    mov cl,ah
    sub cl,al
    xor ch,ch
    shr cx,1
    rep movsw
    jnc command_restore_next
    movsb
command_restore_next:
    inc bp
    cmp bp,200
    jb command_restore_row
    pop ds
    push ds
    pop es
    mov di,offset cmd_new_left
    mov ax,0x5050
    mov cx,100
    rep stosw
    xor ax,ax
    mov cx,100
    rep stosw
    mov ax,[frame_seg]
    mov [draw_seg],ax
    ret
command_present:
    push ds
    mov ds,[frame_seg]
    mov ax,0xb800
    mov es,ax
    xor bp,bp
command_present_row:
    mov al,cs:[cmd_old_left+bp]
    mov ah,cs:[cmd_new_left+bp]
    cmp al,ah
    jbe command_present_left
    mov al,ah
command_present_left:
    mov ah,cs:[cmd_old_right+bp]
    mov cl,cs:[cmd_new_right+bp]
    cmp ah,cl
    jae command_present_right
    mov ah,cl
command_present_right:
    cmp al,ah
    jae command_present_next
    xor bx,bx
    mov bl,al
    mov si,bp
    shl si,1
    mov si,cs:[cga_rows+si]
    add si,bx
    mov di,si
    mov cl,ah
    sub cl,al
    xor ch,ch
    shr cx,1
    rep movsw
    jnc command_present_next
    movsb
command_present_next:
    inc bp
    cmp bp,200
    jb command_present_row
    pop ds
    push ds
    pop es
    mov si,offset cmd_new_left
    mov di,offset cmd_old_left
    mov cx,200
    rep movsw
    ret

# AL color, CX/DX screen coordinate, into the selected offscreen segment.
command_pixel:
    cmp cx,320
    jae command_pixel_done
    cmp dx,200
    jae command_pixel_done
    push ax
    push bx
    push cx
    push dx
    push di
    push es
    mov ah,al
    mov es,[draw_seg]
    mov bx,dx
    shl bx,1
    mov di,[cga_rows+bx]
    mov bx,cx
    shr bx,1
    shr bx,1
    add di,bx
    and cl,3
    shl cl,1
    mov dl,6
    sub dl,cl
    mov cl,dl
    mov al,3
    shl al,cl
    not al
    and es:[di],al
    mov al,ah
    shl al,cl
    or es:[di],al
    pop es
    pop di
    pop dx
    pop cx
    pop bx
    pop ax
command_pixel_done:
    ret
# AX/BX world position -> CX/DX chart position; radar is 160px to the right.
command_project:
    mov cx,ax
    shl ax,1
    add ax,cx
    mov cl,4
    shr ax,cl
    mov cx,ax
    add cx,8
    mov dx,bx
    shl bx,1
    shl bx,1
    add bx,dx
    push cx
    mov cl,5
    shr bx,cl
    pop cx
    mov dx,bx
    add dx,88
    ret
command_paint_boss:
    mov si,offset command_boss_e
    cmp byte ptr [cmd_bb_dir],1
    je command_boss_source
    mov si,offset command_boss_w
command_boss_source:
    push ds
    pop es
    mov di,offset cmd_raw_boss
    mov cx,3584
    call command_unpack
    mov es,[backdrop_seg]
    mov si,offset cmd_raw_boss
    mov bp,8
command_boss_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    add di,8
    mov cx,32
    rep movsw
    inc bp
    cmp bp,64
    jb command_boss_row
    mov byte ptr [cmd_mark_old],1
    mov ax,32
    mov bx,8
    mov cx,256
    mov dx,56
    call command_mark
    mov byte ptr [cmd_mark_old],0
    call command_paint_turrets
    ret

command_copy_text:
    lodsb
    test al,al
    jz command_copy_done
    stosb
    jmp command_copy_text
command_copy_done:
    ret
command_hud:
    push ds
    pop es
    mov di,offset cmd_hud
    mov cx,123
    mov al,' '
    rep stosb
    mov byte ptr [cmd_hud+40],0
    mov byte ptr [cmd_hud+81],0
    mov byte ptr [cmd_hud+122],0
    mov al,[cmd_sel_x]
    add al,'A'
    mov [cmd_hud],al
    mov al,[cmd_sel_y]
    add al,'1'
    mov [cmd_hud+1],al
    xor ax,ax
    mov al,[cmd_weapon]
    mov bx,7
    mul bx
    mov si,offset cmd_weapon_names
    add si,ax
    mov di,offset cmd_hud+4
    mov cx,7
    rep movsb
    mov byte ptr [cmd_hud+13],'-'
    xor bx,bx
    mov bl,[cmd_weapon]
    mov al,[cmd_min_labels+bx]
    mov [cmd_hud+12],al
    mov al,[cmd_range_labels+bx]
    mov [cmd_hud+14],al
    cmp bl,1
    jne command_hud_limits_done
    mov byte ptr [cmd_hud+14],'1'
    mov al,'0'
command_hud_limits_done:
    cmp byte ptr [cmd_weapon],1
    jne command_hud_limits_written
    mov [cmd_hud+15],al
command_hud_limits_written:
    shl bx,1
    mov ax,[cmd_reload+bx]
    mov di,offset cmd_hud+18
    mov si,offset cmd_word_ready
    test ax,ax
    jz command_hud_load
    add ax,17
    xor dx,dx
    mov bx,18
    div bx
    add al,'0'
    mov [cmd_hud+22],al
    mov si,offset cmd_word_load
command_hud_load:
    call command_copy_text
    mov byte ptr [cmd_hud+24],'L'
    mov al,[cmd_level]
    call command_two_digits
    mov [cmd_hud+25],ax
    mov byte ptr [cmd_hud+29],'K'
    mov al,[cmd_sunk]
    call command_two_digits
    mov [cmd_hud+30],ax
    mov byte ptr [cmd_hud+32],'/'
    mov al,[cmd_goal]
    call command_two_digits
    mov [cmd_hud+33],ax
    mov byte ptr [cmd_hud+36],'N'
    mov byte ptr [cmd_hud+37],':'
    mov ax,[cmd_bb_x]
    mov cl,6
    shr ax,cl
    add al,'A'
    mov [cmd_hud+38],al
    mov byte ptr [cmd_hud+39],'0'
    mov ax,[cmd_distance10]
    xor dx,dx
    mov bx,10
    div bx
    push dx
    xor dx,dx
    div bx
    add dx,'0'
    mov [cmd_hud+41+1],dl
    test al,al
    jz command_hud_distance_small
    add al,'0'
    mov [cmd_hud+41],al
command_hud_distance_small:
    mov byte ptr [cmd_hud+41+2],'.'
    pop ax
    add al,'0'
    mov [cmd_hud+41+3],al
    mov byte ptr [cmd_hud+41+4],'/'
    xor bx,bx
    mov bl,[cmd_weapon]
    mov al,[cmd_range_labels+bx]
    mov [cmd_hud+41+5],al
    cmp bl,1
    jne command_hud_distance_limit
    mov byte ptr [cmd_hud+41+5],'1'
    mov byte ptr [cmd_hud+41+6],'0'
command_hud_distance_limit:
    mov si,offset cmd_cells_word
    mov di,offset cmd_hud+41+8
    call command_copy_text
    mov di,offset cmd_hud+41+13
    mov si,offset cmd_word_in
    cmp byte ptr [cmd_in_range],0
    jne command_hud_range
    mov si,offset cmd_word_out
    cmp byte ptr [cmd_too_close],0
    je command_hud_range
    mov si,offset cmd_word_near
command_hud_range:
    call command_copy_text
    mov di,offset cmd_hud+41+17
    mov si,offset cmd_word_clear
    cmp byte ptr [cmd_blocked],0
    je command_hud_path
    mov si,offset cmd_word_coast
    cmp byte ptr [cmd_blocked],1
    je command_hud_path
    mov si,offset cmd_word_rock
command_hud_path:
    cmp byte ptr [cmd_weapon],2
    jne command_hud_lock_ready
    cmp byte ptr [cmd_blocked],0
    jne command_hud_lock_ready
    mov si,offset cmd_word_lock
    cmp byte ptr [cmd_lock],255
    jne command_hud_lock_ready
    mov si,offset cmd_word_nolock
command_hud_lock_ready:
    call command_copy_text
    cmp byte ptr [cmd_lock],255
    je command_hud_contact_done
    xor ax,ax
    mov al,[cmd_lock]
    mov bx,CE_SIZE
    mul bx
    mov bx,ax
    mov byte ptr [cmd_hud+41+31],'R'
    mov al,'6'
    sub al,[cmd_enemies+bx+21]
    mov [cmd_hud+41+32],al
    mov byte ptr [cmd_hud+41+33],'H'
    mov al,[cmd_enemies+bx+19]
    and al,15
    add al,'0'
    mov [cmd_hud+41+34],al
    xor ax,ax
    mov al,[cmd_enemies+bx+23]
    mov bx,ax
    mov al,[cmd_courses+bx]
    mov [cmd_hud+41+36],al
command_hud_contact_done:
    mov byte ptr [cmd_contacts],0
    mov si,offset cmd_enemies
    mov cx,4
command_hud_count_contacts:
    cmp byte ptr [si+18],0
    je command_hud_count_next
    inc byte ptr [cmd_contacts]
command_hud_count_next:
    add si,CE_SIZE
    loop command_hud_count_contacts
    xor bx,bx
    mov bl,[cmd_message]
    shl bx,1
    mov si,[cmd_messages+bx]
    cmp byte ptr [cmd_message],0
    jne command_hud_message_ready
    mov si,offset cmd_scan_message
    cmp byte ptr [cmd_contacts],0
    je command_hud_message_ready
    mov al,[cmd_contacts]
    add al,'0'
    mov [cmd_contact_message+10],al
    mov si,offset cmd_contact_message
command_hud_message_ready:
    mov di,offset cmd_hud+82
    call command_copy_text
    mov byte ptr [cmd_mark_old],1
    mov ax,[backdrop_seg]
    mov [draw_seg],ax
    mov word ptr [cmd_hud_offset],0
    mov word ptr [cmd_hud_y],168
command_hud_row:
    mov bx,[cmd_hud_offset]
    lea si,[cmd_hud+bx]
    lea di,[cmd_hud_cache+bx]
    mov cx,41
    repe cmpsb
    je command_hud_same
    lea si,[cmd_hud+bx]
    xor cx,cx
    mov dx,[cmd_hud_y]
    call command_text
    lea si,[cmd_hud+bx]
    lea di,[cmd_hud_cache+bx]
    mov cx,41
    rep movsb
command_hud_same:
    add word ptr [cmd_hud_offset],41
    add word ptr [cmd_hud_y],8
    cmp word ptr [cmd_hud_offset],123
    jb command_hud_row
    mov al,[cmd_hull]
    cmp al,[cmd_hud_hp]
    je command_hud_end
    mov [cmd_hud_hp],al
    xor ah,ah
    mov bl,10
    div bl
    add ax,0x3030
    mov [cmd_hp_digits],ax
    mov si,offset cmd_hp_digits
    mov cx,288
    xor dx,dx
    call command_text
command_hud_end:
    mov byte ptr [cmd_mark_old],0
    ret
command_two_digits:
    xor ah,ah
    mov bl,10
    div bl
    add ax,0x3030
    ret
cmd_hp_digits: .byte '3','6',0
cmd_scope_cell: .byte 0,0,0
cmd_range_labels: .ascii "406"
cmd_min_labels: .ascii "052"
cmd_word_near: .asciz "MIN"
cmd_courses: .ascii "NESW"
cmd_contacts: .byte 0
cmd_scan_message: .asciz "RADAR SCANNING - WAIT FOR CONTACTS."
cmd_contact_message: .asciz "CONTACTS: 0. ARROWS AIM, ENTER FIRE."
cmd_cells_word: .asciz "CELLS"

command_render:
    call command_cinema_update
    call command_paint_reach
    call command_paint_scope_grid
    call command_begin
    call command_draw_sea
    call command_draw_aim
    call command_draw_scope
    call command_draw_damage
    call command_draw_end_state
    call command_present
    ret
command_draw_end_state:
    cmp byte ptr [cmd_state],0
    je command_end_state_done
    mov si,offset cmd_end_lost
    cmp byte ptr [cmd_state],1
    jne command_end_state_title
    mov si,offset cmd_end_won
command_end_state_title:
    mov cx,104
    mov dx,24
    call command_text
    mov si,offset cmd_end_restart
    mov cx,64
    mov dx,40
    call command_text
command_end_state_done:
    ret
cmd_end_lost: .asciz "BISMARCK SUNK"
cmd_end_won: .asciz "SECTOR CLEAR"
cmd_end_restart: .asciz "ENTER: NEXT / R: RETRY"
.include "src/command-cinema.inc"
command_paint_reach:
    mov ax,[cmd_bb_x]
    mov bx,ax
    shl ax,1
    add ax,bx
    mov cl,4
    shr ax,cl
    add ax,8
    cmp ax,[cmd_reach_cache_x]
    jne command_reach_refresh
    mov bl,[cmd_weapon]
    cmp bl,[cmd_reach_cache_weapon]
    je command_reach_done
command_reach_refresh:
    mov [cmd_reach_cache_x],ax
    mov [cmd_reach_center_x],ax
    mov al,[cmd_weapon]
    mov [cmd_reach_cache_weapon],al
    push ds
    pop es
    mov di,offset cmd_sprite_scratch
    mov cx,2880
    mov si,offset command_paper_rows
    call command_unpack
    mov ax,[backdrop_seg]
    mov [draw_seg],ax
    mov es,ax
    mov si,offset cmd_sprite_scratch
    mov bp,88
command_reach_restore_row:
    mov bx,bp
    shl bx,1
    mov di,[cga_rows+bx]
    add di,2
    mov cx,18
    rep movsw
    inc bp
    cmp bp,168
    jb command_reach_restore_row
    mov byte ptr [cmd_mark_old],1
    mov ax,8
    mov bx,88
    mov cx,144
    mov dx,80
    call command_mark
    mov byte ptr [cmd_mark_old],0
    xor ax,ax
    mov al,[cmd_weapon]
    mov cl,8
    shl ax,cl
    mov si,offset command_reach_points
    add si,ax
    mov bp,64
command_reach_arc:
    lodsw
    mov cx,[cmd_reach_center_x]
    add cx,ax
    lodsw
    mov dx,80
    add dx,ax
    call command_pencil_pixel
    dec bp
    jnz command_reach_arc
    cmp si,offset command_reach_points+768
    ja command_reach_done
    # Draw the inner dead-zone arc after the selected outer arc.
    add si,512
    mov bp,64
    jmp command_reach_arc
command_reach_done:
    ret
command_pencil_pixel:
    cmp cx,8
    jb command_pencil_pixel_done
    cmp cx,152
    jae command_pencil_pixel_done
    cmp dx,88
    jb command_pencil_pixel_done
    cmp dx,168
    jae command_pencil_pixel_done
    xor al,al
    call command_pixel
command_pencil_pixel_done:
    ret
command_draw_aim:
    xor ax,ax
    mov al,[cmd_aim_min_x]
    xor bx,bx
    mov bl,[cmd_aim_min_y]
    xor cx,cx
    mov cl,[cmd_aim_max_x]
    sub cx,ax
    add cx,3
    xor dx,dx
    mov dl,[cmd_aim_max_y]
    sub dx,bx
    add dx,3
    call command_mark
    mov si,offset cmd_trace_points
    mov bp,[cmd_trace_count]
    xor di,di
command_pencil_point:
    test bp,bp
    jz command_pencil_done
    lodsw
    inc di
    test di,1
    jnz command_pencil_skip
    xor cx,cx
    mov cl,al
    xor dx,dx
    mov dl,ah
    cmp cx,8
    jb command_pencil_skip
    cmp cx,152
    jae command_pencil_skip
    cmp dx,88
    jb command_pencil_skip
    cmp dx,168
    jae command_pencil_skip
    xor al,al
    call command_pixel
command_pencil_skip:
    dec bp
    jmp command_pencil_point
command_pencil_done:
    mov ax,[cmd_order_x]
    mov bx,[cmd_order_y]
    call command_project
    mov ax,cx
    mov bx,dx
    sub ax,2
    sub bx,2
    push cx
    push dx
    mov cx,5
    mov dx,5
    call command_mark
    pop dx
    pop cx
    mov bx,dx
    add bx,2
    sub cx,2
    sub dx,2
    mov bp,5
command_pencil_target:
    call command_pencil_pixel
    xchg dx,bx
    call command_pencil_pixel
    xchg dx,bx
    inc dx
    dec bx
    inc cx
    dec bp
    jnz command_pencil_target
    ret
