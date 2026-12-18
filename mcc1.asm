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

if used _fatal
_fatal:
	push rbp
	mov rbp,rsp
	sub rsp,L68
l_msg_8 = -8
	mov qword [rbp+l_msg_8],rdi
	mov eax,2
	push rax
	lea rax,[L69]
	postpone { L69: db 109,99,99,58,32,108,105,110,101,32,37,100,58,32,37,115,10,0 }
	push rax
	movsxd rax,dword [_line]
	push rax
	mov rax,qword [rbp+l_msg_8]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _dprintf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _exit
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L68 = 16
end if

if used _expect
_expect:
	push rbp
	mov rbp,rsp
	sub rsp,L70
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
	movsxd rax,dword [_tok]
	movsxd rcx,dword [rbp+l_t_8]
	cmp rax,rcx
	je L71
	mov eax,2
	push rax
	lea rax,[L72]
	postpone { L72: db 109,99,99,58,32,108,105,110,101,32,37,100,58,32,101,120,112,101,99,116,101,100,32,116,111,107,101,110,32,37,100,32,40,39,37,99,39,41,44,32,102,111,117,110,100,32,116,111,107,101,110,32,37,100,10,0 }
	push rax
	movsxd rax,dword [_line]
	push rax
	movsxd rax,dword [rbp+l_t_8]
	push rax
	movsxd rax,dword [rbp+l_t_8]
	push rax
	movsxd rax,dword [_tok]
	push rax
	pop r9
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _dprintf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _exit
	mov rsp,[rsp+8]
L71:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L70 = 16
end if

if used _isAlpha
_isAlpha:
	push rbp
	mov rbp,rsp
	sub rsp,L73
l_c_8 = -8
	mov qword [rbp+l_c_8],rdi
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,97
	setge al
	movzx rax,al
	test rax,rax
	je L74
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,122
	setle al
	movzx rax,al
	test rax,rax
L74:
	setne al
	movzx rax,al
	test rax,rax
	jne L75
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,65
	setge al
	movzx rax,al
	test rax,rax
	je L76
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,90
	setle al
	movzx rax,al
	test rax,rax
L76:
	setne al
	movzx rax,al
	test rax,rax
L75:
	setne al
	movzx rax,al
	test rax,rax
	jne L77
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,95
	sete al
	movzx rax,al
	test rax,rax
L77:
	setne al
	movzx rax,al
	leave
	ret
	xor eax,eax
	leave
	ret
L73 = 16
end if

if used _isDigit
_isDigit:
	push rbp
	mov rbp,rsp
	sub rsp,L78
l_c_8 = -8
	mov qword [rbp+l_c_8],rdi
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,48
	setge al
	movzx rax,al
	test rax,rax
	je L79
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,57
	setle al
	movzx rax,al
	test rax,rax
L79:
	setne al
	movzx rax,al
	leave
	ret
	xor eax,eax
	leave
	ret
L78 = 16
end if

if used _readFile
_readFile:
	push rbp
	mov rbp,rsp
	sub rsp,L80
l_name_8 = -8
	mov qword [rbp+l_name_8],rdi
l_fd_16 = -16
	mov rax,qword [rbp+l_name_8]
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _open
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_fd_16],eax
l_n_24 = -24
l_buf_32 = -32
	movsxd rax,dword [rbp+l_fd_16]
	cmp rax,0
	jge L81
	mov eax,2
	push rax
	lea rax,[L82]
	postpone { L82: db 109,99,99,58,32,99,97,110,110,111,116,32,111,112,101,110,32,37,115,10,0 }
	push rax
	mov rax,qword [rbp+l_name_8]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _dprintf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _exit
	mov rsp,[rsp+8]
L81:
	movsxd rax,dword [rbp+l_fd_16]
	push rax
	mov eax,0
	push rax
	mov eax,2
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lseek
	mov rsp,[rsp+8]
	mov qword [rbp+l_n_24],rax
	movsxd rax,dword [rbp+l_fd_16]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lseek
	mov rsp,[rsp+8]
	mov rax,qword [rbp+l_n_24]
	add rax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _malloc
	mov rsp,[rsp+8]
	mov qword [rbp+l_buf_32],rax
	movsxd rax,dword [rbp+l_fd_16]
	push rax
	mov rax,qword [rbp+l_buf_32]
	push rax
	mov rax,qword [rbp+l_n_24]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _read
	mov rsp,[rsp+8]
	mov qword [rbp+l_n_24],rax
	mov rax,qword [rbp+l_buf_32]
	mov rcx,qword [rbp+l_n_24]
	lea rax,[rax+rcx*1]
	push rax
	mov eax,0
	pop rdx
	mov byte [rdx],al
	movsxd rax,dword [rbp+l_fd_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _close
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov rax,qword [rbp+l_buf_32]
	leave
	ret
	xor eax,eax
	leave
	ret
L80 = 32
end if

if used _addSym
_addSym:
	push rbp
	mov rbp,rsp
	sub rsp,L83
l_name_8 = -8
	mov qword [rbp+l_name_8],rdi
l_kind_16 = -16
	mov qword [rbp+l_kind_16],rsi
l_type_24 = -24
	mov qword [rbp+l_type_24],rdx
l_val_32 = -32
	mov qword [rbp+l_val_32],rcx
	movsxd rax,dword [_nsym]
	cmp rax,2000
	setge al
	movzx rax,al
	test rax,rax
	jne L85
	mov rax,qword [rbp+l_name_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strlen
	mov rsp,[rsp+8]
	mov rcx,rax
	movsxd rax,dword [_poolLen]
	add rax,rcx
	add rax,1
	cmp rax,131072
	setge al
	movzx rax,al
	test rax,rax
L85:
	je L84
	lea rax,[L86]
	postpone { L86: db 115,121,109,98,111,108,32,116,97,98,108,101,32,102,117,108,108,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L84:
	lea rax,[_pool]
	movsxd rcx,dword [_poolLen]
	add rax,rcx
	push rax
	mov rax,qword [rbp+l_name_8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strcpy
	mov rsp,[rsp+8]
	lea rax,[_symName]
	movsxd rcx,dword [_nsym]
	lea rax,[rax+rcx*8]
	push rax
	lea rax,[_pool]
	movsxd rcx,dword [_poolLen]
	add rax,rcx
	pop rdx
	mov qword [rdx],rax
	mov rax,qword [rbp+l_name_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strlen
	mov rsp,[rsp+8]
	add rax,1
	mov rcx,rax
	movsxd rax,dword [_poolLen]
	add rax,rcx
	mov dword [_poolLen],eax
	lea rax,[_symKind]
	movsxd rcx,dword [_nsym]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [rbp+l_kind_16]
	pop rdx
	mov dword [rdx],eax
	lea rax,[_symType]
	movsxd rcx,dword [_nsym]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [rbp+l_type_24]
	pop rdx
	mov dword [rdx],eax
	lea rax,[_symVal]
	movsxd rcx,dword [_nsym]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [rbp+l_val_32]
	pop rdx
	mov dword [rdx],eax
	lea rax,[_symArr]
	movsxd rcx,dword [_nsym]
	lea rax,[rax+rcx*4]
	push rax
	mov eax,0
	pop rdx
	mov dword [rdx],eax
	movsxd rax,dword [_nsym]
	mov rcx,rax
	add rax,1
	mov dword [_nsym],eax
	mov rax,rcx
	leave
	ret
	xor eax,eax
	leave
	ret
L83 = 32
end if

if used _lookup
_lookup:
	push rbp
	mov rbp,rsp
	sub rsp,L87
l_name_8 = -8
	mov qword [rbp+l_name_8],rdi
l_i_16 = -16
	movsxd rax,dword [_nsym]
	sub rax,1
	mov dword [rbp+l_i_16],eax
L88:
	movsxd rax,dword [rbp+l_i_16]
	cmp rax,0
	jl L89
	jmp L91
L90:
	movsxd rax,dword [rbp+l_i_16]
	mov rcx,rax
	add rax,-1
	mov dword [rbp+l_i_16],eax
	mov rax,rcx
	jmp L88
L91:
	lea rax,[_symName]
	movsxd rcx,dword [rbp+l_i_16]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	mov rax,qword [rbp+l_name_8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strcmp
	mov rsp,[rsp+8]
	movsxd rax,eax
	cmp rax,0
	jne L92
	movsxd rax,dword [rbp+l_i_16]
	leave
	ret
L92:
	jmp L90
L89:
	mov rax,-1
	leave
	ret
	xor eax,eax
	leave
	ret
L87 = 16
end if

if used _initSyms
_initSyms:
	push rbp
	mov rbp,rsp
	sub rsp,L93
	lea rax,[_regName]
	push rax
	lea rax,[L94]
	postpone { L94: db 114,97,120,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,8
	push rax
	lea rax,[L95]
	postpone { L95: db 114,99,120,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,16
	push rax
	lea rax,[L96]
	postpone { L96: db 114,100,120,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,24
	push rax
	lea rax,[L97]
	postpone { L97: db 114,98,120,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,32
	push rax
	lea rax,[L98]
	postpone { L98: db 114,115,112,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,40
	push rax
	lea rax,[L99]
	postpone { L99: db 114,98,112,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,48
	push rax
	lea rax,[L100]
	postpone { L100: db 114,115,105,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,56
	push rax
	lea rax,[L101]
	postpone { L101: db 114,100,105,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,64
	push rax
	lea rax,[L102]
	postpone { L102: db 114,56,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_regName]
	add rax,72
	push rax
	lea rax,[L103]
	postpone { L103: db 114,57,0 }
	pop rdx
	mov qword [rdx],rax
	lea rax,[_argRegs]
	push rax
	mov eax,7
	pop rdx
	mov dword [rdx],eax
	lea rax,[_argRegs]
	add rax,4
	push rax
	mov eax,6
	pop rdx
	mov dword [rdx],eax
	lea rax,[_argRegs]
	add rax,8
	push rax
	mov eax,2
	pop rdx
	mov dword [rdx],eax
	lea rax,[_argRegs]
	add rax,12
	push rax
	mov eax,1
	pop rdx
	mov dword [rdx],eax
	lea rax,[_argRegs]
	add rax,16
	push rax
	mov eax,8
	pop rdx
	mov dword [rdx],eax
	lea rax,[_argRegs]
	add rax,20
	push rax
	mov eax,9
	pop rdx
	mov dword [rdx],eax
	lea rax,[L104]
	postpone { L104: db 105,102,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,132
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L105]
	postpone { L105: db 101,108,115,101,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,133
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L106]
	postpone { L106: db 119,104,105,108,101,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,134
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L107]
	postpone { L107: db 102,111,114,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,135
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L108]
	postpone { L108: db 114,101,116,117,114,110,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,136
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L109]
	postpone { L109: db 98,114,101,97,107,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,137
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L110]
	postpone { L110: db 99,111,110,116,105,110,117,101,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,138
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L111]
	postpone { L111: db 105,110,116,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,139
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L112]
	postpone { L112: db 99,104,97,114,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,140
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L113]
	postpone { L113: db 108,111,110,103,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,141
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L114]
	postpone { L114: db 118,111,105,100,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,142
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L115]
	postpone { L115: db 101,110,117,109,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,143
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L116]
	postpone { L116: db 115,105,122,101,111,102,0 }
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	mov eax,144
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L93 = 0
end if

if used _directive
_directive:
	push rbp
	mov rbp,rsp
	sub rsp,L117
l_name_256 = -256
l_n_264 = -264
	mov eax,0
	mov dword [rbp+l_n_264],eax
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	mov rax,qword [_src]
	push rax
	lea rax,[L119]
	postpone { L119: db 105,110,99,108,117,100,101,32,34,0 }
	push rax
	mov eax,9
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strncmp
	mov rsp,[rsp+8]
	movsxd rax,eax
	cmp rax,0
	jne L118
	mov rax,qword [_src]
	add rax,9
	mov qword [_src],rax
L120:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	test rax,rax
	je L124
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,34
	setne al
	movzx rax,al
	test rax,rax
L124:
	je L121
	lea rax,[rbp+l_name_256]
	push rax
	movsxd rax,dword [rbp+l_n_264]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_264],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	push rax
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	pop rdx
	mov byte [rdx],al
	jmp L120
L121:
	lea rax,[rbp+l_name_256]
	movsxd rcx,dword [rbp+l_n_264]
	lea rax,[rax+rcx*1]
	push rax
	mov eax,0
	pop rdx
	mov byte [rdx],al
L125:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	test rax,rax
	je L129
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,10
	setne al
	movzx rax,al
	test rax,rax
L129:
	je L126
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L125
L126:
	movsxd rax,dword [_incDepth]
	cmp rax,8
	jl L130
	lea rax,[L131]
	postpone { L131: db 105,110,99,108,117,100,101,115,32,110,101,115,116,101,100,32,116,111,111,32,100,101,101,112,108,121,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L130:
	lea rax,[_incStack]
	push rax
	movsxd rax,dword [_incDepth]
	mov rcx,rax
	add rax,1
	mov dword [_incDepth],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	push rax
	mov rax,qword [_src]
	pop rdx
	mov qword [rdx],rax
	lea rax,[rbp+l_name_256]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _readFile
	mov rsp,[rsp+8]
	mov qword [_src],rax
	jmp L132
L118:
	movsxd rax,dword [_rtOnly]
	test rax,rax
	je L134
	mov rax,qword [_src]
	push rax
	lea rax,[L135]
	postpone { L135: db 101,110,100,114,116,0 }
	push rax
	mov eax,5
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strncmp
	mov rsp,[rsp+8]
	movsxd rax,eax
	cmp rax,0
	sete al
	movzx rax,al
	test rax,rax
L134:
	je L133
	lea rax,[L136]
	postpone { L136: db 0 }
	mov qword [_src],rax
	jmp L137
L133:
	movsxd rax,dword [_rtOnly]
	test rax,rax
	sete al
	movzx rax,al
	test rax,rax
	je L139
	mov rax,qword [_src]
	push rax
	lea rax,[L140]
	postpone { L140: db 105,102,100,101,102,32,95,95,77,67,67,95,95,0 }
	push rax
	mov eax,13
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strncmp
	mov rsp,[rsp+8]
	movsxd rax,eax
	cmp rax,0
	sete al
	movzx rax,al
	test rax,rax
L139:
	je L138
L141:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	test rax,rax
	je L145
	mov rax,qword [_src]
	push rax
	lea rax,[L146]
	postpone { L146: db 35,101,110,100,105,102,0 }
	push rax
	mov eax,6
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strncmp
	mov rsp,[rsp+8]
	movsxd rax,eax
	cmp rax,0
	setne al
	movzx rax,al
	test rax,rax
L145:
	je L142
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,10
	jne L147
	movsxd rax,dword [_line]
	mov rcx,rax
	add rax,1
	mov dword [_line],eax
	mov rax,rcx
L147:
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L141
L142:
L148:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	test rax,rax
	je L152
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,10
	setne al
	movzx rax,al
	test rax,rax
L152:
	je L149
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L148
L149:
	jmp L153
L138:
L154:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	test rax,rax
	je L158
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,10
	setne al
	movzx rax,al
	test rax,rax
L158:
	je L155
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L154
L155:
L153:
L137:
L132:
	xor eax,eax
	leave
	ret
L117 = 272
end if

if used _esc
_esc:
	push rbp
	mov rbp,rsp
	sub rsp,L159
l_c_8 = -8
	mov qword [rbp+l_c_8],rdi
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,110
	jne L160
	mov eax,10
	leave
	ret
L160:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,116
	jne L161
	mov eax,9
	leave
	ret
L161:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,114
	jne L162
	mov eax,13
	leave
	ret
L162:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,48
	jne L163
	mov eax,0
	leave
	ret
L163:
	movsxd rax,dword [rbp+l_c_8]
	leave
	ret
	xor eax,eax
	leave
	ret
L159 = 16
end if

if used _two
_two:
	push rbp
	mov rbp,rsp
	sub rsp,L164
l_c_8 = -8
	mov qword [rbp+l_c_8],rdi
l_d_16 = -16
	mov qword [rbp+l_d_16],rsi
l_t_24 = -24
	mov qword [rbp+l_t_24],rdx
	mov rax,qword [_src]
	movsx rax,byte [rax]
	movsxd rcx,dword [rbp+l_c_8]
	cmp rax,rcx
	sete al
	movzx rax,al
	test rax,rax
	je L166
	mov rax,qword [_src]
	add rax,1
	movsx rax,byte [rax]
	movsxd rcx,dword [rbp+l_d_16]
	cmp rax,rcx
	sete al
	movzx rax,al
	test rax,rax
L166:
	je L165
	movsxd rax,dword [rbp+l_t_24]
	mov dword [_tok],eax
	mov rax,qword [_src]
	add rax,2
	mov qword [_src],rax
	mov eax,1
	leave
	ret
L165:
	mov eax,0
	leave
	ret
	xor eax,eax
	leave
	ret
L164 = 32
end if

if used _next
_next:
	push rbp
	mov rbp,rsp
	sub rsp,L167
l_c_8 = -8
l_n_16 = -16
l_id_24 = -24
L168:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	mov dword [rbp+l_c_8],eax
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,10
	jne L172
	movsxd rax,dword [_line]
	mov rcx,rax
	add rax,1
	mov dword [_line],eax
	mov rax,rcx
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L173
L172:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,32
	sete al
	movzx rax,al
	test rax,rax
	jne L175
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,9
	sete al
	movzx rax,al
	test rax,rax
L175:
	setne al
	movzx rax,al
	test rax,rax
	jne L176
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,13
	sete al
	movzx rax,al
	test rax,rax
L176:
	je L174
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L177
L174:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,47
	sete al
	movzx rax,al
	test rax,rax
	je L179
	mov rax,qword [_src]
	add rax,1
	movsx rax,byte [rax]
	cmp rax,47
	sete al
	movzx rax,al
	test rax,rax
L179:
	je L178
L180:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	test rax,rax
	je L184
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,10
	setne al
	movzx rax,al
	test rax,rax
L184:
	je L181
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	jmp L180
L181:
	jmp L185
L178:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,35
	jne L186
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _directive
	mov rsp,[rsp+8]
	jmp L187
L186:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,0
	sete al
	movzx rax,al
	test rax,rax
	je L189
	movsxd rax,dword [_incDepth]
	cmp rax,0
	setg al
	movzx rax,al
	test rax,rax
L189:
	je L188
	lea rax,[_incStack]
	push rax
	movsxd rax,dword [_incDepth]
	add rax,-1
	mov dword [_incDepth],eax
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	mov qword [_src],rax
	jmp L190
L188:
	jmp L169
L190:
L187:
L185:
L177:
L173:
	jmp L168
L169:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,0
	jne L191
	mov eax,128
	mov dword [_tok],eax
	leave
	ret
L191:
	movsxd rax,dword [rbp+l_c_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isAlpha
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	je L192
	mov eax,0
	mov dword [rbp+l_n_16],eax
L193:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isAlpha
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	jne L197
	mov rax,qword [_src]
	movsx rax,byte [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isDigit
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L197:
	je L194
	movsxd rax,dword [rbp+l_n_16]
	cmp rax,63
	jl L198
	lea rax,[L199]
	postpone { L199: db 105,100,101,110,116,105,102,105,101,114,32,116,111,111,32,108,111,110,103,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L198:
	lea rax,[_tokName]
	push rax
	movsxd rax,dword [rbp+l_n_16]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_16],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	push rax
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	pop rdx
	mov byte [rdx],al
	jmp L193
L194:
	lea rax,[_tokName]
	movsxd rcx,dword [rbp+l_n_16]
	lea rax,[rax+rcx*1]
	push rax
	mov eax,0
	pop rdx
	mov byte [rdx],al
	lea rax,[_tokName]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lookup
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_24],eax
	movsxd rax,dword [rbp+l_id_24]
	cmp rax,0
	setge al
	movzx rax,al
	test rax,rax
	je L200
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,0
	sete al
	movzx rax,al
	test rax,rax
L200:
	je L201
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	jmp L202
L201:
	mov eax,130
L202:
	mov dword [_tok],eax
	leave
	ret
L192:
	movsxd rax,dword [rbp+l_c_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isDigit
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	je L203
	mov eax,0
	mov dword [_tokVal],eax
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,48
	sete al
	movzx rax,al
	test rax,rax
	je L205
	mov rax,qword [_src]
	add rax,1
	movsx rax,byte [rax]
	cmp rax,120
	sete al
	movzx rax,al
	test rax,rax
L205:
	je L204
	mov rax,qword [_src]
	add rax,2
	mov qword [_src],rax
L206:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isDigit
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	jne L210
	mov rax,qword [_src]
	movsx rax,byte [rax]
	or rax,32
	cmp rax,97
	setge al
	movzx rax,al
	test rax,rax
	je L211
	mov rax,qword [_src]
	movsx rax,byte [rax]
	or rax,32
	cmp rax,102
	setle al
	movzx rax,al
	test rax,rax
L211:
	setne al
	movzx rax,al
	test rax,rax
L210:
	je L207
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	mov dword [rbp+l_n_16],eax
	movsxd rax,dword [_tokVal]
	shl rax,4
	push rax
	movsxd rax,dword [rbp+l_n_16]
	cmp rax,57
	jg L212
	movsxd rax,dword [rbp+l_n_16]
	sub rax,48
	jmp L213
L212:
	movsxd rax,dword [rbp+l_n_16]
	or rax,32
	sub rax,97
	add rax,10
L213:
	mov rcx,rax
	pop rax
	add rax,rcx
	mov dword [_tokVal],eax
	jmp L206
L207:
	jmp L214
L204:
L215:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isDigit
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	je L216
	movsxd rax,dword [_tokVal]
	imul rax,rax,10
	push rax
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	mov rcx,rax
	pop rax
	add rax,rcx
	sub rax,48
	mov dword [_tokVal],eax
	jmp L215
L216:
L214:
	mov eax,129
	mov dword [_tok],eax
	leave
	ret
L203:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,39
	jne L219
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	mov dword [_tokVal],eax
	movsxd rax,dword [_tokVal]
	cmp rax,92
	jne L220
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _esc
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [_tokVal],eax
L220:
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	mov eax,129
	mov dword [_tok],eax
	leave
	ret
L219:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,34
	jne L221
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	mov eax,0
	mov dword [rbp+l_n_16],eax
L222:
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,34
	je L223
	mov rax,qword [_src]
	movsx rax,byte [rax]
	cmp rax,0
	sete al
	movzx rax,al
	test rax,rax
	jne L227
	movsxd rax,dword [rbp+l_n_16]
	cmp rax,4095
	setge al
	movzx rax,al
	test rax,rax
L227:
	je L226
	lea rax,[L228]
	postpone { L228: db 98,97,100,32,115,116,114,105,110,103,32,108,105,116,101,114,97,108,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L226:
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	mov dword [rbp+l_c_8],eax
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,92
	jne L229
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsx rax,byte [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _esc
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_c_8],eax
L229:
	lea rax,[_strBuf]
	push rax
	movsxd rax,dword [rbp+l_n_16]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_16],eax
	mov rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	push rax
	movsxd rax,dword [rbp+l_c_8]
	pop rdx
	mov byte [rdx],al
	jmp L222
L223:
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	movsxd rax,dword [rbp+l_n_16]
	mov dword [_tokLen],eax
	mov eax,131
	mov dword [_tok],eax
	leave
	ret
L221:
	movsxd rax,dword [rbp+l_c_8]
	cmp rax,46
	sete al
	movzx rax,al
	test rax,rax
	je L231
	mov rax,qword [_src]
	add rax,1
	movsx rax,byte [rax]
	cmp rax,46
	sete al
	movzx rax,al
	test rax,rax
L231:
	setne al
	movzx rax,al
	test rax,rax
	je L232
	mov rax,qword [_src]
	add rax,2
	movsx rax,byte [rax]
	cmp rax,46
	sete al
	movzx rax,al
	test rax,rax
L232:
	je L230
	mov rax,qword [_src]
	add rax,3
	mov qword [_src],rax
	mov eax,157
	mov dword [_tok],eax
	leave
	ret
L230:
	mov eax,61
	push rax
	mov eax,61
	push rax
	mov eax,145
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	jne L234
	mov eax,33
	push rax
	mov eax,61
	push rax
	mov eax,146
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L234:
	setne al
	movzx rax,al
	test rax,rax
	jne L235
	mov eax,60
	push rax
	mov eax,61
	push rax
	mov eax,147
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L235:
	setne al
	movzx rax,al
	test rax,rax
	jne L236
	mov eax,62
	push rax
	mov eax,61
	push rax
	mov eax,148
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L236:
	setne al
	movzx rax,al
	test rax,rax
	jne L237
	mov eax,38
	push rax
	mov eax,38
	push rax
	mov eax,149
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L237:
	setne al
	movzx rax,al
	test rax,rax
	jne L238
	mov eax,124
	push rax
	mov eax,124
	push rax
	mov eax,150
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L238:
	setne al
	movzx rax,al
	test rax,rax
	jne L239
	mov eax,60
	push rax
	mov eax,60
	push rax
	mov eax,151
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L239:
	setne al
	movzx rax,al
	test rax,rax
	jne L240
	mov eax,62
	push rax
	mov eax,62
	push rax
	mov eax,152
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L240:
	setne al
	movzx rax,al
	test rax,rax
	jne L241
	mov eax,43
	push rax
	mov eax,43
	push rax
	mov eax,153
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L241:
	setne al
	movzx rax,al
	test rax,rax
	jne L242
	mov eax,45
	push rax
	mov eax,45
	push rax
	mov eax,154
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L242:
	setne al
	movzx rax,al
	test rax,rax
	jne L243
	mov eax,43
	push rax
	mov eax,61
	push rax
	mov eax,155
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L243:
	setne al
	movzx rax,al
	test rax,rax
	jne L244
	mov eax,45
	push rax
	mov eax,61
	push rax
	mov eax,156
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _two
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L244:
	je L233
	leave
	ret
L233:
	movsxd rax,dword [rbp+l_c_8]
	mov dword [_tok],eax
	mov rax,qword [_src]
	mov rcx,rax
	add rax,1
	mov qword [_src],rax
	mov rax,rcx
	xor eax,eax
	leave
	ret
L167 = 32
end if

if used _sizeOf
_sizeOf:
	push rbp
	mov rbp,rsp
	sub rsp,L245
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,8
	jl L246
	mov eax,8
	leave
	ret
L246:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,1
	jne L247
	mov eax,1
	leave
	ret
L247:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,2
	jne L248
	mov eax,4
	leave
	ret
L248:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,3
	jne L249
	mov eax,8
	leave
	ret
L249:
	mov eax,1
	leave
	ret
	xor eax,eax
	leave
	ret
L245 = 16
end if

if used _isType
_isType:
	push rbp
	mov rbp,rsp
	sub rsp,L250
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,139
	sete al
	movzx rax,al
	test rax,rax
	jne L251
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,140
	sete al
	movzx rax,al
	test rax,rax
L251:
	setne al
	movzx rax,al
	test rax,rax
	jne L252
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,141
	sete al
	movzx rax,al
	test rax,rax
L252:
	setne al
	movzx rax,al
	test rax,rax
	jne L253
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,142
	sete al
	movzx rax,al
	test rax,rax
L253:
	setne al
	movzx rax,al
	leave
	ret
	xor eax,eax
	leave
	ret
L250 = 16
end if

if used _baseType
_baseType:
	push rbp
	mov rbp,rsp
	sub rsp,L254
l_t_8 = -8
	mov eax,0
	mov dword [rbp+l_t_8],eax
	movsxd rax,dword [_tok]
	cmp rax,140
	jne L255
	mov eax,1
	mov dword [rbp+l_t_8],eax
	jmp L256
L255:
	movsxd rax,dword [_tok]
	cmp rax,139
	jne L257
	mov eax,2
	mov dword [rbp+l_t_8],eax
	jmp L258
L257:
	movsxd rax,dword [_tok]
	cmp rax,141
	jne L259
	mov eax,3
	mov dword [rbp+l_t_8],eax
	jmp L260
L259:
	movsxd rax,dword [_tok]
	cmp rax,142
	jne L261
	mov eax,4
	mov dword [rbp+l_t_8],eax
	jmp L262
L261:
	lea rax,[L263]
	postpone { L263: db 116,121,112,101,32,101,120,112,101,99,116,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L262:
L260:
L258:
L256:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	leave
	ret
	xor eax,eax
	leave
	ret
L254 = 16
end if

if used _stars
_stars:
	push rbp
	mov rbp,rsp
	sub rsp,L264
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
L265:
	movsxd rax,dword [_tok]
	cmp rax,42
	jne L266
	movsxd rax,dword [rbp+l_t_8]
	add rax,8
	mov dword [rbp+l_t_8],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L265
L266:
	movsxd rax,dword [rbp+l_t_8]
	leave
	ret
	xor eax,eax
	leave
	ret
L264 = 16
end if

if used _rn
_rn:
	push rbp
	mov rbp,rsp
	sub rsp,L269
l_r_8 = -8
	mov qword [rbp+l_r_8],rdi
	lea rax,[_regName]
	movsxd rcx,dword [rbp+l_r_8]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	leave
	ret
	xor eax,eax
	leave
	ret
L269 = 16
end if

if used _sizeName
_sizeName:
	push rbp
	mov rbp,rsp
	sub rsp,L270
l_s_8 = -8
	mov qword [rbp+l_s_8],rdi
	movsxd rax,dword [rbp+l_s_8]
	cmp rax,1
	jne L271
	lea rax,[L273]
	postpone { L273: db 98,121,116,101,0 }
	jmp L272
L271:
	movsxd rax,dword [rbp+l_s_8]
	cmp rax,4
	jne L274
	lea rax,[L276]
	postpone { L276: db 100,119,111,114,100,0 }
	jmp L275
L274:
	lea rax,[L277]
	postpone { L277: db 113,119,111,114,100,0 }
L275:
L272:
	leave
	ret
	xor eax,eax
	leave
	ret
L270 = 16
end if

if used _loadOp
_loadOp:
	push rbp
	mov rbp,rsp
	sub rsp,L278
l_s_8 = -8
	mov qword [rbp+l_s_8],rdi
	movsxd rax,dword [rbp+l_s_8]
	cmp rax,1
	jne L279
	lea rax,[L281]
	postpone { L281: db 109,111,118,115,120,0 }
	jmp L280
L279:
	movsxd rax,dword [rbp+l_s_8]
	cmp rax,4
	jne L282
	lea rax,[L284]
	postpone { L284: db 109,111,118,115,120,100,0 }
	jmp L283
L282:
	lea rax,[L285]
	postpone { L285: db 109,111,118,0 }
L283:
L280:
	leave
	ret
	xor eax,eax
	leave
	ret
L278 = 16
end if

if used _aluName
_aluName:
	push rbp
	mov rbp,rsp
	sub rsp,L286
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,43
	jne L287
	lea rax,[L288]
	postpone { L288: db 97,100,100,0 }
	leave
	ret
L287:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,45
	jne L289
	lea rax,[L290]
	postpone { L290: db 115,117,98,0 }
	leave
	ret
L289:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,38
	jne L291
	lea rax,[L292]
	postpone { L292: db 97,110,100,0 }
	leave
	ret
L291:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,124
	jne L293
	lea rax,[L294]
	postpone { L294: db 111,114,0 }
	leave
	ret
L293:
	lea rax,[L295]
	postpone { L295: db 120,111,114,0 }
	leave
	ret
	xor eax,eax
	leave
	ret
L286 = 16
end if

if used _ccName
_ccName:
	push rbp
	mov rbp,rsp
	sub rsp,L296
l_cc_8 = -8
	mov qword [rbp+l_cc_8],rdi
	movsxd rax,dword [rbp+l_cc_8]
	cmp rax,132
	jne L297
	lea rax,[L298]
	postpone { L298: db 101,0 }
	leave
	ret
L297:
	movsxd rax,dword [rbp+l_cc_8]
	cmp rax,140
	jne L299
	lea rax,[L300]
	postpone { L300: db 108,0 }
	leave
	ret
L299:
	movsxd rax,dword [rbp+l_cc_8]
	cmp rax,141
	jne L301
	lea rax,[L302]
	postpone { L302: db 103,101,0 }
	leave
	ret
L301:
	movsxd rax,dword [rbp+l_cc_8]
	cmp rax,142
	jne L303
	lea rax,[L304]
	postpone { L304: db 108,101,0 }
	leave
	ret
L303:
	movsxd rax,dword [rbp+l_cc_8]
	cmp rax,143
	jne L305
	lea rax,[L306]
	postpone { L306: db 103,0 }
	leave
	ret
L305:
	lea rax,[L307]
	postpone { L307: db 110,101,0 }
	leave
	ret
	xor eax,eax
	leave
	ret
L296 = 16
end if

if used _flushPush
_flushPush:
	push rbp
	mov rbp,rsp
	sub rsp,L308
	movsxd rax,dword [_owed]
	test rax,rax
	je L309
	mov eax,0
	mov dword [_owed],eax
	lea rax,[L310]
	postpone { L310: db 9,112,117,115,104,32,114,97,120,10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
L309:
	xor eax,eax
	leave
	ret
L308 = 0
end if

if used _pushLater
_pushLater:
	push rbp
	mov rbp,rsp
	sub rsp,L311
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	mov eax,1
	mov dword [_owed],eax
	xor eax,eax
	leave
	ret
L311 = 0
end if

if used _lst
_lst:
	push rbp
	mov rbp,rsp
	sub rsp,L312
l_fmt_8 = -8
	mov qword [rbp+l_fmt_8],rdi
l_a_16 = -16
	mov qword [rbp+l_a_16],rsi
l_b_24 = -24
	mov qword [rbp+l_b_24],rdx
l_c_32 = -32
	mov qword [rbp+l_c_32],rcx
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	lea rax,[L313]
	postpone { L313: db 9,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov rax,qword [rbp+l_fmt_8]
	push rax
	mov rax,qword [rbp+l_a_16]
	push rax
	mov rax,qword [rbp+l_b_24]
	push rax
	mov rax,qword [rbp+l_c_32]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L314]
	postpone { L314: db 10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L312 = 32
end if

if used _ins
_ins:
	push rbp
	mov rbp,rsp
	sub rsp,L315
l_s_8 = -8
	mov qword [rbp+l_s_8],rdi
	mov rax,qword [rbp+l_s_8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L315 = 16
end if

if used _printMem
_printMem:
	push rbp
	mov rbp,rsp
	sub rsp,L316
l_k_8 = -8
	mov qword [rbp+l_k_8],rdi
l_off_16 = -16
	mov qword [rbp+l_off_16],rsi
l_i_24 = -24
	movsxd rax,dword [rbp+l_k_8]
	cmp rax,3
	jne L317
	lea rax,[L318]
	postpone { L318: db 91,95,37,115,93,0 }
	push rax
	lea rax,[_symName]
	mov rcx,qword [rbp+l_off_16]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	leave
	ret
L317:
	movsxd rax,dword [_nsym]
	sub rax,1
	mov dword [rbp+l_i_24],eax
L319:
	movsxd rax,dword [rbp+l_i_24]
	cmp rax,0
	jl L320
	jmp L322
L321:
	movsxd rax,dword [rbp+l_i_24]
	mov rcx,rax
	add rax,-1
	mov dword [rbp+l_i_24],eax
	mov rax,rcx
	jmp L319
L322:
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_i_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,2
	sete al
	movzx rax,al
	test rax,rax
	je L324
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_i_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	mov rcx,qword [rbp+l_off_16]
	cmp rax,rcx
	sete al
	movzx rax,al
	test rax,rax
L324:
	setne al
	movzx rax,al
	test rax,rax
	je L325
	lea rax,[_symName]
	movsxd rcx,dword [rbp+l_i_24]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	movsx rax,byte [rax]
	test rax,rax
L325:
	je L323
	lea rax,[L326]
	postpone { L326: db 91,114,98,112,43,108,95,37,115,95,37,100,93,0 }
	push rax
	lea rax,[_symName]
	movsxd rcx,dword [rbp+l_i_24]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	mov rax,qword [rbp+l_off_16]
	neg rax
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	leave
	ret
L323:
	jmp L321
L320:
	lea rax,[L327]
	postpone { L327: db 91,114,98,112,37,100,93,0 }
	push rax
	mov rax,qword [rbp+l_off_16]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L316 = 32
end if

if used _newLbl
_newLbl:
	push rbp
	mov rbp,rsp
	sub rsp,L328
	movsxd rax,dword [_labelCnt]
	add rax,1
	mov dword [_labelCnt],eax
	leave
	ret
	xor eax,eax
	leave
	ret
L328 = 0
end if

if used _lbl
_lbl:
	push rbp
	mov rbp,rsp
	sub rsp,L329
l_n_8 = -8
	mov qword [rbp+l_n_8],rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	lea rax,[L330]
	postpone { L330: db 76,37,100,58,10,0 }
	push rax
	movsxd rax,dword [rbp+l_n_8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L329 = 16
end if

if used _jump
_jump:
	push rbp
	mov rbp,rsp
	sub rsp,L331
l_n_8 = -8
	mov qword [rbp+l_n_8],rdi
	lea rax,[L332]
	postpone { L332: db 106,109,112,32,76,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_n_8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L331 = 16
end if

if used _jcc
_jcc:
	push rbp
	mov rbp,rsp
	sub rsp,L333
l_cc_8 = -8
	mov qword [rbp+l_cc_8],rdi
l_n_16 = -16
	mov qword [rbp+l_n_16],rsi
	lea rax,[L334]
	postpone { L334: db 106,37,115,32,76,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_cc_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ccName
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_n_16]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L333 = 16
end if

if used _cmp0
_cmp0:
	push rbp
	mov rbp,rsp
	sub rsp,L335
	lea rax,[L336]
	postpone { L336: db 116,101,115,116,32,114,97,120,44,114,97,120,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L335 = 0
end if

if used _movRR
_movRR:
	push rbp
	mov rbp,rsp
	sub rsp,L337
l_dst_8 = -8
	mov qword [rbp+l_dst_8],rdi
l_src_16 = -16
	mov qword [rbp+l_src_16],rsi
	lea rax,[L338]
	postpone { L338: db 109,111,118,32,37,115,44,37,115,0 }
	push rax
	movsxd rax,dword [rbp+l_dst_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_src_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L337 = 16
end if

if used _movImm
_movImm:
	push rbp
	mov rbp,rsp
	sub rsp,L339
l_r_8 = -8
	mov qword [rbp+l_r_8],rdi
l_v_16 = -16
	mov qword [rbp+l_v_16],rsi
	mov rax,qword [rbp+l_v_16]
	cmp rax,0
	jl L340
	lea rax,[L341]
	postpone { L341: db 109,111,118,32,37,115,44,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_r_8]
	cmp rax,0
	jne L342
	lea rax,[L344]
	postpone { L344: db 101,97,120,0 }
	jmp L343
L342:
	lea rax,[L345]
	postpone { L345: db 101,99,120,0 }
L343:
	push rax
	mov rax,qword [rbp+l_v_16]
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
	call _lst
	mov rsp,[rsp+8]
	jmp L346
L340:
	lea rax,[L347]
	postpone { L347: db 109,111,118,32,37,115,44,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_r_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	mov rax,qword [rbp+l_v_16]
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
	call _lst
	mov rsp,[rsp+8]
L346:
	xor eax,eax
	leave
	ret
L339 = 16
end if

if used _pushR
_pushR:
	push rbp
	mov rbp,rsp
	sub rsp,L348
l_r_8 = -8
	mov qword [rbp+l_r_8],rdi
	lea rax,[L349]
	postpone { L349: db 112,117,115,104,32,37,115,0 }
	push rax
	movsxd rax,dword [rbp+l_r_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L348 = 16
end if

if used _popR
_popR:
	push rbp
	mov rbp,rsp
	sub rsp,L350
l_r_8 = -8
	mov qword [rbp+l_r_8],rdi
	lea rax,[L351]
	postpone { L351: db 112,111,112,32,37,115,0 }
	push rax
	movsxd rax,dword [rbp+l_r_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L350 = 16
end if

if used _alu
_alu:
	push rbp
	mov rbp,rsp
	sub rsp,L352
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
	lea rax,[L353]
	postpone { L353: db 37,115,32,114,97,120,44,114,99,120,0 }
	push rax
	mov rax,qword [rbp+l_op_8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L352 = 16
end if

if used _aluImm
_aluImm:
	push rbp
	mov rbp,rsp
	sub rsp,L354
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
l_v_16 = -16
	mov qword [rbp+l_v_16],rsi
	lea rax,[L355]
	postpone { L355: db 37,115,32,114,97,120,44,37,100,0 }
	push rax
	mov rax,qword [rbp+l_op_8]
	push rax
	mov rax,qword [rbp+l_v_16]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L354 = 16
end if

if used _setcc
_setcc:
	push rbp
	mov rbp,rsp
	sub rsp,L356
l_cc_8 = -8
	mov qword [rbp+l_cc_8],rdi
	lea rax,[L357]
	postpone { L357: db 115,101,116,37,115,32,97,108,0 }
	push rax
	movsxd rax,dword [rbp+l_cc_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ccName
	mov rsp,[rsp+8]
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
	call _lst
	mov rsp,[rsp+8]
	lea rax,[L358]
	postpone { L358: db 109,111,118,122,120,32,114,97,120,44,97,108,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L356 = 16
end if

if used _scaleReg
_scaleReg:
	push rbp
	mov rbp,rsp
	sub rsp,L359
l_r_8 = -8
	mov qword [rbp+l_r_8],rdi
l_sz_16 = -16
	mov qword [rbp+l_sz_16],rsi
	movsxd rax,dword [rbp+l_sz_16]
	cmp rax,1
	jle L360
	lea rax,[L361]
	postpone { L361: db 105,109,117,108,32,37,115,44,37,115,44,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_r_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_r_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_sz_16]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lst
	mov rsp,[rsp+8]
L360:
	xor eax,eax
	leave
	ret
L359 = 16
end if

if used _leaveRet
_leaveRet:
	push rbp
	mov rbp,rsp
	sub rsp,L362
	lea rax,[L363]
	postpone { L363: db 108,101,97,118,101,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	lea rax,[L364]
	postpone { L364: db 114,101,116,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L362 = 0
end if

if used _load
_load:
	push rbp
	mov rbp,rsp
	sub rsp,L365
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
l_s_16 = -16
	movsxd rax,dword [rbp+l_t_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_s_16],eax
	lea rax,[L366]
	postpone { L366: db 37,115,32,114,97,120,44,37,115,32,91,114,97,120,93,0 }
	push rax
	movsxd rax,dword [rbp+l_s_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _loadOp
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_s_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeName
	mov rsp,[rsp+8]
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L365 = 16
end if

if used _store
_store:
	push rbp
	mov rbp,rsp
	sub rsp,L367
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
l_s_16 = -16
	movsxd rax,dword [rbp+l_t_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_s_16],eax
	lea rax,[L368]
	postpone { L368: db 109,111,118,32,37,115,32,91,114,100,120,93,44,37,115,0 }
	push rax
	movsxd rax,dword [rbp+l_s_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeName
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_s_16]
	cmp rax,1
	jne L369
	lea rax,[L371]
	postpone { L371: db 97,108,0 }
	jmp L370
L369:
	movsxd rax,dword [rbp+l_s_16]
	cmp rax,4
	jne L372
	lea rax,[L374]
	postpone { L374: db 101,97,120,0 }
	jmp L373
L372:
	lea rax,[L375]
	postpone { L375: db 114,97,120,0 }
L373:
L370:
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
	call _lst
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L367 = 16
end if

if used _isLval
_isLval:
	push rbp
	mov rbp,rsp
	sub rsp,L376
	movsxd rax,dword [_vk]
	cmp rax,1
	setge al
	movzx rax,al
	test rax,rax
	je L377
	movsxd rax,dword [_vk]
	cmp rax,3
	setle al
	movzx rax,al
	test rax,rax
L377:
	setne al
	movzx rax,al
	leave
	ret
	xor eax,eax
	leave
	ret
L376 = 0
end if

if used _varLoad
_varLoad:
	push rbp
	mov rbp,rsp
	sub rsp,L378
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
l_k_16 = -16
	mov qword [rbp+l_k_16],rsi
l_off_24 = -24
	mov qword [rbp+l_off_24],rdx
l_r_32 = -32
	mov qword [rbp+l_r_32],rcx
l_s_40 = -40
	movsxd rax,dword [rbp+l_t_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_s_40],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	lea rax,[L379]
	postpone { L379: db 9,37,115,32,37,115,44,37,115,32,0 }
	push rax
	movsxd rax,dword [rbp+l_s_40]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _loadOp
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_r_32]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	movsxd rax,dword [rbp+l_s_40]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeName
	mov rsp,[rsp+8]
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	movsxd rax,dword [rbp+l_k_16]
	push rax
	mov rax,qword [rbp+l_off_24]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printMem
	mov rsp,[rsp+8]
	lea rax,[L380]
	postpone { L380: db 10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L378 = 48
end if

if used _varStore
_varStore:
	push rbp
	mov rbp,rsp
	sub rsp,L381
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
l_k_16 = -16
	mov qword [rbp+l_k_16],rsi
l_off_24 = -24
	mov qword [rbp+l_off_24],rdx
l_s_32 = -32
	movsxd rax,dword [rbp+l_t_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_s_32],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	lea rax,[L382]
	postpone { L382: db 9,109,111,118,32,37,115,32,0 }
	push rax
	movsxd rax,dword [rbp+l_s_32]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeName
	mov rsp,[rsp+8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	movsxd rax,dword [rbp+l_k_16]
	push rax
	mov rax,qword [rbp+l_off_24]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printMem
	mov rsp,[rsp+8]
	lea rax,[L383]
	postpone { L383: db 44,37,115,10,0 }
	push rax
	movsxd rax,dword [rbp+l_s_32]
	cmp rax,1
	jne L384
	lea rax,[L386]
	postpone { L386: db 97,108,0 }
	jmp L385
L384:
	movsxd rax,dword [rbp+l_s_32]
	cmp rax,4
	jne L387
	lea rax,[L389]
	postpone { L389: db 101,97,120,0 }
	jmp L388
L387:
	lea rax,[L390]
	postpone { L390: db 114,97,120,0 }
L388:
L385:
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L381 = 32
end if

if used _leaVar
_leaVar:
	push rbp
	mov rbp,rsp
	sub rsp,L391
l_r_8 = -8
	mov qword [rbp+l_r_8],rdi
l_k_16 = -16
	mov qword [rbp+l_k_16],rsi
l_off_24 = -24
	mov qword [rbp+l_off_24],rdx
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	lea rax,[L392]
	postpone { L392: db 9,108,101,97,32,37,115,44,0 }
	push rax
	movsxd rax,dword [rbp+l_r_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	movsxd rax,dword [rbp+l_k_16]
	push rax
	mov rax,qword [rbp+l_off_24]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printMem
	mov rsp,[rsp+8]
	lea rax,[L393]
	postpone { L393: db 10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	xor eax,eax
	leave
	ret
L391 = 32
end if

if used _toRcx
_toRcx:
	push rbp
	mov rbp,rsp
	sub rsp,L394
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L395
	mov eax,1
	push rax
	mov rax,qword [_vVal]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movImm
	mov rsp,[rsp+8]
	jmp L396
L395:
	movsxd rax,dword [_ty]
	push rax
	movsxd rax,dword [_vk]
	push rax
	mov rax,qword [_vVal]
	push rax
	mov eax,1
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _varLoad
	mov rsp,[rsp+8]
L396:
	mov eax,0
	mov dword [_vk],eax
	xor eax,eax
	leave
	ret
L394 = 0
end if

if used _toAddr
_toAddr:
	push rbp
	mov rbp,rsp
	sub rsp,L397
	movsxd rax,dword [_vk]
	cmp rax,2
	sete al
	movzx rax,al
	test rax,rax
	jne L399
	movsxd rax,dword [_vk]
	cmp rax,3
	sete al
	movzx rax,al
	test rax,rax
L399:
	je L398
	mov eax,0
	push rax
	movsxd rax,dword [_vk]
	push rax
	mov rax,qword [_vVal]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _leaVar
	mov rsp,[rsp+8]
L398:
	mov eax,1
	mov dword [_vk],eax
	xor eax,eax
	leave
	ret
L397 = 0
end if

if used _rv
_rv:
	push rbp
	mov rbp,rsp
	sub rsp,L400
	movsxd rax,dword [_vk]
	cmp rax,1
	jne L401
	movsxd rax,dword [_ty]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _load
	mov rsp,[rsp+8]
	jmp L402
L401:
	movsxd rax,dword [_vk]
	cmp rax,2
	sete al
	movzx rax,al
	test rax,rax
	jne L404
	movsxd rax,dword [_vk]
	cmp rax,3
	sete al
	movzx rax,al
	test rax,rax
L404:
	je L403
	movsxd rax,dword [_ty]
	push rax
	movsxd rax,dword [_vk]
	push rax
	mov rax,qword [_vVal]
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
	call _varLoad
	mov rsp,[rsp+8]
	jmp L405
L403:
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L406
	mov eax,0
	push rax
	mov rax,qword [_vVal]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movImm
	mov rsp,[rsp+8]
	jmp L407
L406:
	movsxd rax,dword [_vk]
	cmp rax,5
	jne L408
	mov rax,qword [_vVal]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _setcc
	mov rsp,[rsp+8]
	mov eax,2
	mov dword [_ty],eax
L408:
L407:
L405:
L402:
	mov eax,0
	mov dword [_vk],eax
	xor eax,eax
	leave
	ret
L400 = 0
end if

if used _jz
_jz:
	push rbp
	mov rbp,rsp
	sub rsp,L409
l_n_8 = -8
	mov qword [rbp+l_n_8],rdi
	movsxd rax,dword [_vk]
	cmp rax,5
	jne L410
	mov rax,qword [_vVal]
	xor rax,1
	push rax
	movsxd rax,dword [rbp+l_n_8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jcc
	mov rsp,[rsp+8]
	jmp L411
L410:
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L412
	mov rax,qword [_vVal]
	cmp rax,0
	jne L413
	movsxd rax,dword [rbp+l_n_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
L413:
	jmp L414
L412:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _cmp0
	mov rsp,[rsp+8]
	mov eax,132
	push rax
	movsxd rax,dword [rbp+l_n_8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jcc
	mov rsp,[rsp+8]
L414:
L411:
	mov eax,0
	mov dword [_vk],eax
	xor eax,eax
	leave
	ret
L409 = 16
end if

if used _log2Exact
_log2Exact:
	push rbp
	mov rbp,rsp
	sub rsp,L415
l_v_8 = -8
	mov qword [rbp+l_v_8],rdi
l_k_16 = -16
	mov eax,0
	mov dword [rbp+l_k_16],eax
L416:
	movsxd rax,dword [rbp+l_k_16]
	cmp rax,31
	jge L417
	jmp L419
L418:
	movsxd rax,dword [rbp+l_k_16]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_k_16],eax
	mov rax,rcx
	jmp L416
L419:
	mov eax,1
	movsxd rcx,dword [rbp+l_k_16]
	shl rax,cl
	mov rcx,rax
	mov rax,qword [rbp+l_v_8]
	cmp rax,rcx
	jne L420
	movsxd rax,dword [rbp+l_k_16]
	leave
	ret
L420:
	jmp L418
L417:
	mov rax,-1
	leave
	ret
	xor eax,eax
	leave
	ret
L415 = 16
end if

if used _fold
_fold:
	push rbp
	mov rbp,rsp
	sub rsp,L421
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
l_a_16 = -16
	mov qword [rbp+l_a_16],rsi
l_b_24 = -24
	mov qword [rbp+l_b_24],rdx
l_r_32 = -32
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,43
	jne L422
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	add rax,rcx
	mov qword [rbp+l_r_32],rax
	jmp L423
L422:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,45
	jne L424
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	sub rax,rcx
	mov qword [rbp+l_r_32],rax
	jmp L425
L424:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,42
	jne L426
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	imul rax,rcx
	mov qword [rbp+l_r_32],rax
	jmp L427
L426:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,47
	sete al
	movzx rax,al
	test rax,rax
	je L429
	mov rax,qword [rbp+l_b_24]
	cmp rax,0
	setne al
	movzx rax,al
	test rax,rax
L429:
	je L428
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cqo
	idiv rcx
	mov qword [rbp+l_r_32],rax
	jmp L430
L428:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,37
	sete al
	movzx rax,al
	test rax,rax
	je L432
	mov rax,qword [rbp+l_b_24]
	cmp rax,0
	setne al
	movzx rax,al
	test rax,rax
L432:
	je L431
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cqo
	idiv rcx
	mov rax,rdx
	mov qword [rbp+l_r_32],rax
	jmp L433
L431:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,38
	jne L434
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	and rax,rcx
	mov qword [rbp+l_r_32],rax
	jmp L435
L434:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,124
	jne L436
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	or rax,rcx
	mov qword [rbp+l_r_32],rax
	jmp L437
L436:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,94
	jne L438
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	xor rax,rcx
	mov qword [rbp+l_r_32],rax
	jmp L439
L438:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,151
	sete al
	movzx rax,al
	test rax,rax
	je L441
	mov rax,qword [rbp+l_b_24]
	cmp rax,0
	setge al
	movzx rax,al
	test rax,rax
L441:
	setne al
	movzx rax,al
	test rax,rax
	je L442
	mov rax,qword [rbp+l_b_24]
	cmp rax,32
	setl al
	movzx rax,al
	test rax,rax
L442:
	je L440
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	shl rax,cl
	mov qword [rbp+l_r_32],rax
	jmp L443
L440:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,152
	sete al
	movzx rax,al
	test rax,rax
	je L445
	mov rax,qword [rbp+l_b_24]
	cmp rax,0
	setge al
	movzx rax,al
	test rax,rax
L445:
	setne al
	movzx rax,al
	test rax,rax
	je L446
	mov rax,qword [rbp+l_b_24]
	cmp rax,32
	setl al
	movzx rax,al
	test rax,rax
L446:
	je L444
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	sar rax,cl
	mov qword [rbp+l_r_32],rax
	jmp L447
L444:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,60
	jne L448
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cmp rax,rcx
	setl al
	movzx rax,al
	mov qword [rbp+l_r_32],rax
	jmp L449
L448:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,62
	jne L450
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cmp rax,rcx
	setg al
	movzx rax,al
	mov qword [rbp+l_r_32],rax
	jmp L451
L450:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,147
	jne L452
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cmp rax,rcx
	setle al
	movzx rax,al
	mov qword [rbp+l_r_32],rax
	jmp L453
L452:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,148
	jne L454
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cmp rax,rcx
	setge al
	movzx rax,al
	mov qword [rbp+l_r_32],rax
	jmp L455
L454:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,145
	jne L456
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cmp rax,rcx
	sete al
	movzx rax,al
	mov qword [rbp+l_r_32],rax
	jmp L457
L456:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,146
	jne L458
	mov rax,qword [rbp+l_a_16]
	mov rcx,qword [rbp+l_b_24]
	cmp rax,rcx
	setne al
	movzx rax,al
	mov qword [rbp+l_r_32],rax
	jmp L459
L458:
	mov eax,0
	leave
	ret
L459:
L457:
L455:
L453:
L451:
L449:
L447:
L443:
L439:
L437:
L435:
L433:
L430:
L427:
L425:
L423:
	mov rax,qword [rbp+l_r_32]
	movsxd rax,eax
	mov rcx,rax
	mov rax,qword [rbp+l_r_32]
	cmp rax,rcx
	je L460
	mov eax,0
	leave
	ret
L460:
	mov eax,4
	mov dword [_vk],eax
	mov rax,qword [rbp+l_r_32]
	mov qword [_vVal],rax
	mov eax,1
	leave
	ret
	xor eax,eax
	leave
	ret
L421 = 32
end if

if used _divide
_divide:
	push rbp
	mov rbp,rsp
	sub rsp,L461
	lea rax,[L462]
	postpone { L462: db 99,113,111,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	lea rax,[L463]
	postpone { L463: db 105,100,105,118,32,114,99,120,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L461 = 0
end if

if used _arith
_arith:
	push rbp
	mov rbp,rsp
	sub rsp,L464
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
l_lt_16 = -16
	mov qword [rbp+l_lt_16],rsi
l_rt_24 = -24
	mov qword [rbp+l_rt_24],rdx
l_imm_32 = -32
	mov qword [rbp+l_imm_32],rcx
l_iv_40 = -40
	mov qword [rbp+l_iv_40],r8
l_cc_48 = -48
	mov eax,133
	mov dword [rbp+l_cc_48],eax
l_k_56 = -56
	movsxd rax,dword [rbp+l_lt_16]
	cmp rax,3
	sete al
	movzx rax,al
	test rax,rax
	jne L465
	movsxd rax,dword [rbp+l_rt_24]
	cmp rax,3
	sete al
	movzx rax,al
	test rax,rax
L465:
	je L466
	mov eax,3
	jmp L467
L466:
	mov eax,2
L467:
	mov dword [_ty],eax
	mov eax,0
	mov dword [_vk],eax
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,43
	sete al
	movzx rax,al
	test rax,rax
	jne L469
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,45
	sete al
	movzx rax,al
	test rax,rax
L469:
	je L468
	movsxd rax,dword [rbp+l_lt_16]
	cmp rax,8
	setge al
	movzx rax,al
	test rax,rax
	je L471
	movsxd rax,dword [rbp+l_rt_24]
	cmp rax,8
	setl al
	movzx rax,al
	test rax,rax
L471:
	je L470
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
	je L472
	movsxd rax,dword [rbp+l_lt_16]
	sub rax,8
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov rcx,rax
	mov rax,qword [rbp+l_iv_40]
	imul rax,rcx
	mov qword [rbp+l_iv_40],rax
	jmp L473
L472:
	mov eax,1
	push rax
	movsxd rax,dword [rbp+l_lt_16]
	sub rax,8
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _scaleReg
	mov rsp,[rsp+8]
L473:
	movsxd rax,dword [rbp+l_lt_16]
	mov dword [_ty],eax
	jmp L474
L470:
	movsxd rax,dword [rbp+l_lt_16]
	cmp rax,8
	setl al
	movzx rax,al
	test rax,rax
	je L476
	movsxd rax,dword [rbp+l_rt_24]
	cmp rax,8
	setge al
	movzx rax,al
	test rax,rax
L476:
	setne al
	movzx rax,al
	test rax,rax
	je L477
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,43
	sete al
	movzx rax,al
	test rax,rax
L477:
	je L475
	mov eax,0
	push rax
	movsxd rax,dword [rbp+l_rt_24]
	sub rax,8
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _scaleReg
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_rt_24]
	mov dword [_ty],eax
	jmp L478
L475:
	movsxd rax,dword [rbp+l_lt_16]
	cmp rax,8
	setge al
	movzx rax,al
	test rax,rax
	je L480
	movsxd rax,dword [rbp+l_rt_24]
	cmp rax,8
	setge al
	movzx rax,al
	test rax,rax
L480:
	setne al
	movzx rax,al
	test rax,rax
	je L481
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,45
	sete al
	movzx rax,al
	test rax,rax
L481:
	je L479
	lea rax,[L482]
	postpone { L482: db 115,117,98,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _alu
	mov rsp,[rsp+8]
	mov eax,1
	push rax
	movsxd rax,dword [rbp+l_lt_16]
	sub rax,8
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movImm
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _divide
	mov rsp,[rsp+8]
	mov eax,3
	mov dword [_ty],eax
	leave
	ret
L479:
L478:
L474:
L468:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,60
	jne L483
	mov eax,140
	mov dword [rbp+l_cc_48],eax
	jmp L484
L483:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,62
	jne L485
	mov eax,143
	mov dword [rbp+l_cc_48],eax
	jmp L486
L485:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,147
	jne L487
	mov eax,142
	mov dword [rbp+l_cc_48],eax
	jmp L488
L487:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,148
	jne L489
	mov eax,141
	mov dword [rbp+l_cc_48],eax
	jmp L490
L489:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,145
	jne L491
	mov eax,132
	mov dword [rbp+l_cc_48],eax
L491:
L490:
L488:
L486:
L484:
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
	je L493
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,47
	sete al
	movzx rax,al
	test rax,rax
	jne L494
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,37
	sete al
	movzx rax,al
	test rax,rax
L494:
	setne al
	movzx rax,al
	test rax,rax
L493:
	je L492
	mov eax,1
	push rax
	mov rax,qword [rbp+l_iv_40]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movImm
	mov rsp,[rsp+8]
	mov eax,0
	mov dword [rbp+l_imm_32],eax
L492:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,43
	sete al
	movzx rax,al
	test rax,rax
	jne L496
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,45
	sete al
	movzx rax,al
	test rax,rax
L496:
	setne al
	movzx rax,al
	test rax,rax
	jne L497
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,38
	sete al
	movzx rax,al
	test rax,rax
L497:
	setne al
	movzx rax,al
	test rax,rax
	jne L498
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,124
	sete al
	movzx rax,al
	test rax,rax
L498:
	setne al
	movzx rax,al
	test rax,rax
	jne L499
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,94
	sete al
	movzx rax,al
	test rax,rax
L499:
	je L495
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
	je L500
	movsxd rax,dword [rbp+l_op_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluName
	mov rsp,[rsp+8]
	push rax
	mov rax,qword [rbp+l_iv_40]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluImm
	mov rsp,[rsp+8]
	jmp L501
L500:
	movsxd rax,dword [rbp+l_op_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluName
	mov rsp,[rsp+8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _alu
	mov rsp,[rsp+8]
L501:
	jmp L502
L495:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,42
	jne L503
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
	je L504
	mov rax,qword [rbp+l_iv_40]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _log2Exact
	mov rsp,[rsp+8]
	movsxd rax,eax
	jmp L505
L504:
	mov rax,-1
L505:
	mov dword [rbp+l_k_56],eax
	movsxd rax,dword [rbp+l_k_56]
	cmp rax,0
	jle L506
	lea rax,[L507]
	postpone { L507: db 115,104,108,32,114,97,120,44,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_k_56]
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
	call _lst
	mov rsp,[rsp+8]
	jmp L508
L506:
	movsxd rax,dword [rbp+l_k_56]
	cmp rax,0
	setl al
	movzx rax,al
	test rax,rax
	je L510
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
L510:
	je L509
	lea rax,[L511]
	postpone { L511: db 105,109,117,108,32,114,97,120,44,114,97,120,44,37,100,0 }
	push rax
	mov rax,qword [rbp+l_iv_40]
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
	call _lst
	mov rsp,[rsp+8]
	jmp L512
L509:
	movsxd rax,dword [rbp+l_k_56]
	cmp rax,0
	jge L513
	lea rax,[L514]
	postpone { L514: db 105,109,117,108,32,114,97,120,44,114,99,120,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
L513:
L512:
L508:
	jmp L515
L503:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,47
	sete al
	movzx rax,al
	test rax,rax
	jne L517
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,37
	sete al
	movzx rax,al
	test rax,rax
L517:
	je L516
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _divide
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,37
	jne L518
	mov eax,0
	push rax
	mov eax,2
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
L518:
	jmp L519
L516:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,151
	sete al
	movzx rax,al
	test rax,rax
	jne L521
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,152
	sete al
	movzx rax,al
	test rax,rax
L521:
	je L520
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
	je L522
	lea rax,[L523]
	postpone { L523: db 37,115,32,114,97,120,44,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,151
	jne L524
	lea rax,[L526]
	postpone { L526: db 115,104,108,0 }
	jmp L525
L524:
	lea rax,[L527]
	postpone { L527: db 115,97,114,0 }
L525:
	push rax
	mov rax,qword [rbp+l_iv_40]
	and rax,63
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
	call _lst
	mov rsp,[rsp+8]
	jmp L528
L522:
	lea rax,[L529]
	postpone { L529: db 37,115,32,114,97,120,44,99,108,0 }
	push rax
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,151
	jne L530
	lea rax,[L532]
	postpone { L532: db 115,104,108,0 }
	jmp L531
L530:
	lea rax,[L533]
	postpone { L533: db 115,97,114,0 }
L531:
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
	call _lst
	mov rsp,[rsp+8]
L528:
	jmp L534
L520:
	movsxd rax,dword [rbp+l_imm_32]
	test rax,rax
	je L535
	lea rax,[L536]
	postpone { L536: db 99,109,112,0 }
	push rax
	mov rax,qword [rbp+l_iv_40]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluImm
	mov rsp,[rsp+8]
	jmp L537
L535:
	lea rax,[L538]
	postpone { L538: db 99,109,112,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _alu
	mov rsp,[rsp+8]
L537:
	mov eax,5
	mov dword [_vk],eax
	movsxd rax,dword [rbp+l_cc_48]
	mov qword [_vVal],rax
	mov eax,2
	mov dword [_ty],eax
L534:
L519:
L515:
L502:
	xor eax,eax
	leave
	ret
L464 = 64
end if

if used _rightOp
_rightOp:
	push rbp
	mov rbp,rsp
	sub rsp,L539
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
l_lt_16 = -16
	mov qword [rbp+l_lt_16],rsi
l_rt_24 = -24
	mov qword [rbp+l_rt_24],rdx
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L540
	movsxd rax,dword [rbp+l_op_8]
	push rax
	movsxd rax,dword [rbp+l_lt_16]
	push rax
	movsxd rax,dword [rbp+l_rt_24]
	push rax
	mov eax,1
	push rax
	mov rax,qword [_vVal]
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
	jmp L541
L540:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _toRcx
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	push rax
	movsxd rax,dword [rbp+l_lt_16]
	push rax
	movsxd rax,dword [rbp+l_rt_24]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
L541:
	xor eax,eax
	leave
	ret
L539 = 32
end if

if used _prec
_prec:
	push rbp
	mov rbp,rsp
	sub rsp,L542
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,150
	jne L543
	mov eax,1
	leave
	ret
L543:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,149
	jne L544
	mov eax,2
	leave
	ret
L544:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,124
	jne L545
	mov eax,3
	leave
	ret
L545:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,94
	jne L546
	mov eax,4
	leave
	ret
L546:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,38
	jne L547
	mov eax,5
	leave
	ret
L547:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,145
	sete al
	movzx rax,al
	test rax,rax
	jne L549
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,146
	sete al
	movzx rax,al
	test rax,rax
L549:
	je L548
	mov eax,6
	leave
	ret
L548:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,60
	sete al
	movzx rax,al
	test rax,rax
	jne L551
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,62
	sete al
	movzx rax,al
	test rax,rax
L551:
	setne al
	movzx rax,al
	test rax,rax
	jne L552
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,147
	sete al
	movzx rax,al
	test rax,rax
L552:
	setne al
	movzx rax,al
	test rax,rax
	jne L553
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,148
	sete al
	movzx rax,al
	test rax,rax
L553:
	je L550
	mov eax,7
	leave
	ret
L550:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,151
	sete al
	movzx rax,al
	test rax,rax
	jne L555
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,152
	sete al
	movzx rax,al
	test rax,rax
L555:
	je L554
	mov eax,8
	leave
	ret
L554:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,43
	sete al
	movzx rax,al
	test rax,rax
	jne L557
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,45
	sete al
	movzx rax,al
	test rax,rax
L557:
	je L556
	mov eax,9
	leave
	ret
L556:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,42
	sete al
	movzx rax,al
	test rax,rax
	jne L559
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,47
	sete al
	movzx rax,al
	test rax,rax
L559:
	setne al
	movzx rax,al
	test rax,rax
	jne L560
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,37
	sete al
	movzx rax,al
	test rax,rax
L560:
	je L558
	mov eax,10
	leave
	ret
L558:
	mov eax,0
	leave
	ret
	xor eax,eax
	leave
	ret
L542 = 16
end if

if used _signExt
_signExt:
	push rbp
	mov rbp,rsp
	sub rsp,L561
l_t_8 = -8
	mov qword [rbp+l_t_8],rdi
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,1
	jne L562
	lea rax,[L563]
	postpone { L563: db 109,111,118,115,120,32,114,97,120,44,97,108,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	jmp L564
L562:
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,2
	jne L565
	lea rax,[L566]
	postpone { L566: db 109,111,118,115,120,100,32,114,97,120,44,101,97,120,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
L565:
L564:
	xor eax,eax
	leave
	ret
L561 = 16
end if

if used _call
_call:
	push rbp
	mov rbp,rsp
	sub rsp,L567
l_id_8 = -8
	mov qword [rbp+l_id_8],rdi
l_n_16 = -16
	mov eax,0
	mov dword [rbp+l_n_16],eax
l_rt_24 = -24
	movsxd rax,dword [rbp+l_id_8]
	cmp rax,0
	jge L568
	lea rax,[L569]
	postpone { L569: db 99,97,108,108,32,116,111,32,117,110,100,101,99,108,97,114,101,100,32,102,117,110,99,116,105,111,110,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L568:
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,4
	je L570
	lea rax,[L571]
	postpone { L571: db 110,111,116,32,97,32,102,117,110,99,116,105,111,110,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L570:
	lea rax,[_symType]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	mov dword [rbp+l_rt_24],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
L572:
	movsxd rax,dword [_tok]
	cmp rax,41
	je L573
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_n_16]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_16],eax
	mov rax,rcx
	movsxd rax,dword [_tok]
	cmp rax,44
	jne L576
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L577
L576:
	jmp L573
L577:
	jmp L572
L573:
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_n_16]
	cmp rax,6
	jle L578
	lea rax,[L579]
	postpone { L579: db 116,111,111,32,109,97,110,121,32,97,114,103,117,109,101,110,116,115,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L578:
L580:
	movsxd rax,dword [rbp+l_n_16]
	cmp rax,0
	jle L581
	movsxd rax,dword [rbp+l_n_16]
	mov rcx,rax
	add rax,-1
	mov dword [rbp+l_n_16],eax
	mov rax,rcx
	lea rax,[_argRegs]
	movsxd rcx,dword [rbp+l_n_16]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _popR
	mov rsp,[rsp+8]
	jmp L580
L581:
	lea rax,[L584]
	postpone { L584: db 120,111,114,32,101,97,120,44,101,97,120,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	mov eax,4
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushR
	mov rsp,[rsp+8]
	lea rax,[L585]
	postpone { L585: db 112,117,115,104,32,113,119,111,114,100,32,91,114,115,112,93,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	lea rax,[L586]
	postpone { L586: db 97,110,100,32,114,115,112,44,45,49,54,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	lea rax,[L587]
	postpone { L587: db 99,97,108,108,32,95,37,115,0 }
	push rax
	lea rax,[_symName]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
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
	call _lst
	mov rsp,[rsp+8]
	lea rax,[L588]
	postpone { L588: db 109,111,118,32,114,115,112,44,91,114,115,112,43,56,93,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_rt_24]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _signExt
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_rt_24]
	mov dword [_ty],eax
	mov eax,0
	mov dword [_vk],eax
	xor eax,eax
	leave
	ret
L567 = 32
end if

if used _primary
_primary:
	push rbp
	mov rbp,rsp
	sub rsp,L589
l_id_8 = -8
l_n_16 = -16
l_i_24 = -24
	movsxd rax,dword [_tok]
	cmp rax,129
	jne L590
	mov eax,4
	mov dword [_vk],eax
	movsxd rax,dword [_tokVal]
	mov qword [_vVal],rax
	mov eax,2
	mov dword [_ty],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L591
L590:
	movsxd rax,dword [_tok]
	cmp rax,131
	jne L592
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _flushPush
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_n_16],eax
	lea rax,[L593]
	postpone { L593: db 9,108,101,97,32,114,97,120,44,91,76,37,100,93,10,9,112,111,115,116,112,111,110,101,32,123,32,76,37,100,58,32,100,98,32,0 }
	push rax
	movsxd rax,dword [rbp+l_n_16]
	push rax
	movsxd rax,dword [rbp+l_n_16]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,0
	mov dword [rbp+l_i_24],eax
L594:
	movsxd rax,dword [rbp+l_i_24]
	movsxd rcx,dword [_tokLen]
	cmp rax,rcx
	jge L595
	jmp L597
L596:
	movsxd rax,dword [rbp+l_i_24]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_i_24],eax
	mov rax,rcx
	jmp L594
L597:
	lea rax,[L598]
	postpone { L598: db 37,100,44,0 }
	push rax
	lea rax,[_strBuf]
	movsxd rcx,dword [rbp+l_i_24]
	lea rax,[rax+rcx*1]
	movsx rax,byte [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	jmp L596
L595:
	lea rax,[L599]
	postpone { L599: db 48,32,125,10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,9
	mov dword [_ty],eax
	mov eax,0
	mov dword [_vk],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L600
L592:
	movsxd rax,dword [_tok]
	cmp rax,144
	jne L601
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,40
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _baseType
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stars
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_n_16],eax
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	mov eax,4
	mov dword [_vk],eax
	movsxd rax,dword [rbp+l_n_16]
	mov qword [_vVal],rax
	mov eax,3
	mov dword [_ty],eax
	jmp L602
L601:
	movsxd rax,dword [_tok]
	cmp rax,130
	jne L603
	lea rax,[_tokName]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lookup
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_8],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	cmp rax,40
	jne L604
	movsxd rax,dword [rbp+l_id_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _call
	mov rsp,[rsp+8]
	jmp L605
L604:
	movsxd rax,dword [rbp+l_id_8]
	cmp rax,0
	jge L606
	lea rax,[L607]
	postpone { L607: db 117,110,100,101,102,105,110,101,100,32,105,100,101,110,116,105,102,105,101,114,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
	jmp L608
L606:
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,3
	jne L609
	mov eax,4
	mov dword [_vk],eax
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	mov qword [_vVal],rax
	mov eax,2
	mov dword [_ty],eax
	jmp L610
L609:
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,4
	jne L611
	lea rax,[L612]
	postpone { L612: db 102,117,110,99,116,105,111,110,32,117,115,101,100,32,97,115,32,97,32,118,97,108,117,101,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
	jmp L613
L611:
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,2
	jne L614
	mov eax,2
	jmp L615
L614:
	mov eax,3
L615:
	mov dword [_vk],eax
	movsxd rax,dword [_vk]
	cmp rax,2
	jne L616
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	jmp L617
L616:
	movsxd rax,dword [rbp+l_id_8]
L617:
	mov qword [_vVal],rax
	lea rax,[_symType]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	mov dword [_ty],eax
	lea rax,[_symArr]
	movsxd rcx,dword [rbp+l_id_8]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	test rax,rax
	je L618
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _toAddr
	mov rsp,[rsp+8]
	mov eax,0
	mov dword [_vk],eax
	movsxd rax,dword [_ty]
	add rax,8
	mov dword [_ty],eax
L618:
L613:
L610:
L608:
L605:
	jmp L619
L603:
	lea rax,[L620]
	postpone { L620: db 115,121,110,116,97,120,32,101,114,114,111,114,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L619:
L602:
L600:
L591:
	xor eax,eax
	leave
	ret
L589 = 32
end if

if used _incDec
_incDec:
	push rbp
	mov rbp,rsp
	sub rsp,L621
l_op_8 = -8
	mov qword [rbp+l_op_8],rdi
l_post_16 = -16
	mov qword [rbp+l_post_16],rsi
l_t_24 = -24
	movsxd rax,dword [_ty]
	mov dword [rbp+l_t_24],eax
l_k_32 = -32
	movsxd rax,dword [_vk]
	mov dword [rbp+l_k_32],eax
l_d_40 = -40
	mov eax,1
	mov dword [rbp+l_d_40],eax
l_off_48 = -48
	mov rax,qword [_vVal]
	mov qword [rbp+l_off_48],rax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isLval
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	jne L622
	lea rax,[L623]
	postpone { L623: db 108,118,97,108,117,101,32,114,101,113,117,105,114,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L622:
	movsxd rax,dword [rbp+l_t_24]
	cmp rax,8
	jl L624
	movsxd rax,dword [rbp+l_t_24]
	sub rax,8
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_d_40],eax
L624:
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,154
	jne L625
	movsxd rax,dword [rbp+l_d_40]
	neg rax
	mov dword [rbp+l_d_40],eax
L625:
	movsxd rax,dword [rbp+l_k_32]
	cmp rax,1
	jne L626
	mov eax,2
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_24]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _load
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_post_16]
	test rax,rax
	je L627
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushR
	mov rsp,[rsp+8]
L627:
	lea rax,[L628]
	postpone { L628: db 97,100,100,0 }
	push rax
	movsxd rax,dword [rbp+l_d_40]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluImm
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_24]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _store
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_post_16]
	test rax,rax
	je L629
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _popR
	mov rsp,[rsp+8]
L629:
	jmp L630
L626:
	movsxd rax,dword [rbp+l_t_24]
	push rax
	movsxd rax,dword [rbp+l_k_32]
	push rax
	mov rax,qword [rbp+l_off_48]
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
	call _varLoad
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_post_16]
	test rax,rax
	je L631
	mov eax,1
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
L631:
	lea rax,[L632]
	postpone { L632: db 97,100,100,0 }
	push rax
	movsxd rax,dword [rbp+l_d_40]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluImm
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_24]
	push rax
	movsxd rax,dword [rbp+l_k_32]
	push rax
	mov rax,qword [rbp+l_off_48]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _varStore
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_post_16]
	test rax,rax
	je L633
	mov eax,0
	push rax
	mov eax,1
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
L633:
L630:
	mov eax,0
	mov dword [_vk],eax
	movsxd rax,dword [rbp+l_t_24]
	mov dword [_ty],eax
	xor eax,eax
	leave
	ret
L621 = 48
end if

if used _postfixOps
_postfixOps:
	push rbp
	mov rbp,rsp
	sub rsp,L634
l_t_8 = -8
l_sz_16 = -16
L635:
	movsxd rax,dword [_tok]
	cmp rax,91
	jne L639
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [_ty]
	mov dword [rbp+l_t_8],eax
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,8
	jge L640
	lea rax,[L641]
	postpone { L641: db 115,117,98,115,99,114,105,112,116,32,111,102,32,110,111,110,45,112,111,105,110,116,101,114,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L640:
	movsxd rax,dword [rbp+l_t_8]
	sub rax,8
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_sz_16],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushLater
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	movsxd rax,dword [_owed]
	test rax,rax
	je L643
	movsxd rax,dword [_vk]
	cmp rax,4
	sete al
	movzx rax,al
	test rax,rax
L643:
	je L642
	mov eax,0
	mov dword [_owed],eax
	mov rax,qword [_vVal]
	cmp rax,0
	je L644
	lea rax,[L645]
	postpone { L645: db 97,100,100,0 }
	push rax
	mov rax,qword [_vVal]
	movsxd rcx,dword [rbp+l_sz_16]
	imul rax,rcx
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _aluImm
	mov rsp,[rsp+8]
L644:
	jmp L646
L642:
	movsxd rax,dword [_owed]
	test rax,rax
	je L648
	movsxd rax,dword [_vk]
	cmp rax,2
	setge al
	movzx rax,al
	test rax,rax
L648:
	setne al
	movzx rax,al
	test rax,rax
	je L649
	movsxd rax,dword [_vk]
	cmp rax,3
	setle al
	movzx rax,al
	test rax,rax
L649:
	je L647
	mov eax,0
	mov dword [_owed],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _toRcx
	mov rsp,[rsp+8]
	jmp L650
L647:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	mov eax,1
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _popR
	mov rsp,[rsp+8]
L650:
	lea rax,[L651]
	postpone { L651: db 108,101,97,32,114,97,120,44,91,114,97,120,43,114,99,120,42,37,100,93,0 }
	push rax
	movsxd rax,dword [rbp+l_sz_16]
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
	call _lst
	mov rsp,[rsp+8]
L646:
	mov eax,93
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	sub rax,8
	mov dword [_ty],eax
	mov eax,1
	mov dword [_vk],eax
	jmp L652
L639:
	movsxd rax,dword [_tok]
	cmp rax,153
	sete al
	movzx rax,al
	test rax,rax
	jne L654
	movsxd rax,dword [_tok]
	cmp rax,154
	sete al
	movzx rax,al
	test rax,rax
L654:
	je L653
	movsxd rax,dword [_tok]
	mov dword [rbp+l_t_8],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	push rax
	mov eax,1
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _incDec
	mov rsp,[rsp+8]
	jmp L655
L653:
	jmp L636
L655:
L652:
	jmp L635
L636:
	xor eax,eax
	leave
	ret
L634 = 16
end if

if used _unary
_unary:
	push rbp
	mov rbp,rsp
	sub rsp,L656
l_t_8 = -8
	movsxd rax,dword [_tok]
	cmp rax,45
	sete al
	movzx rax,al
	test rax,rax
	jne L658
	movsxd rax,dword [_tok]
	cmp rax,33
	sete al
	movzx rax,al
	test rax,rax
L658:
	setne al
	movzx rax,al
	test rax,rax
	jne L659
	movsxd rax,dword [_tok]
	cmp rax,126
	sete al
	movzx rax,al
	test rax,rax
L659:
	je L657
	movsxd rax,dword [_tok]
	mov dword [rbp+l_t_8],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _unary
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,33
	jne L660
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L661
	mov rax,qword [_vVal]
	cmp rax,0
	sete al
	movzx rax,al
	mov qword [_vVal],rax
	jmp L662
L661:
	movsxd rax,dword [_vk]
	cmp rax,5
	jne L663
	mov rax,qword [_vVal]
	xor rax,1
	mov qword [_vVal],rax
	jmp L664
L663:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _cmp0
	mov rsp,[rsp+8]
	mov eax,5
	mov dword [_vk],eax
	mov eax,132
	mov qword [_vVal],rax
L664:
L662:
	mov eax,2
	mov dword [_ty],eax
	jmp L665
L660:
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L666
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,45
	jne L667
	mov rax,qword [_vVal]
	neg rax
	jmp L668
L667:
	mov rax,qword [_vVal]
	not rax
L668:
	mov qword [_vVal],rax
	jmp L669
L666:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	cmp rax,45
	jne L670
	lea rax,[L672]
	postpone { L672: db 110,101,103,32,114,97,120,0 }
	jmp L671
L670:
	lea rax,[L673]
	postpone { L673: db 110,111,116,32,114,97,120,0 }
L671:
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
L669:
L665:
	jmp L674
L657:
	movsxd rax,dword [_tok]
	cmp rax,42
	jne L675
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _unary
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [_ty]
	cmp rax,8
	jge L676
	lea rax,[L677]
	postpone { L677: db 100,101,114,101,102,101,114,101,110,99,101,32,111,102,32,110,111,110,45,112,111,105,110,116,101,114,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L676:
	movsxd rax,dword [_ty]
	sub rax,8
	mov dword [_ty],eax
	mov eax,1
	mov dword [_vk],eax
	jmp L678
L675:
	movsxd rax,dword [_tok]
	cmp rax,38
	jne L679
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _unary
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isLval
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	jne L680
	lea rax,[L681]
	postpone { L681: db 99,97,110,110,111,116,32,116,97,107,101,32,97,100,100,114,101,115,115,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L680:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _toAddr
	mov rsp,[rsp+8]
	mov eax,0
	mov dword [_vk],eax
	movsxd rax,dword [_ty]
	add rax,8
	mov dword [_ty],eax
	jmp L682
L679:
	movsxd rax,dword [_tok]
	cmp rax,153
	sete al
	movzx rax,al
	test rax,rax
	jne L684
	movsxd rax,dword [_tok]
	cmp rax,154
	sete al
	movzx rax,al
	test rax,rax
L684:
	je L683
	movsxd rax,dword [_tok]
	mov dword [rbp+l_t_8],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _unary
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _incDec
	mov rsp,[rsp+8]
	jmp L685
L683:
	movsxd rax,dword [_tok]
	cmp rax,40
	jne L686
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isType
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	je L687
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _baseType
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stars
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_t_8],eax
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _unary
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _signExt
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_8]
	mov dword [_ty],eax
	jmp L688
L687:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _postfixOps
	mov rsp,[rsp+8]
L688:
	jmp L689
L686:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _primary
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _postfixOps
	mov rsp,[rsp+8]
L689:
L685:
L682:
L678:
L674:
	xor eax,eax
	leave
	ret
L656 = 16
end if

if used _binary
_binary:
	push rbp
	mov rbp,rsp
	sub rsp,L690
l_minPrec_8 = -8
	mov qword [rbp+l_minPrec_8],rdi
l_op_16 = -16
l_p_24 = -24
l_lt_32 = -32
l_rt_40 = -40
l_lk_48 = -48
l_rk_56 = -56
l_l_64 = -64
l_lc_72 = -72
l_rc_80 = -80
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _unary
	mov rsp,[rsp+8]
L691:
	movsxd rax,dword [_tok]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _prec
	mov rsp,[rsp+8]
	movsxd rax,eax
	movsxd rcx,dword [rbp+l_minPrec_8]
	cmp rax,rcx
	jl L692
	movsxd rax,dword [_tok]
	mov dword [rbp+l_op_16],eax
	movsxd rax,dword [rbp+l_op_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _prec
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_p_24],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_16]
	cmp rax,149
	sete al
	movzx rax,al
	test rax,rax
	jne L696
	movsxd rax,dword [rbp+l_op_16]
	cmp rax,150
	sete al
	movzx rax,al
	test rax,rax
L696:
	je L695
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l_64],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _cmp0
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_16]
	cmp rax,149
	jne L697
	mov eax,132
	jmp L698
L697:
	mov eax,133
L698:
	push rax
	movsxd rax,dword [rbp+l_l_64]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jcc
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_p_24]
	add rax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _binary
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _cmp0
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l_64]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	mov eax,5
	mov dword [_vk],eax
	mov eax,133
	mov qword [_vVal],rax
	mov eax,2
	mov dword [_ty],eax
	jmp L699
L695:
	movsxd rax,dword [_ty]
	mov dword [rbp+l_lt_32],eax
	movsxd rax,dword [_vk]
	mov dword [rbp+l_lk_48],eax
	mov rax,qword [_vVal]
	mov qword [rbp+l_lc_72],rax
	movsxd rax,dword [rbp+l_lk_48]
	cmp rax,2
	setge al
	movzx rax,al
	test rax,rax
	je L701
	movsxd rax,dword [rbp+l_lk_48]
	cmp rax,4
	setle al
	movzx rax,al
	test rax,rax
L701:
	je L700
	movsxd rax,dword [rbp+l_p_24]
	add rax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _binary
	mov rsp,[rsp+8]
	movsxd rax,dword [_ty]
	mov dword [rbp+l_rt_40],eax
	movsxd rax,dword [_vk]
	mov dword [rbp+l_rk_56],eax
	mov rax,qword [_vVal]
	mov qword [rbp+l_rc_80],rax
	movsxd rax,dword [rbp+l_lk_48]
	cmp rax,4
	sete al
	movzx rax,al
	test rax,rax
	je L703
	movsxd rax,dword [rbp+l_rk_56]
	cmp rax,4
	sete al
	movzx rax,al
	test rax,rax
L703:
	setne al
	movzx rax,al
	test rax,rax
	je L704
	movsxd rax,dword [rbp+l_lt_32]
	cmp rax,8
	setl al
	movzx rax,al
	test rax,rax
L704:
	setne al
	movzx rax,al
	test rax,rax
	je L705
	movsxd rax,dword [rbp+l_rt_40]
	cmp rax,8
	setl al
	movzx rax,al
	test rax,rax
L705:
	setne al
	movzx rax,al
	test rax,rax
	je L706
	movsxd rax,dword [rbp+l_op_16]
	push rax
	mov rax,qword [rbp+l_lc_72]
	push rax
	mov rax,qword [rbp+l_rc_80]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fold
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
L706:
	je L702
	movsxd rax,dword [rbp+l_lt_32]
	cmp rax,3
	sete al
	movzx rax,al
	test rax,rax
	jne L707
	movsxd rax,dword [rbp+l_rt_40]
	cmp rax,3
	sete al
	movzx rax,al
	test rax,rax
L707:
	je L708
	mov eax,3
	jmp L709
L708:
	mov eax,2
L709:
	mov dword [_ty],eax
	jmp L691
L702:
	movsxd rax,dword [rbp+l_rk_56]
	cmp rax,2
	setl al
	movzx rax,al
	test rax,rax
	jne L711
	movsxd rax,dword [rbp+l_rk_56]
	cmp rax,4
	setg al
	movzx rax,al
	test rax,rax
L711:
	je L710
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	mov eax,1
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
L710:
	movsxd rax,dword [rbp+l_lk_48]
	mov dword [_vk],eax
	mov rax,qword [rbp+l_lc_72]
	mov qword [_vVal],rax
	movsxd rax,dword [rbp+l_lt_32]
	mov dword [_ty],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_rk_56]
	mov dword [_vk],eax
	mov rax,qword [rbp+l_rc_80]
	mov qword [_vVal],rax
	movsxd rax,dword [rbp+l_rt_40]
	mov dword [_ty],eax
	movsxd rax,dword [rbp+l_rk_56]
	cmp rax,2
	setl al
	movzx rax,al
	test rax,rax
	jne L713
	movsxd rax,dword [rbp+l_rk_56]
	cmp rax,4
	setg al
	movzx rax,al
	test rax,rax
L713:
	je L712
	movsxd rax,dword [rbp+l_op_16]
	push rax
	movsxd rax,dword [rbp+l_lt_32]
	push rax
	movsxd rax,dword [rbp+l_rt_40]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
	jmp L714
L712:
	movsxd rax,dword [rbp+l_op_16]
	push rax
	movsxd rax,dword [rbp+l_lt_32]
	push rax
	movsxd rax,dword [rbp+l_rt_40]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rightOp
	mov rsp,[rsp+8]
L714:
	jmp L715
L700:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushLater
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_p_24]
	add rax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _binary
	mov rsp,[rsp+8]
	movsxd rax,dword [_ty]
	mov dword [rbp+l_rt_40],eax
	movsxd rax,dword [_owed]
	test rax,rax
	je L717
	movsxd rax,dword [_vk]
	cmp rax,2
	setge al
	movzx rax,al
	test rax,rax
L717:
	setne al
	movzx rax,al
	test rax,rax
	je L718
	movsxd rax,dword [_vk]
	cmp rax,4
	setle al
	movzx rax,al
	test rax,rax
L718:
	je L716
	mov eax,0
	mov dword [_owed],eax
	movsxd rax,dword [rbp+l_op_16]
	push rax
	movsxd rax,dword [rbp+l_lt_32]
	push rax
	movsxd rax,dword [rbp+l_rt_40]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rightOp
	mov rsp,[rsp+8]
	jmp L719
L716:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	mov eax,1
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _popR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_16]
	push rax
	movsxd rax,dword [rbp+l_lt_32]
	push rax
	movsxd rax,dword [rbp+l_rt_40]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
L719:
L715:
L699:
	jmp L691
L692:
	xor eax,eax
	leave
	ret
L690 = 80
end if

if used _assign
_assign:
	push rbp
	mov rbp,rsp
	sub rsp,L720
l_op_8 = -8
l_t_16 = -16
l_k_24 = -24
l_l1_32 = -32
l_l2_40 = -40
l_rt_48 = -48
l_off_56 = -56
	mov eax,1
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _binary
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	cmp rax,63
	jne L721
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l1_32],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l2_40],eax
	movsxd rax,dword [rbp+l_l1_32]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jz
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_40]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l1_32]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	mov eax,58
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_40]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	jmp L722
L721:
	movsxd rax,dword [_tok]
	cmp rax,61
	sete al
	movzx rax,al
	test rax,rax
	jne L724
	movsxd rax,dword [_tok]
	cmp rax,155
	sete al
	movzx rax,al
	test rax,rax
L724:
	setne al
	movzx rax,al
	test rax,rax
	jne L725
	movsxd rax,dword [_tok]
	cmp rax,156
	sete al
	movzx rax,al
	test rax,rax
L725:
	je L723
	movsxd rax,dword [_tok]
	mov dword [rbp+l_op_8],eax
	movsxd rax,dword [_ty]
	mov dword [rbp+l_t_16],eax
	movsxd rax,dword [_vk]
	mov dword [rbp+l_k_24],eax
	mov rax,qword [_vVal]
	mov qword [rbp+l_off_56],rax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isLval
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	jne L726
	lea rax,[L727]
	postpone { L727: db 108,118,97,108,117,101,32,114,101,113,117,105,114,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L726:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_k_24]
	cmp rax,1
	jne L728
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,61
	je L729
	movsxd rax,dword [rbp+l_t_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _load
	mov rsp,[rsp+8]
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushR
	mov rsp,[rsp+8]
L729:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,61
	je L730
	mov eax,1
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
	mov eax,0
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _popR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,155
	jne L731
	mov eax,43
	jmp L732
L731:
	mov eax,45
L732:
	push rax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [_ty]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
L730:
	mov eax,2
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _popR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _store
	mov rsp,[rsp+8]
	jmp L733
L728:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,61
	jne L734
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	jmp L735
L734:
	movsxd rax,dword [_ty]
	mov dword [rbp+l_rt_48],eax
	movsxd rax,dword [_vk]
	cmp rax,4
	jne L736
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [rbp+l_k_24]
	push rax
	mov rax,qword [rbp+l_off_56]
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
	call _varLoad
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,155
	jne L737
	mov eax,43
	jmp L738
L737:
	mov eax,45
L738:
	push rax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [rbp+l_rt_48]
	push rax
	mov eax,1
	push rax
	mov rax,qword [_vVal]
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
	jmp L739
L736:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	mov eax,1
	push rax
	mov eax,0
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [rbp+l_k_24]
	push rax
	mov rax,qword [rbp+l_off_56]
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
	call _varLoad
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_op_8]
	cmp rax,155
	jne L740
	mov eax,43
	jmp L741
L740:
	mov eax,45
L741:
	push rax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [rbp+l_rt_48]
	push rax
	mov eax,0
	push rax
	mov eax,0
	push rax
	pop r8
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _arith
	mov rsp,[rsp+8]
L739:
L735:
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [rbp+l_k_24]
	push rax
	mov rax,qword [rbp+l_off_56]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _varStore
	mov rsp,[rsp+8]
L733:
	movsxd rax,dword [rbp+l_t_16]
	mov dword [_ty],eax
	mov eax,0
	mov dword [_vk],eax
L723:
L722:
	xor eax,eax
	leave
	ret
L720 = 64
end if

if used _expr
_expr:
	push rbp
	mov rbp,rsp
	sub rsp,L742
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L742 = 0
end if

if used _condJump
_condJump:
	push rbp
	mov rbp,rsp
	sub rsp,L743
l_target_8 = -8
	mov qword [rbp+l_target_8],rdi
	mov eax,40
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_target_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jz
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L743 = 16
end if

if used _localDecl
_localDecl:
	push rbp
	mov rbp,rsp
	sub rsp,L744
l_bt_8 = -8
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _baseType
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_bt_8],eax
l_t_16 = -16
l_id_24 = -24
l_n_32 = -32
l_sz_40 = -40
L745:
	movsxd rax,dword [rbp+l_bt_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stars
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_t_16],eax
	movsxd rax,dword [_tok]
	cmp rax,130
	je L749
	lea rax,[L750]
	postpone { L750: db 118,97,114,105,97,98,108,101,32,110,97,109,101,32,101,120,112,101,99,116,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L749:
	lea rax,[_tokName]
	push rax
	mov eax,2
	push rax
	movsxd rax,dword [rbp+l_t_16]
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
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_24],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,8
	mov dword [rbp+l_sz_40],eax
	movsxd rax,dword [_tok]
	cmp rax,91
	jne L751
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tokVal]
	mov dword [rbp+l_n_32],eax
	mov eax,129
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	mov eax,93
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	lea rax,[_symArr]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	push rax
	mov eax,1
	pop rdx
	mov dword [rdx],eax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov rcx,rax
	movsxd rax,dword [rbp+l_n_32]
	imul rax,rcx
	add rax,7
	and rax,-8
	mov dword [rbp+l_sz_40],eax
L751:
	movsxd rax,dword [rbp+l_sz_40]
	mov rcx,rax
	movsxd rax,dword [_locOff]
	add rax,rcx
	mov dword [_locOff],eax
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [_locOff]
	neg rax
	pop rdx
	mov dword [rdx],eax
	lea rax,[L752]
	postpone { L752: db 108,95,37,115,95,37,100,32,61,32,37,100,10,0 }
	push rax
	lea rax,[_symName]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	movsxd rax,dword [_locOff]
	push rax
	movsxd rax,dword [_locOff]
	neg rax
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	movsxd rax,dword [_tok]
	cmp rax,61
	jne L753
	lea rax,[_symArr]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	test rax,rax
	je L754
	lea rax,[L755]
	postpone { L755: db 97,114,114,97,121,32,105,110,105,116,105,97,108,105,115,101,114,32,110,111,116,32,115,117,112,112,111,114,116,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L754:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _assign
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_t_16]
	push rax
	mov eax,2
	push rax
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _varStore
	mov rsp,[rsp+8]
L753:
	movsxd rax,dword [_tok]
	cmp rax,44
	jne L756
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L757
L756:
	jmp L746
L757:
	jmp L745
L746:
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L744 = 48
end if

if used _compound
_compound:
	push rbp
	mov rbp,rsp
	sub rsp,L758
l_save_8 = -8
	movsxd rax,dword [_nsym]
	mov dword [rbp+l_save_8],eax
	mov eax,123
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
L759:
	movsxd rax,dword [_tok]
	cmp rax,125
	je L760
	movsxd rax,dword [_tok]
	cmp rax,128
	jne L763
	lea rax,[L764]
	postpone { L764: db 117,110,101,120,112,101,99,116,101,100,32,101,110,100,32,111,102,32,102,105,108,101,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L763:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stmt
	mov rsp,[rsp+8]
	jmp L759
L760:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_save_8]
	mov dword [_nsym],eax
	xor eax,eax
	leave
	ret
L758 = 16
end if

if used _stmt
_stmt:
	push rbp
	mov rbp,rsp
	sub rsp,L765
l_l1_8 = -8
l_l2_16 = -16
l_l3_24 = -24
l_l4_32 = -32
l_oldBrk_40 = -40
l_oldCont_48 = -48
l_save_56 = -56
	movsxd rax,dword [_tok]
	cmp rax,123
	jne L766
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _compound
	mov rsp,[rsp+8]
	jmp L767
L766:
	movsxd rax,dword [_tok]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isType
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	je L768
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _localDecl
	mov rsp,[rsp+8]
	jmp L769
L768:
	movsxd rax,dword [_tok]
	cmp rax,59
	jne L770
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L771
L770:
	movsxd rax,dword [_tok]
	cmp rax,132
	jne L772
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l1_8],eax
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _condJump
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stmt
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	cmp rax,133
	jne L773
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l2_16],eax
	movsxd rax,dword [rbp+l_l2_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stmt
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	jmp L774
L773:
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
L774:
	jmp L775
L772:
	movsxd rax,dword [_tok]
	cmp rax,134
	sete al
	movzx rax,al
	test rax,rax
	jne L777
	movsxd rax,dword [_tok]
	cmp rax,135
	sete al
	movzx rax,al
	test rax,rax
L777:
	je L776
	movsxd rax,dword [_nsym]
	mov dword [rbp+l_save_56],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l1_8],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l2_16],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l3_24],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_l4_32],eax
	movsxd rax,dword [_brkLbl]
	mov dword [rbp+l_oldBrk_40],eax
	movsxd rax,dword [_contLbl]
	mov dword [rbp+l_oldCont_48],eax
	movsxd rax,dword [_tok]
	cmp rax,134
	jne L778
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _condJump
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_16]
	mov dword [_brkLbl],eax
	movsxd rax,dword [rbp+l_l1_8]
	mov dword [_contLbl],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stmt
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
	jmp L779
L778:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,40
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _isType
	mov rsp,[rsp+8]
	movsxd rax,eax
	test rax,rax
	je L780
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _localDecl
	mov rsp,[rsp+8]
	jmp L781
L780:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
L781:
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jz
	mov rsp,[rsp+8]
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l4_32]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l3_24]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l4_32]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l2_16]
	mov dword [_brkLbl],eax
	movsxd rax,dword [rbp+l_l3_24]
	mov dword [_contLbl],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stmt
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l3_24]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
L779:
	movsxd rax,dword [rbp+l_l2_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lbl
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_oldBrk_40]
	mov dword [_brkLbl],eax
	movsxd rax,dword [rbp+l_oldCont_48]
	mov dword [_contLbl],eax
	movsxd rax,dword [rbp+l_save_56]
	mov dword [_nsym],eax
	jmp L782
L776:
	movsxd rax,dword [_tok]
	cmp rax,136
	jne L783
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	cmp rax,59
	je L784
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rv
	mov rsp,[rsp+8]
L784:
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _leaveRet
	mov rsp,[rsp+8]
	jmp L785
L783:
	movsxd rax,dword [_tok]
	cmp rax,137
	sete al
	movzx rax,al
	test rax,rax
	jne L787
	movsxd rax,dword [_tok]
	cmp rax,138
	sete al
	movzx rax,al
	test rax,rax
L787:
	je L786
	movsxd rax,dword [_tok]
	cmp rax,137
	jne L788
	movsxd rax,dword [_brkLbl]
	jmp L789
L788:
	movsxd rax,dword [_contLbl]
L789:
	mov dword [rbp+l_l1_8],eax
	movsxd rax,dword [rbp+l_l1_8]
	cmp rax,0
	jne L790
	lea rax,[L791]
	postpone { L791: db 98,114,101,97,107,47,99,111,110,116,105,110,117,101,32,111,117,116,115,105,100,101,32,97,32,108,111,111,112,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L790:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_l1_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _jump
	mov rsp,[rsp+8]
	jmp L792
L786:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expr
	mov rsp,[rsp+8]
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
L792:
L785:
L782:
L775:
L771:
L769:
L767:
	xor eax,eax
	leave
	ret
L765 = 64
end if

if used _enumDecl
_enumDecl:
	push rbp
	mov rbp,rsp
	sub rsp,L793
l_v_8 = -8
	mov eax,0
	mov dword [rbp+l_v_8],eax
l_id_16 = -16
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,123
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
L794:
	movsxd rax,dword [_tok]
	cmp rax,125
	je L795
	movsxd rax,dword [_tok]
	cmp rax,130
	je L798
	lea rax,[L799]
	postpone { L799: db 101,110,117,109,101,114,97,116,111,114,32,101,120,112,101,99,116,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L798:
	lea rax,[_tokName]
	push rax
	mov eax,3
	push rax
	mov eax,2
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
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_16],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	cmp rax,61
	jne L800
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tokVal]
	mov dword [rbp+l_v_8],eax
	mov eax,129
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
L800:
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_id_16]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [rbp+l_v_8]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_v_8],eax
	mov rax,rcx
	pop rdx
	mov dword [rdx],eax
	movsxd rax,dword [_tok]
	cmp rax,44
	jne L801
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
L801:
	jmp L794
L795:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L793 = 16
end if

if used _funcDecl
_funcDecl:
	push rbp
	mov rbp,rsp
	sub rsp,L802
l_nm_8 = -8
	mov qword [rbp+l_nm_8],rdi
l_rt_16 = -16
	mov qword [rbp+l_rt_16],rsi
l_id_24 = -24
	mov rax,qword [rbp+l_nm_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _lookup
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_24],eax
l_save_32 = -32
l_n_40 = -40
	mov eax,0
	mov dword [rbp+l_n_40],eax
l_t_48 = -48
l_i_56 = -56
l_pid_64 = -64
l_fl_72 = -72
	movsxd rax,dword [rbp+l_id_24]
	cmp rax,0
	setl al
	movzx rax,al
	test rax,rax
	jne L804
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,4
	setne al
	movzx rax,al
	test rax,rax
L804:
	je L803
	mov rax,qword [rbp+l_nm_8]
	push rax
	mov eax,4
	push rax
	movsxd rax,dword [rbp+l_rt_16]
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
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_24],eax
L803:
	movsxd rax,dword [_nsym]
	mov dword [rbp+l_save_32],eax
	mov eax,0
	mov dword [_locOff],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
L805:
	movsxd rax,dword [_tok]
	cmp rax,41
	je L806
	movsxd rax,dword [_tok]
	cmp rax,157
	jne L809
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L806
L809:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _baseType
	mov rsp,[rsp+8]
	movsxd rax,eax
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stars
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_t_48],eax
	movsxd rax,dword [_tok]
	cmp rax,130
	jne L810
	lea rax,[_tokName]
	push rax
	mov eax,2
	push rax
	movsxd rax,dword [rbp+l_t_48]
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
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_pid_64],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L811
L810:
	lea rax,[L812]
	postpone { L812: db 0 }
	push rax
	mov eax,2
	push rax
	movsxd rax,dword [rbp+l_t_48]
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
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_pid_64],eax
L811:
	movsxd rax,dword [_tok]
	cmp rax,91
	jne L813
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	mov eax,93
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	lea rax,[_symType]
	movsxd rcx,dword [rbp+l_pid_64]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [rax]
	push rax
	mov eax,8
	mov rcx,rax
	pop rax
	add rax,rcx
	pop rdx
	mov dword [rdx],eax
L813:
	movsxd rax,dword [_locOff]
	add rax,8
	mov dword [_locOff],eax
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_pid_64]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [_locOff]
	neg rax
	pop rdx
	mov dword [rdx],eax
	movsxd rax,dword [rbp+l_n_40]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_n_40],eax
	mov rax,rcx
	movsxd rax,dword [_tok]
	cmp rax,44
	jne L814
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
L814:
	jmp L805
L806:
	mov eax,41
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_n_40]
	cmp rax,6
	jle L815
	lea rax,[L816]
	postpone { L816: db 116,111,111,32,109,97,110,121,32,112,97,114,97,109,101,116,101,114,115,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L815:
	movsxd rax,dword [_tok]
	cmp rax,59
	jne L817
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [rbp+l_save_32]
	mov dword [_nsym],eax
	leave
	ret
L817:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _newLbl
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_fl_72],eax
	lea rax,[L818]
	postpone { L818: db 10,105,102,32,117,115,101,100,32,95,37,115,10,95,37,115,58,10,0 }
	push rax
	mov rax,qword [rbp+l_nm_8]
	push rax
	mov rax,qword [rbp+l_nm_8]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,5
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _pushR
	mov rsp,[rsp+8]
	mov eax,5
	push rax
	mov eax,4
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _movRR
	mov rsp,[rsp+8]
	lea rax,[L819]
	postpone { L819: db 115,117,98,32,114,115,112,44,76,37,100,0 }
	push rax
	movsxd rax,dword [rbp+l_fl_72]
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
	call _lst
	mov rsp,[rsp+8]
	mov eax,0
	mov dword [rbp+l_i_56],eax
L820:
	movsxd rax,dword [rbp+l_i_56]
	movsxd rcx,dword [rbp+l_n_40]
	cmp rax,rcx
	jge L821
	jmp L823
L822:
	movsxd rax,dword [rbp+l_i_56]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_i_56],eax
	mov rax,rcx
	jmp L820
L823:
	lea rax,[_symName]
	push rax
	movsxd rax,dword [rbp+l_save_32]
	movsxd rcx,dword [rbp+l_i_56]
	add rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	movsx rax,byte [rax]
	test rax,rax
	je L824
	lea rax,[L825]
	postpone { L825: db 108,95,37,115,95,37,100,32,61,32,37,100,10,0 }
	push rax
	lea rax,[_symName]
	push rax
	movsxd rax,dword [rbp+l_save_32]
	movsxd rcx,dword [rbp+l_i_56]
	add rax,rcx
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	movsxd rax,dword [rbp+l_i_56]
	add rax,1
	mov rcx,rax
	mov eax,8
	imul rax,rcx
	push rax
	movsxd rax,dword [rbp+l_i_56]
	add rax,1
	mov rcx,rax
	mov rax,-8
	imul rax,rcx
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
L824:
	lea rax,[L826]
	postpone { L826: db 9,109,111,118,32,113,119,111,114,100,32,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,2
	push rax
	movsxd rax,dword [rbp+l_i_56]
	add rax,1
	mov rcx,rax
	mov rax,-8
	imul rax,rcx
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printMem
	mov rsp,[rsp+8]
	lea rax,[L827]
	postpone { L827: db 44,37,115,10,0 }
	push rax
	lea rax,[_argRegs]
	movsxd rcx,dword [rbp+l_i_56]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _rn
	mov rsp,[rsp+8]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	jmp L822
L821:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _compound
	mov rsp,[rsp+8]
	lea rax,[L828]
	postpone { L828: db 120,111,114,32,101,97,120,44,101,97,120,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _ins
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _leaveRet
	mov rsp,[rsp+8]
	lea rax,[L829]
	postpone { L829: db 76,37,100,32,61,32,37,100,10,101,110,100,32,105,102,10,0 }
	push rax
	movsxd rax,dword [rbp+l_fl_72]
	push rax
	movsxd rax,dword [_locOff]
	add rax,15
	and rax,-16
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	movsxd rax,dword [rbp+l_save_32]
	mov dword [_nsym],eax
	xor eax,eax
	leave
	ret
L802 = 80
end if

if used _topLevel
_topLevel:
	push rbp
	mov rbp,rsp
	sub rsp,L830
l_bt_8 = -8
l_t_16 = -16
l_id_24 = -24
l_n_32 = -32
l_nm_96 = -96
	movsxd rax,dword [_tok]
	cmp rax,143
	jne L831
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _enumDecl
	mov rsp,[rsp+8]
	leave
	ret
L831:
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _baseType
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_bt_8],eax
L832:
	movsxd rax,dword [rbp+l_bt_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _stars
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_t_16],eax
	movsxd rax,dword [_tok]
	cmp rax,130
	je L836
	lea rax,[L837]
	postpone { L837: db 110,97,109,101,32,101,120,112,101,99,116,101,100,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _fatal
	mov rsp,[rsp+8]
L836:
	lea rax,[rbp+l_nm_96]
	push rax
	lea rax,[_tokName]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strcpy
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tok]
	cmp rax,40
	jne L838
	lea rax,[rbp+l_nm_96]
	push rax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _funcDecl
	mov rsp,[rsp+8]
	leave
	ret
L838:
	mov eax,0
	mov dword [rbp+l_n_32],eax
	movsxd rax,dword [_tok]
	cmp rax,91
	jne L839
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	movsxd rax,dword [_tokVal]
	mov dword [rbp+l_n_32],eax
	mov eax,129
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	mov eax,93
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
L839:
	lea rax,[rbp+l_nm_96]
	push rax
	mov eax,1
	push rax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	movsxd rax,dword [rbp+l_n_32]
	cmp rax,0
	jle L840
	movsxd rax,dword [rbp+l_n_32]
	jmp L841
L840:
	mov eax,1
L841:
	push rax
	movsxd rax,dword [rbp+l_t_16]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _sizeOf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov rcx,rax
	pop rax
	imul rax,rcx
	push rax
	pop rcx
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov dword [rbp+l_id_24],eax
	lea rax,[_symArr]
	movsxd rcx,dword [rbp+l_id_24]
	lea rax,[rax+rcx*4]
	push rax
	movsxd rax,dword [rbp+l_n_32]
	cmp rax,0
	setg al
	movzx rax,al
	pop rdx
	mov dword [rdx],eax
	movsxd rax,dword [_tok]
	cmp rax,44
	jne L842
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
	jmp L843
L842:
	jmp L833
L843:
	jmp L832
L833:
	mov eax,59
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _expect
	mov rsp,[rsp+8]
	xor eax,eax
	leave
	ret
L830 = 96
end if

if used _compileFile
_compileFile:
	push rbp
	mov rbp,rsp
	sub rsp,L844
l_path_8 = -8
	mov qword [rbp+l_path_8],rdi
	mov rax,qword [rbp+l_path_8]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _readFile
	mov rsp,[rsp+8]
	mov qword [_src],rax
	mov eax,1
	mov dword [_line],eax
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _next
	mov rsp,[rsp+8]
L845:
	movsxd rax,dword [_tok]
	cmp rax,128
	je L846
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _topLevel
	mov rsp,[rsp+8]
	jmp L845
L846:
	xor eax,eax
	leave
	ret
L844 = 16
end if

if used _main
_main:
	push rbp
	mov rbp,rsp
	sub rsp,L849
l_argc_8 = -8
	mov qword [rbp+l_argc_8],rdi
l_argv_16 = -16
	mov qword [rbp+l_argv_16],rsi
l_rtPath_272 = -272
l_i_280 = -280
l_n_288 = -288
	movsxd rax,dword [rbp+l_argc_8]
	cmp rax,2
	jge L850
	mov eax,2
	push rax
	lea rax,[L851]
	postpone { L851: db 117,115,97,103,101,58,32,109,99,99,32,102,105,108,101,46,99,32,62,32,102,105,108,101,46,97,115,109,32,38,38,32,102,97,115,109,32,102,105,108,101,46,97,115,109,32,102,105,108,101,10,0 }
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _dprintf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,1
	leave
	ret
L850:
	lea rax,[rbp+l_rtPath_272]
	push rax
	mov rax,qword [rbp+l_argv_16]
	mov rax,qword [rax]
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strcpy
	mov rsp,[rsp+8]
	lea rax,[rbp+l_rtPath_272]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strlen
	mov rsp,[rsp+8]
	mov dword [rbp+l_n_288],eax
L852:
	movsxd rax,dword [rbp+l_n_288]
	cmp rax,0
	setg al
	movzx rax,al
	test rax,rax
	je L856
	lea rax,[rbp+l_rtPath_272]
	push rax
	movsxd rax,dword [rbp+l_n_288]
	sub rax,1
	mov rcx,rax
	pop rax
	lea rax,[rax+rcx*1]
	movsx rax,byte [rax]
	cmp rax,47
	setne al
	movzx rax,al
	test rax,rax
L856:
	je L853
	movsxd rax,dword [rbp+l_n_288]
	mov rcx,rax
	add rax,-1
	mov dword [rbp+l_n_288],eax
	mov rax,rcx
	jmp L852
L853:
	lea rax,[rbp+l_rtPath_272]
	movsxd rcx,dword [rbp+l_n_288]
	add rax,rcx
	push rax
	lea rax,[L857]
	postpone { L857: db 109,99,99,46,99,0 }
	push rax
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _strcpy
	mov rsp,[rsp+8]
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _initSyms
	mov rsp,[rsp+8]
	lea rax,[L858]
	postpone { L858: db 115,121,115,99,97,108,108,0 }
	push rax
	mov eax,4
	push rax
	mov eax,3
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
	call _addSym
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L859]
	postpone { L859: db 102,111,114,109,97,116,32,69,76,70,54,52,32,101,120,101,99,117,116,97,98,108,101,32,51,10,101,110,116,114,121,32,115,116,97,114,116,10,115,101,103,109,101,110,116,32,114,101,97,100,97,98,108,101,32,101,120,101,99,117,116,97,98,108,101,10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L860]
	postpone { L860: db 115,116,97,114,116,58,10,9,109,111,118,32,114,100,105,44,91,114,115,112,93,10,9,108,101,97,32,114,115,105,44,91,114,115,112,43,56,93,10,9,99,97,108,108,32,95,109,97,105,110,10,9,109,111,118,32,114,100,105,44,114,97,120,10,9,99,97,108,108,32,95,101,120,105,116,10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	lea rax,[L861]
	postpone { L861: db 105,102,32,117,115,101,100,32,95,115,121,115,99,97,108,108,10,95,115,121,115,99,97,108,108,58,10,9,109,111,118,32,114,97,120,44,114,100,105,10,9,109,111,118,32,114,100,105,44,114,115,105,10,9,109,111,118,32,114,115,105,44,114,100,120,10,9,109,111,118,32,114,100,120,44,114,99,120,10,9,115,121,115,99,97,108,108,10,9,114,101,116,10,101,110,100,32,105,102,10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,1
	mov dword [_rtOnly],eax
	lea rax,[rbp+l_rtPath_272]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _compileFile
	mov rsp,[rsp+8]
	mov eax,0
	mov dword [_rtOnly],eax
	mov rax,qword [rbp+l_argv_16]
	add rax,8
	mov rax,qword [rax]
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _compileFile
	mov rsp,[rsp+8]
	lea rax,[L862]
	postpone { L862: db 112,111,115,116,112,111,110,101,32,123,32,115,101,103,109,101,110,116,32,114,101,97,100,97,98,108,101,32,119,114,105,116,101,97,98,108,101,32,125,10,0 }
	push rax
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
	mov eax,0
	mov dword [rbp+l_i_280],eax
L863:
	movsxd rax,dword [rbp+l_i_280]
	movsxd rcx,dword [_nsym]
	cmp rax,rcx
	jge L864
	jmp L866
L865:
	movsxd rax,dword [rbp+l_i_280]
	mov rcx,rax
	add rax,1
	mov dword [rbp+l_i_280],eax
	mov rax,rcx
	jmp L863
L866:
	lea rax,[_symKind]
	movsxd rcx,dword [rbp+l_i_280]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	cmp rax,1
	jne L867
	lea rax,[L868]
	postpone { L868: db 112,111,115,116,112,111,110,101,32,123,32,97,108,105,103,110,32,56,10,95,37,115,32,114,98,32,37,100,32,125,10,0 }
	push rax
	lea rax,[_symName]
	movsxd rcx,dword [rbp+l_i_280]
	lea rax,[rax+rcx*8]
	mov rax,qword [rax]
	push rax
	lea rax,[_symVal]
	movsxd rcx,dword [rbp+l_i_280]
	lea rax,[rax+rcx*4]
	movsxd rax,dword [rax]
	push rax
	pop rdx
	pop rsi
	pop rdi
	xor eax,eax
	push rsp
	push qword [rsp]
	and rsp,-16
	call _printf
	mov rsp,[rsp+8]
	movsxd rax,eax
L867:
	jmp L865
L864:
	mov eax,0
	leave
	ret
	xor eax,eax
	leave
	ret
L849 = 288
end if
postpone { segment readable writeable }
postpone { align 8
_outBuf rb 65536 }
postpone { align 8
_outLen rb 4 }
postpone { align 8
_heapEnd rb 8 }
postpone { align 8
_src rb 8 }
postpone { align 8
_incStack rb 64 }
postpone { align 8
_incDepth rb 4 }
postpone { align 8
_tok rb 4 }
postpone { align 8
_tokVal rb 4 }
postpone { align 8
_tokLen rb 4 }
postpone { align 8
_tokName rb 64 }
postpone { align 8
_strBuf rb 4096 }
postpone { align 8
_line rb 4 }
postpone { align 8
_rtOnly rb 4 }
postpone { align 8
_pool rb 131072 }
postpone { align 8
_poolLen rb 4 }
postpone { align 8
_symName rb 16000 }
postpone { align 8
_symKind rb 8000 }
postpone { align 8
_symType rb 8000 }
postpone { align 8
_symVal rb 8000 }
postpone { align 8
_symArr rb 8000 }
postpone { align 8
_nsym rb 4 }
postpone { align 8
_ty rb 4 }
postpone { align 8
_vk rb 4 }
postpone { align 8
_vVal rb 8 }
postpone { align 8
_owed rb 4 }
postpone { align 8
_labelCnt rb 4 }
postpone { align 8
_locOff rb 4 }
postpone { align 8
_brkLbl rb 4 }
postpone { align 8
_contLbl rb 4 }
postpone { align 8
_argRegs rb 24 }
postpone { align 8
_regName rb 80 }
