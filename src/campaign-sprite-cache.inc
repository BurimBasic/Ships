# Recover COM space for tactics without changing displayed sprite pixels.
prepare_sprite_cache:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov ax,[art_cache_seg]
    mov es,ax
    xor di,di
    mov bp,offset sprite_decode_table
    mov dx,offset SPRITE_DECODE_COUNT
sprite_cache_image:
    mov si,[bp]
    mov cx,[bp+2]
sprite_cache_byte:
    lodsb
    mov bl,al
    mov ah,al
    shr al,1
    or al,ah
    and al,0x55
    mov ah,al
    shl al,1
    or al,ah
    stosb
    mov al,bl
    stosb
    loop sprite_cache_byte
    add bp,4
    dec dx
    jnz sprite_cache_image
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
