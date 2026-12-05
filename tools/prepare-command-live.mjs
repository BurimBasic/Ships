import fs from 'node:fs';
const endedTest=process.env.BISMARCK_LIVE_ENDED==='1';
fs.mkdirSync('build/command-live',{recursive:true});
let main=fs.readFileSync('src/command-main.inc','utf8').replace(/\r\n/g,'\n');
main=main.replace('command_key_store:\n',`command_key_store:
    test ah,ah
    jz live_key_count_done
    cmp bl,0x1c
    je live_raw_key
    cmp bl,0x2a
    je live_raw_key
    cmp bl,0x36
    jne live_raw_done
live_raw_key:
    inc word ptr [live_raw_makes]
live_raw_done:
    cmp byte ptr [key_state+bx],0
    jne live_key_count_done
    cmp bl,0x1c
    je live_key_count
    cmp bl,0x2a
    je live_key_count
    cmp bl,0x36
    jne live_key_count_done
live_key_count:
    inc word ptr [live_input_makes]
live_key_count_done:
`);
main=main.replace('command_loop:',`    call live_trace_init
command_loop:`).replace('    call command_render\n    jmp command_loop',`    call command_render
    call live_trace_step
    jmp command_loop`).replace('command_exit:\n',`command_exit:
    call live_trace_end
`);
main=main.replace('    call command_controls\n    call command_tick','    call live_force_end\n    call command_controls\n    call command_tick');
main+=`
live_file: .asciz "REAL.TRK"
live_frame: .asciz "REAL.B8"
live_shot_frame: .asciz "SHOT.B8"
live_handle: .word 0
live_input_makes: .word 0
live_raw_makes: .word 0
live_attempts: .word 0
live_end_mode: .byte ${endedTest?1:0}
live_end_injected: .byte 0
live_end_captured: .byte 0
live_end_frame: .asciz "LIVEEND.B8"
live_header: .space 24
live_trace_init:
    mov dx,offset live_file
    xor cx,cx
    mov ah,0x3c
    int 0x21
    mov [live_handle],ax
    ret
live_trace_step:
    mov ax,[tick_count]
    mov [live_header],ax
    mov ax,[frame_clock]
    mov [live_header+2],ax
    mov al,[cmd_spawned]
    mov [live_header+4],al
    mov al,[cmd_message]
    mov [live_header+5],al
    mov al,[cmd_launch_age]
    mov [live_header+6],al
    mov al,[cmd_state]
    mov [live_header+7],al
    mov ax,[cmd_reload]
    mov [live_header+8],ax
    mov ax,word ptr [cmd_sel_x]
    mov [live_header+10],ax
    mov al,[key_state+0x1c]
    mov [live_header+12],al
    mov al,[key_state+0x2a]
    mov [live_header+13],al
    mov al,[cmd_enemies+18]
    mov [live_header+14],al
    mov al,[cmd_enemies+CE_SIZE+18]
    mov [live_header+15],al
    mov al,[cmd_enemies+2*CE_SIZE+18]
    mov [live_header+16],al
    mov al,[cmd_enemies+3*CE_SIZE+18]
    mov [live_header+17],al
    mov al,[cmd_weapon]
    mov [live_header+18],al
    mov al,[cmd_hull]
    mov [live_header+19],al
    mov ax,[live_attempts]
    mov [live_header+20],ax
    mov ax,[live_input_makes]
    mov [live_header+22],ax
    # Include raw delivered make codes in the spare output bits. This catches
    # emulator injection loss separately from held-key/latch behavior.
    mov al,byte ptr [live_raw_makes]
    mov [live_header+18],al
    mov bx,[live_handle]
    mov dx,offset live_header
    mov cx,24
    mov ah,0x40
    int 0x21
    cmp byte ptr [cmd_launch_age],31
    jne live_trace_no_shot
    mov dx,offset live_shot_frame
    call command_capture
live_trace_no_shot:
    cmp byte ptr [cmd_state],2
    jne live_trace_end_capture_done
    cmp byte ptr [live_end_captured],0
    jne live_trace_end_capture_done
    mov byte ptr [live_end_captured],1
    mov dx,offset live_end_frame
    call command_capture
live_trace_end_capture_done:
    cmp word ptr [tick_count],360
    jb live_trace_step_done
    jmp command_exit
live_trace_step_done:
    ret
live_trace_end:
    mov bx,[live_handle]
    mov ah,0x3e
    int 0x21
    mov dx,offset live_frame
    call command_capture
    ret
live_force_end:
    cmp byte ptr [live_end_mode],0
    je live_force_end_done
    cmp byte ptr [live_end_injected],0
    jne live_force_end_done
    cmp word ptr [tick_count],36
    jb live_force_end_done
    mov byte ptr [live_end_injected],1
    mov byte ptr [cmd_state],2
    mov byte ptr [cmd_hull],0
    call command_clear_shots
    mov al,11
    call command_set_message
live_force_end_done:
    ret
`;
fs.writeFileSync('build/command-live/main.inc',main);
fs.writeFileSync('build/command-live/combat.inc',fs.readFileSync('src/command-combat.inc','utf8').replace('command_fire:','command_fire:\n    inc word ptr [live_attempts]'));
fs.writeFileSync('build/command-live/bismarck.S',fs.readFileSync('src/bismarck.S','utf8').replace('src/command-main.inc','build/command-live/main.inc').replace('src/command-combat.inc','build/command-live/combat.inc'));
