; sndload.inc

; int read_sound(fd, offset, length, n): [bp+4] fd, [bp+6] offset (long), [bp+10] length
; of the file, [bp+12] its high word, [bp+14] sound number. 0 = fine.
; The file starts with the size of a Huffman tree; 0 = the samples follow unpacked.
;   [bp-2] entry in sound_tab, then bits left; [bp-4] samples left
read_sound_:
	push	bp
	mov	bp,sp
	sub	sp,8
	push	ds
	push	es
	push	si
	push	di
	mov	bx,word ptr [bp+14]
	shl	bx,1
	shl	bx,1
	add	bx,offset sound_tab
	mov	word ptr [bp-2],bx
	call	free_sounds
	mov	ah,42h			; go to the offset
	mov	al,0
	mov	bx,word ptr [bp+4]
	mov	cx,word ptr [bp+8]
	mov	dx,word ptr [bp+6]
	int	21h
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	xor	dx,dx
	mov	bx,word ptr [bp+4]
	mov	cx,2
	mov	ah,3fh
	int	21h
	xor	bx,bx
	mov	ax,word ptr [bx]
	or	ax,ax
	jne	rs_packed
	mov	bx,word ptr [bp-2]
	mov	ax,word ptr [bp+10]
	sub	ax,2
	mov	word ptr cs:[bx+2],ax
	add	ax,0fh
	mov	cl,4
	shr	ax,cl
	mov	bx,ax
	mov	ah,48h
	int	21h
	jb	rs_error
	mov	bx,word ptr [bp-2]
	mov	word ptr cs:[bx],ax
	mov	ds,ax
	xor	dx,dx
	mov	bx,word ptr [bp+4]
	mov	cx,word ptr [bp+10]
	sub	cx,2
	mov	ah,3fh
	int	21h
	xor	ax,ax
rs_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
rs_error:
	mov	ax,word ptr [bp-2]
	jmp	rs_exit
rs_packed:
	mov	cx,ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	xor	dx,dx
	mov	bx,word ptr [bp+4]
	mov	ah,3fh
	int	21h
	mov	dx,400h
	mov	bx,word ptr [bp+4]
	mov	cx,1000h
	mov	ah,3fh
	int	21h
	mov	si,400h
	mov	di,0
	lodsw
	mov	word ptr [bp-4],ax
	mov	bx,word ptr [bp-2]
	mov	word ptr cs:[bx+2],ax
	add	ax,0fh
	mov	cl,4
	shr	ax,cl
	mov	bx,ax
	mov	ah,48h
	int	21h
	jb	rs_error
	mov	bx,word ptr [bp-2]
	mov	word ptr cs:[bx],ax
	mov	es,ax
	call	unpack_sound
	xor	ax,ax
	jmp	rs_exit

unpack_sound:
	mov	word ptr [bp-2],8
	lodsb
us_next:
	cmp	word ptr [bp-4],0
	je	us_exit
	call	sound_byte
	mov	byte ptr es:[di],bl
	inc	di
	dec	word ptr [bp-4]
	jmp	us_next
us_exit:
	ret

; Decode one sample to bl, like huff_char, reading the file 4 KB at a time.
sound_byte:
	mov	cx,word ptr [bp-2]
	xor	bx,bx
sb_bit:
	shl	al,1
	jb	sb_one
	test	word ptr [bx],8000h
	jne	sb_node0
	mov	bx,word ptr [bx]
	jmp	short sb_found
sb_node0:
	mov	bx,word ptr [bx]
	neg	bx
	shl	bx,1
	shl	bx,1
sb_more:
	loop	sb_bit
	mov	cx,8
	lodsb
	cmp	si,1400h
	jb	sb_bit
	push	ax
	push	di
	push	bx
	push	cx
	mov	dx,400h
	mov	bx,word ptr [bp+4]
	mov	cx,1000h
	mov	ah,3fh
	int	21h
	mov	si,400h
	pop	cx
	pop	bx
	pop	di
	pop	ax
	jmp	sb_bit
sb_one:
	test	word ptr [bx+2],8000h
	jne	sb_node1
	mov	bx,word ptr [bx+2]
	jmp	short sb_found
sb_node1:
	mov	bx,word ptr [bx+2]
	neg	bx
	shl	bx,1
	shl	bx,1
	jmp	sb_more
sb_found:
	dec	cx
	jne	sb_exit
	mov	cx,8
	lodsb
	cmp	si,1400h
	jb	sb_exit
	push	ax
	push	di
	push	bx
	push	cx
	mov	dx,400h
	mov	bx,word ptr [bp+4]
	mov	cx,1000h
	mov	ah,3fh
	int	21h
	mov	si,400h
	pop	cx
	pop	bx
	pop	di
	pop	ax
sb_exit:
	mov	word ptr [bp-2],cx
	ret

; Free the sounds from the entry bx on.
free_sounds:
	mov	ax,word ptr cs:[bx]
	or	ax,ax
	je	free_sounds_1
	cmp	ax,0ffffh
	je	free_sounds_2
	mov	es,ax
	mov	ah,49h
	push	bx
	int	21h
	pop	bx
	xor	ax,ax
	mov	word ptr cs:[bx],ax
	mov	word ptr cs:[bx+2],ax
free_sounds_1:
	add	bx,4
	jmp	free_sounds
free_sounds_2:
	ret

; Segment and length of each sound.
sound_tab	dw	64 dup (0)
	dw	0ffffh,0ffffh		; end of the table

; start_sound(n, slow, volume, mode): [bp+4] n (-1: none, to set up the device),
; [bp+6] slow, [bp+8] volume, [bp+10] mode. See player.
start_sound_:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	push	di
	push	word ptr [bp+10]
	push	word ptr [bp+8]
	push	word ptr [bp+6]
	mov	bx,word ptr [bp+4]
	cmp	bx,0ffffh
	jne	ss_play
	xor	ax,ax
	push	ax
	push	ax
	push	ax
	push	ax
	jmp	short ss_call
ss_play:
	shl	bx,1
	shl	bx,1
	add	bx,offset sound_tab
	mov	ax,word ptr cs:[bx+2]
	push	ax
	xor	ax,ax
	push	ax
	mov	bx,word ptr cs:[bx]
	push	bx
	push	ax
ss_call:
	call	player
	add	sp,0eh
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; int wait_sound(): wait for the end of the sound. Returns cpu_class.
wait_sound_:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	push	di
	xor	ax,ax
	push	ax
	push	ax
	push	ax
	push	ax
	push	ax
	push	ax
	push	ax
	call	player
	add	sp,0eh
	xor	ax,ax
	mov	al,byte ptr cs:cpu_class
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
