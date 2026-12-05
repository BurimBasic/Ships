# Previous-frame coverage is restored from the world cache; the union of old
# and new spans is committed only after all objects have been composed.
begin_frame:
    mov byte ptr [board_full],0
    cmp byte ptr [scene_valid],0
    je begin_full
    mov ax,[camera_x]
    cmp ax,[last_camera_x]
    jne begin_full
    mov ax,[camera_y]
    cmp ax,[last_camera_y]
    jne begin_full
    call restore_previous_spans
    jmp begin_reset_new
begin_full:
    mov byte ptr [board_full],1
    call render_map
begin_reset_new:
    push es
    push ds
    pop es
    mov di,offset new_left
    mov ax,0x4040
    mov cx,96
    rep stosw
    mov di,offset new_right
    xor ax,ax
    mov cx,96
    rep stosw
    pop es
    ret

restore_previous_spans:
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
    jz restore_phase_ready
    add bx,0x1800
restore_phase_ready:
    xor bp,bp
restore_span_row:
    mov al,cs:[old_left+bp]
    mov ah,cs:[old_right+bp]
    cmp al,ah
    jae restore_span_next
    mov ds,bx
    xor dx,dx
    mov dl,al
    mov cx,bp
    shl cx,1
    mov di,cx
    mov di,cs:[cga_rows+di]
    add di,dx
    mov si,cs:[camera_x]
    shr si,1
    shr si,1
    add si,dx
    mov cl,ah
    sub cl,al
    xor ch,ch
    shr cx,1
    rep movsw
    jnc restore_span_next
    movsb
restore_span_next:
    add bx,12
    inc bp
    cmp bp,192
    jb restore_span_row
    pop es
    pop ds
    ret

# AX/BX top-left, CX/DX dimensions. All arguments/registers are preserved.
mark_rect:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    add cx,ax
    add dx,bx
    cmp ax,256
    jge mark_rect_done
    cmp bx,192
    jge mark_rect_done
    cmp cx,0
    jle mark_rect_done
    cmp dx,0
    jle mark_rect_done
    test ax,ax
    jns mark_left_bound
    xor ax,ax
mark_left_bound:
    test bx,bx
    jns mark_top_bound
    xor bx,bx
mark_top_bound:
    cmp cx,256
    jle mark_right_bound
    mov cx,256
mark_right_bound:
    cmp dx,192
    jle mark_bottom_bound
    mov dx,192
mark_bottom_bound:
    shr ax,1
    shr ax,1
    add cx,3
    shr cx,1
    shr cx,1
    mov si,bx
mark_scan:
    cmp [new_left+si],al
    jbe mark_skip_left
    mov [new_left+si],al
mark_skip_left:
    cmp [new_right+si],cl
    jae mark_skip_right
    mov [new_right+si],cl
mark_skip_right:
    inc si
    cmp si,dx
    jb mark_scan
mark_rect_done:
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret

present_board:
    push ds
    push es
    mov ax,[frame_seg]
    mov ds,ax
    mov ax,0xb800
    mov es,ax
    xor bp,bp
    mov ax,cs:[radio_ptr]
    or ax,cs:[radio_hold]
    jz present_choose
    cmp word ptr cs:[radio_seg],0
    je present_choose
    mov bp,36
present_choose:
    cmp byte ptr cs:[board_full],0
    jne present_wide_row
present_span:
    mov al,cs:[old_left+bp]
    mov ah,cs:[new_left+bp]
    cmp al,ah
    jbe present_left
    mov al,ah
present_left:
    mov ah,cs:[old_right+bp]
    mov cl,cs:[new_right+bp]
    cmp ah,cl
    jae present_right
    mov ah,cl
present_right:
    cmp al,ah
    jae present_span_next
    xor dx,dx
    mov dl,al
    mov bx,bp
    shl bx,1
    mov si,cs:[cga_rows+bx]
    add si,dx
    mov di,si
    mov cl,ah
    sub cl,al
    xor ch,ch
    shr cx,1
    rep movsw
    jnc present_span_next
    movsb
present_span_next:
    inc bp
    cmp bp,192
    jb present_span
    jmp present_finish
present_wide_row:
    mov bx,bp
    shl bx,1
    mov si,cs:[cga_rows+bx]
    mov di,si
    mov cx,32
    rep movsw
    inc bp
    cmp bp,192
    jb present_wide_row
present_finish:
    pop es
    pop ds
    push es
    push ds
    pop es
    mov si,offset new_left
    mov di,offset old_left
    mov cx,192
    rep movsw
    pop es
    mov ax,[camera_x]
    mov [last_camera_x],ax
    mov ax,[camera_y]
    mov [last_camera_y],ax
    mov byte ptr [scene_valid],1
    ret
board_full: .byte 0
