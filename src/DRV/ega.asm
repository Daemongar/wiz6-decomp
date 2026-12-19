; ega.asm: The graphics driver EGA.DRV. Screen mode 0dh: 320 x 200 dots, 16 colors in four planes.
; A byte is eight dots, so a character is 8 bytes in each plane, 40 bytes from one line to the next.
; The hidden page has the planes one after the other, 2000h bytes apart; the fonts have 8 bytes for
; each plane of a character.
; Build it with tools/drvmatch.py. The program calls the entries in entry.inc; their parameters on the
; stack are read from the caller's frame: [bp+12] is the first argument of the C function.

SCREEN	equ	0a000h			; segment of the screen
DEPTH	equ	4			; bits per dot in MAZEDATA
PAGEB	equ	8000h			; bytes in a full screen
MOUSE_W	equ	640			; the mouse driver counts this far to the right
COL_SHIFT	equ	4		; from there to columns of characters
STEP	equ	1			; from a cell of the screen to the next one
ROW	equ	320			; to the next row of cells
CURBUF	equ	288			; buffer for nine cells
MASKBUF	equ	72			; the cursor's mask in nine cells

codeseg	segment para public 'code'
	assume	cs:codeseg

	include	ENTRY.INC

; Each byte with its bits in opposite order, to draw mirrored.
mirror	db	0,80h,40h,0c0h,20h,0a0h,60h,0e0h,10h,90h,50h,0d0h,30h,0b0h,70h,0f0h
	db	8,88h,48h,0c8h,28h,0a8h,68h,0e8h,18h,98h,58h,0d8h,38h,0b8h,78h,0f8h
	db	4,84h,44h,0c4h,24h,0a4h,64h,0e4h,14h,94h,54h,0d4h,34h,0b4h,74h,0f4h
	db	0ch,8ch,4ch,0cch,2ch,0ach,6ch,0ech,1ch,9ch,5ch,0dch,3ch,0bch,7ch,0fch
	db	2,82h,42h,0c2h,22h,0a2h,62h,0e2h,12h,92h,52h,0d2h,32h,0b2h,72h,0f2h
	db	0ah,8ah,4ah,0cah,2ah,0aah,6ah,0eah,1ah,9ah,5ah,0dah,3ah,0bah,7ah,0fah
	db	6,86h,46h,0c6h,26h,0a6h,66h,0e6h,16h,96h,56h,0d6h,36h,0b6h,76h,0f6h
	db	0eh,8eh,4eh,0ceh,2eh,0aeh,6eh,0eeh,1eh,9eh,5eh,0deh,3eh,0beh,7eh,0feh
	db	1,81h,41h,0c1h,21h,0a1h,61h,0e1h,11h,91h,51h,0d1h,31h,0b1h,71h,0f1h
	db	9,89h,49h,0c9h,29h,0a9h,69h,0e9h,19h,99h,59h,0d9h,39h,0b9h,79h,0f9h
	db	5,85h,45h,0c5h,25h,0a5h,65h,0e5h,15h,95h,55h,0d5h,35h,0b5h,75h,0f5h
	db	0dh,8dh,4dh,0cdh,2dh,0adh,6dh,0edh,1dh,9dh,5dh,0ddh,3dh,0bdh,7dh,0fdh
	db	3,83h,43h,0c3h,23h,0a3h,63h,0e3h,13h,93h,53h,0d3h,33h,0b3h,73h,0f3h
	db	0bh,8bh,4bh,0cbh,2bh,0abh,6bh,0ebh,1bh,9bh,5bh,0dbh,3bh,0bbh,7bh,0fbh
	db	7,87h,47h,0c7h,27h,0a7h,67h,0e7h,17h,97h,57h,0d7h,37h,0b7h,77h,0f7h
	db	0fh,8fh,4fh,0cfh,2fh,0afh,6fh,0efh,1fh,9fh,5fh,0dfh,3fh,0bfh,7fh,0ffh

; An empty character.
blank	db	0,0,0,0,0,0,0,0

; putc: Character al of font 0 at di on the screen. ah: color, in the high half.
;   [bp+8] not 0: reversed. [bp+10] high byte: the cell's flags, 40h if the mouse cursor is
;   on it. Then the character goes into the work buffer, and draw_cell adds the cursor.
;   Each of the four planes gets the character or, where the color has a 0 bit, nothing:
;   [bp-4] far pointer to the character, [bp-8] to the empty one.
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
	mov	cl,3
	shl	bx,cl
	mov	dx,word ptr cs:blk_font0+2
	mov	word ptr [bp-2],dx
	mov	word ptr [bp-4],bx
	mov	dx,cs
	mov	word ptr [bp-6],dx	; the segment of blank
	lea	dx,blank
	mov	word ptr [bp-8],dx
	mov	dx,SCREEN
	mov	es,dx
	mov	dx,word ptr [bp+10]
	and	dh,40h
	je	putc_p0
	jmp	putc_cursor
putc_p0:
	push	di			; plane 0
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al			; only plane 0 gets written
	mov	cx,39			; to the next line
	test	ah,10h
	jne	putc_ink0
	lds	si,dword ptr [bp-8]
	jmp	short putc_copy0
putc_ink0:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_rev0
putc_copy0:
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	jmp	short putc_p1
putc_rev0:
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
putc_p1:
	pop	di
	push	di			; plane 1
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	test	ah,20h
	jne	putc_ink1
	lds	si,dword ptr [bp-8]
	jmp	short putc_copy1
putc_ink1:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_rev1
putc_copy1:
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	jmp	short putc_p2
putc_rev1:
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
putc_p2:
	pop	di
	push	di			; plane 2
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,4
	out	dx,al
	test	ah,40h
	jne	putc_ink2
	lds	si,dword ptr [bp-8]
	jmp	short putc_copy2
putc_ink2:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_rev2
putc_copy2:
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	jmp	short putc_p3
putc_rev2:
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
putc_p3:
	pop	di			; plane 3
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,8
	out	dx,al
	test	ah,80h
	jne	putc_ink3
	lds	si,dword ptr [bp-8]
	jmp	short putc_copy3
putc_ink3:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_rev3
putc_copy3:
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	jmp	short putc_done
putc_rev3:
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb
	add	di,cx
	lodsb
	not	al
	stosb

; Back to writing all planes.
putc_done:
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,15
	out	dx,al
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
	add	cx,8
	add	bx,2
	jmp	putc_which
putc_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	test	ah,10h
	jne	putc_cink0
	lds	si,dword ptr [bp-8]
	jmp	short putc_ccopy0
putc_cink0:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_crev0
putc_ccopy0:
	mov	cx,8
	rep	movsb
	jmp	short putc_c1
putc_crev0:
	mov	cx,8
putc_cbyte0:
	lodsb
	not	al
	stosb
	loop	putc_cbyte0
putc_c1:
	add	di,64			; next plane in the buffer: 9 x 8 bytes on
	test	ah,20h
	jne	putc_cink1
	lds	si,dword ptr [bp-8]
	jmp	short putc_ccopy1
putc_cink1:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_crev1
putc_ccopy1:
	mov	cx,8
	rep	movsb
	jmp	short putc_c2
putc_crev1:
	mov	cx,8
putc_cbyte1:
	lodsb
	not	al
	stosb
	loop	putc_cbyte1
putc_c2:
	add	di,64
	test	ah,40h
	jne	putc_cink2
	lds	si,dword ptr [bp-8]
	jmp	short putc_ccopy2
putc_cink2:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_crev2
putc_ccopy2:
	mov	cx,8
	rep	movsb
	jmp	short putc_c3
putc_crev2:
	mov	cx,8
putc_cbyte2:
	lodsb
	not	al
	stosb
	loop	putc_cbyte2
putc_c3:
	add	di,64
	test	ah,80h
	jne	putc_cink3
	lds	si,dword ptr [bp-8]
	jmp	short putc_ccopy3
putc_cink3:
	lds	si,dword ptr [bp-4]
	cmp	word ptr [bp+8],0
	jne	putc_crev3
putc_ccopy3:
	mov	cx,8
	rep	movsb
	jmp	short putc_cdone
putc_crev3:
	mov	cx,8
putc_cbyte3:
	lodsb
	not	al
	stosb
	loop	putc_cbyte3
putc_cdone:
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
	mov	ds,dx
	mov	dx,word ptr [bp+8]
	and	dh,40h
	je	putf_screen
	jmp	putf_cursor
putf_screen:
	mov	dx,SCREEN
	mov	es,dx			; plane 0
	push	di
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al
	mov	cx,39
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	pop	di
	push	di
	mov	dx,3c4h			; plane 1
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	pop	di
	push	di
	mov	dx,3c4h			; plane 2
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,4
	out	dx,al
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	pop	di
	mov	dx,3c4h			; plane 3
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,8
	out	dx,al
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	add	di,cx
	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,15
	out	dx,al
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
	mov	bx,cs
	mov	es,bx
	mov	bx,offset old_addr
	xor	cx,cx
putf_which:
	cmp	di,word ptr cs:[bx]
	je	putf_found
	add	cx,8
	add	bx,2
	jmp	putf_which
putf_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	cx,8
	rep	movsb
	add	di,64
	mov	cx,8
	rep	movsb
	add	di,64
	mov	cx,8
	rep	movsb
	add	di,64
	mov	cx,8
	rep	movsb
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
	mov	bx,39
	mov	dx,3ceh			; write mode 2: al is a color
	mov	al,5
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	dec	dx
	mov	al,8			; dark grey
	stosb
	add	di,bx
	stosb
	add	di,bx
	stosb
	add	di,bx
	stosb
	add	di,bx
	stosb
	add	di,bx
	stosb
	add	di,bx
	stosb
	add	di,bx
	stosb
	mov	al,5			; write mode 0 again
	out	dx,al
	inc	dx
	mov	al,0
	out	dx,al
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
	add	cx,8
	add	bx,2
	jmp	uncover_which
uncover_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	xor	al,al
	mov	cx,8
	rep	stosb
	add	di,64
	mov	cx,8
	rep	stosb
	add	di,64
	mov	cx,8
	rep	stosb
	add	di,64
	mov	al,0ffh			; color 8: only plane 3 is set
	mov	cx,8
	rep	stosb
	pop	cx
	pop	di
	call	draw_cell
	jmp	uncover_exit

	include	LOAD.INC

; fill: Fill a rectangle of the hidden page. [bp+12] rect: width, height, x, y in characters,
;   [bp+14] the byte to fill with; [bp-2] lines, [bp-4] address, [bp-6] bytes per line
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
	mov	cl,3
	shl	ax,cl
	mov	bx,40
	mul	bx
	mov	bl,byte ptr [si+2]
	xor	bh,bh
	add	ax,bx
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si]
	xor	ah,ah
	mov	word ptr [bp-6],ax
	mov	al,byte ptr [bp+14]
fill_line:
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	rep	stosb
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]	; the other planes
	add	di,2000h
	rep	stosb
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,4000h
	rep	stosb
	mov	cx,word ptr [bp-6]
	mov	di,word ptr [bp-4]
	add	di,6000h
	rep	stosb
	add	word ptr [bp-4],40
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
;   If the mouse cursor is on it, its cells are first drawn into the hidden page, so that
;   they come out right, and put back afterwards.
;   [bp-2] width, [bp-4] lines, [bp-6] address; the rest is for show_save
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
	mov	cl,3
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
	add	dx,ax
	mov	word ptr [bp-6],dx
	call	show_save
	mov	ax,SCREEN
	mov	es,ax
	mov	ax,word ptr cs:blk_page+2
	mov	ds,ax
show_line:
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al
	mov	si,word ptr [bp-6]
	mov	di,si
	mov	cx,word ptr [bp-2]
	rep	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	mov	si,word ptr [bp-6]
	mov	di,si
	add	si,2000h
	mov	cx,word ptr [bp-2]
	rep	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,4
	out	dx,al
	mov	si,word ptr [bp-6]
	mov	di,si
	add	si,4000h
	mov	cx,word ptr [bp-2]
	rep	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,8
	out	dx,al
	mov	si,word ptr [bp-6]
	mov	di,si
	add	si,6000h
	mov	cx,word ptr [bp-2]
	rep	movsb
	add	word ptr [bp-6],40
	dec	word ptr [bp-4]
	jne	show_line
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,15
	out	dx,al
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
	mov	bx,39
	mov	cx,8
save_p0:
	movsb
	add	si,bx
	loop	save_p0
	pop	si
	push	si
	add	si,2000h
	mov	cx,8
save_p1:
	movsb
	add	si,bx
	loop	save_p1
	pop	si
	push	si
	add	si,4000h
	mov	cx,8
save_p2:
	movsb
	add	si,bx
	loop	save_p2
	pop	si
	push	si
	add	si,6000h
	mov	cx,8
save_p3:
	movsb
	add	si,bx
	loop	save_p3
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
	add	cx,8
	add	bx,2
	jmp	cursor_which
cursor_found:
	push	cx
	mov	di,word ptr cs:under
	add	di,cx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	bx,39
	mov	si,word ptr [bp-12]
	mov	cx,8
cursor_p0:
	movsb
	add	si,bx
	loop	cursor_p0
	add	di,64
	mov	si,word ptr [bp-12]
	add	si,2000h
	mov	cx,8
cursor_p1:
	movsb
	add	si,bx
	loop	cursor_p1
	add	di,64
	mov	si,word ptr [bp-12]
	add	si,4000h
	mov	cx,8
cursor_p2:
	movsb
	add	si,bx
	loop	cursor_p2
	add	di,64
	mov	si,word ptr [bp-12]
	add	si,6000h
	mov	cx,8
cursor_p3:
	movsb
	add	si,bx
	loop	cursor_p3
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
	mov	cx,8
cursor_line:
	mov	dl,byte ptr [bx]
	mov	dh,dl			; only where the mask has a 1 ...
	not	dh
	mov	al,byte ptr [si]
	and	byte ptr es:[di],dh	; ... the shape replaces the picture
	and	al,dl
	or	byte ptr es:[di],al
	mov	al,byte ptr [si+72]
	and	byte ptr es:[di+2000h],dh
	and	al,dl
	or	byte ptr es:[di+2000h],al
	mov	al,byte ptr [si+144]
	and	byte ptr es:[di+4000h],dh
	and	al,dl
	or	byte ptr es:[di+4000h],al
	mov	al,byte ptr [si+216]
	and	byte ptr es:[di+6000h],dh
	and	al,dl
	or	byte ptr es:[di+6000h],al
	inc	si
	add	di,40
	inc	bx
	loop	cursor_line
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
	mov	bx,39
	mov	cx,8
restore_p0:
	movsb
	add	di,bx
	loop	restore_p0
	pop	di
	push	di
	add	di,2000h
	mov	cx,8
restore_p1:
	movsb
	add	di,bx
	loop	restore_p1
	pop	di
	push	di
	add	di,4000h
	mov	cx,8
restore_p2:
	movsb
	add	di,bx
	loop	restore_p2
	pop	di
	push	di
	add	di,6000h
	mov	cx,8
restore_p3:
	movsb
	add	di,bx
	loop	restore_p3
	mov	word ptr [bp-10],si
	pop	di
	pop	ds
	pop	cx
	pop	bx
	ret

; piece: Draw a piece of the maze view on the hidden page, over the full height of its shape.
;   [bp+12] piece, [bp+14] not 0: mix with what is there by or
;   [bp+16] -1, or draw it mirrored: the piece whose place and width to use
;   [bp-2] bytes per plane, [bp-4] columns to draw, [bp-6] bytes per line of the shape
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
	cld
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
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si+1]	; screen column plus first column of the shape
	cbw
	mov	bl,byte ptr [si+3]
	xor	bh,bh
	add	ax,bx
	mov	di,ax
	mov	al,byte ptr [si+2]	; line
	mov	cl,40
	mul	cl
	add	di,ax
	mov	al,byte ptr [si]	; its shape
	mov	bl,5
	mul	bl
	add	ax,word ptr cs:shapes
	mov	bx,ax
	mov	cl,byte ptr [bx+3]
	xor	ch,ch
	mov	word ptr [bp-6],cx
	xor	ch,ch
	mov	cl,byte ptr [bx+4]
	mov	al,byte ptr [bx+3]
	mul	cl
	mov	word ptr [bp-2],ax
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	mov	dl,byte ptr [si+3]
	xor	dh,dh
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
	push	cx
piece_or0:
	lodsb
	or	al,byte ptr es:[di]
	stosb
	loop	piece_or0
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,2000h
	add	si,word ptr [bp-2]
piece_or1:
	lodsb
	or	al,byte ptr es:[di]
	stosb
	loop	piece_or1
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,4000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
piece_or2:
	lodsb
	or	al,byte ptr es:[di]
	stosb
	loop	piece_or2
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	add	di,6000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
piece_or3:
	lodsb
	or	al,byte ptr es:[di]
	stosb
	loop	piece_or3
	jmp	short piece_next
piece_copy:
	push	cx
	rep	movsb
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,2000h
	add	si,word ptr [bp-2]
	rep	movsb
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,4000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
	rep	movsb
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	add	di,6000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
	rep	movsb
piece_next:
	pop	di
	add	di,40
	pop	ax
	mov	dx,word ptr [bp-6]
	add	ax,dx
	pop	si
	pop	cx
	loop	piece_jump
	jmp	piece_exit
piece_jump:
	jmp	piece_line
piece_mirror:
	cld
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
	xor	ah,ah
	mov	al,byte ptr [si+4]
	or	ax,ax
	jne	piece_mcols
	jmp	piece_exit
piece_mcols:
	mov	word ptr [bp-4],ax
	mov	al,byte ptr [si+1]
	cbw
	mov	bl,byte ptr [si+3]
	xor	bh,bh
	add	ax,bx
	mov	di,ax
	mov	al,byte ptr [si+2]
	mov	cl,40
	mul	cl
	add	di,ax
	mov	bx,word ptr [bp-2]
	mov	cl,byte ptr [bx+3]
	xor	ch,ch
	mov	word ptr [bp-6],cx
	xor	ch,ch
	mov	cl,byte ptr [bx+4]
	mov	al,byte ptr [bx+3]
	mul	cl
	mov	word ptr [bp-2],ax
	xor	ah,ah
	mov	al,byte ptr [bx+2]
	xor	dh,dh
	mov	dl,byte ptr [bx+3]
	dec	dx			; start with the last column and go left
	add	ax,dx
	mov	dl,byte ptr [si+3]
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
	push	cx
piece_mor0:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	or	al,byte ptr es:[di]
	stosb
	loop	piece_mor0
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,2000h
	add	si,word ptr [bp-2]
piece_mor1:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	or	al,byte ptr es:[di]
	stosb
	loop	piece_mor1
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,4000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
piece_mor2:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	or	al,byte ptr es:[di]
	stosb
	loop	piece_mor2
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	add	di,6000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
piece_mor3:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	or	al,byte ptr es:[di]
	stosb
	loop	piece_mor3
	jmp	short piece_mnext
piece_mcopy:
	push	cx
piece_mcopy0:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	stosb
	loop	piece_mcopy0
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,2000h
	add	si,word ptr [bp-2]
piece_mcopy1:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	stosb
	loop	piece_mcopy1
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	push	cx
	add	di,4000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
piece_mcopy2:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	stosb
	loop	piece_mcopy2
	pop	cx
	pop	di
	pop	si
	push	si
	push	di
	add	di,6000h
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
	add	si,word ptr [bp-2]
piece_mcopy3:
	mov	al,byte ptr [si]
	dec	si
	xlat	byte ptr cs:[bx]
	stosb
	loop	piece_mcopy3
piece_mnext:
	pop	di
	add	di,40
	pop	ax
	mov	dx,word ptr [bp-6]
	add	ax,dx
	pop	si
	pop	cx
	loop	piece_mjump
	jmp	piece_exit
piece_mjump:
	jmp	piece_mline
piece_exit:
	pop	si
	pop	di
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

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
	mov	dx,word ptr [bp+8]
	and	dh,40h
	je	page_screen
	jmp	page_cursor
page_screen:
	mov	dx,SCREEN
	mov	es,dx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	word ptr [bp-2],di
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al
	mov	cx,39
	mov	di,word ptr [bp-2]
	mov	si,di
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	mov	di,word ptr [bp-2]
	mov	si,di
	add	si,2000h
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,4
	out	dx,al
	mov	di,word ptr [bp-2]
	mov	si,di
	add	si,4000h
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,8
	out	dx,al
	mov	di,word ptr [bp-2]
	mov	si,di
	add	si,6000h
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
	add	di,cx
	add	si,cx
	movsb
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
	add	cx,8
	add	bx,2
	jmp	page_which
page_found:
	push	di
	push	cx
	mov	di,offset work
	add	di,cx
	mov	dx,word ptr cs:blk_page+2
	mov	ds,dx
	mov	bx,39
	mov	si,word ptr [bp-2]
	mov	cx,8
page_p0:
	movsb
	add	si,bx
	loop	page_p0
	add	di,64
	mov	si,word ptr [bp-2]
	add	si,2000h
	mov	cx,8
page_p1:
	movsb
	add	si,bx
	loop	page_p1
	add	di,64
	mov	si,word ptr [bp-2]
	add	si,4000h
	mov	cx,8
page_p2:
	movsb
	add	si,bx
	loop	page_p2
	add	di,64
	mov	si,word ptr [bp-2]
	add	si,6000h
	mov	cx,8
page_p3:
	movsb
	add	si,bx
	loop	page_p3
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
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al
	call	hide_plane
	add	si,72
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	call	hide_plane
	add	si,72
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,4
	out	dx,al
	call	hide_plane
	add	si,72
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,8
	out	dx,al
	call	hide_plane
	pop	si
	pop	di
	pop	es
	pop	ds
mhide_exit:
	mov	sp,bp
	pop	bp
	ret

; One plane of the cursor's nine cells: buffer to screen. There the cells follow one
; another, eight lines each; on the screen, line after line goes through three cells.
hide_plane:
	push	di
	push	si
	mov	dx,7
	mov	ax,si
	mov	bx,di
	mov	cx,3
hide_row:
	push	cx
	mov	cx,8
hide_line:
	push	cx
	mov	cx,3
hide_cell:
	movsb
	add	si,dx
	loop	hide_cell
	inc	ax
	mov	si,ax
	add	bx,40
	mov	di,bx
	pop	cx
	loop	hide_line
	add	ax,16
	mov	si,ax
	pop	cx
	loop	hide_row
	pop	si
	pop	di
	ret

	include	MOUSE.INC
	include	ARROW.INC
	include	CLICK.INC

moves	proc	far
; move_to: Move the cursor to cx, dx.
move_to:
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
	mov	si,ax
	mov	bx,offset new_addr
	mov	cx,3
move_addr:
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,1
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,1
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,318
	loop	move_addr
	mov	ax,di
	mov	bx,offset new_cells
	mov	cx,3
move_cell:
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,1
	mov	word ptr cs:[bx],ax
	add	bx,2
	add	ax,1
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
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,318
	add	bx,38
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	add	si,318
	add	bx,38
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
	inc	si
	inc	bx
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	call	get_cell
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
	mov	cx,288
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
	mov	dh,dl
	mov	dl,8
	sub	dl,dh
	mov	ax,cs
	mov	ds,ax
	mov	es,ax
	call	shift_shape
	mov	dl,8
	add	di,16			; the middle one
	call	shift_shape
	or	dh,dh
	je	move_mask
	mov	dl,dh			; the rest in the lower one
	add	di,16
	call	shift_shape
move_mask:
	mov	di,offset mask_now
	push	cx
	mov	cx,36
	xor	ax,ax
	rep	stosw
	pop	cx
	pop	dx
	mov	si,offset cur_mask
	mov	di,offset mask_now
	add	di,dx
	mov	dh,dl
	mov	dl,8
	sub	dl,dh
	call	shift_mask
	mov	dl,8
	add	di,16
	call	shift_mask
	or	dh,dh
	je	move_draw
	mov	dl,dh
	add	di,16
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
	add	si,16
	jmp	short move_row2
move_col2:
	inc	di
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	jne	move_col3
	add	di,319
	add	si,8
	jmp	short move_row2
move_col3:
	inc	di
	call	put_cell
	add	di,318
move_row2:
	cmp	byte ptr cs:new_rows,1
	je	move_old
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	jne	move_col2b
	add	di,320
	add	si,16
	jmp	short move_row3
move_col2b:
	inc	di
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	jne	move_col3b
	add	di,319
	add	si,8
	jmp	short move_row3
move_col3b:
	inc	di
	call	put_cell
	add	di,318
move_row3:
	cmp	byte ptr cs:new_rows,2
	je	move_old
	call	put_cell
	cmp	byte ptr cs:new_cols,1
	je	move_old
	inc	di
	call	put_cell
	cmp	byte ptr cs:new_cols,2
	je	move_old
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
	inc	di
	call	uncover_cell
	inc	bx
	inc	di
	call	uncover_cell
	add	bx,38
	add	di,318
	call	uncover_cell
	inc	bx
	inc	di
	call	uncover_cell
	inc	bx
	inc	di
	call	uncover_cell
	add	bx,38
	add	di,318
	call	uncover_cell
	inc	bx
	inc	di
	call	uncover_cell
	inc	bx
	inc	di
	call	uncover_cell
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,15
	out	dx,al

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
	mov	cl,3
	shl	ax,cl
	mov	si,word ptr cs:under
	add	si,ax
	mov	cx,8
	cld
	rep	movsb
	add	di,64
	add	si,64
	mov	cx,8
	rep	movsb
	add	di,64
	add	si,64
	mov	cx,8
	rep	movsb
	add	di,64
	add	si,64
	mov	cx,8
	rep	movsb
	pop	di
	add	di,8
	pop	ds
	pop	si
	jmp	short get_exit
get_screen:
	push	ds
	push	di
	mov	ax,SCREEN
	mov	ds,ax
	cld
	mov	dx,3ceh			; read plane 0
	mov	al,4
	out	dx,al
	inc	dx
	mov	al,0
	out	dx,al
	call	get_plane
	add	di,64
	mov	dx,3ceh			; plane 1
	mov	al,4
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al
	call	get_plane
	add	di,64
	mov	dx,3ceh			; plane 2
	mov	al,4
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	call	get_plane
	add	di,64
	mov	dx,3ceh			; plane 3
	mov	al,4
	out	dx,al
	inc	dx
	mov	al,3
	out	dx,al
	call	get_plane
	pop	di
	add	di,8
	pop	ds
get_exit:
	ret

; The eight bytes of a cell in one plane, from the screen to es:di.
get_plane:
	mov	al,byte ptr [si]
	stosb
	mov	al,byte ptr [si+40]
	stosb
	mov	al,byte ptr [si+80]
	stosb
	mov	al,byte ptr [si+120]
	stosb
	mov	al,byte ptr [si+160]
	stosb
	mov	al,byte ptr [si+200]
	stosb
	mov	al,byte ptr [si+240]
	stosb
	mov	al,byte ptr [si+280]
	stosb
	ret

; Restore cell bx at di from the buffer at si, if it still has its mark.
uncover_cell:
	mov	al,byte ptr [bx]
	and	byte ptr [bx],0bfh
	and	al,40h
	jne	put_cell
	add	si,8
	ret

; Draw the cell at cs:si at di on the screen, and go to the next one.
put_cell:
	push	ds
	push	es
	push	di
	push	si
	mov	ax,SCREEN
	mov	es,ax
	mov	ax,cs
	mov	ds,ax
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,1
	out	dx,al
	call	put_plane
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,2
	out	dx,al
	call	put_plane
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,4
	out	dx,al
	call	put_plane
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,8
	out	dx,al
	call	put_plane
	pop	si
	add	si,8
	pop	di
	pop	es
	pop	ds
	ret

; The same for one plane.
put_plane:
	push	di
	mov	dx,39
	mov	cx,8
put_line:
	movsb
	add	di,dx
	loop	put_line
	add	si,64
	pop	di
	ret

; Shift dl lines of the arrow at si by cl dots into three cells each, 8 bytes apart.
shift_shape:
	push	dx
	mov	ax,word ptr [si]
	shr	ax,cl
	mov	byte ptr [di],ah
	mov	byte ptr [di+8],al
	mov	ax,word ptr [si+32]
	shr	ax,cl
	mov	byte ptr [di+72],ah
	mov	byte ptr [di+80],al
	mov	ax,word ptr [si+64]
	shr	ax,cl
	mov	byte ptr [di+144],ah
	mov	byte ptr [di+152],al
	mov	ax,word ptr [si+96]
	shr	ax,cl
	mov	byte ptr [di+216],ah
	mov	byte ptr [di+224],al
	mov	ah,byte ptr [si]
	shr	ax,cl
	mov	byte ptr [di+16],al
	mov	ah,byte ptr [si+32]
	shr	ax,cl
	mov	byte ptr [di+88],al
	mov	ah,byte ptr [si+64]
	shr	ax,cl
	mov	byte ptr [di+160],al
	mov	ah,byte ptr [si+96]
	shr	ax,cl
	mov	byte ptr [di+232],al
	add	si,2
	inc	di
	pop	dx
	dec	dl
	je	shift_exit
	jmp	shift_shape
shift_exit:
	ret

; The same for its mask; what comes in from the left is empty.
shift_mask:
	push	dx
	mov	ax,word ptr [si]
	shr	ax,cl
	mov	byte ptr [di],ah
	mov	byte ptr [di+8],al
	mov	ah,byte ptr [si]
	xor	al,al
	shr	ax,cl
	mov	byte ptr [di+16],al
	add	si,2
	inc	di
	pop	dx
	dec	dl
	jne	shift_mask
	ret

; Draw the moved arrow on top of the background in work.
mix_shape:
	mov	si,offset shape_now
	mov	di,offset work
	mov	cx,4
mix_plane:
	push	cx
	mov	bx,offset mask_now
	mov	cx,72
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
	pop	cx
	loop	mix_plane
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
	mov	bx,64
	mov	cx,8
	rep	movsb
	add	si,bx
	add	di,bx
	mov	cx,8
	rep	movsb
	add	si,bx
	add	di,bx
	mov	cx,8
	rep	movsb
	add	si,bx
	add	di,bx
	mov	cx,8
	rep	movsb
	pop	cx
	mov	si,offset shape_now
	mov	di,offset work
	mov	bx,offset mask_now
	add	bx,cx
	add	si,cx
	add	di,cx
	push	di
	mov	cx,8
draw_line:
	mov	al,byte ptr [si]
	mov	dl,byte ptr [bx]
	mov	dh,dl
	not	dh
	and	byte ptr [di],dh
	and	al,dl
	or	byte ptr [di],al
	mov	al,byte ptr [si+72]
	and	byte ptr [di+72],dh
	and	al,dl
	or	byte ptr [di+72],al
	mov	al,byte ptr [si+144]
	and	byte ptr [di+144],dh
	and	al,dl
	or	byte ptr [di+144],al
	mov	al,byte ptr [si+216]
	and	byte ptr [di+216],dh
	and	al,dl
	or	byte ptr [di+216],al
	inc	si
	inc	di
	inc	bx
	loop	draw_line
	pop	si
	pop	di
	call	put_cell
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,15
	out	dx,al
	ret

; unpack: Unpack a picture into a slot. [bp+12] file, [bp+14] position, long (the caller's length
;   at [bp+18] is not used), [bp+22] slot; [bp-2] segment of the slot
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
	je	unpack_end		; 0: the end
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
unpack_end:
	pop	di
	pop	si
	pop	es
	pop	ds
	mov	sp,bp
	pop	bp
	ret

; frames: Draw a list of frames of a picture on top of each other.
;   [bp+12] slot, [bp+14] x, [bp+16] y, [bp+18] left edge, [bp+20] right edge, in dots,
;   [bp+22] 1 mirrored, 2 upside down, [bp+24] 1: on the screen instead of the hidden page,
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
	mov	ax,255			; all dots in color 15, see-through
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
	mov	cl,5
	shl	ax,cl
	mov	cx,ax
	mov	bx,offset mirror
frames_mbyte:
	mov	al,byte ptr es:[di]
	xlat	byte ptr [bx]
	stosb
	loop	frames_mbyte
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
	push	cx
	mov	cx,4
frames_lines:
	mov	al,byte ptr [si]
	xchg	byte ptr [si+7],al
	mov	byte ptr [si],al
	mov	al,byte ptr [si+1]
	xchg	byte ptr [si+6],al
	mov	byte ptr [si+1],al
	mov	al,byte ptr [si+2]
	xchg	byte ptr [si+5],al
	mov	byte ptr [si+2],al
	mov	al,byte ptr [si+3]
	xchg	byte ptr [si+4],al
	mov	byte ptr [si+3],al
	add	si,8
	loop	frames_lines
	pop	cx
	loop	frames_tile
	pop	ds

; Make everything left of the left edge see-through: [bp-6] dots to go, [bp-10] column of
; tiles, [bp-8] from the end of a tile to the same column in the next row
frames_left:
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
	jb	frames_lpart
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
frames_lpart:
	mov	cx,word ptr [bp-6]
	mov	al,0ffh
	shr	al,cl
	mov	ah,al
	not	ah
	mov	word ptr [bp-12],ax
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_lrow:
	push	cx
	mov	cx,32
	mov	ax,word ptr [bp-12]
frames_lbyte:
	and	byte ptr [di],al
	or	byte ptr [di],ah
	inc	di
	loop	frames_lbyte
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_lrow

; And everything from the right edge on.
frames_right:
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
	sub	word ptr [bp-6],cx
	mov	ah,0ffh
	shl	ah,cl
	mov	al,ah
	not	al
	mov	word ptr [bp-12],ax
	mov	ax,word ptr [bp-2]
	dec	ax
	mov	cl,5
	shl	ax,cl
	mov	word ptr [bp-8],ax
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	cx,word ptr [bp-4]
	mov	di,word ptr [bp-10]
frames_rrow:
	push	cx
	mov	cx,32
	mov	ax,word ptr [bp-12]
frames_rbyte:
	and	byte ptr [di],ah
	or	byte ptr [di],al
	inc	di
	loop	frames_rbyte
	add	di,word ptr [bp-8]
	pop	cx
	loop	frames_rrow
	add	word ptr [bp-10],32
	jmp	frames_rcol

; Address on the page, and how far to shift into the first byte (x can be negative).
;   [bp-6] dots to shift, [bp-8] bits of the first and second byte that a tile's byte covers
frames_place:
	mov	ax,word ptr [bp+16]
	mov	bx,40
	mul	bx
	mov	di,ax
	mov	ax,word ptr [bp+14]
	test	ax,8000h
	je	frames_pos
	neg	ax
	mov	bx,ax
	mov	cl,3
	shr	ax,cl
	sub	di,ax
	and	bx,7
	je	frames_shift
	dec	di
frames_shift:
	mov	cx,8
	sub	cx,bx
	and	cl,7
	mov	ax,0ff00h
	shr	ax,cl
	mov	word ptr [bp-6],cx
	xchg	ah,al
	mov	word ptr [bp-8],ax
	jmp	short frames_draw
frames_pos:
	mov	cl,3
	shr	ax,cl
	add	di,ax
	mov	cx,word ptr [bp+14]
	and	cx,7
	mov	ax,0ff00h
	shr	ax,cl
	mov	word ptr [bp-6],cx
	xchg	ah,al
	mov	word ptr [bp-8],ax
frames_draw:
	mov	bx,word ptr cs:blk_page+2
	mov	es,bx
	mov	ax,word ptr cs:blk_load+2
	mov	ds,ax
	mov	si,0
	mov	cx,word ptr [bp-4]
	test	word ptr [bp+24],1
	je	frames_drow
	mov	dx,3c4h			; map mask and bit mask, for drawing on the screen
	mov	al,2
	out	dx,al
	mov	dx,3ceh
	mov	al,8
	out	dx,al

; Row of tiles, tile, line. The dots are the bytes of four planes, 8 apart.
frames_drow:
	push	cx
	push	di
	mov	word ptr [bp-12],di
	mov	cx,word ptr [bp-2]
frames_dtile:
	push	cx
	mov	cx,8
frames_dline:
	push	cx
	cmp	di,1680h		; below line 144, the maze view ends
	jb	frames_dots
	jmp	frames_dnext
frames_dots:
	mov	cx,word ptr [bp-6]
	mov	bh,byte ptr [si]	; color 15 is see-through: 1 in all planes
	and	bh,byte ptr [si+8]
	and	bh,byte ptr [si+16]
	and	bh,byte ptr [si+24]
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
	test	word ptr [bp+24],1
	je	frames_hid0
	push	es
	push	dx
	push	ax
	mov	dx,3c5h
	mov	al,1
	out	dx,al
	mov	dx,3cfh
	mov	al,byte ptr [bp-8]	; only these dots change
	out	dx,al
	mov	ax,SCREEN
	mov	es,ax
	mov	al,byte ptr es:[di]	; fills the latches of the card
	pop	ax
	mov	byte ptr es:[di],al
	mov	dx,3cfh
	mov	al,byte ptr [bp-7]
	out	dx,al
	mov	al,byte ptr es:[di+1]
	mov	byte ptr es:[di+1],ah
	pop	dx
	pop	es
	jmp	short frames_p1
frames_hid0:
	mov	word ptr es:[di],ax
frames_p1:
	mov	ah,byte ptr [si+8]
	shr	ax,cl
	and	ax,bx
	xchg	ah,al
	mov	word ptr [bp-10],ax
	mov	ax,word ptr es:[di+2000h]
	and	ax,dx
	or	ax,word ptr [bp-10]
	test	word ptr [bp+24],1
	je	frames_hid1
	push	es
	push	dx
	push	ax
	mov	dx,3c5h
	mov	al,2
	out	dx,al
	mov	dx,3cfh
	mov	ax,word ptr [bp-8]
	out	dx,al
	mov	ax,SCREEN
	mov	es,ax
	mov	al,byte ptr es:[di]
	pop	ax
	mov	byte ptr es:[di],al
	mov	dx,3cfh
	mov	al,byte ptr [bp-7]
	out	dx,al
	mov	al,byte ptr es:[di+1]
	mov	byte ptr es:[di+1],ah
	pop	dx
	pop	es
	jmp	short frames_p2
frames_hid1:
	mov	word ptr es:[di+2000h],ax
frames_p2:
	mov	ah,byte ptr [si+16]
	shr	ax,cl
	and	ax,bx
	xchg	ah,al
	mov	word ptr [bp-10],ax
	mov	ax,word ptr es:[di+4000h]
	and	ax,dx
	or	ax,word ptr [bp-10]
	test	word ptr [bp+24],1
	je	frames_hid2
	push	es
	push	dx
	push	ax
	mov	dx,3c5h
	mov	al,4
	out	dx,al
	mov	dx,3cfh
	mov	ax,word ptr [bp-8]
	out	dx,al
	mov	ax,SCREEN
	mov	es,ax
	mov	al,byte ptr es:[di]
	pop	ax
	mov	byte ptr es:[di],al
	mov	dx,3cfh
	mov	al,byte ptr [bp-7]
	out	dx,al
	mov	al,byte ptr es:[di+1]
	mov	byte ptr es:[di+1],ah
	pop	dx
	pop	es
	jmp	short frames_p3
frames_hid2:
	mov	word ptr es:[di+4000h],ax
frames_p3:
	mov	ah,byte ptr [si+24]
	shr	ax,cl
	and	ax,bx
	xchg	ah,al
	mov	word ptr [bp-10],ax
	mov	ax,word ptr es:[di+6000h]
	and	ax,dx
	or	ax,word ptr [bp-10]
	test	word ptr [bp+24],1
	je	frames_hid3
	push	es
	push	dx
	push	ax
	mov	dx,3c5h
	mov	al,8
	out	dx,al
	mov	dx,3cfh
	mov	ax,word ptr [bp-8]
	out	dx,al
	mov	ax,SCREEN
	mov	es,ax
	mov	al,byte ptr es:[di]
	pop	ax
	mov	byte ptr es:[di],al
	mov	dx,3cfh
	mov	al,byte ptr [bp-7]
	out	dx,al
	mov	al,byte ptr es:[di+1]
	mov	byte ptr es:[di+1],ah
	pop	dx
	pop	es
	jmp	short frames_dnext
frames_hid3:
	mov	word ptr es:[di+6000h],ax
frames_dnext:
	inc	si
	add	di,40
	pop	cx
	loop	frames_jline
	add	si,24
	inc	word ptr [bp-12]
	mov	di,word ptr [bp-12]
	pop	cx
	loop	frames_jtile
	pop	di
	add	di,320
	pop	cx
	loop	frames_jrow
	test	word ptr [bp+24],1
	je	frames_exit
	mov	dx,3c4h
	mov	al,2
	out	dx,al
	inc	dx
	mov	al,15
	out	dx,al
	mov	dx,3ceh
	mov	al,8
	out	dx,al
	inc	dx
	mov	al,0ffh
	out	dx,al
	jmp	short frames_exit
frames_jrow:
	jmp	frames_drow
frames_jtile:
	jmp	frames_dtile
frames_jline:
	jmp	frames_dline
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
	mov	cx,8
add_line:
	mov	bl,byte ptr [si]
	and	bl,byte ptr [si+8]
	and	bl,byte ptr [si+16]
	and	bl,byte ptr [si+24]
	mov	bh,bl			; see-through dots keep what is there
	not	bl
	mov	al,byte ptr [si]
	and	al,bl
	mov	ah,byte ptr es:[di]
	and	ah,bh
	or	al,ah
	mov	byte ptr es:[di],al
	mov	al,byte ptr [si+8]
	and	al,bl
	mov	ah,byte ptr es:[di+8]
	and	ah,bh
	or	al,ah
	mov	byte ptr es:[di+8],al
	mov	al,byte ptr [si+16]
	and	al,bl
	mov	ah,byte ptr es:[di+16]
	and	ah,bh
	or	al,ah
	mov	byte ptr es:[di+16],al
	mov	al,byte ptr [si+24]
	and	al,bl
	mov	ah,byte ptr es:[di+24]
	and	ah,bh
	or	al,ah
	mov	byte ptr es:[di+24],al
	inc	si
	inc	di
	loop	add_line
	pop	bx
	add	si,24
	add	di,24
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

codeseg	ends
	end
