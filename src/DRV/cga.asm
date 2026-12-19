; cga.asm: The graphics driver CGA.DRV. Screen mode 4: 320 x 200 dots, 4 colors.
; A byte is four dots. The even lines are at 0, 80 bytes each, the odd ones at 2000h. The hidden page
; is arranged in the same way.
; Build it with tools/drvmatch.py. The program calls the entries in entry.inc; their parameters on the
; stack are read from the caller's frame: [bp+12] is the first argument of the C function.

SCREEN	equ	0b800h			; segment of the screen
DEPTH	equ	2			; bits per dot in MAZEDATA
PAGEB	equ	4000h			; bytes in a full screen
MOUSE_W	equ	640			; the mouse driver counts this far to the right
COL_SHIFT	equ	4		; from there to columns of characters
STEP	equ	2			; from a cell of the screen to the next one
ROW	equ	320			; to the next row of cells
CURBUF	equ	144			; buffer for nine cells
MASKBUF	equ	144			; the cursor's mask in nine cells

codeseg	segment para public 'code'
	assume	cs:codeseg

	include	ENTRY.INC
	include	CGATAB.INC

; putc: Character al of font 0 at di on the screen. ah: color, in the high half.
;   [bp+8] not 0: reversed. [bp+10] high byte: the cell's flags, 40h if the mouse cursor is
;   on it. Then the character goes into the work buffer, and draw_cell adds the cursor.
;   A character is 16 bytes: 8 lines of 8 dots. The screen has the even lines at 0 and the
;   odd ones at 2000h, so there and back: cx and dx.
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
	mov	cl,4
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
	mov	cx,1ffeh
	mov	dx,1fb2h
	mov	ax,word ptr cs:blk_font0+2
	mov	ds,ax
	test	word ptr [bp+10],4000h
	je	putc_screen
	jmp	putc_cursor
putc_screen:
	cmp	word ptr [bp+8],0
	jne	putc_rev
	lodsw				; even line
	and	ax,bx
	stosw
	add	di,cx			; to the odd one below
	lodsw
	and	ax,bx
	stosw
	sub	di,dx			; and to the next even one
	lodsw
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	and	ax,bx
	stosw
	sub	di,dx
	lodsw
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	and	ax,bx
	stosw
	sub	di,dx
	lodsw
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	and	ax,bx
	stosw
	jmp	short putc_exit
putc_rev:
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	not	ax
	and	ax,bx
	stosw
	sub	di,dx
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	not	ax
	and	ax,bx
	stosw
	sub	di,dx
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	not	ax
	and	ax,bx
	stosw
	sub	di,dx
	lodsw
	not	ax
	and	ax,bx
	stosw
	add	di,cx
	lodsw
	not	ax
	and	ax,bx
	stosw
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
	add	cx,16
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
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	lodsw
	and	ax,bx
	stosw
	jmp	short putc_mix
putc_crev:
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
	lodsw
	not	ax
	and	ax,bx
	stosw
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
	mov	cl,4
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
	mov	cx,1ffeh
	mov	dx,1fb2h
	movsw
	add	di,cx
	movsw
	sub	di,dx
	movsw
	add	di,cx
	movsw
	sub	di,dx
	movsw
	add	di,cx
	movsw
	sub	di,dx
	movsw
	add	di,cx
	movsw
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

; Not used.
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
	add	cx,16
	add	bx,2
	jmp	putf_which
putf_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,cs
	mov	es,dx
	mov	cx,8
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
	mov	cx,1ffeh
	mov	dx,1fb2h
	mov	ax,0aaaah		; color 2 everywhere
	stosw
	add	di,cx
	stosw
	sub	di,dx
	stosw
	add	di,cx
	stosw
	sub	di,dx
	stosw
	add	di,cx
	stosw
	sub	di,dx
	stosw
	add	di,cx
	stosw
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
	add	cx,16
	add	bx,2
	jmp	uncover_which
uncover_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,cs
	mov	es,dx
	mov	ax,0aaaah
	mov	cx,8
	rep	stosw
	pop	cx
	pop	di
	call	draw_cell
	jmp	uncover_exit

	include	LOAD.INC
	include	CGAFILL.INC

; show: Copy a rectangle of the hidden page to the screen. [bp+12] rect, as for fill.
;   If the mouse cursor is on it, its cells are first drawn into the hidden page, so that
;   they come out right, and put back afterwards.
;   [bp-2] width, [bp-4] pairs of lines, [bp-6] address; the rest is for show_save
show:
	push	bp
	mov	bp,sp
	sub	sp,22
	push	ds
	push	es
	push	di
	push	si
	call	begin_draw
	cld
	mov	bx,word ptr [bp+12]
	mov	al,byte ptr [bx+1]
	xor	ah,ah
	mov	cl,2
	shl	ax,cl
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [bx]
	xor	ah,ah
	mov	word ptr [bp-2],ax
	mov	al,byte ptr [bx+3]
	mov	dx,320
	mul	dx
	mov	dl,byte ptr [bx+2]
	xor	dh,dh
	add	ax,dx
	add	ax,dx
	mov	word ptr [bp-6],ax
	call	show_save
	mov	ax,SCREEN
	mov	es,ax
	mov	ax,word ptr cs:blk_page+2
	mov	ds,ax
show_line:
	mov	si,word ptr [bp-6]
	mov	di,si
	mov	cx,word ptr [bp-2]
	rep	movsw
	mov	si,word ptr [bp-6]
	add	si,2000h		; odd line
	mov	di,si
	mov	cx,word ptr [bp-2]
	rep	movsw
	add	word ptr [bp-6],80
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
; [bp-18] and [bp-20] address, [bp-22] height
show_save:
	cmp	byte ptr cs:cursor_on,1
	jne	show_save_exit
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
	mov	word ptr [bp-20],si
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
	inc	si
	inc	si
	loop	show_save_cell
	add	word ptr [bp-14],40
	mov	bx,word ptr [bp-14]
	add	word ptr [bp-18],320
	mov	si,word ptr [bp-18]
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
	mov	bx,1ffeh
	mov	dx,1fb2h
	mov	cx,4
save_line:
	movsw
	add	si,bx
	movsw
	sub	si,dx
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
	mov	word ptr [bp-12],si
	mov	bx,cs
	mov	ds,bx
	mov	bx,offset old_addr
	xor	cx,cx
cursor_which:
	cmp	si,word ptr cs:[bx]
	je	cursor_found
	add	cx,16
	add	bx,2
	jmp	cursor_which
cursor_found:
	push	cx
	mov	di,word ptr cs:under
	add	di,cx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	bx,1ffeh
	mov	dx,1fb2h
	mov	si,word ptr [bp-12]
	mov	cx,4
cursor_save:
	movsw
	add	si,bx
	movsw
	sub	si,dx
	loop	cursor_save
	pop	cx
	mov	ax,cs
	mov	ds,ax
	push	es
	mov	ax,word ptr cs:blk_page+2
	mov	es,ax
	mov	si,offset shape_now
	mov	di,word ptr [bp-12]
	mov	bx,offset mask_now
	add	bx,cx
	add	si,cx
	mov	cx,4
cursor_lines:
	mov	dl,byte ptr [bx]	; two lines at a time, two bytes each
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
	add	di,1fffh
	inc	si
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
	sub	di,1fb1h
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
	inc	di
	inc	di
	loop	show_rest_cell
	add	word ptr [bp-16],40
	mov	bx,word ptr [bp-16]
	add	word ptr [bp-20],320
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
	mov	bx,1ffeh
	mov	dx,1fb2h
	mov	cx,4
restore_line:
	movsw
	add	di,bx
	movsw
	sub	di,dx
	loop	restore_line
	mov	word ptr [bp-10],si
	pop	di
	pop	ds
	pop	cx
	pop	bx
	ret

	include	CGAPIECE.INC

; page_cell: Copy the cell at di from the hidden page to the screen. [bp+8] high byte: flags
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
	mov	ds,dx
	mov	word ptr [bp-2],di
	mov	si,di
	mov	cx,1ffeh
	mov	dx,1fb2h
	movsw
	add	di,cx
	mov	si,di
	movsw
	sub	di,dx
	mov	si,di
	movsw
	add	di,cx
	mov	si,di
	movsw
	sub	di,dx
	mov	si,di
	movsw
	add	di,cx
	mov	si,di
	movsw
	sub	di,dx
	mov	si,di
	movsw
	add	di,cx
	mov	si,di
	movsw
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

; Not used.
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
	add	cx,16
	add	bx,2
	jmp	page_which
page_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	si,word ptr [bp-2]
	mov	bx,1ffeh
	mov	dx,1fb2h
	mov	cx,4
page_line:
	movsw
	add	si,bx
	movsw
	sub	si,dx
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
	mov	bx,1ffeh
	mov	dx,1fb2h
	mov	cx,3
mhide_row:
	push	cx
	push	di
	mov	cx,3
mhide_cell:
	push	cx
	push	di
	mov	cx,4
mhide_line:
	movsw
	add	di,bx
	movsw
	sub	di,dx
	loop	mhide_line
	pop	di
	pop	cx
	add	di,2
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

; The arrow: 16 lines of 16 dots, two bits each, the second word first; and which dots
; belong to it.
cur_shape	dw	0,0			; ................
	dw	0,1555h			; .1111111........
	dw	0,1005h			; .1....11........
	dw	0,1414h			; .11..11.........
	dw	0,1050h			; .1..11..........
	dw	0,1154h			; .1.1111.........
	dw	0,1515h			; .111.111........
	dw	4000h,1405h		; .11...111.......
	dw	5000h,1			; .......111......
	dw	5400h,0			; ........111.....
	dw	1000h,0			; .........1......
	dw	0,0			; ................
	dw	0,0			; ................
	dw	0,0			; ................
	dw	0,0			; ................
	dw	0,0			; ................
cur_mask	dw	0c000h,0ffffh		; 333333333.......
	dw	0c000h,0ffffh		; 333333333.......
	dw	0c000h,0ffffh		; 333333333.......
	dw	0,0ffffh		; 33333333........
	dw	0,0ffffh		; 33333333........
	dw	0c000h,0ffffh		; 333333333.......
	dw	0f000h,0ffffh		; 3333333333......
	dw	0fc00h,0ffffh		; 33333333333.....
	dw	0ff00h,0fc3fh		; 333..3333333....
	dw	0ff00h,0fh		; ......333333....
	dw	0ff00h,3		; .......33333....
	dw	0fc00h,0		; ........333.....
	dw	0,0			; ................
	dw	0,0			; ................
	dw	0,0			; ................
	dw	0,0			; ................

	include	CLICK.INC

moves	proc	far
; move_to: Move the cursor to cx, dx.
move_to:
	cmp	cx,640
	jb	move_in
	mov	cx,639			; the event can report more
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
	mov	cl,4
	shr	bx,cl
	add	ax,bx
	mov	cl,40			; columns to the edge
	sub	cl,bl
	mov	byte ptr cs:new_cols,cl
	mov	di,ax
	mov	ax,320			; address
	mul	dx
	add	ax,bx
	add	ax,bx
	mov	si,ax
	mov	bx,offset new_addr
	mov	cx,3
move_addr:
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,2
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,2
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,316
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
	inc	si
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,316
	add	bx,38
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,316
	add	bx,38
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	si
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
	mov	cx,144
	rep	movsb
	mov	dx,word ptr cs:new_y
	and	dx,7			; line inside the cell
	push	dx
	mov	cx,word ptr cs:new_x
	shr	cx,1
	and	cl,7			; dot inside the cell
	mov	si,offset cur_shape	; the upper row of cells
	mov	di,offset shape_now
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
	add	di,32			; the middle one
	call	shift_shape
	or	dh,dh
	je	move_mask
	mov	dl,dh			; the rest in the lower one
	add	di,32
	call	shift_shape
move_mask:
	mov	di,offset mask_now
	push	cx
	mov	cx,72
	xor	ax,ax
	rep	stosw
	pop	cx
	pop	dx
	mov	si,offset cur_mask
	mov	di,offset mask_now
	add	di,dx
	add	di,dx
	mov	dh,dl
	mov	dl,8
	sub	dl,dh
	call	shift_mask
	mov	dl,8
	add	di,32
	call	shift_mask
	or	dh,dh
	je	move_draw
	mov	dl,dh
	add	di,32
	call	shift_mask

; Draw the cells that are on the screen: row by row, up to three columns.
move_draw:
	call	mix_shape
	mov	di,word ptr cs:new_addr
	mov	si,offset work
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	jne	move_col2
	add	di,320
	add	si,32
	jmp	short move_row2
move_col2:
	inc	di
	inc	di
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	jne	move_col3
	add	di,318
	add	si,16
	jmp	short move_row2
move_col3:
	inc	di
	inc	di
	call	put_cell
	add	di,316
move_row2:
	cmp	byte ptr cs:new_rows,1
	je	move_old
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	jne	move_col2b
	add	di,320
	add	si,32
	jmp	short move_row3
move_col2b:
	inc	di
	inc	di
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	jne	move_col3b
	add	di,318
	add	si,16
	jmp	short move_row3
move_col3b:
	inc	di
	inc	di
	call	put_cell
	add	di,316
move_row3:
	cmp	byte ptr cs:new_rows,2
	je	move_old
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	je	move_old
	inc	di
	inc	di
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	je	move_old
	inc	di
	inc	di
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
	add	di,2
	call	uncover_cell
	inc	bx
	add	di,2
	call	uncover_cell
	add	bx,38
	add	di,316
	call	uncover_cell
	inc	bx
	add	di,2
	call	uncover_cell
	inc	bx
	add	di,2
	call	uncover_cell
	add	bx,38
	add	di,316
	call	uncover_cell
	inc	bx
	add	di,2
	call	uncover_cell
	inc	bx
	add	di,2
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
	mov	cl,4
	shl	ax,cl
	mov	si,word ptr cs:under
	add	si,ax
	mov	cx,16
	cld
	rep	movsb
	pop	di
	add	di,16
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
	mov	cx,4
get_line:
	movsw
	add	si,1ffeh
	movsw
	sub	si,1fb2h
	loop	get_line
	pop	di
	add	di,16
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
	add	si,16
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
	mov	bx,1ffeh
	mov	dx,1fb2h
	mov	cx,4
put_line:
	movsw
	add	di,bx
	movsw
	sub	di,dx
	loop	put_line
	pop	bx
	pop	si
	add	si,16
	pop	di
	pop	es
	pop	ds
	ret

	include	CGACURS.INC
	include	CGAPICS.INC

codeseg	ends
	end
