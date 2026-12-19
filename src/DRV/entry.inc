; entry.inc: Entry points and the memory blocks.

; The program calls these addresses; it has them in its own table (video.inc).
entries	proc	far
	call	putc			; character of font 0
	ret
	call	putf			; character of fonts 1 to 4
	ret
	call	uncover			; background of a cell
	ret
	call	mshow			; show the mouse cursor
	ret
	call	mhide			; hide it
	ret
	call	mpoll			; clicked rectangle
	ret
	call	begin_draw		; before drawing on the screen
	ret
	call	end_draw		; after it
	ret
	call	page_cell		; cell from the hidden page
	ret
	call	unpack			; unpack a picture into a slot
	ret
	call	frames			; draw frames of a picture
	ret
	call	screen			; load a full screen
	ret
	call	pieces			; load MAZEDATA
	ret
	call	fill			; fill a rectangle
	ret
	call	show			; hidden page to the screen
	ret
	call	piece			; piece of the maze view
	ret
	call	flush			; forget a mouse click
	ret
entries	endp

; The program copies its own block table here (load_driver in video.inc): size in
; paragraphs and segment of each block, then has_mouse.
blk_pieces	dw	2000h,0		; MAZEDATA: pictures for the maze view
blk_page	dw	800h,0		; hidden page
blk_cells	dw	45h,0		; window of each character cell; 40h: the mouse cursor is on it
blk_font0	dw	40h,0		; font 0: one bit per dot
blk_font1	dw	100h,0		; fonts 1 to 4: colored
blk_font2	dw	100h,0
blk_font3	dw	100h,0
blk_font4	dw	100h,0
blk_slots	dw	1c00h,0		; pictures, see slots
blk_load	dw	140h,0		; for unpacking a file and for building a picture
blk_tree	dw	40h,0		; MISC.HDR
blk_driver	dw	240h,0		; this driver
has_mouse	db	0

; State of the mouse cursor. While drawing is set, the mouse handler leaves it alone.
cursor_on	db	0		; the cursor is on the screen
drawing	db	0			; 1 between begin_draw and end_draw

; Where the ten picture slots start in blk_slots, in paragraphs. Full screens go to slot 5.
slots	dw	0,180h,340h,600h,700h,0d00h,1300h,1900h,1a00h,1b00h

; MAZEDATA starts with the number of shapes (bitmaps) and of places (pieces), then 5 bytes
; for each shape: segment from the start of blk_pieces, offset, width in bytes, height;
; and for each place: shape, column on the screen, line, first column of the shape, columns.
shapes	dw	4			; offset of the shapes
places	dw	0			; of the places
