; output.inc: Characters in windows. Each window keeps its characters, two bytes each: the code, then the
; font (1-4) or 16 * the color (plain font). A cell of the screen belongs to the window
; whose number (1 = top) is in the block blk_cells.

; win_putc(win, ch, color): [bp+4] win, [bp+6] ch, [bp+8] color (< 0: on top of what is
; there). Doesn't scroll: after the last position comes the first.
win_putc_:
	push	bp
	mov	bp,sp
	sub	sp,6
	push	ds
	push	es
	push	di
	push	si
	call	dword ptr cs:drv_begin
	mov	word ptr [bp-6],0
	mov	ax,word ptr [bp+8]
	test	ah,80h
	je	wp_find
	mov	word ptr [bp-6],1
	neg	ax
	mov	word ptr [bp+8],ax
wp_find:
	mov	si,word ptr [bp+4]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
wp_find_1:
	cmp	si,bx
	je	wp_found
	or	bx,bx
	jne	wp_find_2
	jmp	wp_next
wp_find_2:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	wp_find_1
wp_found:
	mov	al,byte ptr [si+W_CY]
	mov	bl,byte ptr [si]
	mul	bl
	mov	bl,byte ptr [si+W_CX]
	xor	bh,bh
	add	bx,ax
	shl	bx,1
	mov	ax,word ptr [bp+8]
	mov	ah,al
	mov	cl,4
	shl	ah,cl
	mov	al,byte ptr [bp+6]
	mov	word ptr [bx+si+W_CELLS],ax	; keep the character
	mov	word ptr [bp-2],ax
	test	byte ptr [si+W_FLAGS],1	; hidden window?
	je	wp_visible
	jmp	wp_next
wp_visible:
	mov	al,byte ptr [si+W_Y]
	add	al,byte ptr [si+W_CY]
	mov	bl,40
	mul	bl
	mov	di,ax
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si+W_X]
	add	al,byte ptr [si+W_CX]
	cbw
	mov	bx,ax
	add	di,ax
	mov	ax,word ptr cs:blk_cells+2
	push	ds
	mov	ds,ax
	mov	al,byte ptr [di]
	and	al,3fh
	cmp	al,dl			; is this cell ours?
	jne	wp_pop
	cmp	word ptr [bp-6],0
	je	wp_cell
	or	al,80h
wp_cell:
	mov	ah,byte ptr [di]
	push	ax
	mov	byte ptr [di],al
	cmp	byte ptr cs:is_herc,0
	je	wp_addr
	pop	ax
	pop	ds
	push	ds
	push	ax
	mov	al,byte ptr [si+W_Y]
	add	al,byte ptr [si+W_CY]
	mov	bl,180
	mul	bl
	mov	di,ax
	mov	al,byte ptr [si+W_X]
	add	al,byte ptr [si+W_CX]
	cbw
	add	di,ax
	add	di,ax
	mov	ax,di
	add	ax,654h			; the picture is in the middle of the Hercules screen
	jmp	short wp_draw
wp_addr:
	mov	ax,word ptr [bp-4]
	mov	cl,3
	shl	ax,cl
	add	ax,bx
	cmp	byte ptr cs:is_ega,1
	je	wp_draw
	add	ax,bx
	cmp	byte ptr cs:is_tandy,1
	jne	wp_draw
	add	ax,bx
	add	ax,bx
wp_draw:
	mov	di,ax
	mov	ax,word ptr [bp-2]
	push	word ptr [bp-6]
	call	dword ptr cs:drv_putc
	add	sp,4
wp_pop:
	pop	ds
wp_next:
	call	dword ptr cs:drv_end
	mov	al,byte ptr [si+W_CX]
	inc	al
	cmp	al,byte ptr [si]
	jl	wp_exit
	xor	al,al
	inc	byte ptr [si+W_CY]
	mov	ah,byte ptr [si+W_CY]
	cmp	ah,byte ptr [si+W_H]
	jl	wp_exit
	mov	byte ptr [si+W_CY],0
wp_exit:
	mov	byte ptr [si+W_CX],al
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; putc_font(win, ch, font): [bp+4] win, [bp+6] ch, [bp+8] font 1-4.
putc_font_:
	push	bp
	mov	bp,sp
	sub	sp,4
	push	ds
	push	es
	push	di
	push	si
	call	dword ptr cs:drv_begin
	mov	si,word ptr [bp+4]
	lea	di,win_list
	mov	bx,word ptr cs:[di]
	mov	dx,1
pf_find_1:
	cmp	si,bx
	je	pf_found
	or	bx,bx
	jne	pf_find_2
	jmp	pf_next
pf_find_2:
	add	di,2
	mov	bx,word ptr cs:[di]
	inc	dx
	jmp	pf_find_1
pf_found:
	mov	al,byte ptr [si+W_CY]
	mov	bl,byte ptr [si]
	mul	bl
	mov	bl,byte ptr [si+W_CX]
	xor	bh,bh
	add	bx,ax
	shl	bx,1
	mov	ax,word ptr [bp+8]
	mov	ah,al
	mov	al,byte ptr [bp+6]
	mov	word ptr [bx+si+W_CELLS],ax
	mov	word ptr [bp-2],ax
	test	byte ptr [si+W_FLAGS],1
	je	pf_visible
	jmp	pf_next
pf_visible:
	mov	al,byte ptr [si+W_Y]
	add	al,byte ptr [si+W_CY]
	mov	bl,40
	mul	bl
	mov	di,ax
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si+W_X]
	add	al,byte ptr [si+W_CX]
	cbw
	mov	bx,ax
	add	di,ax
	mov	ax,word ptr cs:blk_cells+2
	push	ds
	mov	ds,ax
	mov	al,byte ptr [di]
	mov	ah,al
	and	al,3fh
	cmp	al,dl
	jne	pf_pop
	mov	byte ptr [di],al
	push	ax
	cmp	byte ptr cs:is_herc,0
	je	pf_addr
	pop	ax
	pop	ds
	push	ds
	push	ax
	mov	al,byte ptr [si+W_Y]
	add	al,byte ptr [si+W_CY]
	mov	bl,180
	mul	bl
	mov	di,ax
	mov	al,byte ptr [si+W_X]
	add	al,byte ptr [si+W_CX]
	cbw
	add	di,ax
	add	di,ax
	mov	ax,di
	add	ax,654h
	jmp	short pf_draw
pf_addr:
	mov	ax,word ptr [bp-4]
	mov	cl,3
	shl	ax,cl
	add	ax,bx
	cmp	byte ptr cs:is_ega,1
	je	pf_draw
	add	ax,bx
	cmp	byte ptr cs:is_tandy,1
	jne	pf_draw
	add	ax,bx
	add	ax,bx
pf_draw:
	mov	di,ax
	mov	ax,word ptr [bp-2]
	call	dword ptr cs:drv_putf
	add	sp,2
pf_pop:
	pop	ds
pf_next:
	call	dword ptr cs:drv_end
	mov	al,byte ptr [si+W_CX]
	inc	al
	cmp	al,byte ptr [si]
	jl	pf_exit
	xor	al,al
	inc	byte ptr [si+W_CY]
	mov	ah,byte ptr [si+W_CY]
	cmp	ah,byte ptr [si+W_H]
	jl	pf_exit
	mov	byte ptr [si+W_CY],0
pf_exit:
	mov	byte ptr [si+W_CX],al
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; win_puts(win, str, color): [bp+4] win, [bp+6] str, [bp+8] color.
win_puts_:
	push	bp
	mov	bp,sp
	sub	sp,4
	push	si
	push	es
	push	ds
	mov	si,word ptr [bp+6]
	mov	word ptr [bp-2],si
	mov	si,word ptr [bp+4]
win_puts_1:
	mov	bx,word ptr [bp-2]
	inc	word ptr [bp-2]
	mov	al,byte ptr [bx]
	xor	ah,ah
	or	al,al
	je	win_puts_2
	push	word ptr [bp+8]
	push	ax
	push	si
	call	win_putc_
	add	sp,6
	jmp	win_puts_1
win_puts_2:
	pop	ds
	pop	es
	pop	si
	mov	sp,bp
	pop	bp
	ret

; puts_font(win, str, font): [bp+4] win, [bp+6] str, [bp+8] font.
puts_font_:
	push	bp
	mov	bp,sp
	sub	sp,4
	push	si
	push	es
	push	ds
	mov	si,word ptr [bp+6]
	mov	word ptr [bp-2],si
	push	word ptr [bp+8]
	push	ax
	mov	si,word ptr [bp+4]
	push	si
puts_font_1:
	mov	bx,word ptr [bp-2]
	inc	word ptr [bp-2]
	mov	al,byte ptr [bx]
	xor	ah,ah
	or	al,al
	je	puts_font_2
	mov	bx,sp
	mov	word ptr [bx+W_X],ax
	call	putc_font_
	jmp	puts_font_1
puts_font_2:
	add	sp,6
	pop	ds
	pop	es
	pop	si
	mov	sp,bp
	pop	bp
	ret
