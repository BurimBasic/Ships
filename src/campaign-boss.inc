# Native-resolution packed color plane; mask and reverse heading cached once.
native_source: .word 0
native_bytes: .word 0
native_width: .word 0
native_height: .word 0
load_carrier_desc:
    mov word ptr [native_source],offset carrier_native_art
    mov word ptr [native_bytes],1280
    mov word ptr [native_width],128
    mov word ptr [native_height],40
    jmp load_native_desc
load_boss_desc:
    mov word ptr [native_source],offset boss_native_art
    mov word ptr [native_bytes],3584
    mov word ptr [native_width],256
    mov word ptr [native_height],56
load_native_desc:
    push bx
    mov bx,[si]
    mov ax,bx
    cmp ax,[boss_cached_ptr]
    je boss_desc_cached
    mov [boss_cached_ptr],ax
    mov al,[bx]
    call boss_decode
boss_desc_cached:
    mov ax,[boss_buffer_seg]
    mov [sprite_data_seg],ax
    mov word ptr [sprite_ptr],0
    mov ax,[native_width]
    mov [sprite_w],ax
    mov ax,[native_height]
    mov [sprite_h],ax
    mov byte ptr [sprite_fade],0
    pop bx
    ret
boss_decode:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov dl,al
    mov ax,[boss_buffer_seg]
    mov es,ax
    mov di,8192
    mov si,[native_source]
    call unpack_native
    mov si,8192
    cmp dl,3
    jne boss_decode_forward
    add si,[native_bytes]
    dec si
boss_decode_forward:
    mov cx,[native_bytes]
    push ds
    mov ax,[boss_buffer_seg]
    mov ds,ax
    xor di,di
boss_decode_byte:
    mov al,[si]
    cmp dl,3
    jne boss_byte_forward
    dec si
    rol al,1
    rol al,1
    rol al,1
    rol al,1
    mov ah,al
    and al,0x33
    shl al,1
    shl al,1
    and ah,0xcc
    shr ah,1
    shr ah,1
    or al,ah
    jmp boss_byte_mask
boss_byte_forward:
    inc si
boss_byte_mask:
    mov dh,al
    mov ah,al
    shr al,1
    or al,ah
    and al,0x55
    mov ah,al
    shl al,1
    or al,ah
    stosb
    mov al,dh
    stosb
    loop boss_decode_byte
    pop ds
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
unpack_native:
    push bp
    mov bp,[native_bytes]
unpack_native_block:
    lodsb
    xor ch,ch
    test al,0x80
    jnz unpack_native_repeat
    mov cl,al
    sub bp,cx
    rep movsb
    jmp unpack_native_next
unpack_native_repeat:
    and al,127
    mov cl,al
    sub bp,cx
    lodsb
    rep stosb
unpack_native_next:
    test bp,bp
    jnz unpack_native_block
    pop bp
    ret
