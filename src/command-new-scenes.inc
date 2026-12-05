cmd_over0: .asciz "OVER0.BIN"
cmd_over1: .asciz "OVER1.BIN"
cmd_overfull: .asciz "OVERFULL.BIN"
cmd_ranks_file: .asciz "RANKS.BIN"
cmd_ranksfull_file: .asciz "RANKFULL.BIN"
cmd_rules_log_file: .asciz "RULES.BIN"
cmd_rules_log: .space 8
command_new_scenes:
    mov byte ptr [cmd_level],1
    call command_test_target
    mov word ptr [cmd_bb_x],192
    mov byte ptr [cmd_sel_x],2
    mov byte ptr [cmd_sel_y],5
    mov byte ptr [cmd_weapon],1
    mov word ptr [cmd_enemies+2],160
    mov word ptr [cmd_enemies+4],352
    mov byte ptr [cmd_enemies+18],0
    mov byte ptr [cmd_enemies+20],255
    mov word ptr [cmd_spawn_wait],1000
    call command_order
    mov al,[cmd_blocked]
    mov [cmd_rules_log],al
    mov al,[cmd_in_range]
    mov [cmd_rules_log+1],al
    call command_fire
    call command_hud
    call command_render
    mov dx,offset cmd_over0
    call command_capture
    mov bp,110
    call command_cinema_advance
    mov al,[cmd_sunk]
    mov [cmd_rules_log+2],al
    mov dx,offset cmd_over1
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_overfull
    call command_capture
    mov byte ptr [cmd_level],10
    call command_init
    mov si,offset cmd_enemies
    xor bp,bp
command_rank_scene:
    mov byte ptr [si],1
    mov ax,bp
    add al,2
    mov [si+1],al
    mov [si+19],al
    mov [si+21],al
    mov bx,bp
    shl bx,1
    mov ax,[command_spawn_x+bx]
    mov [si+14],ax
    mov word ptr [si+16],112
    mov byte ptr [si+18],90
    add si,CE_SIZE
    inc bp
    cmp bp,4
    jb command_rank_scene
    mov byte ptr [cmd_sel_x],10
    mov byte ptr [cmd_sel_y],1
    mov byte ptr [cmd_weapon],1
    call command_order
    call command_hud
    call command_render
    mov dx,offset cmd_ranks_file
    call command_capture
    mov byte ptr [cmd_full_frame],1
    call command_render
    mov dx,offset cmd_ranksfull_file
    call command_capture
    mov dx,offset cmd_rules_log_file
    mov si,offset cmd_rules_log
    mov cx,8
    call command_write_blob
    ret
