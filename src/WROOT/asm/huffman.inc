; huffman.inc: The texts of the game are packed with one Huffman tree. A node is two words, for
; the bits 0 and 1: a character, or minus the number of the next node.

; read_tree(fd): [bp+4] fd.
read_tree_:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	mov	cx,400h
	mov	bx,word ptr cs:blk_tree+2
	mov	ds,bx
	xor	dx,dx
	mov	bx,word ptr [bp+4]
	mov	ah,3fh
	int	21h
	jb	rt_error
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
rt_error:
	mov	ax,cs
	mov	ds,ax
	mov	dx,offset msg_tree
	mov	ah,9
	int	21h
	mov	ax,4c01h
	int	21h

msg_tree	db	7,13,10,'I/O error loading Misc. table.',13,10,'$'

; huff_decode(src, dst): [bp+4] src, a length byte and the bits; [bp+6] dst.
huff_decode_:
	push	bp
	mov	bp,sp
	sub	sp,4
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+4]
	mov	di,word ptr [bp+6]
	mov	ax,word ptr cs:blk_tree+2
	mov	es,ax
	lodsb
	xor	ah,ah
	mov	word ptr [bp-4],ax
	mov	word ptr [bp-2],8
	lodsb
hd_next:
	cmp	word ptr [bp-4],0
	je	hd_done
	call	huff_char
	mov	byte ptr [di],bl
	inc	di
	dec	word ptr [bp-4]
	jmp	hd_next
hd_done:
	mov	word ptr [di],0
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; Decode one character to bl. al has the bits, [bp-2] how many are left in it.
huff_char:
	mov	cx,word ptr [bp-2]
	xor	bx,bx
hc_bit:
	shl	al,1
	jb	hc_one
	test	word ptr es:[bx],8000h
	jne	hc_node0
	mov	bx,word ptr es:[bx]
	jmp	short hc_found
hc_node0:
	mov	bx,word ptr es:[bx]
	neg	bx
	shl	bx,1
	shl	bx,1
hc_more:
	loop	hc_bit
	mov	cx,8
	lodsb
	jmp	hc_bit
hc_one:
	test	word ptr es:[bx+2],8000h
	jne	hc_node1
	mov	bx,word ptr es:[bx+2]
	jmp	short hc_found
hc_node1:
	mov	bx,word ptr es:[bx+2]
	neg	bx
	shl	bx,1
	shl	bx,1
	jmp	hc_more
hc_found:
	dec	cx
	jne	hc_exit
	mov	cx,8
	lodsb
hc_exit:
	mov	word ptr [bp-2],cx
	ret
