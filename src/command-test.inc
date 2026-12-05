command_tests:
    mov byte ptr [sound_on],0
    call command_alloc
    call command_init
    call command_rules_tests
    mov dx,offset cmd_pass
    mov ah,9
    int 0x21
    mov ax,0x4c00
    int 0x21
command_test_fail:
    mov dx,offset command_stage_file
    mov si,offset cmd_stage
    mov cx,1
    call command_write_blob
    mov dx,offset cmd_fail
    mov ah,9
    int 0x21
    mov ax,0x4c01
    int 0x21
command_stage_file: .asciz "STAGE.BIN"
command_visual:
    mov byte ptr [sound_on],0
    call command_alloc
    call command_video
    call command_init
    call command_render
    mov dx,offset command_start_file
    call command_capture
    mov si,offset cmd_enemies
    mov cx,4
    xor bx,bx
command_visual_enemies:
    mov byte ptr [si],1
    mov byte ptr [si+1],3
    mov di,bx
    shl di,1
    mov ax,[command_scene_x+di]
    mov [si+2],ax
    mov ax,[command_scene_y+di]
    mov [si+4],ax
    mov byte ptr [si+20],2
    mov [si+10],bl
    mov word ptr [si+8],180
    inc byte ptr [si+22]
    add si,CE_SIZE
    inc bx
    loop command_visual_enemies
    mov word ptr [cmd_spawn_wait],1000
    call command_render
    mov dx,offset command_unseen_file
    call command_capture
    mov bp,64
command_visual_scan:
    push bp
    call command_tick
    pop bp
    dec bp
    jnz command_visual_scan
    call command_hud
    call command_render
    mov dx,offset command_scan_file
    call command_capture
    mov ax,[cmd_enemies+CE_SIZE+14]
    mov cl,6
    shr ax,cl
    mov [cmd_sel_x],al
    mov ax,[cmd_enemies+CE_SIZE+16]
    shr ax,cl
    mov [cmd_sel_y],al
    mov byte ptr [cmd_weapon],2
    call command_order
    call command_fire
    call command_hud
    call command_render
    mov dx,offset command_fire_file
    call command_capture
    mov bp,24
command_visual_flight:
    push bp
    call command_tick
    pop bp
    dec bp
    jnz command_visual_flight
    call command_hud
    call command_render
    mov dx,offset command_flight_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset command_full_file
    call command_capture
    call command_extra_scenes
    jmp command_diagnostic_exit
command_start_file: .asciz "START.BIN"
command_unseen_file: .asciz "UNSEEN.BIN"
command_scan_file: .asciz "SCAN.BIN"
command_fire_file: .asciz "FIRE.BIN"
command_flight_file: .asciz "FLIGHT.BIN"
command_full_file: .asciz "FULL.BIN"
command_scene_x: .word 112,304,496,656
command_scene_y: .word 336,352,288,320
command_auto_capture:
    jmp command_wave_capture
command_benchmark:
    jmp command_bench_capture
command_video:
    mov ax,4
    int 0x10
    mov dx,0x3d9
    mov al,0x21
    out dx,al
    ret
command_diagnostic_exit:
    mov ax,3
    int 0x10
    mov ax,0x4c00
    int 0x21
command_write_blob:
    push cx
    push si
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov bx,ax
    pop dx
    pop cx
    mov ah,0x40
    int 0x21
    mov ah,0x3e
    int 0x21
    ret
command_capture:
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov bx,ax
    push ds
    mov ax,0xb800
    mov ds,ax
    xor dx,dx
    mov cx,16384
    mov ah,0x40
    int 0x21
    pop ds
    mov ah,0x3e
    int 0x21
    ret
.include "src/command-checks.inc"
