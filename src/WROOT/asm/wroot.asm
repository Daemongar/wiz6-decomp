; WROOT, CS:1462-36dc: the part of the resident code written in assembler, for Aztec's as.
; Check it with tools/asmmatch.py. Functions called from C have a _ at the end.

codeseg	segment para public 'code'
	assume	cs:codeseg

	public	video_init_
	public	video_done_
	public	load_font_
	public	set_glyphs_
	public	win_putc_
	public	putc_font_
	public	win_puts_
	public	puts_font_
	public	rand16_
	public	key_ready_
	public	read_key_
	public	flush_keys_
	public	wait_tenth_
	public	wait_short_
	public	set_bit_
	public	get_bit_
	public	set_field_
	public	get_field_
	public	bits_of_
	public	read_tree_
	public	huff_decode_
	public	redraw_all_
	public	win_draw_
	public	win_add_
	public	win_remove_
	public	win_hide_
	public	win_show_
	public	win_clear_
	public	win_fill_
	public	find_char_
	public	find_str_
	public	read_sound_
	public	start_sound_
	public	wait_sound_
	public	unpack_pic_
	public	put_frames_
	public	load_screen_
	public	load_pieces_
	public	fill_rect_
	public	show_rect_
	public	draw_piece_
	public	mouse_show_
	public	mouse_hide_
	public	mouse_poll_

; struct window (include/wiz.h)
W_W	equ	0			; size in characters
W_H	equ	1
W_X	equ	2			; place
W_Y	equ	3
W_LAYER	equ	4			; higher ones are on top
W_FLAGS	equ	5			; 1 hidden, 2 shows the hidden page
W_CX	equ	6			; cursor
W_CY	equ	7
W_FRAME	equ	8			; eight characters, see win_draw
W_CELLS	equ	16			; contents

	include	SOUND.INC
	include	VIDEO.INC
	include	OUTPUT.INC
	include	RANDOM.INC
	include	KEYS.INC
	include	BITS.INC
	include	HUFFMAN.INC
	include	WINDOW.INC
	include	STRINGS.INC
	include	SNDLOAD.INC
	include	DRIVER.INC

codeseg	ends
	end
