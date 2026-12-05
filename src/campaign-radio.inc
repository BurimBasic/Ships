# Fictional orders use call signs and concise naval radiotelephone prowords.
radio_seg: .word 0
radio_ptr: .word 0
radio_cell: .word 0
radio_hold: .word 0
radio_gap: .byte 0
radio_char: .byte 0
radio_visible: .byte 0
radio_dirty_cell: .word 0xffff
radio_init:
    mov byte ptr [radio_gap],0
    mov word ptr [radio_hold],0
    mov word ptr [radio_cell],0
    mov byte ptr [radio_visible],0
    mov word ptr [radio_dirty_cell],0xffff
    xor bx,bx
    mov bl,[level]
    dec bx
    shl bx,1
    mov ax,[radio_orders+bx]
    mov [radio_ptr],ax
    cmp word ptr [radio_seg],0
    je radio_init_done
    mov es,[radio_seg]
    xor di,di
    mov cx,1152
    xor ax,ax
    rep stosw
    mov di,34*64
    mov cx,32
    mov ax,0x5555
    rep stosw
    # One short CQ at the start, never a continuous printing sound.
    mov word ptr [morse_cooldown],1
radio_init_done:
    ret
radio_tick:
    cmp word ptr [radio_seg],0
    je radio_tick_done
    cmp word ptr [radio_ptr],0
    je radio_age
    mov si,[radio_ptr]
    lodsb
    mov [radio_ptr],si
    test al,al
    jz radio_finished
    cmp al,10
    jne radio_letter
    mov ax,[radio_cell]
    and ax,0xffe0
    add ax,32
    mov [radio_cell],ax
    ret
radio_letter:
    mov [radio_char],al
    xor ah,ah
    mov cl,3
    shl ax,cl
    add ax,0xfa6e
    mov si,ax
    mov ax,[radio_cell]
    mov bx,ax
    and bx,31
    shl bx,1
    and ax,0xffe0
    shl ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    add bx,ax
    mov es,[radio_seg]
    push ds
    mov ax,0xf000
    mov ds,ax
    mov bp,8
radio_font_row:
    lodsb
    mov dl,al
    xor ax,ax
    mov cx,8
radio_font_bit:
    shl ax,1
    shl ax,1
    shl dl,1
    jnc radio_font_blank
    or al,3
radio_font_blank:
    loop radio_font_bit
    xchg al,ah
    mov es:[bx],ax
    add bx,64
    dec bp
    jnz radio_font_row
    pop ds
    mov ax,[radio_cell]
    mov [radio_dirty_cell],ax
    inc word ptr [radio_cell]
    ret
radio_finished:
    mov word ptr [radio_ptr],0
    mov word ptr [radio_hold],72
    ret
radio_age:
    cmp word ptr [radio_hold],0
    je radio_tick_done
    dec word ptr [radio_hold]
    jnz radio_tick_done
    mov byte ptr [scene_valid],0
    mov byte ptr [radio_visible],0
radio_tick_done:
    ret
radio_draw:
    cmp word ptr [radio_seg],0
    je radio_draw_done
    mov ax,[radio_ptr]
    or ax,[radio_hold]
    jz radio_draw_done
    mov ax,0xb800
    mov es,ax
    cmp byte ptr [radio_visible],0
    jne radio_changed_cell
    mov byte ptr [radio_visible],1
    xor si,si
    xor bp,bp
    push ds
    mov ds,[radio_seg]
radio_copy:
    mov bx,bp
    shl bx,1
    mov di,cs:[cga_rows+bx]
    mov cx,32
    rep movsw
    inc bp
    cmp bp,36
    jb radio_copy
    pop ds
    mov word ptr [radio_dirty_cell],0xffff
    ret
radio_changed_cell:
    mov ax,[radio_dirty_cell]
    cmp ax,0xffff
    je radio_draw_done
    mov word ptr [radio_dirty_cell],0xffff
    mov bx,ax
    and bx,31
    shl bx,1
    and ax,0xffe0
    mov cl,4
    shl ax,cl
    add ax,bx
    mov si,ax
    mov ax,[radio_dirty_cell]
    # Offset of the first row from the linear radio buffer.
    mov ax,si
    xor dx,dx
    mov cx,64
    div cx
    mov bp,ax
    mov bx,dx
    push ds
    mov ds,[radio_seg]
    mov dx,8
radio_copy_cell:
    push bx
    mov di,bp
    shl di,1
    mov di,cs:[cga_rows+di]
    add di,bx
    movsw
    add si,62
    inc bp
    pop bx
    dec dx
    jnz radio_copy_cell
    pop ds
radio_draw_done:
    ret
radio_orders: .word radio_1,radio_2,radio_3,radio_4,radio_5,radio_6,radio_7,radio_8,radio_9,radio_10
radio_1: .asciz "BLUE ONE, THIS IS HOME.\nSECTOR ABLE. CLEAR APPROACHES.\nDESTROY ENEMY PATROL. OVER.\nBLUE ONE: WILCO. OUT."
radio_2: .asciz "BLUE ONE, THIS IS HOME.\nSECTOR BAKER. PATROL NORTH.\nKEEP HARBOR APPROACHES CLEAR.\nBLUE ONE: WILCO. OUT."
radio_3: .asciz "BLUE ONE, THIS IS HOME.\nENEMY CRUISERS REPORTED.\nINTERCEPT. DEFEND HARBOR.\nBLUE ONE: WILCO. OUT."
radio_4: .asciz "BLUE ONE, THIS IS HOME.\nENEMY FLAGSHIP WITH ESCORT.\nBREAK SCREEN. SINK FLAGSHIP.\nBLUE ONE: WILCO. OUT."
radio_5: .asciz "BLUE ONE, THIS IS HOME.\nENEMY CARRIER TO THE NORTH.\nEXPECT AIR ATTACK. SINK HER.\nBLUE ONE: WILCO. OUT."
radio_6: .asciz "BLUE ONE, THIS IS HOME.\nENEMY FORCE ENTERING SECTOR.\nHOLD CHANNEL. REPULSE ATTACK.\nBLUE ONE: WILCO. OUT."
radio_7: .asciz "BLUE ONE, THIS IS HOME.\nSCOUTS SIGHTED ON BOTH FLANKS.\nDENY APPROACHES TO HARBOR.\nBLUE ONE: WILCO. OUT."
radio_8: .asciz "BLUE ONE, THIS IS HOME.\nHEAVY UNITS WITH ESCORT.\nINTERCEPT BEFORE THEY CLOSE.\nBLUE ONE: WILCO. OUT."
radio_9: .asciz "BLUE ONE, THIS IS HOME.\nENEMY MAIN FORCE APPROACHING.\nHOLD HARBOR AT ALL COSTS.\nBLUE ONE: WILCO. OUT."
radio_10: .asciz "BLUE ONE, THIS IS HOME.\nBISMARCK SIGHTED. INTERCEPT.\nPROTECT HARBOR. SINK BISMARCK.\nBLUE ONE: WILCO. OUT."
