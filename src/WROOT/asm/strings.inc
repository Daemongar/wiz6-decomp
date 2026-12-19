; strings.inc

; int find_char(str, ch): [bp+4] str, [bp+6] ch. Where ch is in str, or -1.
find_char_:
	push	bp
	mov	bp,sp
	push	es
	push	di
	cld
	mov	di,word ptr [bp+4]
	mov	bx,di
	mov	al,0
	mov	cx,0ffffh
	repnz	scasb
	mov	cx,di
	sub	cx,bx
	dec	cx
	mov	di,bx
	mov	al,byte ptr [bp+6]
	repnz	scasb
	dec	di
	cmp	al,byte ptr es:[di]
	jne	fc_none
	mov	ax,di
	sub	ax,bx
	jmp	fc_exit
fc_none:
	mov	ax,0ffffh
fc_exit:
	pop	di
	pop	es
	mov	sp,bp
	pop	bp
	ret

; int find_str(str, part): [bp+4] str, [bp+6] part. Where part is in str, or -1.
find_str_:
	push	bp
	mov	bp,sp
	sub	sp,6
	push	ds
	push	es
	push	si
	push	di
	cld
	mov	di,word ptr [bp+4]
	mov	si,word ptr [bp+6]
	mov	bx,di
	mov	al,0
	mov	cx,0ffffh
	repnz	scasb
	mov	cx,di
	sub	cx,bx
	dec	cx
	mov	word ptr [bp-2],cx
	mov	di,bx
fs_first:
	mov	al,byte ptr [si]
	repnz	scasb
	dec	di
	cmp	al,byte ptr es:[di]
	jne	fs_none
	mov	dx,di
	sub	dx,bx
	push	si
	push	di
fs_compare:
	inc	si
	inc	di
	mov	al,byte ptr [si]
	cmp	al,0
	je	fs_found
	cmp	byte ptr es:[di],0
	je	fs_next
	cmp	al,byte ptr es:[di]
	je	fs_compare
fs_next:
	pop	di
	pop	si
	inc	di
	mov	cx,word ptr [bp-2]
	sub	cx,dx
	dec	cx
	je	fs_none
	jmp	fs_first
fs_found:
	pop	si
	pop	di
	mov	ax,dx
	jmp	short fs_exit
fs_none:
	mov	ax,0ffffh
fs_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
