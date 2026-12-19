; cgapiece.inc: The maze view. The same for CGA and Hercules.

; piece: Draw a piece of the maze view on the hidden page, over the full height of its shape.
;   [bp+12] piece, [bp+14] not 0: mix with what is there by or
;   [bp+16] -1, or draw it mirrored: the piece whose place and width to use
;   [bp-4] columns to draw, [bp-6] bytes per line of the shape
;   Lines, columns and widths in MAZEDATA are for the EGA: a column is two bytes here.
piece:
	push	bp
	mov	bp,sp
	sub	sp,14
	push	ds
	push	es
	push	di
	push	si
	cld
	cld
	mov	ax,word ptr [bp+16]
	cmp	ax,0ffffh
	je	piece_plain
	jmp	piece_mirror
piece_plain:
	mov	bx,word ptr [bp+12]
	mov	ax,5
	mul	bx
	add	ax,word ptr cs:places
	mov	si,ax
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	ax,word ptr cs:blk_pieces+2
	mov	ds,ax
	mov	al,byte ptr [si+4]
	xor	ah,ah
	or	ax,ax
	jne	piece_cols
	jmp	piece_exit		; nothing to draw
piece_cols:
	mov	word ptr [bp-4],ax	; words
	mov	al,byte ptr [si+1]	; screen column plus first column of the shape
	mov	dl,2
	imul	dl
	mov	bl,byte ptr [si+3]
	xor	bh,bh
	shl	bx,1
	add	ax,bx
	mov	di,ax
	mov	al,byte ptr [si+2]	; line
	xor	dx,dx			; odd line?
	rcr	al,1
	jae	piece_addr
	mov	dx,2000h
piece_addr:
	mov	cl,80
	mul	cl
	add	ax,dx
	add	ax,di
	mov	di,ax
	mov	al,byte ptr [si]
	xor	ah,ah
	mov	bl,5
	mul	bl
	add	ax,word ptr cs:shapes
	mov	bx,ax
	mov	al,byte ptr [bx+3]
	xor	ah,ah
	shl	ax,1
	mov	word ptr [bp-6],ax
	mov	cl,byte ptr [bx+4]
	xor	ch,ch
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	mov	dl,byte ptr [si+3]
	xor	dh,dh
	shl	dx,1
	add	ax,dx
	mov	dx,ds			; segment of the bitmap
	add	dx,word ptr [bx]
	mov	ds,dx
piece_line:
	push	cx
	mov	cx,word ptr [bp-4]
	push	si
	push	ax
	push	di
	xchg	ax,si
	cmp	word ptr [bp+14],0
	je	piece_copy
piece_or:
	lodsw
	or	ax,word ptr es:[di]
	stosw
	loop	piece_or
	jmp	short piece_next
piece_copy:
	rep	movsw
piece_next:
	pop	di
	add	di,2000h		; to the odd line ...
	cmp	di,4000h
	jb	piece_down
	sub	di,4000h		; ... or the even one after it
	add	di,80
piece_down:
	pop	ax
	mov	dx,word ptr [bp-6]
	add	ax,dx
	pop	si
	pop	cx
	loop	piece_line
	jmp	piece_exit
piece_mirror:
	mov	bx,word ptr [bp+12]
	mov	ax,5
	mul	bx
	add	ax,word ptr cs:places
	mov	si,ax
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	ax,word ptr cs:blk_pieces+2
	mov	ds,ax
	mov	al,byte ptr [si]	; the shape, then the place of the other piece
	mov	bl,5
	mul	bl
	add	ax,word ptr cs:shapes
	mov	word ptr [bp-2],ax
	mov	ax,word ptr [bp+16]
	mov	bx,5
	mul	bx
	add	ax,word ptr cs:places
	mov	si,ax
	mov	al,byte ptr [si+4]
	xor	ah,ah
	or	ax,ax
	jne	piece_mcols
	jmp	piece_exit
piece_mcols:
	shl	ax,1
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si+1]
	mov	dl,2
	imul	dl
	mov	bl,byte ptr [si+3]
	xor	bh,bh
	shl	bx,1
	add	ax,bx
	mov	di,ax
	mov	al,byte ptr [si+2]
	xor	dx,dx			; odd line?
	rcr	al,1
	jae	piece_maddr
	mov	dx,2000h
piece_maddr:
	mov	cl,80
	mul	cl
	add	ax,dx
	add	ax,di
	mov	di,ax
	mov	bx,word ptr [bp-2]
	mov	al,byte ptr [bx+3]
	xor	ah,ah
	shl	ax,1
	mov	word ptr [bp-6],ax
	mov	cl,byte ptr [bx+4]
	xor	ch,ch
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	xor	dh,dh
	mov	dl,byte ptr [bx+3]
	shl	dx,1
	dec	dx			; start with the last column and go left
	add	ax,dx
	mov	dl,byte ptr [si+3]
	xor	dh,dh
	shl	dx,1
	sub	ax,dx
	mov	dx,ds
	add	dx,word ptr [bx]
	mov	ds,dx
	mov	bx,offset mirror
piece_mline:
	push	cx
	mov	cx,word ptr [bp-4]
	push	si
	push	ax
	push	di
	xchg	ax,si
	cmp	word ptr [bp+14],0
	je	piece_mcopy
piece_mor:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	or	ax,word ptr es:[di]	; a word, but only al is used
	stosb
	loop	piece_mor
	jmp	short piece_mnext
piece_mcopy:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	stosb
	loop	piece_mcopy
piece_mnext:
	pop	di
	add	di,2000h
	cmp	di,4000h
	jb	piece_mdown
	sub	di,4000h
	add	di,80
piece_mdown:
	pop	ax
	mov	dx,word ptr [bp-6]
	add	ax,dx
	pop	si
	pop	cx
	loop	piece_mline
piece_exit:
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
