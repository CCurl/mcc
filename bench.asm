format ELF64 executable 3
entry start
segment readable executable
start:
	mov rdi,[rsp]
	lea rsi,[rsp+8]
	call _main
	mov rdi,rax
	call _exit
if used _syscall
_syscall:
	mov rax,rdi
	mov rdi,rsi
	mov rsi,rdx
	mov rdx,rcx
	syscall
	ret
end if

if used _write
_write:
	push rbp
	mov rbp,rsp
	sub rsp,L1
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_buf_16 = -16
	mov qword [rbp+l_buf_16],rsi
l_n_24 = -24
	mov qword [rbp+l_n_24],rdx
	mov eax,1
	push rax
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_buf_16]
	push rax
	mov rax,qword [rbp+l_n_24]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	leave
	ret
	xor eax,eax
	leave
	ret
L1 = 32
end if

if used _read
_read:
	push rbp
	mov rbp,rsp
	sub rsp,L2
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_buf_16 = -16
	mov qword [rbp+l_buf_16],rsi
l_n_24 = -24
	mov qword [rbp+l_n_24],rdx
	mov eax,0
	push rax
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_buf_16]
	push rax
	mov rax,qword [rbp+l_n_24]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	leave
	ret
	xor eax,eax
	leave
	ret
L2 = 32
end if

if used _open
_open:
	push rbp
	mov rbp,rsp
	sub rsp,L3
l_path_8 = -8
	mov qword [rbp+l_path_8],rdi
l_flags_16 = -16
	mov qword [rbp+l_flags_16],rsi
	mov eax,2
	push rax
	mov rax,qword [rbp+l_path_8]
	push rax
	movsxd rax,dword [rbp+l_flags_16]
	push rax
	mov eax,0
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	leave
	ret
	xor eax,eax
	leave
	ret
L3 = 16
end if

if used _close
_close:
	push rbp
	mov rbp,rsp
	sub rsp,L4
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
	mov eax,3
	push rax
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	leave
	ret
	xor eax,eax
	leave
	ret
L4 = 16
end if

if used _lseek
_lseek:
	push rbp
	mov rbp,rsp
	sub rsp,L5
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_off_16 = -16
	mov qword [rbp+l_off_16],rsi
l_whence_24 = -24
	mov qword [rbp+l_whence_24],rdx
	mov eax,8
	push rax
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_off_16]
	push rax
	movsxd rax,dword [rbp+l_whence_24]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	leave
	ret
	xor eax,eax
	leave
	ret
L5 = 32
end if

if used _flushOut
_flushOut:
	push rbp
	mov rbp,rsp
	sub rsp,L6
	movsxd rax,dword [_outLen]
	cmp rax,0
	jle L7
	mov eax,1
	push rax
	lea rax,[_outBuf]
	push rax
	movsxd rax,dword [_outLen]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _write
	mov rsp,[rsp+8]
L7:
	mov eax,0
	mov dword [_outLen],eax
	xor eax,eax
	leave
	ret
L6 = 0
end if

if used _exit
_exit:
	push rbp
	mov rbp,rsp
	sub rsp,L8
l_code_8 = -8
	mov qword [rbp+l_code_8],rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushOut
	mov rsp,[rsp+8]
	mov eax,60
	push rax
	movsxd rax,dword [rbp+l_code_8]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L8 = 16
end if

if used _malloc
_malloc:
	push rbp
	mov rbp,rsp
	sub rsp,L9
l_n_8 = -8
	mov qword [rbp+l_n_8],rdi
l_p_16 = -16
	mov rax,qword [_heapEnd]
	cmp rax,0
	jne L10
	mov eax,12
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	mov qword [_heapEnd],rax
L10:
	mov rax,qword [_heapEnd]
	mov qword [rbp+l_p_16],rax
	mov rax,qword [rbp+l_n_8]
	add rax,15
	and rax,-16
	mov rcx,rax
	mov rax,qword [rbp+l_p_16]
	add rax,rcx
	mov qword [_heapEnd],rax
	mov eax,12
	push rax
	mov rax,qword [_heapEnd]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _syscall
	mov rsp,[rsp+8]
	mov rax,qword [rbp+l_p_16]
	leave
	ret
	xor eax,eax
	leave
	ret
L9 = 16
end if

if used _strlen
_strlen:
	push rbp
	mov rbp,rsp
	sub rsp,L11
l_s_8 = -8
	mov qword [rbp+l_s_8],rdi
l_n_16 = -16
	mov eax,0
	mov qword [rbp+l_n_16],rax
L12:
	mov rax,qword [rbp+l_s_8]
	mov rcx,qword [rbp+l_n_16]
	lea rax,[rax+rcx*1]
	movsx rax,byte [rax]
	test rax,rax
	je L13
	mov rax,qword [rbp+l_n_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_n_16],rax
	mov rax,rcx
	jmp L12
L13:
	mov rax,qword [rbp+l_n_16]
	leave
	ret
	xor eax,eax
	leave
	ret
L11 = 16
end if

if used _strcmp
_strcmp:
	push rbp
	mov rbp,rsp
	sub rsp,L16
l_a_8 = -8
	mov qword [rbp+l_a_8],rdi
l_b_16 = -16
	mov qword [rbp+l_b_16],rsi
L17:
	mov rax,qword [rbp+l_a_8]
	movsx rax,byte [rax]
	test rax,rax
	je L21
	mov rax,qword [rbp+l_a_8]
	movsx rax,byte [rax]
	push rax
	mov rax,qword [rbp+l_b_16]
	movsx rax,byte [rax]
	mov rcx,rax
	pop rax
	cmp rax,rcx
	sete al
	movzx rax,al
	test rax,rax
L21:
	je L18
	mov rax,qword [rbp+l_a_8]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_a_8],rax
	mov rax,rcx
	mov rax,qword [rbp+l_b_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_b_16],rax
	mov rax,rcx
	jmp L17
L18:
	mov rax,qword [rbp+l_a_8]
	movsx rax,byte [rax]
	push rax
	mov rax,qword [rbp+l_b_16]
	movsx rax,byte [rax]
	mov rcx,rax
	pop rax
	sub rax,rcx
	leave
	ret
	xor eax,eax
	leave
	ret
L16 = 16
end if

if used _strncmp
_strncmp:
	push rbp
	mov rbp,rsp
	sub rsp,L22
l_a_8 = -8
	mov qword [rbp+l_a_8],rdi
l_b_16 = -16
	mov qword [rbp+l_b_16],rsi
l_n_24 = -24
	mov qword [rbp+l_n_24],rdx
L23:
	mov rax,qword [rbp+l_n_24]
	cmp rax,0
	setg al
	movzx rax,al
	test rax,rax
	je L27
	mov rax,qword [rbp+l_a_8]
	movsx rax,byte [rax]
	test rax,rax
L27:
	setne al
	movzx rax,al
	test rax,rax
	je L28
	mov rax,qword [rbp+l_a_8]
	movsx rax,byte [rax]
	push rax
	mov rax,qword [rbp+l_b_16]
	movsx rax,byte [rax]
	mov rcx,rax
	pop rax
	cmp rax,rcx
	sete al
	movzx rax,al
	test rax,rax
L28:
	je L24
	mov rax,qword [rbp+l_a_8]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_a_8],rax
	mov rax,rcx
	mov rax,qword [rbp+l_b_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_b_16],rax
	mov rax,rcx
	mov rax,qword [rbp+l_n_24]
	mov rcx,rax
	add rax,-1
	mov qword [rbp+l_n_24],rax
	mov rax,rcx
	jmp L23
L24:
	mov rax,qword [rbp+l_n_24]
	cmp rax,0
	jne L29
	mov eax,0
	leave
	ret
L29:
	mov rax,qword [rbp+l_a_8]
	movsx rax,byte [rax]
	push rax
	mov rax,qword [rbp+l_b_16]
	movsx rax,byte [rax]
	mov rcx,rax
	pop rax
	sub rax,rcx
	leave
	ret
	xor eax,eax
	leave
	ret
L22 = 32
end if

if used _strcpy
_strcpy:
	push rbp
	mov rbp,rsp
	sub rsp,L30
l_d_8 = -8
	mov qword [rbp+l_d_8],rdi
l_s_16 = -16
	mov qword [rbp+l_s_16],rsi
l_r_24 = -24
	mov rax,qword [rbp+l_d_8]
	mov qword [rbp+l_r_24],rax
L31:
	mov rax,qword [rbp+l_s_16]
	movsx rax,byte [rax]
	test rax,rax
	je L32
	mov rax,qword [rbp+l_d_8]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_d_8],rax
	mov rax,rcx
	push rax
	mov rax,qword [rbp+l_s_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_s_16],rax
	mov rax,rcx
	movsx rax,byte [rax]
	pop rdx
	mov byte [rdx],al
	jmp L31
L32:
	mov rax,qword [rbp+l_d_8]
	push rax
	mov eax,0
	pop rdx
	mov byte [rdx],al
	mov rax,qword [rbp+l_r_24]
	leave
	ret
	xor eax,eax
	leave
	ret
L30 = 32
end if

if used _putCh
_putCh:
	push rbp
	mov rbp,rsp
	sub rsp,L35
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_c_16 = -16
	mov qword [rbp+l_c_16],rsi
l_ch_24 = -24
	movsxd rax,dword [rbp+l_c_16]
	mov byte [rbp+l_ch_24],al
	movsxd rax,dword [rbp+l_fd_8]
	cmp rax,1
	je L36
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	lea rax,[rbp+l_ch_24]
	push rax
	mov eax,1
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _write
	mov rsp,[rsp+8]
	leave
	ret
L36:
	movsxd rax,dword [_outLen]
	cmp rax,65536
	jl L37
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushOut
	mov rsp,[rsp+8]
L37:
	lea rax,[_outBuf]
	push rax
	movsxd rax,dword [_outLen]
	mov rcx,rax
	add rax,1
	mov dword [_outLen],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	push rax
	movsxd rax,dword [rbp+l_c_16]
	pop rdx
	mov byte [rdx],al
	xor eax,eax
	leave
	ret
L35 = 32
end if

if used _putNum
_putNum:
	push rbp
	mov rbp,rsp
	sub rsp,L38
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_v_16 = -16
	mov qword [rbp+l_v_16],rsi
l_tmp_40 = -40
l_n_48 = -48
	mov eax,0
	mov dword [rbp+l_n_48],eax
	mov rax,qword [rbp+l_v_16]
	cmp rax,0
	jge L39
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov eax,45
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
	mov rax,qword [rbp+l_v_16]
	neg rax
	mov qword [rbp+l_v_16],rax
L39:
	mov rax,qword [rbp+l_v_16]
	cmp rax,0
	jne L40
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov eax,48
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
L40:
L41:
	mov rax,qword [rbp+l_v_16]
	cmp rax,0
	jle L42
	lea rax,[rbp+l_tmp_40]
	push rax
	movsxd rax,dword [rbp+l_n_48]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_48],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	push rax
	mov rax,qword [rbp+l_v_16]
	mov ecx,10
	cqo
	idiv rcx
	mov rax,rdx
	mov rcx,rax
	mov eax,48
	add rax,rcx
	pop rdx
	mov byte [rdx],al
	mov rax,qword [rbp+l_v_16]
	mov ecx,10
	cqo
	idiv rcx
	mov qword [rbp+l_v_16],rax
	jmp L41
L42:
L45:
	movsxd rax,dword [rbp+l_n_48]
	cmp rax,0
	jle L46
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	lea rax,[rbp+l_tmp_40]
	push rax
	movsxd rax,dword [rbp+l_n_48]
	add rax,-1
	mov dword [rbp+l_n_48],eax
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	movsx rax,byte [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
	jmp L45
L46:
	xor eax,eax
	leave
	ret
L38 = 48
end if

if used _vfmt
_vfmt:
	push rbp
	mov rbp,rsp
	sub rsp,L49
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_f_16 = -16
	mov qword [rbp+l_f_16],rsi
l_args_24 = -24
	mov qword [rbp+l_args_24],rdx
l_n_32 = -32
	mov eax,0
	mov dword [rbp+l_n_32],eax
l_s_40 = -40
L50:
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	test rax,rax
	je L51
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	cmp rax,37
	je L54
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_f_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_f_16],rax
	mov rax,rcx
	movsx rax,byte [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
	jmp L50
L54:
	mov rax,qword [rbp+l_f_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_f_16],rax
	mov rax,rcx
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	cmp rax,108
	jne L55
	mov rax,qword [rbp+l_f_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_f_16],rax
	mov rax,rcx
L55:
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	cmp rax,100
	jne L56
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_args_24]
	push rax
	movsxd rax,dword [rbp+l_n_32]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_32],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putNum
	mov rsp,[rsp+8]
	jmp L57
L56:
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	cmp rax,115
	jne L58
	mov rax,qword [rbp+l_args_24]
	push rax
	movsxd rax,dword [rbp+l_n_32]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_32],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	mov qword [rbp+l_s_40],rax
L59:
	mov rax,qword [rbp+l_s_40]
	movsx rax,byte [rax]
	test rax,rax
	je L60
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_s_40]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_s_40],rax
	mov rax,rcx
	movsx rax,byte [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
	jmp L59
L60:
	jmp L63
L58:
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	cmp rax,99
	jne L64
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_args_24]
	push rax
	movsxd rax,dword [rbp+l_n_32]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_32],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
	jmp L65
L64:
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_f_16]
	movsx rax,byte [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _putCh
	mov rsp,[rsp+8]
L65:
L63:
L57:
	mov rax,qword [rbp+l_f_16]
	mov rcx,rax
	add rax,1
	mov qword [rbp+l_f_16],rax
	mov rax,rcx
	jmp L50
L51:
	xor eax,eax
	leave
	ret
L49 = 48
end if

if used _printf
_printf:
	push rbp
	mov rbp,rsp
	sub rsp,L66
l_fmt_8 = -8
	mov qword [rbp+l_fmt_8],rdi
l_a_16 = -16
	mov qword [rbp+l_a_16],rsi
l_b_24 = -24
	mov qword [rbp+l_b_24],rdx
l_c_32 = -32
	mov qword [rbp+l_c_32],rcx
l_d_40 = -40
	mov qword [rbp+l_d_40],r8
l_e_48 = -48
	mov qword [rbp+l_e_48],r9
l_args_88 = -88
	lea rax,[rbp+l_args_88]
	push rax
	mov rax,qword [rbp+l_a_16]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_88]
	add rax,8
	push rax
	mov rax,qword [rbp+l_b_24]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_88]
	add rax,16
	push rax
	mov rax,qword [rbp+l_c_32]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_88]
	add rax,24
	push rax
	mov rax,qword [rbp+l_d_40]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_88]
	add rax,32
	push rax
	mov rax,qword [rbp+l_e_48]
	pop rdx
	mov qword [rdx],rax
	mov eax,1
	push rax
	mov rax,qword [rbp+l_fmt_8]
	push rax
	lea rax,[rbp+l_args_88]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _vfmt
	mov rsp,[rsp+8]
	mov eax,0
	leave
	ret
	xor eax,eax
	leave
	ret
L66 = 96
end if

if used _dprintf
_dprintf:
	push rbp
	mov rbp,rsp
	sub rsp,L67
l_fd_8 = -8
	mov qword [rbp+l_fd_8],rdi
l_fmt_16 = -16
	mov qword [rbp+l_fmt_16],rsi
l_a_24 = -24
	mov qword [rbp+l_a_24],rdx
l_b_32 = -32
	mov qword [rbp+l_b_32],rcx
l_c_40 = -40
	mov qword [rbp+l_c_40],r8
l_d_48 = -48
	mov qword [rbp+l_d_48],r9
l_args_80 = -80
	lea rax,[rbp+l_args_80]
	push rax
	mov rax,qword [rbp+l_a_24]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_80]
	add rax,8
	push rax
	mov rax,qword [rbp+l_b_32]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_80]
	add rax,16
	push rax
	mov rax,qword [rbp+l_c_40]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_args_80]
	add rax,24
	push rax
	mov rax,qword [rbp+l_d_48]
	pop rdx
	mov qword [rdx],rax
	movsxd rax,dword [rbp+l_fd_8]
	push rax
	mov rax,qword [rbp+l_fmt_16]
	push rax
	lea rax,[rbp+l_args_80]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _vfmt
	mov rsp,[rsp+8]
	mov eax,0
	leave
	ret
	xor eax,eax
	leave
	ret
L67 = 80
end if

if used _main
_main:
	push rbp
	mov rbp,rsp
	sub rsp,L68
l_i_8 = -8
	mov eax,0
	mov dword [rbp+l_i_8],eax
L69:
	movsxd rax,dword [rbp+l_i_8]
	cmp rax,1000000000
	jge L70
	jmp L72
L71:
	movsxd rax,dword [rbp+l_i_8]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_i_8],eax
	mov rax,rcx
	jmp L69
L72:
	jmp L71
L70:
	xor eax,eax
	leave
	ret
L68 = 16
end if
postpone { segment readable writeable }
postpone { align 8
_outBuf rb 65536 }
postpone { align 8
_outLen rb 4 }
postpone { align 8
_heapEnd rb 8 }
