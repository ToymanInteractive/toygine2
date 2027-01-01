/*
  Overlay of the ClownMDSDK cartridge linker script (SDK v4.0.0, cartridge.ld), kept under thirdparty per the
  dependency rules. md_create_rom() swaps this copy in as the sole -T script: the upstream script discards the
  sections crtbegin.o references (.dtors, .fini, .eh_frame, .tm_clone_table), which an ELF link must resolve.

  Diff from upstream:

  * .elf_end parks the empty crtend.o sections that define __DTOR_END__-style end markers at address 0, so the
    references in crtbegin's helper code resolve to zero, their upstream binary-output value, and the raw ROM
    stays byte-identical. It must precede .elf_only: input sections go to the first matching output section.
  * .elf_only collects the crtbegin-referenced sections into a NOLOAD section parked past the 4 MiB ROM window,
    where nothing else maps.
  * .debug_* leave /DISCARD/ and flow as orphans, so the ELF companion keeps DWARF; the raw ROM never carries
    them either way. /DISCARD/ keeps only .comment.

  Update this copy together with the ClownMDSDK version bump and re-verify the raw ROM against the upstream
  script's output.
*/

STARTUP(crt0-cartridge.o)
 # This is needed so that _EntryPoint is not
 # optimised-away due to being "unused".
ENTRY(_EntryPoint)
OUTPUT_FORMAT(binary)

MEMORY
{
	ROM (rx) : ORIGIN = 0x00000000, LENGTH = 4M
	RAM (rwx) : ORIGIN = 0xFFFF0000, LENGTH = 64K
}

SECTIONS
{
	.rom : {
		*(.text.init)  # crt0-cartridge.s
		*(.init)       # Global constructors
		*(.text.entry) # _EntryPoint
		*(.text)
		*(.text.*)
		*(.rodata)
		*(.rodata.*)
		. = ALIGN(4);
		*(.ctors)
		. = ALIGN(4);
	} > ROM

	.ram : {
		. = ALIGN(2);
	_DATA_ROM_START_ = LOADADDR(.ram);
	_DATA_RAM_START_ = .;
		*(.data)
		*(.data.*)
		. = ALIGN(4);
	_DATA_RAM_END_ = .;
	_DATA_SIZE_ = ABSOLUTE(_DATA_RAM_END_ - _DATA_RAM_START_);
	_DATA_LOOP_COUNT_ = ABSOLUTE(_DATA_SIZE_ / 16);
	_DATA_LOOP_OFFSET_ = ABSOLUTE(-(_DATA_SIZE_ % 16 / 4 * 2));
		. = ALIGN(2);
	} > RAM AT> ROM

	.bss : {
	_BSS_START_ = .;
		*(.bss)
		*(.bss.*)
		. = ALIGN(4);
	_BSS_END_ = .;
	_BSS_SIZE_ = ABSOLUTE(_BSS_END_ - _BSS_START_);
	_BSS_LOOP_COUNT_ = ABSOLUTE(_BSS_SIZE_ / 16);
	_BSS_LOOP_OFFSET_ = ABSOLUTE(-(_BSS_SIZE_ % 16 / 4 * 2));
	} > RAM

	.elf_end 0x00000000 (NOLOAD) : {
		*crtend.o(.dtors .fini .eh_frame .tm_clone_table)
	}

	.elf_only 0x400000 (NOLOAD) : {
		*(.dtors)
		*(.fini)
		*(.eh_frame)
		*(.tm_clone_table)
	}

	/DISCARD/ : {
		*(.comment)
	}
}
