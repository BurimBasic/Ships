keyboard_irq:
    push ax
    push bx
    push ds
    push cs
    pop ds
    in al,0x60
    mov bl,al
    and bx,0x007f
    test al,0x80
    jz key_make
    mov byte ptr [key_state+bx],0
    jmp key_ack
key_make:
    mov byte ptr [key_state+bx],1
key_ack:
    in al,0x61
    mov ah,al
    or al,0x80
    out 0x61,al
    mov al,ah
    out 0x61,al
    mov al,0x20
    out 0x20,al
    pop ds
    pop bx
    pop ax
    iret

read_bios_tick:
    push es
    mov ax,0x40
    mov es,ax
    mov ax,es:[0x6c]
    pop es
    ret

hud_string:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push ds
    push es
    xor bx,bx
    mov bl,dh
    mov cl,4
    shl bx,cl
    mov di,[cga_rows+bx]
    xor bx,bx
    mov bl,dl
    shl bx,1
    add di,bx
    mov ax,0xb800
    mov es,ax
    mov ax,0xf000
    mov ds,ax
hs_next:
    mov al,cs:[si]
    inc si
    test al,al
    jz hs_done
    xor ah,ah
    mov cl,3
    shl ax,cl
    add ax,0xfa6e
    mov bp,ax
    push di
    mov cx,8
hs_font_row:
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
    jnz hs_font_next
    add di,80
hs_font_next:
    loop hs_font_row
    pop di
    add di,2
    jmp hs_next
hs_done:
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

hud_number:
    push ax
    push bx
    push cx
    push dx
    xor ah,ah
    mov bl,10
    div bl
    add al,'0'
    add ah,'0'
    mov [hud_number_buffer],ax
    push si
    mov si,offset hud_number_buffer
    call hud_string
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
hud_number_buffer: .byte '0','0',0

