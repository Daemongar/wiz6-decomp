; tandy.asm: The graphics driver TANDY.DRV. Screen mode 9: 320 x 200 dots, 16 colors.
; A byte is two dots. The lines go through four banks, 2000h apart, with 160 bytes each. On the hidden
; page they simply follow one another.
; Build it with tools/drvmatch.py. The program calls the entries in entry.inc; their parameters on the
; stack are read from the caller's frame: [bp+12] is the first argument of the C function.

SCREEN	equ	0b800h			; segment of the screen
DEPTH	equ	4			; bits per dot in MAZEDATA
PAGEB	equ	8000h			; bytes in a full screen
MOUSE_W	equ	1280			; the mouse driver counts this far to the right
COL_SHIFT	equ	5		; from there to columns of characters
STEP	equ	4			; from a cell of the screen to the next one
ROW	equ	360			; to the next row of cells (really 320, but this is never used)
CURBUF	equ	288			; buffer for nine cells
MASKBUF	equ	288			; the cursor's mask in nine cells

codeseg	segment para public 'code'
	assume	cs:codeseg

	include	ENTRY.INC

; Which of the two dots in a byte are see-through: 0fh for each one of color 15.
clear	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0fh
	db	0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0f0h,0ffh

; The 16 colors of the text: a word with four dots.
colors	dw	0,1111h,2222h,3333h,4444h,5555h,6666h,7777h,8888h,9999h
	dw	0aaaah,0bbbbh,0cccch,0ddddh,0eeeeh,0ffffh

; putc: Character al of font 0 at di on the screen. ah: color, in the high half.
;   [bp+8] not 0: reversed. [bp+10] high byte: the cell's flags, 40h if the mouse cursor is
;   on it. Then the character goes into the work buffer, and draw_cell adds the cursor.
;   A character is 32 bytes: 8 lines of 8 dots. The screen has four banks of lines, 2000h
;   apart: down with dx.
putc:
	push	bp
	mov	bp,sp
	sub	sp,8
	push	ds
	push	es
	push	si
	push	di
	push	dx
	push	cx
	push	bx
	mov	bl,al
	xor	bh,bh
	mov	cl,5
	shl	bx,cl
	mov	si,bx
	mov	dx,SCREEN
	mov	es,dx
	lea	bx,colors		; the dots of this color
	mov	al,ah
	xor	ah,ah
	mov	cl,3
	shr	ax,cl
	add	bx,ax
	mov	bx,word ptr cs:[bx]
	mov	word ptr [bp-2],bx
	mov	dx,1ffch
	mov	ax,word ptr cs:blk_font0+2
	mov	ds,ax
	test	word ptr [bp+10],4000h
	je	putc_screen
	jmp	putc_cursor
putc_screen:
	cmp	word ptr [bp+8],0
	jne	putc_rev
	mov	cx,2
putc_lines:
	lodsw				; line in the first bank
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	add	di,dx			; the one below
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	add	di,dx
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	add	di,dx
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	sub	di,5f64h		; back to the first bank
	loop	putc_lines
	jmp	short putc_exit
putc_rev:
	mov	cx,2
putc_rlines:
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,dx
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,dx
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,dx
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	sub	di,5f64h
	loop	putc_rlines
putc_exit:
	pop	bx
	pop	cx
	pop	dx
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; Under the mouse cursor: which of its nine cells is it? cx: offset in the buffers.
putc_cursor:
	mov	bx,cs
	mov	es,bx
	mov	bx,offset old_addr
	xor	cx,cx
putc_which:
	cmp	di,word ptr cs:[bx]
	je	putc_found
	add	cx,32
	add	bx,2
	jmp	putc_which
putc_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	bx,word ptr [bp-2]
	cmp	word ptr [bp+8],0
	jne	putc_crev
	mov	cx,16
putc_byte:
	lodsw
	and	ax,bx
	stosw
	loop	putc_byte
	jmp	short putc_mix
putc_crev:
	mov	cx,16
putc_rbyte:
	lodsw
	not	ax
	and	ax,bx
	stosw
	loop	putc_rbyte
putc_mix:
	pop	cx
	pop	di
	call	draw_cell
	jmp	putc_exit

; putf: Character al of font ah (1 to 4) at di on the screen. [bp+8] high byte: flags of the cell.
putf:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	push	di
	push	dx
	push	cx
	push	bx
	mov	bl,al
	xor	bh,bh
	mov	cl,5
	shl	bx,cl
	mov	si,bx
	mov	dx,word ptr cs:blk_font1+2
	dec	ah
	je	putf_font
	mov	dx,word ptr cs:blk_font2+2
	dec	ah
	je	putf_font
	mov	dx,word ptr cs:blk_font3+2
	dec	ah
	je	putf_font
	mov	dx,word ptr cs:blk_font4+2
putf_font:
	test	word ptr [bp+8],4000h
	je	putf_screen
	jmp	putf_cursor
putf_screen:
	mov	ds,dx
	mov	dx,SCREEN
	mov	es,dx
	mov	bx,1ffch
	mov	dx,5f64h
	mov	cx,2
putf_lines:
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	sub	di,dx
	loop	putf_lines
putf_exit:
	pop	bx
	pop	cx
	pop	dx
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
putf_cursor:
	mov	ds,dx
	mov	bx,cs
	mov	es,bx
	mov	bx,offset old_addr
	xor	cx,cx
putf_which:
	cmp	di,word ptr cs:[bx]
	je	putf_found
	add	cx,32
	add	bx,2
	jmp	putf_which
putf_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,cs
	mov	es,dx
	mov	cx,16
	rep	movsw
	pop	cx
	pop	di
	call	draw_cell
	jmp	putf_exit

; uncover: Background for the cell at di, where no window is. ah: flags of the cell.
uncover:
	push	bp
	mov	bp,sp
	push	ds
	push	es
	push	si
	push	di
	push	dx
	push	cx
	push	bx
	and	ah,40h
	jne	uncover_cursor
	mov	dx,SCREEN
	mov	es,dx
	mov	bx,1ffch
	mov	dx,5f64h
	mov	ax,8888h		; color 8, dark grey
	mov	cx,2
uncover_lines:
	stosw
	stosw
	add	di,bx
	stosw
	stosw
	add	di,bx
	stosw
	stosw
	add	di,bx
	stosw
	stosw
	sub	di,dx
	loop	uncover_lines
uncover_exit:
	pop	bx
	pop	cx
	pop	dx
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
uncover_cursor:
	mov	bx,cs
	mov	es,bx
	mov	bx,offset old_addr
	xor	cx,cx
uncover_which:
	cmp	di,word ptr cs:[bx]
	je	uncover_found
	add	cx,32
	add	bx,2
	jmp	uncover_which
uncover_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,cs
	mov	es,dx
	mov	ax,8888h
	mov	cx,16
	rep	stosw
	pop	cx
	pop	di
	call	draw_cell
	jmp	uncover_exit

	include	LOAD.INC

	ret				; not used

; fill: Fill a rectangle of the hidden page. [bp+12] rect: width, height, x, y in characters,
;   [bp+14] the byte to fill with; [bp-2] lines, [bp-4] address, [bp-6] bytes per line
;   On the hidden page the lines are one after the other, 160 bytes each.
fill:
	push	bp
	mov	bp,sp
	sub	sp,6
	push	ds
	push	es
	push	si
	push	di
	mov	si,word ptr [bp+12]
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	al,byte ptr [si+1]
	xor	ah,ah
	mov	cl,3
	shl	ax,cl
	mov	word ptr [bp-2],ax
	mov	al,byte ptr [si+3]
	xor	ah,ah
	mov	bx,500h
	mul	bx
	mov	bl,byte ptr [si+2]
	xor	bh,bh
	mov	cl,2
	shl	bx,cl
	add	ax,bx
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si]
	xor	ah,ah
	mov	cl,2
	shl	ax,cl
	mov	word ptr [bp-6],ax
	mov	al,byte ptr [bp+14]
fill_line:
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	rep	stosb
	add	word ptr [bp-4],160
	dec	word ptr [bp-2]
	jne	fill_line
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; show: Copy a rectangle of the hidden page to the screen. [bp+12] rect, as for fill.
;   The lines of the hidden page follow one another, and the screen has four banks, so a step
;   is four lines.
;   [bp-2] width, [bp-4] groups of four lines, [bp-6] address on the screen, [bp-8] on the page;
;   the rest is for show_save
show:
	push	bp
	mov	bp,sp
	sub	sp,26
	push	ds
	push	es
	push	di
	push	si
	call	begin_draw
	cld
	mov	bx,word ptr [bp+12]
	mov	al,byte ptr [bx+1]
	xor	ah,ah
	mov	cl,1
	shl	ax,cl
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [bx]
	xor	ah,ah
	mov	word ptr [bp-2],ax
	mov	al,byte ptr [bx+3]
	mov	dx,320
	mul	dx
	mov	cx,ax
	shl	cx,1
	shl	cx,1
	mov	word ptr [bp-8],cx
	mov	dl,byte ptr [bx+2]
	xor	dh,dh
	shl	dx,1
	shl	dx,1
	add	ax,dx
	add	word ptr [bp-8],dx
	mov	word ptr [bp-6],ax
	call	show_save
	mov	ax,SCREEN
	mov	es,ax
	mov	ax,word ptr cs:blk_page+2
	mov	ds,ax
	mov	si,word ptr [bp-8]
show_line:
	mov	di,word ptr [bp-6]
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	di,word ptr [bp-6]
	add	di,2000h
	add	word ptr [bp-8],160
	mov	si,word ptr [bp-8]
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	di,word ptr [bp-6]
	add	di,4000h
	add	word ptr [bp-8],160
	mov	si,word ptr [bp-8]
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	di,word ptr [bp-6]
	add	di,6000h
	add	word ptr [bp-8],160
	mov	si,word ptr [bp-8]
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	cx,word ptr [bp-2]
	rep	movsw
	add	word ptr [bp-6],160
	add	word ptr [bp-8],160
	mov	si,word ptr [bp-8]
	dec	word ptr [bp-4]
	jne	show_line
	call	show_restore		; the hidden page without the cursor again
	call	end_draw
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; For every cell of the rectangle that the cursor is on: save it and draw the cursor into
; it. It uses the frame of show: [bp-10] where to save, [bp-14] and [bp-16] cell number,
; [bp-18] address on the screen, [bp-20], [bp-24] and [bp-26] on the page, [bp-22] height
show_save:
	cmp	byte ptr cs:cursor_on,1
	jne	show_save_exit
	mov	ax,word ptr [bp-8]
	mov	word ptr [bp-24],ax
	mov	word ptr [bp-26],ax
	mov	word ptr [bp-20],ax
	mov	ax,word ptr cs:under_new
	mov	word ptr [bp-10],ax
	mov	cl,byte ptr [bx+1]
	xor	ch,ch
	mov	word ptr [bp-22],cx
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	mov	cx,ax
	mov	al,byte ptr [bx+3]
	mov	dl,40
	mul	dl
	add	ax,cx
	mov	word ptr [bp-14],ax
	mov	word ptr [bp-16],ax
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,cs
	mov	es,ax
	mov	si,word ptr [bp-6]
	mov	word ptr [bp-18],si
	mov	bx,word ptr [bp-14]
	mov	cx,word ptr [bp-22]
show_save_row:
	push	cx
	mov	cx,word ptr [bp-2]
show_save_cell:
	mov	al,byte ptr [bx]
	and	al,40h			; is the cursor on this cell?
	je	show_save_next
	call	save_cell
	call	cursor_cell
show_save_next:
	inc	bx
	add	si,4
	add	word ptr [bp-24],4
	loop	show_save_cell
	add	word ptr [bp-14],40
	mov	bx,word ptr [bp-14]
	add	word ptr [bp-18],320
	mov	si,word ptr [bp-18]
	add	word ptr [bp-26],500h
	mov	ax,word ptr [bp-26]
	mov	word ptr [bp-24],ax
	pop	cx
	loop	show_save_row
show_save_exit:
	ret

; Save the cell at si of the hidden page.
save_cell:
	push	bx
	push	cx
	push	ds
	push	si
	mov	di,word ptr [bp-10]
	mov	ax,word ptr cs:blk_page+2
	mov	ds,ax
	mov	bx,156
	mov	cx,8
	mov	si,word ptr [bp-24]
save_line:
	movsw
	movsw
	add	si,bx
	loop	save_line
	mov	word ptr [bp-10],di
	pop	si
	pop	ds
	pop	cx
	pop	bx
	ret

; Draw the cursor into the cell at si of the hidden page. What was there goes into the
; buffer under too: that is what the cursor will cover now.
cursor_cell:
	push	bx
	push	cx
	push	ds
	push	si
	mov	bx,cs
	mov	ds,bx
	mov	bx,offset old_addr
	xor	cx,cx
cursor_which:
	cmp	si,word ptr cs:[bx]
	je	cursor_found
	add	cx,32
	add	bx,2
	jmp	cursor_which
cursor_found:
	push	cx
	mov	di,word ptr cs:under
	add	di,cx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	bx,156
	mov	si,word ptr [bp-24]
	mov	cx,8
cursor_save:
	movsw
	movsw
	add	si,bx
	loop	cursor_save
	pop	cx
	mov	ax,cs
	mov	ds,ax
	push	es
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	si,offset shape_now
	mov	di,word ptr [bp-24]
	mov	bx,offset mask_now
	add	bx,cx
	add	si,cx
	mov	cx,8
cursor_lines:
	mov	dl,byte ptr [bx]
	mov	dh,dl			; only where the mask has a 1 ...
	not	dh
	mov	al,byte ptr [si]
	and	byte ptr es:[di],dh	; ... the shape replaces the picture
	and	al,dl
	or	byte ptr es:[di],al
	inc	si
	inc	di
	inc	bx
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	mov	al,byte ptr [si]
	and	byte ptr es:[di],dh
	and	al,dl
	or	byte ptr es:[di],al
	inc	si
	inc	di
	inc	bx
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	mov	al,byte ptr [si]
	and	byte ptr es:[di],dh
	and	al,dl
	or	byte ptr es:[di],al
	inc	si
	inc	di
	inc	bx
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	mov	al,byte ptr [si]
	and	byte ptr es:[di],dh
	and	al,dl
	or	byte ptr es:[di],al
	add	di,157
	inc	si
	inc	bx
	loop	cursor_lines
	pop	es
	pop	si
	pop	ds
	pop	cx
	pop	bx
	ret

; Put back the cells of the hidden page that show_save has changed.
show_restore:
	cmp	byte ptr cs:cursor_on,1
	jne	show_rest_exit
	mov	ax,word ptr cs:under_new
	mov	word ptr [bp-10],ax
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	di,word ptr [bp-20]
	mov	bx,word ptr [bp-16]
	mov	cx,word ptr [bp-22]
show_rest_row:
	push	cx
	mov	cx,word ptr [bp-2]
show_rest_cell:
	mov	al,byte ptr [bx]
	and	al,40h
	je	show_rest_next
	call	restore_cell
show_rest_next:
	inc	bx
	add	di,4
	loop	show_rest_cell
	add	word ptr [bp-16],40
	mov	bx,word ptr [bp-16]
	add	word ptr [bp-20],500h
	mov	di,word ptr [bp-20]
	pop	cx
	loop	show_rest_row
show_rest_exit:
	ret

; Put back one cell at di of the hidden page.
restore_cell:
	push	bx
	push	cx
	push	ds
	push	di
	mov	si,word ptr [bp-10]
	mov	ax,cs
	mov	ds,ax
	mov	bx,156
	mov	cx,8
restore_line:
	movsw
	movsw
	add	di,bx
	loop	restore_line
	mov	word ptr [bp-10],si
	pop	di
	pop	ds
	pop	cx
	pop	bx
	ret

; piece: Draw a piece of the maze view on the hidden page, over the full height of its shape.
;   [bp+12] piece, [bp+14] not 0: mix with what is there by or
;   [bp+16] -1, or draw it mirrored: the piece whose place and width to use
;   [bp-4] words or bytes to draw in a line, [bp-6] bytes per line of the shape
piece:
	push	bp
	mov	bp,sp
	sub	sp,14
	push	ds
	push	es
	push	di
	push	si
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
	xor	ah,ah
	mov	al,byte ptr [si+4]	; columns
	or	ax,ax
	jne	piece_cols
	jmp	piece_exit		; nothing to draw
piece_cols:
	shl	ax,1
	mov	word ptr [bp-4],ax	; words
	mov	al,byte ptr [si+1]	; screen column plus first column of the shape
	mov	dl,4
	imul	dl
	mov	bl,byte ptr [si+3]
	xor	bh,bh
	shl	bx,1
	shl	bx,1
	add	ax,bx
	mov	di,ax
	mov	al,byte ptr [si+2]	; line
	xor	ah,ah
	mov	cx,160
	mul	cx
	add	di,ax
	mov	al,byte ptr [si]	; its shape
	mov	bl,5
	mul	bl
	add	ax,word ptr cs:shapes
	mov	bx,ax
	mov	al,byte ptr [bx+3]
	xor	ah,ah
	shl	ax,1
	shl	ax,1
	mov	word ptr [bp-6],ax
	mov	cl,byte ptr [bx+4]
	xor	ch,ch
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	xor	dh,dh
	mov	dl,byte ptr [si+3]
	shl	dx,1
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
	add	di,160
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
	shl	ax,1
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si+1]
	mov	dl,4
	imul	dl
	mov	bl,byte ptr [si+3]
	xor	bh,bh
	shl	bx,1
	shl	bx,1
	add	ax,bx
	mov	di,ax
	mov	al,byte ptr [si+2]
	xor	ah,ah
	mov	cx,160
	mul	cx
	add	di,ax
	mov	bx,word ptr [bp-2]
	mov	al,byte ptr [bx+3]
	xor	ah,ah
	shl	ax,1
	shl	ax,1
	mov	word ptr [bp-6],ax
	mov	cl,byte ptr [bx+4]
	xor	ch,ch
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	xor	dh,dh
	mov	dl,byte ptr [bx+3]
	shl	dx,1
	shl	dx,1
	dec	dx			; start with the last column and go left
	add	ax,dx
	mov	dl,byte ptr [si+3]
	xor	dh,dh
	shl	dx,1
	shl	dx,1
	sub	ax,dx
	mov	dx,ds
	add	dx,word ptr [bx]
	mov	ds,dx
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
	mov	bx,cx
	mov	cl,4			; exchange the two dots
	mov	al,byte ptr [si]
	dec	si
	rol	al,cl
	or	al,byte ptr es:[di]
	stosb
	mov	cx,bx
	loop	piece_mor
	jmp	short piece_mnext
piece_mcopy:
	mov	bx,cx
	mov	cl,4
	mov	al,byte ptr [si]
	dec	si
	rol	al,cl
	stosb
	mov	cx,bx
	loop	piece_mcopy
piece_mnext:
	pop	di
	add	di,160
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

; page_cell: Copy the cell at di on the screen from the hidden page. [bp+8] high byte: flags
;   of the cell.
page_cell:
	push	bp
	mov	bp,sp
	sub	sp,6
	push	ds
	push	es
	push	si
	push	di
	push	dx
	push	cx
	push	bx
	test	word ptr [bp+8],4000h
	jne	page_cursor
	mov	dx,SCREEN
	mov	es,dx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx			; from the address on the screen to the one on the page
	mov	ax,di
	xor	dx,dx
	mov	bx,320
	div	bx
	push	dx
	mov	cx,500h
	mul	cx
	pop	si
	add	si,ax
	mov	bx,1ffch
	mov	dx,156
	mov	cx,2
page_lines:
	movsw
	movsw
	add	di,bx
	add	si,dx
	movsw
	movsw
	add	di,bx
	add	si,dx
	movsw
	movsw
	add	di,bx
	add	si,dx
	movsw
	movsw
	sub	di,5f64h
	add	si,dx
	loop	page_lines
page_exit:
	pop	bx
	pop	cx
	pop	dx
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret
page_cursor:
	mov	word ptr [bp-2],di
	mov	bx,cs
	mov	es,bx
	mov	bx,offset old_addr
	xor	cx,cx
page_which:
	cmp	di,word ptr cs:[bx]
	je	page_found
	add	cx,32
	add	bx,2
	jmp	page_which
page_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	ax,word ptr [bp-2]
	xor	dx,dx
	mov	bx,160
	div	bx
	push	dx
	mov	cx,640
	mul	cx
	pop	si
	add	si,ax
	mov	bx,156
	mov	cx,8
page_line:
	movsw
	movsw
	add	si,bx
	loop	page_line
	pop	cx
	pop	di
	call	draw_cell
	jmp	page_exit

	include	MSHOW.INC

; mhide: Hide the mouse cursor and stop the events.
mhide:
	push	bp
	mov	bp,sp
	cmp	byte ptr cs:cursor_on,0
	je	mhide_exit
	mov	byte ptr cs:cursor_on,0
	mov	ax,0
	int	33h
	push	ds
	push	es
	push	di
	push	si
	mov	di,word ptr cs:old_addr	; what the cursor covers
	mov	si,word ptr cs:under
	mov	ax,cs
	mov	ds,ax
	mov	ax,SCREEN
	mov	es,ax
	mov	bx,1ffch
	mov	dx,5f64h
	mov	cx,3
mhide_row:
	push	cx
	push	di
	mov	cx,3
mhide_cell:
	push	cx
	push	di
	mov	cx,2
mhide_line:
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	sub	di,dx
	loop	mhide_line
	pop	di
	pop	cx
	add	di,4
	loop	mhide_cell
	pop	di
	pop	cx
	add	di,320
	loop	mhide_row
	pop	si
	pop	di
	pop	es
	pop	ds
mhide_exit:
	mov	sp,bp
	pop	bp
	ret

	include	MOUSE.INC

; The arrow: 16 lines of 16 dots, half a byte each, and which dots belong to it.
cur_shape	db	0,0,0,0,0,0,0,0	; ................
	db	5,55h,55h,55h,0,0,0,0	; .5555555........
	db	5,4ch,0cch,5dh,0,0,0,0	; .54ccc5d........
	db	5,14h,0c5h,0d0h,0,0,0,0	; .514c5d.........
	db	5,44h,55h,0,0,0,0,0	; .54455..........
	db	5,45h,55h,0d0h,0,0,0,0	; .54555d.........
	db	5,5dh,5,5dh,0,0,0,0	; .55d.55d........
	db	5,0d0h,0,55h,0d0h,0,0,0	; .5d...55d.......
	db	0,0,0,5,5dh,0,0,0	; .......55d......
	db	0,0,0,0,55h,0d0h,0,0	; ........55d.....
	db	0,0,0,0,5,0,0,0		; .........5......
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................
cur_mask	db	0ffh,0ffh,0ffh,0ffh,0f0h,0,0,0	; fffffffff.......
	db	0ffh,0ffh,0ffh,0ffh,0f0h,0,0,0	; fffffffff.......
	db	0ffh,0ffh,0ffh,0ffh,0f0h,0,0,0	; fffffffff.......
	db	0ffh,0ffh,0ffh,0ffh,0,0,0,0	; ffffffff........
	db	0ffh,0ffh,0ffh,0ffh,0,0,0,0	; ffffffff........
	db	0ffh,0ffh,0ffh,0ffh,0f0h,0,0,0	; fffffffff.......
	db	0ffh,0ffh,0ffh,0ffh,0ffh,0,0,0	; ffffffffff......
	db	0ffh,0ffh,0ffh,0ffh,0ffh,0f0h,0,0	; fffffffffff.....
	db	0ffh,0f0h,0fh,0ffh,0ffh,0ffh,0,0	; fff..fffffff....
	db	0,0,0,0ffh,0ffh,0ffh,0,0	; ......ffffff....
	db	0,0,0,0fh,0ffh,0ffh,0,0	; .......fffff....
	db	0,0,0,0,0ffh,0f0h,0,0	; ........fff.....
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................
	db	0,0,0,0,0,0,0,0		; ................

	include	CLICK.INC

moves	proc	far
; move_to: Move the cursor to cx, dx.
move_to:
	cmp	cx,500h
	jb	move_in
	mov	cx,4ffh			; the event can report more
move_in:
	mov	word ptr cs:new_x,cx
	mov	word ptr cs:new_y,dx
	call	mark_cells

; move_cursor: Draw the cursor at new_x, new_y and restore its old place.
move_cursor:
	mov	si,word ptr cs:old_cells
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	ax,word ptr cs:new_y
	mov	cl,3
	shr	ax,cl
	mov	dx,ax			; row
	mov	bl,25			; rows to the edge of the screen
	sub	bl,al
	mov	byte ptr cs:new_rows,bl
	mov	bl,40
	mul	bl			; cell number
	mov	bx,word ptr cs:new_x
	mov	cl,5
	shr	bx,cl
	add	ax,bx
	mov	cl,40			; columns to the edge
	sub	cl,bl
	mov	byte ptr cs:new_cols,cl
	mov	di,ax
	mov	ax,320			; address
	mul	dx
	mov	cl,2
	shl	bx,cl
	add	ax,bx
	mov	si,ax
	mov	bx,offset new_addr
	mov	cx,3
move_addr:
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,4
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,4
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,312
	loop	move_addr
	mov	ax,di
	mov	bx,offset new_cells
	mov	cx,3
move_cell:
	mov	word ptr cs:[bx],ax
	add	bx,2
	inc	ax
	mov	word ptr cs:[bx],ax
	add	bx,2
	inc	ax
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,38
	loop	move_cell

; Get the background of the nine new cells. Where the old cursor is in the way, it comes
; from its buffer; these cells lose their mark.
	mov	bx,di
	mov	di,word ptr cs:under_new
	mov	ax,cs
	mov	es,ax
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,4
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,4
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,312
	add	bx,38
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,4
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,4
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,312
	add	bx,38
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,4
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,4
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell

; Put the cursor together with the background in work.
	mov	ax,cs
	mov	es,ax
	mov	ds,ax
	mov	di,offset work
	mov	si,word ptr cs:under_new
	mov	cx,288
	rep	movsb
	mov	dx,word ptr cs:new_y
	and	dx,7			; line inside the cell
	push	dx
	mov	cx,word ptr cs:new_x
	shr	cx,1
	shr	cx,1
	and	cl,7			; dot inside the cell
	mov	si,offset cur_shape	; the upper row of cells
	mov	di,offset shape_now
	add	di,dx
	add	di,dx
	add	di,dx
	add	di,dx
	mov	dh,dl
	mov	dl,8
	sub	dl,dh
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	call	shift_shape
	mov	dl,8
	add	di,64			; the middle one
	call	shift_shape
	or	dh,dh
	je	move_mask
	mov	dl,dh			; the rest in the lower one
	add	di,64
	call	shift_shape
move_mask:
	mov	di,offset mask_now
	push	cx
	mov	cx,144
	xor	ax,ax
	rep	stosw
	pop	cx
	pop	dx
	mov	si,offset cur_mask
	mov	di,offset mask_now
	add	di,dx
	add	di,dx
	add	di,dx
	add	di,dx
	mov	dh,dl
	mov	dl,8
	sub	dl,dh
	call	shift_shape
	mov	dl,8
	add	di,64
	call	shift_shape
	or	dh,dh
	je	move_draw
	mov	dl,dh
	add	di,64
	call	shift_shape

; Draw the cells that are on the screen: row by row, up to three columns.
move_draw:
	call	mix_shape
	mov	di,word ptr cs:new_addr
	mov	si,offset work
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	jne	move_col2
	add	di,320
	add	si,64
	jmp	short move_row2
move_col2:
	add	di,4
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	jne	move_col3
	add	di,316
	add	si,32
	jmp	short move_row2
move_col3:
	add	di,4
	call	put_cell
	add	di,312
move_row2:
	cmp	byte ptr cs:new_rows,1
	je	move_old
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	jne	move_col2b
	add	di,320
	add	si,64
	jmp	short move_row3
move_col2b:
	add	di,4
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	jne	move_col3b
	add	di,316
	add	si,32
	jmp	short move_row3
move_col3b:
	add	di,4
	call	put_cell
	add	di,312
move_row3:
	cmp	byte ptr cs:new_rows,2
	je	move_old
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	je	move_old
	add	di,4
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	je	move_old
	add	di,4
	call	put_cell

; Restore the old cells that still have their mark, so they are not under the new cursor.
move_old:
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	bx,word ptr cs:old_cells
	mov	di,word ptr cs:old_addr
	mov	si,word ptr cs:under
	call	uncover_cell
	inc	bx
	add	di,4
	call	uncover_cell
	inc	bx
	add	di,4
	call	uncover_cell
	add	bx,38
	add	di,312
	call	uncover_cell
	inc	bx
	add	di,4
	call	uncover_cell
	inc	bx
	add	di,4
	call	uncover_cell
	add	bx,38
	add	di,312
	call	uncover_cell
	inc	bx
	add	di,4
	call	uncover_cell
	inc	bx
	add	di,4
	call	uncover_cell

; The new place becomes the old one.
	mov	ax,word ptr cs:under
	mov	bx,word ptr cs:under_new
	mov	word ptr cs:under_new,ax
	mov	word ptr cs:under,bx
	mov	ax,word ptr cs:new_x
	mov	word ptr cs:last_x,ax
	mov	ax,word ptr cs:new_y
	mov	word ptr cs:last_y,ax
	mov	al,byte ptr cs:new_rows
	mov	byte ptr cs:old_rows,al
	mov	al,byte ptr cs:new_cols
	mov	byte ptr cs:old_cols,al
	mov	ax,cs
	mov	es,ax
	mov	ds,ax
	mov	si,offset new_cells
	mov	di,offset old_cells
	mov	cx,18
	rep	movsb
	mov	si,offset new_addr
	mov	di,offset old_addr
	mov	cx,18
	rep	movsb
	ret
moves	endp

	include	MARK.INC

; Background of a new cell into the buffer at es:di. bx: cell, si: its address on the screen,
; al: its old flags.
get_cell:
	and	al,40h
	je	get_screen
	push	si
	push	ds
	push	di
	mov	ax,cs
	mov	ds,ax
	mov	ax,0
	mov	si,offset old_cells
get_which:
	cmp	bx,word ptr cs:[si]
	je	get_found
	inc	ax
	add	si,2
	jmp	get_which
get_found:
	mov	cl,5
	shl	ax,cl
	mov	si,word ptr cs:under
	add	si,ax
	mov	cx,16
	cld
	rep	movsw
	pop	di
	add	di,32
	pop	ds
	pop	si
	jmp	short get_exit
get_screen:
	push	si
	push	ds
	push	di
	mov	ax,SCREEN
	mov	ds,ax
	cld
	mov	cx,2
get_line:
	movsw
	movsw
	add	si,1ffch
	movsw
	movsw
	add	si,1ffch
	movsw
	movsw
	add	si,1ffch
	movsw
	movsw
	sub	si,5f64h
	loop	get_line
	pop	di
	add	di,32
	pop	ds
	pop	si
get_exit:
	ret

; Restore cell bx at di from the buffer at si, if it still has its mark.
uncover_cell:
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	and	al,40h
	jne	put_cell
	add	si,32
	ret

; Draw the cell at cs:si at di on the screen, and go to the next one.
put_cell:
	push	ds
	push	es
	push	di
	push	si
	push	bx
	mov	ax,SCREEN
	mov	es,ax
	mov	ax,cs
	mov	ds,ax
	mov	bx,1ffch
	mov	dx,5f64h
	mov	cx,2
put_line:
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	add	di,bx
	movsw
	movsw
	sub	di,dx
	loop	put_line
	pop	bx
	pop	si
	add	si,32
	pop	di
	pop	es
	pop	ds
	ret

; Shift dl lines of the arrow (then of the mask) at si by cl dots into three cells each,
; 32 bytes apart: whole bytes by one of four loops, and a single dot by bits.
shift_shape:
	mov	ch,cl
	xor	bx,bx
	mov	bl,cl
	shr	bx,1
	and	cl,1
	shl	cl,1
	shl	cl,1
	or	bx,bx
	je	shift_0
	cmp	bl,1
	je	shift_1
	cmp	bl,2
	je	shift_j2
	jmp	shift_3
shift_j2:
	jmp	shift_2
shift_0:
	push	dx
	mov	ah,byte ptr [si]
	mov	al,byte ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di],ah
	mov	byte ptr [di+1],al
	mov	ah,byte ptr [si+1]
	mov	al,byte ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di+2],al
	mov	ah,byte ptr [si+2]
	mov	al,byte ptr [si+3]
	shr	ax,cl
	mov	byte ptr [di+3],al
	mov	ah,byte ptr [si+3]
	mov	al,byte ptr [si+4]
	shr	ax,cl
	mov	byte ptr [di+32],al
	mov	ah,byte ptr [si+4]
	mov	al,byte ptr [si+5]
	shr	ax,cl
	mov	byte ptr [di+33],al
	mov	ah,byte ptr [si+5]
	mov	al,byte ptr [si+6]
	shr	ax,cl
	mov	byte ptr [di+34],al
	mov	ah,byte ptr [si+6]
	mov	al,byte ptr [si+7]
	shr	ax,cl
	mov	byte ptr [di+35],al
	mov	ah,byte ptr [si+7]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+64],al
	add	si,8
	add	di,4
	pop	dx
	dec	dl
	jne	shift_0
	mov	cl,ch
	ret
shift_1:
	push	dx
	mov	ah,byte ptr [si]
	mov	al,byte ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+1],ah
	mov	byte ptr [di+2],al
	mov	ah,byte ptr [si+1]
	mov	al,byte ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di+3],al
	mov	ah,byte ptr [si+2]
	mov	al,byte ptr [si+3]
	shr	ax,cl
	mov	byte ptr [di+32],al
	mov	ah,byte ptr [si+3]
	mov	al,byte ptr [si+4]
	shr	ax,cl
	mov	byte ptr [di+33],al
	mov	ah,byte ptr [si+4]
	mov	al,byte ptr [si+5]
	shr	ax,cl
	mov	byte ptr [di+34],al
	mov	ah,byte ptr [si+5]
	mov	al,byte ptr [si+6]
	shr	ax,cl
	mov	byte ptr [di+35],al
	mov	ah,byte ptr [si+6]
	mov	al,byte ptr [si+7]
	shr	ax,cl
	mov	byte ptr [di+64],al
	mov	ah,byte ptr [si+7]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+65],al
	add	si,8
	add	di,4
	pop	dx
	dec	dl
	jne	shift_1
	mov	cl,ch
	ret
shift_2:
	push	dx
	mov	ah,byte ptr [si]
	mov	al,byte ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+2],ah
	mov	byte ptr [di+3],al
	mov	ah,byte ptr [si+1]
	mov	al,byte ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di+32],al
	mov	ah,byte ptr [si+2]
	mov	al,byte ptr [si+3]
	shr	ax,cl
	mov	byte ptr [di+33],al
	mov	ah,byte ptr [si+3]
	mov	al,byte ptr [si+4]
	shr	ax,cl
	mov	byte ptr [di+34],al
	mov	ah,byte ptr [si+4]
	mov	al,byte ptr [si+5]
	shr	ax,cl
	mov	byte ptr [di+35],al
	mov	ah,byte ptr [si+5]
	mov	al,byte ptr [si+6]
	shr	ax,cl
	mov	byte ptr [di+64],al
	mov	ah,byte ptr [si+6]
	mov	al,byte ptr [si+7]
	shr	ax,cl
	mov	byte ptr [di+65],al
	mov	ah,byte ptr [si+7]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+66],al
	add	si,8
	add	di,4
	pop	dx
	dec	dl
	jne	shift_2
	mov	cl,ch
	ret
shift_3:
	push	dx
	mov	ah,byte ptr [si]
	mov	al,byte ptr [si+1]
	shr	ax,cl
	mov	byte ptr [di+3],ah
	mov	byte ptr [di+32],al
	mov	ah,byte ptr [si+1]
	mov	al,byte ptr [si+2]
	shr	ax,cl
	mov	byte ptr [di+33],al
	mov	ah,byte ptr [si+2]
	mov	al,byte ptr [si+3]
	shr	ax,cl
	mov	byte ptr [di+34],al
	mov	ah,byte ptr [si+3]
	mov	al,byte ptr [si+4]
	shr	ax,cl
	mov	byte ptr [di+35],al
	mov	ah,byte ptr [si+4]
	mov	al,byte ptr [si+5]
	shr	ax,cl
	mov	byte ptr [di+64],al
	mov	ah,byte ptr [si+5]
	mov	al,byte ptr [si+6]
	shr	ax,cl
	mov	byte ptr [di+65],al
	mov	ah,byte ptr [si+6]
	mov	al,byte ptr [si+7]
	shr	ax,cl
	mov	byte ptr [di+66],al
	mov	ah,byte ptr [si+7]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+67],al
	add	si,8
	add	di,4
	pop	dx
	dec	dl
	jne	shift_3
	mov	cl,ch
	ret

; Draw the moved arrow on top of the background in work.
mix_shape:
	mov	si,offset shape_now
	mov	di,offset work
	mov	bx,offset mask_now
	mov	cx,288
mix_byte:
	lodsb
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	and	byte ptr [di],dh
	and	al,dl
	or	byte ptr [di],al
	inc	di
	inc	bx
	loop	mix_byte
	ret

; draw_cell: One of the cells under the cursor has changed: work has the new contents at offset
; cx. Save them in under, draw the cursor on top, and the cell at di on the screen.
draw_cell:
	push	di
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	push	cx
	mov	si,offset work
	mov	di,word ptr cs:under
	add	si,cx
	add	di,cx
	mov	cx,16
	rep	movsw
	pop	cx
	mov	si,offset shape_now
	mov	di,offset work
	mov	bx,offset mask_now
	add	bx,cx
	add	si,cx
	add	di,cx
	push	di
	mov	cx,32
draw_byte:
	mov	al,byte ptr [si]
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	and	byte ptr [di],dh
	and	al,dl
	or	byte ptr [di],al
	inc	si
	inc	di
	inc	bx
	loop	draw_byte
	pop	si
	pop	di
	call	put_cell
	ret

; unpack: Unpack a picture into a slot. [bp+12] file, [bp+14] position, long (the caller's length
;   at [bp+18] is not used), [bp+22] slot; [bp-2] segment of the slot
; The .PIC files are the same for all cards, so the tiles are then changed from four planes
; to two dots in a byte.
unpack:
	push	bp
	mov	bp,sp
	sub	sp,8
	push	ds
	push	es
	push	si
	push	di
	mov	ax,word ptr [bp+22]
	shl	ax,1
	mov	bx,offset slots
	add	bx,ax
	mov	ax,word ptr cs:[bx]
	mov	bx,word ptr cs:blk_slots+2
	add	bx,ax
	mov	word ptr [bp-2],bx
	mov	es,bx
	mov	ds,word ptr cs:blk_load+2
	mov	ah,42h			; go to the position
	mov	al,0
	mov	bx,word ptr [bp+12]
	mov	cx,word ptr [bp+16]
	mov	dx,word ptr [bp+14]
	int	21h
	xor	di,di
unpack_read:
	xor	dx,dx
	mov	bx,word ptr [bp+12]
	mov	cx,1000h		; 4 KB
	mov	ah,3fh
	int	21h
	xor	si,si
unpack_run:
	cmp	si,0fffh
	jae	unpack_read
	xor	cx,cx
	lodsb
	or	al,al
	je	unpack_tiles		; 0: the end
	test	al,80h
	jne	unpack_rep
	mov	cl,al
	rep	movsb			; this many bytes as they are
	jmp	unpack_run
unpack_rep:
	neg	al			; one byte, many times
	mov	cl,al
	lodsb
	rep	stosb
	jmp	unpack_run
unpack_tiles:
	mov	ax,di
	sub	ax,600			; the headers, 25 of 24 bytes, stay as they are
	mov	cl,5
	shr	ax,cl			; bytes to tiles
	mov	cx,ax
	mov	si,600
	mov	bx,offset pairs
	mov	es,word ptr [bp-2]
	mov	ax,cs
	mov	ds,ax
	mov	word ptr [bp-4],si
unpack_tile:
	push	cx
	mov	si,word ptr [bp-4]
	call	pack_tile
	add	word ptr [bp-4],32
	pop	cx
	loop	unpack_tile
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

tile	db	32 dup (0)

; Change the tile at es:si. For every two dots of a line, the two bits of each plane together
; are the index into pairs, which has the two colors as halves of a byte.
pack_tile:
	push	si
	mov	di,offset tile
	mov	cx,8
pack_line:
	push	cx			; dots 0 and 1
	mov	cl,6
	mov	ah,byte ptr es:[si]
	mov	ch,0c0h
	and	ah,ch
	shr	ah,cl
	mov	al,byte ptr es:[si+8]
	and	al,ch
	mov	cl,4
	shr	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	shr	al,1
	shr	al,1
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	or	al,ah
	xlat	byte ptr [bx]
	mov	byte ptr [di],al
	inc	di
	mov	ch,30h
	mov	ah,byte ptr es:[si]
	and	ah,ch
	mov	cl,4			; dots 2 and 3
	shr	ah,cl
	mov	al,byte ptr es:[si+8]
	and	al,ch
	mov	cl,2
	shr	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	shl	al,1
	shl	al,1
	or	al,ah
	xlat	byte ptr [bx]
	mov	byte ptr [di],al
	inc	di
	mov	cl,2
	mov	ah,byte ptr es:[si]	; dots 4 and 5
	mov	ch,12
	and	ah,ch
	shr	ah,cl
	mov	al,byte ptr es:[si+8]
	and	al,ch
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	shl	al,1
	shl	al,1
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	mov	cl,4
	shl	al,cl
	or	al,ah
	xlat	byte ptr [bx]
	mov	byte ptr [di],al
	inc	di
	mov	ch,3
	mov	ah,byte ptr es:[si]
	and	ah,ch
	mov	al,byte ptr es:[si+8]	; dots 6 and 7
	and	al,ch
	mov	cl,2
	shl	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+16]
	and	al,ch
	mov	cl,4
	shl	al,cl
	or	ah,al
	mov	al,byte ptr es:[si+24]
	and	al,ch
	mov	cl,6
	shl	al,cl
	or	al,ah
	xlat	byte ptr [bx]
	mov	byte ptr [di],al
	inc	di
	inc	si
	pop	cx
	loop	pack_jump
	pop	di
	mov	si,offset tile
	mov	cx,32
	rep	movsb
	ret
pack_jump:
	jmp	pack_line

; frames: Draw a list of frames of a picture on top of each other.
;   [bp+12] slot, [bp+14] x, [bp+16] y, [bp+18] left edge, [bp+20] right edge, in dots,
;   [bp+22] 1 mirrored, 2 upside down, [bp+24] not 0: to the screen, does nothing here,
;   [bp+26] numbers of the frames, 0 ends the list
;   [bp-2], [bp-4] width and height in tiles, as in the first frame
; They are put together in blk_load: 32 bytes for each tile of 8 x 8 dots.
frames:
	push	bp
	mov	bp,sp
	sub	sp,16
	push	ds
	push	es
	push	si
	push	di
	push	ds
	pop	es
	push	es
	mov	ax,word ptr cs:blk_load+2
	mov	es,ax
	mov	di,0
	mov	cx,1400h
	mov	al,0ffh			; all dots in color 15, see-through
	rep	stosb
	pop	es
	mov	ax,word ptr [bp+12]
	shl	ax,1
	mov	bx,offset slots
	add	bx,ax
	mov	ax,word ptr cs:[bx]
	mov	bx,word ptr cs:blk_slots+2
	add	bx,ax
	mov	ds,bx
	mov	si,word ptr [bp+26]
	mov	al,byte ptr es:[si]
	dec	al
	mov	bl,24			; header: 24 bytes a frame
	mul	bl
	mov	bx,ax
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	mov	word ptr [bp-2],ax
	mov	cx,ax
	mov	al,byte ptr [bx+3]
	mov	word ptr [bp-4],ax
	or	ax,cx
	jne	frames_next
	jmp	frames_exit
frames_next:
	mov	si,word ptr [bp+26]
	inc	word ptr [bp+26]
	mov	al,byte ptr es:[si]
	or	al,al
	je	frames_mirror
	call	add_frame
	jmp	frames_next

; Mirrored: add_frame has the tiles in opposite order, so only the dots in them are left.
frames_mirror:
	test	word ptr [bp+22],1
	je	frames_turn
	push	es
	push	ds
	mov	ax,word ptr cs:blk_load+2
	mov	es,ax
	mov	ax,cs
	mov	ds,ax
	mov	di,0
	mov	ax,word ptr [bp-2]
	mov	bx,word ptr [bp-4]
	mul	bl
	mov	cl,3
	shl	ax,cl
	mov	cx,ax
frames_mline:
	mov	bx,cx			; four bytes, eight dots, in opposite order
	mov	cl,4
	mov	al,byte ptr es:[di]
	rol	al,cl
	mov	ah,al
	mov	al,byte ptr es:[di+3]
	rol	al,cl
	mov	byte ptr es:[di],al
	mov	byte ptr es:[di+3],ah
	mov	al,byte ptr es:[di+1]
	rol	al,cl
	mov	ah,al
	mov	al,byte ptr es:[di+2]
	rol	al,cl
	mov	byte ptr es:[di+1],al
	mov	byte ptr es:[di+2],ah
	add	di,4
	mov	cx,bx
	loop	frames_mline
	pop	ds
	pop	es

; Upside down, in the same way.
frames_turn:
	test	word ptr [bp+22],2
	je	frames_left
	push	ds
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	cx,word ptr [bp-2]
	mov	ax,word ptr [bp-4]
	mul	cl
	mov	cx,ax
	mov	si,0
frames_tile:
	mov	ax,word ptr [si]	; the line at 0 and the one at 28, and so on
	xchg	word ptr [si+28],ax
	mov	word ptr [si],ax
	mov	ax,word ptr [si+2]
	xchg	word ptr [si+30],ax
	mov	word ptr [si+2],ax
	mov	ax,word ptr [si+4]
	xchg	word ptr [si+24],ax
	mov	word ptr [si+4],ax
	mov	ax,word ptr [si+6]
	xchg	word ptr [si+26],ax
	mov	word ptr [si+6],ax
	mov	ax,word ptr [si+8]
	xchg	word ptr [si+20],ax
	mov	word ptr [si+8],ax
	mov	ax,word ptr [si+10]
	xchg	word ptr [si+22],ax
	mov	word ptr [si+10],ax
	mov	ax,word ptr [si+12]
	xchg	word ptr [si+16],ax
	mov	word ptr [si+12],ax
	mov	ax,word ptr [si+14]
	xchg	word ptr [si+18],ax
	mov	word ptr [si+14],ax
	add	si,32
	loop	frames_tile
	pop	ds

; Make everything left of the left edge see-through: [bp-6] dots to go, [bp-10] place,
; [bp-8] from the end of a tile to the same column in the next row, [bp-14] from there to the
; next tile. First whole tiles, then half of one (a word), then the last dots.
frames_left:
	mov	word ptr [bp-14],32
	mov	ax,word ptr [bp+14]
	cmp	ax,word ptr [bp+18]
	jl	frames_l1
	jmp	frames_right
frames_l1:
	mov	bx,word ptr [bp+18]
	sub	bx,ax
	mov	ax,word ptr [bp-2]
	mov	cl,3
	shl	ax,cl
	cmp	bx,ax
	jb	frames_l2
	jmp	frames_exit		; all of it
frames_l2:
	mov	word ptr [bp-6],bx
	mov	word ptr [bp-10],0
frames_lcol:
	mov	bx,word ptr [bp-6]
	or	bx,bx
	jne	frames_l3
	jmp	frames_right
frames_l3:
	mov	bx,word ptr [bp-6]
	cmp	bx,8			; a whole column of tiles?
	jb	frames_lhalf
	sub	word ptr [bp-6],8
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_lfull:
	push	cx
	mov	cx,16
	mov	ax,0ffffh
	rep	stosw
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_lfull
	add	word ptr [bp-10],32
	jmp	frames_lcol
frames_lhalf:
	mov	bx,word ptr [bp-6]
	cmp	bx,4
	jb	frames_lpart
	sub	word ptr [bp-6],4
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_lhrow:
	push	cx
	mov	cx,8
	mov	ax,0ffffh
frames_lhword:
	stosw
	add	di,2
	loop	frames_lhword
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_lhrow
	add	word ptr [bp-10],2
	sub	word ptr [bp-14],2
	jmp	frames_lhalf
frames_lpart:
	mov	bx,word ptr [bp-6]
	or	bx,bx
	je	frames_ldone
	mov	cx,word ptr [bp-6]
	shl	cx,1
	shl	cx,1
	mov	ax,0ffffh
	shr	ax,cl
	xchg	ah,al
	mov	bx,ax
	not	bx
	mov	word ptr [bp-12],ax
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_lrow:
	push	cx
	mov	cx,8
	mov	ax,word ptr [bp-12]
frames_lword:
	or	word ptr [di],bx
	add	di,4
	loop	frames_lword
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_lrow
frames_ldone:
	mov	ax,word ptr [bp-14]
	add	word ptr [bp-10],ax

; And everything from the right edge on.
frames_right:
	mov	word ptr [bp-14],32
	mov	ax,word ptr [bp-2]
	mov	cl,3
	shl	ax,cl
	add	ax,word ptr [bp+14]
	mov	bx,word ptr [bp+20]
	cmp	ax,bx
	jae	frames_r1
	jmp	frames_place
frames_r1:
	cmp	bx,word ptr [bp+14]
	jg	frames_r2
	jmp	frames_exit		; all of it
frames_r2:
	sub	ax,bx
	mov	word ptr [bp-6],ax
	mov	bx,word ptr [bp-2]
	mov	cl,3
	shl	bx,cl
	sub	bx,ax
	mov	cl,3
	shr	bx,cl
	mov	cl,5
	shl	bx,cl
	mov	word ptr [bp-10],bx
frames_rcol:
	mov	bx,word ptr [bp-6]
	or	bx,bx
	jne	frames_r3
	jmp	frames_place
frames_r3:
	test	bx,7
	jne	frames_rpart
	sub	word ptr [bp-6],8
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_rfull:
	push	cx
	mov	cx,16
	mov	ax,0ffffh
	rep	stosw
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_rfull
	add	word ptr [bp-10],32
	jmp	frames_rcol
frames_rpart:
	mov	cx,word ptr [bp-6]
	and	cx,7
	jne	frames_rhalf
	mov	ax,word ptr [bp-14]
	add	word ptr [bp-10],ax
	jmp	frames_rcol
frames_rhalf:
	test	cx,4
	je	frames_rdots
	sub	word ptr [bp-6],4
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
	add	di,2
frames_rhrow:
	push	cx
	mov	cx,8
	mov	ax,0ffffh
frames_rhword:
	stosw
	add	di,2
	loop	frames_rhword
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_rhrow
	sub	word ptr [bp-10],2
	add	word ptr [bp-14],2
	jmp	frames_rpart
frames_rdots:
	sub	word ptr [bp-6],cx
	shl	cx,1
	shl	cx,1
	mov	ax,0ffffh
	shl	ax,cl
	not	ax
	xchg	ah,al
	mov	bx,ax
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	es,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
	add	di,2
frames_rrow:
	push	cx
	mov	cx,8
frames_rword:
	or	word ptr [di],bx
	add	di,4
	loop	frames_rword
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_rrow
	jmp	frames_rpart
frames_place:
	cmp	word ptr [bp+24],0
	je	frames_addr
	jmp	frames_screen		; only the EGA can

; Address on the page, and how far to shift into the first byte: 0 or 4 bits. x can be
; negative.
frames_addr:
	mov	ax,word ptr [bp+16]
	mov	bx,160
	mul	bx
	mov	di,ax
	mov	ax,word ptr [bp+14]
	test	ax,8000h
	je	frames_pos
	neg	ax
	mov	bx,ax
	mov	cl,1
	shr	ax,cl
	neg	ax
	add	di,ax
	and	bx,1
	je	frames_half
	dec	di
frames_half:
	mov	cx,4
	jmp	short frames_draw
frames_pos:
	mov	cl,1
	shr	ax,cl
	add	di,ax
	mov	cx,word ptr [bp+14]
	and	cx,1
	je	frames_draw
	mov	cl,4
frames_draw:
	mov	ax,0ff00h
	shr	ax,cl
	mov	word ptr [bp-6],cx
	xchg	ah,al
	mov	word ptr [bp-8],ax
	mov	bx,word ptr cs:blk_page+2
	mov	es,bx
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	si,0
	mov	cx,word ptr [bp-4]

; Row of tiles, tile, line, byte.
frames_drow:
	push	cx
	push	di
	mov	cx,word ptr [bp-2]
frames_dtile:
	push	cx
	mov	cx,8
	push	di
	push	si
frames_dline:
	push	cx
	mov	cx,4
frames_dbyte:
	push	cx
	mov	cx,word ptr [bp-6]
	mov	al,byte ptr [si]
	mov	bx,offset clear
	xlat	byte ptr cs:[bx]
	mov	bh,al
	mov	bl,255
	stc				; bx: where to draw, dx: where not
	rcr	bx,cl
	mov	dx,bx
	not	bx
	xchg	dh,dl
	mov	ah,byte ptr [si]
	shr	ax,cl
	and	ax,bx
	xchg	ah,al
	mov	word ptr [bp-10],ax
	mov	ax,word ptr es:[di]
	and	ax,dx
	or	ax,word ptr [bp-10]
	mov	word ptr es:[di],ax
	inc	di
	inc	si
	pop	cx
	loop	frames_dbyte
	pop	cx
	add	di,156
	cmp	di,5a00h		; below line 144, the maze view ends
	jae	frames_dend
	loop	frames_dline
frames_dend:
	pop	si
	pop	di
	add	di,4
	add	si,32
	pop	cx
	loop	frames_dtile
	pop	di
	add	di,500h
	pop	cx
	cmp	di,5a00h
	jae	frames_exit
	loop	frames_drow
	jmp	short frames_exit
frames_screen:
	jmp	frames_exit
frames_exit:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; Add frame al to the picture in blk_load. ds: slot. [bp-6] place in the buffer, [bp-10] bit of
; the tile map, [bp-12] its byte, [bp-8] next tile in the file
add_frame:
	push	es
	dec	al
	mov	bl,24
	mul	bl
	mov	bx,ax
	mov	ax,0
	mov	word ptr [bp-6],ax
	test	word ptr [bp+22],2
	je	add_row0
	push	bx
	mov	ax,word ptr [bp-2]
	mov	cl,5
	shl	ax,cl
	mov	bx,word ptr [bp-4]
	dec	bx			; upside down: start with the last row
	mul	bx
	mov	word ptr [bp-6],ax
	pop	bx
add_row0:
	test	word ptr [bp+22],1
	je	add_start
	mov	ax,word ptr [bp-2]	; mirrored: the last column is first
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-16],ax
add_start:
	mov	si,word ptr [bx]
	mov	word ptr [bp-10],1
	lea	ax,[bx+4]
	mov	word ptr [bp-12],ax
	mov	cx,word ptr [bp-4]

; Skip a row without any tiles.
add_row:
	push	cx
	mov	bx,word ptr [bp-12]
	mov	dl,byte ptr [bp-10]
	mov	cx,word ptr [bp-2]
add_look:
	mov	al,byte ptr [bx]
	and	al,dl
	jne	add_tiles
	rol	dl,1
	cmp	dl,1
	jne	add_lnext
	inc	bx
add_lnext:
	loop	add_look
	mov	byte ptr [bp-10],dl
	mov	word ptr [bp-12],bx
	mov	ax,word ptr [bp-2]
	mov	cl,5
	shl	ax,cl
	add	word ptr [bp-6],ax
	mov	word ptr [bp-8],si
	jmp	add_end
add_tiles:
	mov	bx,word ptr [bp-12]
	mov	ax,word ptr cs:blk_load+2
	mov	es,ax
	mov	di,word ptr [bp-6]
	test	word ptr [bp+22],1
	je	add_go
	add	di,word ptr [bp-16]
add_go:
	mov	cx,word ptr [bp-2]
add_tile:
	push	cx
	mov	al,byte ptr [bx]
	and	al,byte ptr [bp-10]
	je	add_empty
	push	bx
	mov	cx,32
add_line:
	mov	bx,offset clear
	mov	al,byte ptr [si]
	xlat	byte ptr cs:[bx]
	mov	bl,al
	mov	bh,bl			; see-through dots keep what is there
	not	bl
	mov	al,byte ptr [si]
	and	al,bl
	mov	ah,byte ptr es:[di]
	and	ah,bh
	or	al,ah
	mov	byte ptr es:[di],al
	inc	si
	inc	di
	loop	add_line
	pop	bx
	jmp	short add_next
add_empty:
	add	di,32
add_next:
	mov	word ptr [bp-8],si
	pop	cx
	test	word ptr [bp+22],1
	je	add_bit
	sub	di,64
add_bit:
	rol	byte ptr [bp-10],1
	cmp	byte ptr [bp-10],1
	jne	add_more
	inc	bx
	inc	word ptr [bp-12]
add_more:
	loop	add_jtile
	test	word ptr [bp+22],1
	je	add_place
	mov	ax,word ptr [bp-2]
	mov	cl,5
	shl	ax,cl
	add	di,ax
	add	di,32
add_place:
	mov	word ptr [bp-6],di
	jmp	short add_end
add_jtile:
	jmp	add_tile
add_end:
	test	word ptr [bp+22],2
	je	add_rows
	mov	ax,word ptr [bp-2]	; upside down: two rows back
	mov	cl,5
	shl	ax,cl
	sub	word ptr [bp-6],ax
	sub	word ptr [bp-6],ax
add_rows:
	mov	si,word ptr [bp-8]
	pop	cx
	loop	add_jrow
	pop	es
	ret
add_jrow:
	jmp	add_row

; For pack_tile: 1st and 2nd dot from the bits of planes 0 to 3, two bits each.
pairs	db	0,1,10h,11h,2,3,12h,13h,20h,21h,30h,31h,22h,23h,32h,33h
	db	4,5,14h,15h,6,7,16h,17h,24h,25h,34h,35h,26h,27h,36h,37h
	db	40h,41h,50h,51h,42h,43h,52h,53h,60h,61h,70h,71h,62h,63h,72h,73h
	db	44h,45h,54h,55h,46h,47h,56h,57h,64h,65h,74h,75h,66h,67h,76h,77h
	db	8,9,18h,19h,0ah,0bh,1ah,1bh,28h,29h,38h,39h,2ah,2bh,3ah,3bh
	db	0ch,0dh,1ch,1dh,0eh,0fh,1eh,1fh,2ch,2dh,3ch,3dh,2eh,2fh,3eh,3fh
	db	48h,49h,58h,59h,4ah,4bh,5ah,5bh,68h,69h,78h,79h,6ah,6bh,7ah,7bh
	db	4ch,4dh,5ch,5dh,4eh,4fh,5eh,5fh,6ch,6dh,7ch,7dh,6eh,6fh,7eh,7fh
	db	80h,81h,90h,91h,82h,83h,92h,93h,0a0h,0a1h,0b0h,0b1h,0a2h,0a3h,0b2h,0b3h
	db	84h,85h,94h,95h,86h,87h,96h,97h,0a4h,0a5h,0b4h,0b5h,0a6h,0a7h,0b6h,0b7h
	db	0c0h,0c1h,0d0h,0d1h,0c2h,0c3h,0d2h,0d3h,0e0h,0e1h,0f0h,0f1h,0e2h,0e3h,0f2h,0f3h
	db	0c4h,0c5h,0d4h,0d5h,0c6h,0c7h,0d6h,0d7h,0e4h,0e5h,0f4h,0f5h,0e6h,0e7h,0f6h,0f7h
	db	88h,89h,98h,99h,8ah,8bh,9ah,9bh,0a8h,0a9h,0b8h,0b9h,0aah,0abh,0bah,0bbh
	db	8ch,8dh,9ch,9dh,8eh,8fh,9eh,9fh,0ach,0adh,0bch,0bdh,0aeh,0afh,0beh,0bfh
	db	0c8h,0c9h,0d8h,0d9h,0cah,0cbh,0dah,0dbh,0e8h,0e9h,0f8h,0f9h,0eah,0ebh,0fah,0fbh
	db	0cch,0cdh,0dch,0ddh,0ceh,0cfh,0deh,0dfh,0ech,0edh,0fch,0fdh,0eeh,0efh,0feh,0ffh
	db	0

codeseg	ends
	end
