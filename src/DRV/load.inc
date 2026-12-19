; load.inc: Loading a full screen and MAZEDATA.

; screen: Load a full screen into slot 5 and copy it to the hidden page.
;   [bp+12] file, or -1 to copy the one that is still there
screen:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	push	di
	mov	bx,offset slots+10	; slot 5
	mov	ax,word ptr cs:[bx]
	mov	bx,word ptr cs:blk_slots+2
	add	bx,ax
	mov	ds,bx
	mov	ax,word ptr [bp+12]
	test	ah,80h
	jne	screen_copy
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	cx,PAGEB
	mov	ah,3fh
	int	21h
screen_copy:
	mov	cx,PAGEB
	xor	si,si
	xor	di,di
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	rep	movsb
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; pieces: Load MAZEDATA into blk_pieces, and turn the positions of the shapes into segments.
;   [bp+12] file; [bp-2], [bp-4] end of the tables, where the bitmaps start: paragraph, rest;
;   [bp-8] bytes left to read, long
pieces:
	push	bp
	mov	bp,sp
	sub	sp,8
	push	ds
	push	es
	push	di
	push	si
	cld
	mov	cx,800h
	mov	bx,word ptr cs:blk_pieces+2
	mov	ds,bx
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	ah,3fh
	int	21h
	mov	bx,0
	mov	ax,word ptr [bx]	; number of shapes
	mov	cx,5
	mul	cx
	add	ax,4
	mov	word ptr cs:places,ax
	inc	bx
	inc	bx
	mov	ax,word ptr [bx]	; number of places
	mov	bx,5
	mul	bx
	add	ax,word ptr cs:places
	mov	word ptr [bp-2],ax
	and	ax,0fh
	mov	word ptr [bp-4],ax
	mov	ax,word ptr [bp-2]
	mov	cl,4
	shr	ax,cl
	mov	word ptr [bp-2],ax
	mov	bx,0
	mov	cx,word ptr [bx]
	mov	bx,word ptr cs:shapes
pieces_shape:
	mov	al,byte ptr [bx+2]
	add	al,byte ptr [bp-4]
	mov	ah,al			; the bitmap's own offset plus the rest
	and	ah,0fh
	mov	byte ptr [bx+2],ah
	shr	al,1			; whole paragraphs go into the segment
	shr	al,1
	shr	al,1
	shr	al,1
	xor	ah,ah
	add	ax,word ptr [bx]
	add	ax,word ptr [bp-2]
	mov	word ptr [bx],ax
	add	bx,5
	loop	pieces_shape

; The last shape ends the file: its start plus its size, less the 2 KB already read.
	mov	bx,word ptr cs:places
	sub	bx,5
	mov	cl,byte ptr [bx+4]
	mov	al,byte ptr [bx+3]
	mul	cl			; its size
	shl	ax,1
	if	DEPTH eq 4
	shl	ax,1
	endif
	mov	cl,byte ptr [bx+2]
	xor	ch,ch
	add	ax,cx
	push	ax
	xor	dx,dx
	mov	ax,word ptr [bx]
	mov	cx,16
	mul	cx
	pop	cx
	add	ax,cx
	adc	dx,0
	sub	ax,800h
	sbb	dx,0
	mov	word ptr [bp-8],ax
	mov	word ptr [bp-6],dx
	mov	ax,ds
	add	ax,128
	mov	ds,ax
	mov	dx,0
pieces_read:
	cmp	word ptr [bp-6],0
	je	pieces_rest
	dec	word ptr [bp-6]
	mov	cx,8000h		; 64 KB at a time, in two halves
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	ah,3fh
	int	21h
	mov	ax,ds
	add	ax,800h
	mov	ds,ax
	mov	cx,8000h
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	ah,3fh
	int	21h
	mov	ax,ds
	add	ax,800h
	mov	ds,ax
	jmp	pieces_read
pieces_rest:
	mov	cx,word ptr [bp-8]
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	ah,3fh
	int	21h
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
