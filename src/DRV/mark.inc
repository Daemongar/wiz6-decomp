; mark.inc: Which cells the mouse cursor is on.

; flush: Forget a click that nobody has asked for.
flush:
	mov	word ptr cs:click_button,0
	ret

; Mark the cells the cursor is on with 40h in blk_cells.
mark_cells:
	mov	si,word ptr cs:old_cells
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	al,40h
	or	byte ptr [si],al
	cmp	byte ptr cs:old_cols,1
	je	mark_row2
	or	byte ptr [si+1],al
	cmp	byte ptr cs:old_cols,2
	je	mark_row2
	or	byte ptr [si+2],al
mark_row2:
	cmp	byte ptr cs:old_rows,1
	je	mark_exit
	or	byte ptr [si+40],al
	cmp	byte ptr cs:old_cols,1
	je	mark_row3
	or	byte ptr [si+41],al
	cmp	byte ptr cs:old_cols,2
	je	mark_row3
	or	byte ptr [si+42],al
mark_row3:
	cmp	byte ptr cs:old_rows,2
	je	mark_exit
	or	byte ptr [si+80],al
	cmp	byte ptr cs:old_cols,1
	je	mark_exit
	or	byte ptr [si+81],al
	cmp	byte ptr cs:old_cols,2
	je	mark_exit
	or	byte ptr [si+82],al
mark_exit:
	ret

; Remove the marks.
unmark_cells:
	mov	si,word ptr cs:old_cells
	mov	ax,word ptr cs:blk_cells+2
	mov	ds,ax
	mov	al,0bfh
	and	byte ptr [si],al
	and	byte ptr [si+1],al
	and	byte ptr [si+2],al
	and	byte ptr [si+40],al
	and	byte ptr [si+41],al
	and	byte ptr [si+42],al
	and	byte ptr [si+80],al
	and	byte ptr [si+81],al
	and	byte ptr [si+82],al
	ret
