import fs from 'node:fs';
function flatten(path,root='.'){return fs.readFileSync(root+'/'+path,'utf8').replace(/^\.include "([^"]+)"\s*$/gm,(_,p)=>flatten(p,root));}
for(const version of ['old','new']){
 const dir=`build/bench-${version}`;fs.mkdirSync(dir,{recursive:true});
 let source=flatten('src/ships.S',version==='old'?(process.env.SHIPS_BENCH_BASE||'build/v013-source'):'.');
 source=source.replace(/_start:\s+jmp start/,'_start:\n    jmp bench_entry');
 const modern=true;
 const extra=modern?'    mov byte ptr [frame_timer_ready],1\n':'';
 const before=modern?'    mov ax,[player_x]\n    mov [prev_player_x],ax\n    mov ax,[player_y]\n    mov [prev_player_y],ax\n':'';
 const first=modern?'    mov byte ptr [render_half],0\n':'';
 const second=modern?'    mov byte ptr [render_half],1\n    call camera_tick\n    call render_frame\n':'';
 const code=`bench_entry:
    push cs
    pop ds
    cld
    mov byte ptr [sound_on],0
    call frame_alloc
    call video_mode
    mov byte ptr [level],1
    call level_init
    call render_frame
    call hud_static
    call hud_update
${extra}    mov byte ptr [key_state+0x20],1
    mov dx,offset bench_start_frame
    call capture_screen
    call read_bios_tick
    mov [bench_start],ax
    mov bp,${Number(process.env.SHIPS_BENCH_STEPS||100)}
bench_loop:
    push bp
${before}    call game_tick
${first}    call camera_tick
    call render_frame
${second}    inc word ptr [tick_count]
    pop bp
    dec bp
    jnz bench_loop
    call read_bios_tick
    sub ax,[bench_start]
    mov [bench_ticks],ax
    mov dx,offset bench_name
    mov si,offset bench_ticks
    mov cx,2
    call write_blob
    mov dx,offset bench_end_frame
    call capture_screen
    jmp diagnostic_exit
bench_start: .word 0
bench_ticks: .word 0
bench_name: .asciz "BENCH.BIN"
bench_start_frame: .asciz "BENCHA.BIN"
bench_end_frame: .asciz "BENCHB.BIN"
`;
 source=source.replace(/\.global image_end\s+image_end:/,code+'\n.global image_end\nimage_end:');
 fs.writeFileSync(`${dir}/ships.S`,source);
}
